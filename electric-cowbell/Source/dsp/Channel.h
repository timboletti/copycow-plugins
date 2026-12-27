// One of the two independent synthesis channels: trigger input, voices, LFO, S/H, output stage.
#pragma once
#include "../ParamDefs.h"
#include "Common.h"
#include "SyncussionModes.h"
#include "Oscillator.h"
#include "Envelopes.h"
#include "Filters.h"
#include "Lfo.h"

namespace zap
{
class Channel
{
public:
    static constexpr int MaxVoices = 8;

    void prepare (double sampleRate, int channelIndex)
    {
        fs = sampleRate;
        os = fs < 60000 ? 4 : fs < 120000 ? 2 : 1;
        dt = (float) (1.0 / (fs * os));
        dtBase = (float) (1.0 / fs);
        noiseGain = 0.55f * std::sqrt ((float) (1.0 / dt / 48000.0));
        rng.s = 0x1234567u + 7919u * (uint32_t) channelIndex;
        for (auto& s : sm) s.prepare (fs, 6.0);
        quick = false;
        for (int i = 0; i < MaxVoices; ++i)
        {
            auto& v = voices[i];
            v = VoiceX();
            // fixed component tolerances, different per channel and voice
            Rng t; t.s = 0xA5A5A5u * (uint32_t) (i + 1) + 0x3779u * (uint32_t) (channelIndex + 1);
            for (int k = 0; k < 8; ++k) t.next();
            v.o1.skew = 0.5f + 0.012f * t.bi(); v.o2.skew = 0.5f + 0.012f * t.bi();
            v.tol2 = 0.004f * t.bi();
            v.o1.phase = t.uni(); v.o2.phase = t.uni();
        }
        d1.reset(); d2.reset();
        lfo.phase = 0.13f + 0.41f * (float) channelIndex; lfo2 = Lfo2();
        for (auto& a : ap) a.reset();
        apLen[0] = (int) (0.00236 * fs); apLen[1] = (int) (0.00502 * fs); apLen[2] = std::min (2047, (int) (0.00827 * fs));
        first = true; active = false; driftZ[0] = driftZ[1] = 0; stepVal = 0;
    }

    // The stereo picture beyond 100 %: amount 0..1, side -1 left, +1 right, 0 stays in the middle. Call before setParams.
    void setStage (float amount, float side) { set (sApart, 0.55f * amount * side); set (sSwing, amount); set (sWide, 0.12f * amount); }

    // Copies the current settings; values are smoothed inside render().
    void setParams (const float* p, bool extended, bool modeENoise)
    {
        ext = extended;
        auto sw = [p] (int i) { return (int) std::lround (p[i]); };
        const auto& m = modeSetup (sw (pMode));
        auto x = [&] (int i, float neutral) { return ext ? p[i] : neutral; };
        const float bal = x (xMix, 0);
        float l1 = m.osc1, l2 = m.osc2;
        if (sw (pMode) != 5) { // the balance control fades the other oscillator in or out
            if (bal < 0) { l1 += -bal * (1.0f - l1); l2 *= 1.0f + bal; } else { l2 += bal * (1.0f - l2); l1 *= 1.0f - bal; } }
        set (sL1, l1); set (sL2, l2);
        set (sNoise, (sw (pMode) == 4 && ! modeENoise ? 0.0f : m.noise) + x (xNoise, 0) * 0.8f);
        set (sFm, m.fm + 4.0f * x (xFM, 0) * x (xFM, 0));
        set (sInterval, m.interval + x (xDetune, 0) / 12.0f);
        set (sEnvPitch, m.envPitch); set (sCut, m.cutoff); set (sSaw, m.saw);
        tuneX = p[pTune] * 0.1f;
        set (sTune, 6.0f * tuneX + p[pPedal] / 12.0f);
        set (sWidth, p[pWidth] * 0.1f);
        t40 = (float) decaySec (p[pDecay] * 0.1, tuneX);
        sweepT = (float) sweepSec (p[pSwSpeed] * 0.1);
        const int dir = sw (pSwDir);
        set (sSweep, (dir == 0 ? 1.0f : dir == 2 ? -1.0f : 0.0f) * m.sweep * (float) sweepOct (p[pSwRange] * 0.1));
        lfoRate = (float) lfoHz (p[pLfoSpeed] * 0.1);
        const int lw = sw (pLfoWave);
        const float dep = (float) lfoOct (p[pLfoDepth] * 0.1);
        if (lw == 1) set (sSwing, 0.0f); else sm[sSwing].target *= 0.45f; // no LFO, no movement
        set (sLfoSq, lw == 0 ? dep : 0.0f); set (sLfoTri, lw == 2 ? dep : 0.0f);
        const bool sh = sw (pSH) != 0;
        const bool stepped = ext && sw (xSHMode) == 1;
        shOct = sh ? x (xSHAmt, 1.0f) : 0.0f; set (sShHit, stepped ? 0.0f : shOct); set (sShStep, stepped ? shOct : 0.0f);
        muted = p[pMute] > 0.5f;
        set (sGain, (float) outGain (p[pOutput] * 0.1)); set (sPan, p[pPan]);
        sense = p[pSense] * 0.1f;

        wave1 = ext ? sw (xWave1) : 0; wave2 = ext ? sw (xWave2) : 0; phaseMode = ext ? sw (xPhase) : 0;
        attack = x (xAttack, 0) * 0.001f; hold = x (xHold, 0) * 0.001f; curve = x (xCurve, 0);
        gate = ext && p[xGate] > 0.5f; rel = x (xRelease, 60) * 0.001f;
        set (sPunch, x (xPAmt, 0) / 12.0f); punchT = x (xPTime, 20) * 0.001f;
        const int ft = ext ? sw (xFType) : 0;
        if (ft != 0) fltType = ft;
        set (sFltOn, ft != 0 ? 1.0f : 0.0f);
        set (sFltCut, std::log2 (x (xFCut, 2000))); set (sFltRes, x (xFRes, 0.2f)); set (sFltDrv, x (xFDrive, 0)); set (sFltEnv, x (xFEnv, 0));
        l2wave = sw (xL2Wave); l2rate = p[xL2Rate]; l2free = sw (xL2Sync) == 0;
        const float ld = x (xL2Depth, 0); const int dst = sw (xL2Dest);
        for (int i = 0; i < 5; ++i) set (sL2a + i, dst == i ? ld : 0.0f);
        set (sDrift, x (xDrift, 0)); set (sSat, x (xSat, 0)); set (sClip, x (xClip, 0)); set (sSpread, x (xSpread, 0));
        if (first) { for (auto& s : sm) s.z = s.target; first = false; }
    }
    void setQuick (bool q) // while a target is modulated, its smoothing gets out of the way of fast movements
    {
        if (q == quick) return;
        quick = q; for (int i : { sTune, sWidth, sSweep, sPunch, sNoise, sFltCut, sPan }) sm[i].prepare (fs, q ? 1.5 : 6.0);
    }
    void snapPitch() { sm[sTune].z = sm[sTune].target; }
    void setVoices (int n) { numVoices = std::clamp (ext ? n : 1, 1, MaxVoices); }
    void setBend (float oct) { bend = oct; }

    // velocity 0..1. Returns the strength that got through the SENSE control (0: below the threshold).
    float trigger (float velocity, int note, float keyOct)
    {
        float s = velocity * exp2Fast (6.0f * (sense - 0.5f));
        if (muted || s < 0.03f) return 0;
        s = std::min (s, 1.0f);
        int best = 0;
        if (numVoices > 1)
        {
            float low = 1e9f;
            for (int i = 0; i < numVoices; ++i) { const auto& v = voices[i]; const float l = v.eg.stage == HitEg::Idle ? -1.0f : v.eg.v; if (l < low) { low = l; best = i; } }
        }
        auto& v = voices[best];
        if (v.eg.stage == HitEg::Idle) // silent voices are not rendered: catch up the free-running oscillators
        {
            v.o1.phase = rng.uni(); v.o2.phase = rng.uni(); v.vcf.reset(); v.flt.reset(); v.filterCount = 0;
        }
        if (phaseMode == 1) { v.o1.phase = v.o1.skew * 0.5f; v.o2.phase = v.o2.skew * 0.5f; }
        else if (phaseMode == 2) { v.o1.phase = rng.uni(); v.o2.phase = rng.uni(); }
        v.eg.trigger (0.12f + 0.88f * s);
        v.sweep.trigger (fs * os);
        v.sh = lfo.triangle();
        v.punch = 1.0f; v.note = note; v.key = keyOct; v.held = true;
        v.hitDrift = rng.bi();
        if (! l2free) { lfo2.phase = 0; lfo2.rnd = lfo2.rng.bi(); }
        active = true;
        return s;
    }
    void noteOff (int note) { for (auto& v : voices) if (v.held && v.note == note) { v.held = false; if (gate) v.eg.release(); } }
    void silence() { for (auto& v : voices) { v.eg.v = 0; v.eg.stage = HitEg::Idle; } }

    // adds to L/R
    void render (float* L, float* R, int n)
    {
        peakEnv = 0;
        for (int i = 0; i < n; ++i)
        {
            for (auto& s : sm) s.tick();
            const float oldPhase = lfo.phase;
            lfo.advance (lfoRate, dtBase);
            if (lfo.phase < oldPhase) stepVal = rng.bi();
            driftTick();
            if (! active)
            {
                lfo2.phase += l2rate * dtBase; lfo2.phase -= std::floor (lfo2.phase);
                outputStage (0.0f, 0.0f, L[i], R[i]);
                continue;
            }
            const float l2 = lfo2.tick (l2rate, dtBase, l2wave);
            float buf[4];
            for (int k = 0; k < os; ++k) buf[k] = voicesTick (l2);
            shape (buf); // still oversampled: the harmonics it adds are filtered out on the way down instead of folding back
            float y = buf[0];
            if (os == 4) { const float a = d1.process (buf[0], buf[1]); const float b = d1.process (buf[2], buf[3]); y = d2.process (a, b); } // in this order: the filters have memory
            else if (os == 2) y = d2.process (buf[0], buf[1]);
            outputStage (y, l2, L[i], R[i]);
        }
        if (active)
        {
            bool any = false;
            for (auto& v : voices) { any |= v.eg.stage != HitEg::Idle; peakEnv = std::max (peakEnv, v.eg.v); }
            if (any) tail = (int) (0.25 * fs); // let the filters ring out
            else if ((tail -= n) <= 0) { active = false; d1.reset(); d2.reset(); }
        }
    }
    float envelope() const { return peakEnv; }
    int latency() const { return os == 4 ? 11 : os == 2 ? 7 : 0; }

private:
    enum { sL1, sL2, sNoise, sFm, sInterval, sEnvPitch, sCut, sSaw, sTune, sWidth, sSweep, sLfoSq, sLfoTri, sShHit, sShStep, sGain, sPan,
           sPunch, sFltOn, sFltCut, sFltRes, sFltDrv, sFltEnv, sL2a, sL2b, sL2c, sL2d, sL2e, sDrift, sSat, sClip, sSpread, sApart, sSwing, sWide, NumS };
    struct Voice
    {
        Vco o1, o2; HitEg eg; SweepEg sweep; WidthFilter vcf; ResoFilter flt;
        float sh = 0, punch = 0, key = 0, hitDrift = 0, tol2 = 0, last1 = 0; int note = -1, filterCount = 0; bool held = false;
    };
    struct Allpass { float z[2048] {}; int p = 0; void reset() { std::memset (z, 0, sizeof z); p = 0; }
        float tick (float x, int len, float g) { const float d = z[p]; const float y = d - g * x; z[p] = x + g * y; if (++p >= len) p = 0; return y; } };

    void set (int i, float v) { sm[i].target = v; }
    float s (int i) const { return sm[i].z; }

    void driftTick()
    {
        if (--driftCount > 0) return;
        driftCount = (int) (fs * 0.02);
        for (auto& z : driftZ) z = 0.985f * z + 0.17f * rng.bi() * 0.6f;
    }

    float voicesTick (float l2)
    {
        float sum = 0;
        const float common = s (sTune) + bend + s (sLfoSq) * lfo.square() + s (sLfoTri) * lfo.triangle()
                           + s (sShStep) * stepVal + s (sL2a) * s (sL2a) * 3.0f * l2;
        const float fmD = s (sFm) + s (sL2c) * 2.5f * (0.5f + 0.5f * l2);
        const float dr = s (sDrift);
        const float amp = 1.0f - s (sL2d) * (0.5f - 0.5f * l2);
        for (int vi = 0; vi < MaxVoices; ++vi)
        {
            auto& v = voices[vi];
            if (v.eg.stage == HitEg::Idle && v.filterCount == 0) continue;
            if (muted) v.eg.kill (dt);
            const float e = v.eg.tick (dt, attack, hold, t40, rel, curve);
            if (v.eg.stage == HitEg::Idle) { if (--v.filterCount <= 0) { v.filterCount = 0; v.vcf.reset(); v.flt.reset(); } }
            else v.filterCount = 8;
            const float sw = v.sweep.tick (dt, sweepT);
            v.punch -= v.punch * std::min (1.0f, dt * 3.0f / punchT);
            const float pitch = common + v.key + s (sSweep) * sw + s (sEnvPitch) * e + s (sShHit) * v.sh
                              + s (sPunch) * v.punch + dr * 0.02f * v.hitDrift;
            const float base = 30.0f * exp2Fast (std::clamp (pitch, -3.0f, 9.3f));
            const float f1 = base * (dr > 0 ? exp2Fast (dr * 0.05f * driftZ[0]) : 1.0f);
            const float a = v.o1.tick (f1, dt, 0.0f, wave1);
            v.last1 = a;
            float x = s (sL1) * a;
            if (s (sL2) > 1e-5f)
            {
                const float p2 = s (sInterval) + v.tol2 + fmD * a + dr * 0.05f * driftZ[1];
                const float b = v.o2.tick (std::min (base * exp2Fast (p2), 20000.0f), dt, s (sSaw), wave2);
                x += s (sL2) * b;
            }
            if (s (sNoise) > 1e-5f) x += s (sNoise) * noiseGain * rng.bi();
            if ((++v.ctr & 3) == 0 || v.ctr < 4) updateFilters (v, base, e, l2);
            float y = v.vcf.tick (x * 0.85f) * 1.18f;
            if (s (sFltOn) > 1e-4f)
            {
                const float dv = 1.0f + 9.0f * s (sFltDrv) * s (sFltDrv);
                const float in = s (sFltDrv) > 1e-4f ? tanhFast (y * dv) / (0.35f + 0.65f * tanhFast (dv)) : y;
                y += s (sFltOn) * (v.flt.tick (in, fltType) - y);
            }
            sum += tanhFast (y * e * amp * 0.9f) * 1.1f; // differential-pair VCA
        }
        return sum;
    }
    template <class V> void updateFilters (V& v, float base, float e, float l2)
    {
        v.vcf.set (base * 1.6f, s (sCut) + s (sWidth) * 6.5f * e, dt);
        if (s (sFltOn) > 1e-4f)
            v.flt.set (exp2Fast (std::clamp (s (sFltCut) + s (sFltEnv) * e + s (sL2b) * 3.0f * l2, 3.0f, 14.4f)), s (sFltRes), dt);
    }
    // SAT and CLIP. At zero the samples pass untouched.
    void shape (float* b) const
    {
        const float sa = s (sSat);
        if (sa > 1e-4f)
        {
            const float d = 1.0f + 11.0f * sa * sa, bias = 0.12f * sa, rest = tanhFast (bias), g = 1.0f / (0.45f + 0.55f * tanhFast (d));
            for (int k = 0; k < os; ++k) b[k] = (tanhFast (b[k] * d + bias) - rest) * g;
        }
        const float c = s (sClip);
        if (c > 1e-4f)
        {
            const float t = 1.0f - 0.75f * c, g = t / std::sqrt (t);
            for (int k = 0; k < os; ++k) b[k] = g * tanhFast (b[k] / t);
        }
    }
    void outputStage (float y, float l2, float& L, float& R)
    {
        dc += 0.0008f * (y - dc) * (float) (48000.0 / fs); y -= dc;
        y *= s (sGain);
        const float pan = std::clamp (s (sPan) + s (sL2e) * l2 + s (sApart) + s (sSwing) * lfo.triangle(), -1.0f, 1.0f);
        const float sp = std::min (1.0f, s (sSpread) + s (sWide));
        float side = 0;
        if (sp > 1e-4f) side = sp * 0.7f * ap[2].tick (ap[1].tick (ap[0].tick (y, apLen[0], 0.6f), apLen[1], 0.6f), apLen[2], 0.5f);
        // balance-style pan: centre is unity on both sides, so the mono original stays untouched
        L += (y + side) * std::min (1.0f, 1.0f - pan);
        R += (y - side) * std::min (1.0f, 1.0f + pan);
    }

    double fs = 48000; int os = 4; float dt = 1, dtBase = 1, noiseGain = 1;
    struct VoiceX : Voice { unsigned ctr = 0; };
    struct VoiceArr { VoiceX v[MaxVoices]; VoiceX& operator[] (int i) { return v[i]; } VoiceX* begin() { return v; } VoiceX* end() { return v + MaxVoices; } } voices;
    Smooth sm[NumS]; HalfBand d1, d2; Lfo lfo; Lfo2 lfo2; Rng rng; Allpass ap[3]; int apLen[3] { 113, 241, 397 };
    bool quick = false, ext = false, first = true, active = false, muted = false, gate = false, l2free = false;
    int numVoices = 1, wave1 = 0, wave2 = 0, phaseMode = 0, fltType = 1, l2wave = 0, tail = 0, driftCount = 0;
    float tuneX = 0, t40 = 1, sweepT = 1, lfoRate = 1, shOct = 0, sense = 0.5f, attack = 0, hold = 0, curve = 0, rel = 0.1f, punchT = 0.02f, l2rate = 1, bend = 0;
    float driftZ[2] {}, stepVal = 0, dc = 0, peakEnv = 0;
};
}
