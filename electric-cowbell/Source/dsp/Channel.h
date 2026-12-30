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
        lfo.phase = 0.13f + 0.41f * (float) channelIndex;
        first = true; active = false;
    }

    // Copies the current settings; values are smoothed inside render().
    void setParams (const float* p, bool modeENoise)
    {
        auto sw = [p] (int k) { return (int) std::lround (p[k]); };
        const auto& m = modeSetup (sw (pMode));
        const float bal = p[xMix];
        float l1 = m.osc1, l2 = m.osc2;
        if (sw (pMode) != 5) { // the balance control fades the other oscillator in or out
            if (bal < 0) { l1 += -bal * (1.0f - l1); l2 *= 1.0f + bal; } else { l2 += bal * (1.0f - l2); l1 *= 1.0f - bal; } }
        set (sL1, l1); set (sL2, l2);
        set (sNoise, (sw (pMode) == 4 && ! modeENoise ? 0.0f : m.noise) + p[xNoise] * 0.8f);
        set (sFm, m.fm + 4.0f * p[xFM] * p[xFM]);
        set (sInterval, m.interval + p[xDetune] / 12.0f);
        set (sEnvPitch, m.envPitch); set (sCut, m.cutoff); set (sSaw, m.saw);
        const float tuneX = p[pTune] * 0.1f;
        set (sTune, 6.0f * tuneX + p[pPedal] / 12.0f);
        set (sWidth, p[pWidth] * 0.1f);
        t40 = (float) decaySec (p[pDecay] * 0.1, tuneX);
        sweepT = (float) sweepSec (p[pSwSpeed] * 0.1);
        set (sSweep, (sw (pSwDir) == kUp ? 1.0f : -1.0f) * m.sweep * (float) sweepOct (p[pSwRange] * 0.1));
        lfoRate = (float) lfoHz (p[pLfoSpeed] * 0.1);
        const bool square = sw (pLfoWave) == kSquare; const float dep = (float) lfoOct (p[pLfoDepth] * 0.1);
        set (sLfoSq, square ? dep : 0.0f); set (sLfoTri, square ? 0.0f : dep);
        set (sShHit, sw (pSH) != 0 ? 1.0f : 0.0f);
        muted = p[pMute] > 0.5f;
        set (sGain, (float) outGain (p[pOutput] * 0.1)); set (sPan, p[pPan]);
        sense = p[pSense] * 0.1f; wave = sw (xWave);
        if (first) { for (auto& x : sm) x.z = x.target; first = false; }
    }
    void setQuick (bool q) // while a target is modulated, its smoothing gets out of the way of fast movements
    {
        if (q == quick) return;
        quick = q; for (int i : { sTune, sWidth, sSweep, sL1, sL2, sFm, sNoise, sPan }) sm[i].prepare (fs, q ? 1.5 : 6.0);
    }
    void snapPitch() { sm[sTune].z = sm[sTune].target; }
    void setVoices (int n) { numVoices = std::clamp (n, 1, MaxVoices); }
    void setBend (float oct) { bend = oct; }
    void setDrift (int voice, float oct) { drift[voice] = oct; } // the circuit under the badge; 0 when it is CLEAN

    // velocity 0..1. Returns the strength that got through the SENSE control (0: below the threshold).
    float trigger (float velocity, float keyOct)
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
            v.o1.phase = rng.uni(); v.o2.phase = rng.uni(); v.vcf.reset(); v.filterCount = 0;
        }
        v.eg.trigger (0.12f + 0.88f * s);
        v.sweep.trigger (fs * os);
        v.sh = lfo.triangle();
        v.key = keyOct;
        active = true;
        return s;
    }
    void silence() { for (auto& v : voices) { v.eg.v = 0; v.eg.stage = HitEg::Idle; } }

    // adds to L/R
    void render (float* L, float* R, int n)
    {
        peakEnv = 0;
        for (int i = 0; i < n; ++i)
        {
            for (auto& s : sm) s.tick();
            lfo.advance (lfoRate, dtBase);
            if (! active) { outputStage (0.0f, L[i], R[i]); continue; }
            float buf[4] {};
            for (int k = 0; k < os; ++k) buf[k] = voicesTick();
            float y = buf[0];
            if (os == 4) { const float a = d1.process (buf[0], buf[1]); const float b = d1.process (buf[2], buf[3]); y = d2.process (a, b); } // in this order: the filters have memory
            else if (os == 2) y = d2.process (buf[0], buf[1]);
            outputStage (y, L[i], R[i]);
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
    float takePeak (int side) { const float p = peakOut[side]; peakOut[side] = 0; return p; } // for the channel's meter
    int latency() const { return os == 4 ? 11 : os == 2 ? 7 : 0; }

private:
    enum { sL1, sL2, sNoise, sFm, sInterval, sEnvPitch, sCut, sSaw, sTune, sWidth, sSweep, sLfoSq, sLfoTri, sShHit, sGain, sPan, NumS };
    struct Voice
    {
        Vco o1, o2; HitEg eg; SweepEg sweep; WidthFilter vcf;
        float sh = 0, key = 0, tol2 = 0; int filterCount = 0;
    };

    void set (int i, float v) { sm[i].target = v; }
    float s (int i) const { return sm[i].z; }

    float voicesTick()
    {
        float sum = 0;
        const float common = s (sTune) + bend + s (sLfoSq) * lfo.square() + s (sLfoTri) * lfo.triangle();
        for (int vi = 0; vi < MaxVoices; ++vi)
        {
            auto& v = voices[vi];
            if (v.eg.stage == HitEg::Idle && v.filterCount == 0) continue;
            if (muted) v.eg.kill (dt);
            const float e = v.eg.tick (dt, t40);
            if (v.eg.stage == HitEg::Idle) { if (--v.filterCount <= 0) { v.filterCount = 0; v.vcf.reset(); } }
            else v.filterCount = 8;
            const float sw = v.sweep.tick (dt, sweepT);
            const float pitch = common + v.key + drift[vi] + s (sSweep) * sw + s (sEnvPitch) * e + s (sShHit) * v.sh;
            const float base = 30.0f * exp2Fast (std::clamp (pitch, -3.0f, 9.3f));
            const float a = v.o1.tick (base, dt, 0.0f, wave);
            float x = s (sL1) * a;
            if (s (sL2) > 1e-5f)
            {
                const float p2 = s (sInterval) + v.tol2 + s (sFm) * a;
                const float b = v.o2.tick (std::min (base * exp2Fast (p2), 20000.0f), dt, s (sSaw), wave);
                x += s (sL2) * b;
            }
            if (s (sNoise) > 1e-5f) x += s (sNoise) * noiseGain * rng.bi();
            if ((++v.ctr & 3) == 0 || v.ctr < 4) v.vcf.set (base * 1.6f, s (sCut) + s (sWidth) * 6.5f * e, dt);
            const float y = v.vcf.tick (x * 0.85f) * 1.18f;
            sum += tanhFast (y * e * 0.9f) * 1.1f; // differential-pair VCA
        }
        return sum;
    }
    void outputStage (float y, float& L, float& R)
    {
        dc += 0.0008f * (y - dc) * (float) (48000.0 / fs); y -= dc;
        y *= s (sGain);
        const float pan = std::clamp (s (sPan), -1.0f, 1.0f);
        // balance-style pan: centre is unity on both sides, so the mono original stays untouched
        const float l = y * std::min (1.0f, 1.0f - pan), r = y * std::min (1.0f, 1.0f + pan); L += l; R += r;
        peakOut[0] = std::max (peakOut[0], std::fabs (l)); peakOut[1] = std::max (peakOut[1], std::fabs (r));
    }

    double fs = 48000; int os = 4; float dt = 1, dtBase = 1, noiseGain = 1;
    struct VoiceX : Voice { unsigned ctr = 0; };
    struct VoiceArr { VoiceX v[MaxVoices]; VoiceX& operator[] (int i) { return v[i]; } VoiceX* begin() { return v; } VoiceX* end() { return v + MaxVoices; } } voices;
    Smooth sm[NumS]; HalfBand d1, d2; Lfo lfo; Rng rng;
    bool quick = false, first = true, active = false, muted = false;
    int numVoices = 1, wave = 0, tail = 0;
    float t40 = 1, sweepT = 1, lfoRate = 1, sense = 0.5f, bend = 0, dc = 0, peakEnv = 0, peakOut[2] {}, drift[MaxVoices] {};
};
}
