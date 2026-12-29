#include "PitchForkCore.h"

namespace pitchfork
{
//==============================================================================
void Voice::prepare (std::unique_ptr<PitchEngine> e, double fs)
{
    engine = std::move (e);
    engine->prepare (fs);
    L = engine->latency();
    fadeLen = std::max (8, (int) (0.005 * fs));
    for (int c = 0; c < 2; ++c) { dryRing[c].prepare ((size_t) (L + 2 * kChunk)); ratioRing[c].prepare ((size_t) (L + 2 * kChunk)); }
    resyncRing.prepare ((size_t) (L + 2 * kChunk));
    start();
}

void Voice::start()
{
    engine->start();
    w = 0; wetGain = 0; sinceMove = 1 << 20;
    for (auto& r : dryRing) r.clear();
    for (auto& r : ratioRing) std::fill (r.data.begin(), r.data.end(), 1.0f);
    resyncRing.clear();
}

void Voice::process (const float* const* in, const float* const* ratio, const uint8_t* resync, float* const* wet, float* const* dry, int n)
{
    for (int i = 0; i < n; ++i)
    {
        ++w;
        for (int c = 0; c < 2; ++c)
        {
            dryRing[c][w] = in[c][i]; ratioRing[c][w] = ratio[c][i];
            dry[c][i] = dryRing[c][w - L]; rOut[c][i] = ratioRing[c][w - L];
        }
        resyncRing[w] = resync[i]; sOut[i] = resyncRing[w - L];
    }
    const float* ro[2] = { rOut[0], rOut[1] };
    engine->process ({ in, wet, ratio, ro, sOut, n });

    // Neutralstellung: steht der Pitch auf 0, laeuft das unveraenderte (verzoegerte) Original durch.
    // Der Blick fadeLen Samples voraus sorgt dafuer, dass die Blende vor der Bewegung fertig ist.
    const int look = std::min (fadeLen, L);
    const float inc = 1.0f / (float) fadeLen;
    for (int i = 0; i < n; ++i)
    {
        const int64_t t = w - n + 1 + i - L + look;
        const bool moving = ratioRing[0][t] != 1.0f || ratioRing[1][t] != 1.0f;
        sinceMove = moving ? 0 : std::min (sinceMove + 1, 1 << 20);
        const float target = sinceMove < look + 3 * fadeLen ? 1.0f : 0.0f;
        wetGain = target > wetGain ? std::min (1.0f, wetGain + inc) : std::max (target, wetGain - inc);
        if (wetGain < 1.0f)
            for (int c = 0; c < 2; ++c) wet[c][i] = wetGain <= 0.0f ? dry[c][i] : dry[c][i] + wetGain * (wet[c][i] - dry[c][i]);
    }
}

//==============================================================================
float PitchForkCore::semitonesToRatio (float st, Character c)
{
    if (st == 0.0f) return 1.0f;
    st = std::clamp (st, -48.0f, 48.0f);
    float r = std::exp2 (st / 12.0f);
    if (c == Character::tape && st < -24.0f) r *= std::max (0.0f, (36.0f + st) / 12.0f); // ab -24 HT bremst das Band, ab -36 HT steht es
    return r;
}

PitchForkCore::Slot PitchForkCore::slotFor (const CoreParams& p, bool linked)
{
    const int q = (int) p.quality;
    if (p.character == Character::tape) return (Slot) (tapeLow + q);
    return q == 0 ? tdLow : q == 1 ? tdBalanced : linked ? hqLinked : hqDual;
}

void PitchForkCore::prepare (double sr, const CoreParams& p)
{
    fs = sr;
    using TD = TimeDomainEngine;
    voices[tdLow].prepare (std::make_unique<TD> (TD::Config { 1, 24, 6, false }), fs);
    voices[tdBalanced].prepare (std::make_unique<TD> (TD::Config { 2, 50, 10, false }), fs);
    voices[hqLinked].prepare (std::make_unique<HybridEngine> (true), fs);
    voices[hqDual].prepare (std::make_unique<HybridEngine> (false), fs);
    // Tape bekommt exakt die Latenz des Clean-Modus gleicher Qualitaet: min + max = 2 * Latenz
    const double hqMs = 1000.0 * voices[hqLinked].latency() / fs;
    voices[tapeLow].prepare (std::make_unique<TD> (TD::Config { 1, 24, 6, true }), fs);
    voices[tapeBalanced].prepare (std::make_unique<TD> (TD::Config { 2, 50, 10, true }), fs);
    voices[tapeHigh].prepare (std::make_unique<TD> (TD::Config { 2, 2 * hqMs - 2, 12, true }), fs);
    mod.prepare (fs);
    formant.prepare (fs); drive.prepare (fs); driveHQ.prepare (fs); for (auto& q : dryHQ) q.prepare ((size_t) (TubeDriveHQ::latency + 2 * kChunk)); dryW = 0; ranPlain = true; ranHQ = false;
    shake.prepare (kOwnTargets, tPitch);
    for (auto& r : late) r.prepare ((size_t) (latencyOf (hqLinked) + 4 * kChunk));
    lateW = 0; follow = 0; hitNext = false; shakeTail = 0;
    followFall = std::exp (-1.0f / (float) (0.03 * fs));
    smoothFast = 1.0f - std::exp (-1.0f / (float) (0.003 * fs));
    xfadeLen = (int) (0.02 * fs);
    smooth = 1.0f - std::exp (-1.0f / (float) (0.01 * fs));
    mix = p.mix; gain = p.gain; dull = p.mod.stoned; for (auto& c : dullState) for (auto& s : c) s = 0;
    active = next = slotFor (p, p.mod.stereoPhase == 0 && p.mod.stereoSpread == 0);
    warm = xfade = 0;
    latencyNow = latencyOf (active);
}

void PitchForkCore::reset()
{
    mod.reset(); formant.reset(); drive.reset(); driveHQ.reset(); for (auto& q : dryHQ) q.clear(); ranPlain = true; ranHQ = false; shake.reset(); hitNext = false; follow = 0; shakeTail = 0; for (auto& c : dullState) for (auto& s : c) s = 0;
    for (auto& r : late) r.clear();
    active = next;
    warm = xfade = 0;
    voices[active].start();
    latencyNow = latencyOf (active);
}

int PitchForkCore::latencyFor (Quality q) const { return latencyOf (q == Quality::lowLatency ? tdLow : q == Quality::balanced ? tdBalanced : hqLinked); }

bool PitchForkCore::shakeActive (const milkshake::Settings& s)
{
    for (auto& m : s.slot)
    {
        if (std::abs (m.depth) >= 0.004f) return true;
        for (int t = 0; t < kAllTargets; ++t) if (std::abs (m.extra[t]) >= 0.004f) return true;
    }
    return false;
}

// Reglerweg je Ziel, gleiche Kennlinie wie die Parameter der Oberflaeche
struct TargetRange { float lo, hi, centre; };
static constexpr TargetRange targetRange[kOwnTargets] = { { -1, 1, 0 }, { -1, 1, 0 }, { 0, 500, 50 }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { -12, 12, 0 }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { -24, 12, -6 }, { 0, 1, 0.5f },
    { -1, 1, 0 }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { 0, 1000, 100 }, { 0, 2000, 200 }, { 1, 8, 4.5f }, { -60, 0, -30 }, { 0, 0.5f, 0.25f }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { 0, 1, 0.5f }, { 0, 1, 0.5f } };
static float toNorm (const TargetRange& r, float v)
{
    const float x = std::clamp ((v - r.lo) / (r.hi - r.lo), 0.0f, 1.0f), c = (r.centre - r.lo) / (r.hi - r.lo);
    return c == 0.5f || x <= 0 ? x : std::exp (std::log (x) * std::log (0.5f) / std::log (c));
}
static float fromNorm (const TargetRange& r, float x)
{
    const float c = (r.centre - r.lo) / (r.hi - r.lo);
    if (c != 0.5f && x > 0) x = std::exp (std::log (x) * std::log (c) / std::log (0.5f));
    return r.lo + (r.hi - r.lo) * x;
}

float PitchForkCore::shift (ModTarget t, float plain, float offset)
{
    if (offset == 0.0f) return plain;
    return fromNorm (targetRange[t], std::clamp (toNorm (targetRange[t], plain) + offset, 0.0f, 1.0f));
}

float PitchForkCore::shiftRate (ModParams& m, float offset)
{
    const float x = std::clamp (m.rateNorm + offset, 0.0f, 1.0f);
    if (m.sync)
    {
        const int k = (int) std::lround (x * (ModParams::numRates - 1));
        if (k != m.rateIndex) m.cycleBeats *= m.rateBeats[k] / m.rateBeats[m.rateIndex];
        return (float) k / (ModParams::numRates - 1);
    }
    static constexpr TargetRange hz { 0.02f, 20, 1 }; // wie der Regler Free Rate
    if (offset != 0) m.cycleHz *= fromNorm (hz, x) / fromNorm (hz, m.rateNorm);
    return x;
}

float PitchForkCore::shiftLength (ModParams& m, float offset)
{
    const int k = (int) std::lround (shift (tLength, (float) m.length, offset));
    if (k != m.length) { m.cycleBeats *= (double) k / m.length; m.cycleHz *= (double) m.length / k; }
    return toNorm (targetRange[tLength], (float) k);
}

float PitchForkCore::shiftLfoRate (ModParams& m, float offset)
{
    const float x = std::clamp (m.lfoNorm + offset, 0.0f, 1.0f);
    if (m.lfoSync) { const int k = (int) std::lround (x * (ModParams::numRates - 1)); if (k != m.lfoIndex) m.lfoBeats = m.rateBeats[k]; return (float) k / (ModParams::numRates - 1); }
    static constexpr TargetRange hz { 0.02f, 30, 2 }; // wie der Regler LFO Rate
    if (offset != 0) m.lfoHz *= fromNorm (hz, x) / fromNorm (hz, m.lfoNorm);
    return x;
}

float PitchForkCore::normalised (ModTarget t, const CoreParams& p)
{
    const float v[kOwnTargets] = { 0, p.mod.depth, p.mod.smoothMs, p.mod.mutate, p.mod.drift, p.mod.phase, p.mod.stereoSpread, p.formant, p.drive, p.mix, 20.0f * std::log10 (std::max (1.0e-6f, p.gain)), p.mod.rateNorm,
        p.mod.offset, p.mod.motion, p.mod.humanize, p.mod.stepChance, p.mod.attackMs, p.mod.releaseMs, (float) p.mod.length, 20.0f * std::log10 (std::max (1.0e-6f, p.mod.triggerThreshold)), p.mod.stereoPhase, p.mod.lfoDepth, p.mod.lfoNorm, p.mod.drunk, p.mod.stoned, p.mod.spaced };
    return toNorm (targetRange[t], v[t]);
}

void PitchForkCore::process (float* const* io, int ch, int n, const CoreParams& p, const Transport& t)
{
    Curve c;
    if (curveQueue.read (c)) mod.setCurve (c);
    Transport tr = t;
    const bool shaking = ! p.bypass && shakeActive (p.shake);
    if (! shaking) uiShake.store (0.0f, std::memory_order_relaxed);
    if (! shaking) for (int i = 0; i < milkshake::kMods; ++i) for (auto* o : { &shake.out[i], &shake.rateMod[i], &shake.depthMod[i] }) o->store (0.0f, std::memory_order_relaxed);
    for (int pos = 0; pos < n; pos += kChunk)
    {
        const int m = std::min (kChunk, n - pos);
        float* ptr[2] = { io[0] + pos, ch > 1 ? io[1] + pos : io[0] + pos };
        processChunk (ptr, ch, m, p, tr, shaking);
        tr.ppq += m * tr.bpm / 60.0 / fs;
    }
}

void PitchForkCore::processChunk (float* const* io, int ch, int n, const CoreParams& p, const Transport& t, bool shaking)
{
    constexpr int step = kChunk / 2; // 32 Samples: Rechenschritt der Modulation
    float in[2][kChunk], mono[kChunk], ratio[2][kChunk], wet[2][kChunk], dry[2][kChunk], wet2[2][kChunk], dry2[2][kChunk];
    uint8_t resync[kChunk];
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < 2; ++c) { const float v = io[c][i]; in[c][i] = std::isfinite (v) ? std::clamp (v, -64.0f, 64.0f) : 0.0f; }
        mono[i] = 0.5f * (in[0][i] + in[1][i]);
    }
    bool spreadMoves = false, rateMoves = false; float stonedNow = p.bypass ? 0.0f : p.mod.stoned;
    if (shaking) for (auto& s : p.shake.slot) rateMoves = rateMoves || std::abs (milkshake::amount (s, tRate)) >= 0.004f || std::abs (milkshake::amount (s, tLength)) >= 0.004f;
    if (! shaking)
    {
        mod.process (p.mod, t, mono, ratio[0], ratio[1], resync, n);
        for (int i = 0; i < n; ++i) { ++lateW; for (auto& r : late) r[lateW] = 0; }
    }
    else for (int pos = 0; pos < n; pos += step)
    {
        const int m = std::min (step, n - pos);
        for (int i = pos; i < pos + m; ++i) follow = std::max (std::max (std::abs (in[0][i]), std::abs (in[1][i])), follow * followFall);
        if (hitNext) { shake.hit(); hitNext = false; }
        const milkshake::Transport mt { t.playing, t.ppq + pos * t.bpm / 60.0 / fs + 1.0e-9, t.bpm }; // Rundungsfehler nicht ueber die Taktgrenze lassen
        shake.process (m / fs, p.shake, mt, follow);
        ModParams q = p.mod; q.fast = true;
        q.offset = shift (tFine, q.offset, shake.offset (tFine)) + shake.semitones();
        q.depth = shift (tDepth, q.depth, shake.offset (tDepth));
        q.smoothMs = shift (tSmooth, q.smoothMs, shake.offset (tSmooth));
        q.mutate = shift (tMutate, q.mutate, shake.offset (tMutate));
        q.drift = shift (tDrift, q.drift, shake.offset (tDrift));
        q.phase = shift (tPhase, q.phase, shake.offset (tPhase));
        q.stereoSpread = shift (tSpread, q.stereoSpread, shake.offset (tSpread));
        q.motion = shift (tMotion, q.motion, shake.offset (tMotion));
        q.humanize = shift (tHumanize, q.humanize, shake.offset (tHumanize));
        q.stepChance = shift (tSteps, q.stepChance, shake.offset (tSteps));
        q.attackMs = shift (tAttack, q.attackMs, shake.offset (tAttack));
        q.releaseMs = shift (tRelease, q.releaseMs, shake.offset (tRelease));
        q.stereoPhase = shift (tOffset, q.stereoPhase, shake.offset (tOffset));
        q.lfoDepth = shift (tLfoDepth, q.lfoDepth, shake.offset (tLfoDepth));
        q.drunk = shift (tDrunk, q.drunk, shake.offset (tDrunk)); q.stoned = shift (tStoned, q.stoned, shake.offset (tStoned)); q.spaced = shift (tSpaced, q.spaced, shake.offset (tSpaced));
        stonedNow = q.stoned; uiShake.store (shake.semitones(), std::memory_order_relaxed);
        if (const float o = shake.offset (tThresh); o != 0) q.triggerThreshold = std::pow (10.0f, 0.05f * shift (tThresh, 20.0f * std::log10 (std::max (1.0e-6f, q.triggerThreshold)), o));
        const float lfoNow = shiftLfoRate (q, shake.offset (tLfoRate));
        float rateNow = q.rateNorm, lengthNow = normalised (tLength, p); if (rateMoves) { q.rateMoves = true; rateNow = shiftRate (q, shake.offset (tRate)); lengthNow = shiftLength (q, shake.offset (tLength)); }
        spreadMoves = spreadMoves || q.stereoSpread != 0 || q.stereoPhase != 0;
        Transport ts = t; ts.ppq = t.ppq + pos * t.bpm / 60.0 / fs;
        mod.process (q, ts, mono + pos, ratio[0] + pos, ratio[1] + pos, resync + pos, m);
        for (int i = pos; i < pos + m; ++i)
        {
            hitNext = hitNext || (resync[i] != 0 && mod.currentCycleActive());
            ++lateW; for (int k = 0; k < 4; ++k) late[k][lateW] = shake.offset (tFormant + k);
        }
        for (int k = 0; k < kOwnTargets; ++k) uiTarget[k].store (shake.apply (k, normalised ((ModTarget) k, p)), std::memory_order_relaxed);
        uiTarget[tRate].store (rateNow, std::memory_order_relaxed); uiTarget[tLength].store (lengthNow, std::memory_order_relaxed); uiTarget[tLfoRate].store (lfoNow, std::memory_order_relaxed);
    }
    // Nach dem Abschalten laufen verzoegerte Werte noch aus
    shakeTail = shaking ? latencyOf (hqLinked) + kChunk : std::max (0, shakeTail - n);
    uiSemiL.store (ratio[0][n - 1], std::memory_order_relaxed);
    uiSemiR.store (ratio[1][n - 1], std::memory_order_relaxed);
    uiPhase.store (mod.currentPhase(), std::memory_order_relaxed);
    uiActive.store (mod.currentCycleActive(), std::memory_order_relaxed);

    bool same = p.mod.stereoPhase == 0 && p.mod.stereoSpread == 0 && ! spreadMoves;
    for (int i = 0; i < n; ++i)
    {
        const float l = ratio[0][i], r = ratio[1][i];
        same = same && l == r;
        ratio[0][i] = semitonesToRatio (l, p.character);
        ratio[1][i] = l == r ? ratio[0][i] : semitonesToRatio (r, p.character);
    }
    // Zurueck zum gekoppelten Vocoder erst, wenn L und R eine Weile gleich sind
    linkedHold = same ? std::min (linkedHold + n, (int) fs) : 0;
    const bool linked = same && (active != hqDual || linkedHold >= (int) (0.5 * fs));

    // Moduswechsel: neue Voice laeuft unhoerbar warm, dann Ueberblendung
    if (active == next)
        if (const Slot want = slotFor (p, linked); want != active)
        {
            next = want; voices[next].start(); warm = voices[next].warmup(); xfade = xfadeLen;
        }

    const float* inP[2] = { in[0], in[1] }; const float* rP[2] = { ratio[0], ratio[1] };
    float* wP[2] = { wet[0], wet[1] }; float* dP[2] = { dry[0], dry[1] };
    voices[active].process (inP, rP, resync, wP, dP, n);
    const bool fromHigh = isHigh (active), toHigh = isHigh (next); float high[kChunk]; // 0 = normaler Drive, 1 = HQ-Drive
    std::fill (high, high + n, fromHigh ? 1.0f : 0.0f);
    if (next != active)
    {
        float* w2[2] = { wet2[0], wet2[1] }; float* d2[2] = { dry2[0], dry2[1] };
        voices[next].process (inP, rP, resync, w2, d2, n);
        for (int i = 0; i < n; ++i)
        {
            if (warm > 0) { --warm; continue; }
            if (xfade > 0) --xfade;
            const float g = 1.0f - (float) xfade / (float) xfadeLen;
            if (fromHigh != toHigh) high[i] = toHigh ? g : 1.0f - g;
            for (int c = 0; c < 2; ++c) { wet[c][i] += g * (wet2[c][i] - wet[c][i]); dry[c][i] += g * (dry2[c][i] - dry[c][i]); }
        }
        if (warm == 0 && xfade == 0) { active = next; latencyNow.store (latencyOf (active), std::memory_order_relaxed); }
    }

    // Klangfarbe der gepitchten Stimme: erst Formant, dann Drive; Dry bleibt unberuehrt
    const float ratioOut = voices[active].ratioAtOutput (n);
    const bool moved = shakeTail > 0;
    // Beim Wechsel zwischen High Quality und den anderen Stufen laufen beide Drives, der neue schon waehrend des Vorlaufs
    const bool plain = ! (fromHigh && toHigh), hq = fromHigh || toHigh;
    if (plain && ! ranPlain) drive.jumpTo (driveHQ.current());
    if (hq && ! ranHQ) { driveHQ.reset(); driveHQ.jumpTo (drive.current()); for (auto& q : dryHQ) q.clear(); }
    ranPlain = plain; ranHQ = hq;
    for (int pos = 0, m; pos < n; pos += m)
    {
        m = moved ? std::min (step, n - pos) : n;
        float formantNow = p.formant, driveNow = p.drive, mixNow = p.mix, gainNow = p.gain;
        if (moved && ! p.bypass)
        {
            const int64_t at = lateW - n + pos + m - voices[active].latency();
            formantNow = shift (tFormant, formantNow, late[0][at]);
            driveNow = shift (tDrive, driveNow, late[1][at]);
            const int64_t after = at - (isHigh (active) ? TubeDriveHQ::latency : 0); // Mix und Gain liegen hinter dem Drive
            mixNow = shift (tMix, mixNow, late[2][after]);
            if (const float o = late[3][after]; o != 0) gainNow = std::pow (10.0f, 0.05f * shift (tLevel, 20.0f * std::log10 (std::max (1.0e-6f, gainNow)), o));
        }
        float* wq[2] = { wet[0] + pos, wet[1] + pos };
        float warp = formantNow == 0.0f ? 1.0f : std::exp2 (formantNow / 12.0f);
        if (! p.formantLink) warp /= std::max (0.05f, ratioOut);
        formant.process (wq, m, warp);
        float hqWet[2][kChunk], hqDry[2][kChunk];
        if (hq)
        {
            float* hw[2] = { hqWet[0], hqWet[1] };
            for (int c = 0; c < 2; ++c) std::copy (wq[c], wq[c] + m, hw[c]);
            driveHQ.process (hw, m, driveNow, moved);
            for (int i = 0; i < m; ++i) { ++dryW; for (int c = 0; c < 2; ++c) { dryHQ[c][dryW] = dry[c][pos + i]; hqDry[c][i] = dryHQ[c][dryW - TubeDriveHQ::latency]; } }
        }
        if (plain) drive.process (wq, m, driveNow, moved);
        if (hq) for (int i = 0; i < m; ++i)
        {
            const float g = high[pos + i];
            for (int c = 0; c < 2; ++c)
            {
                float &w = wet[c][pos + i], &d = dry[c][pos + i];
                if (g >= 1.0f) { w = hqWet[c][i]; d = hqDry[c][i]; } else if (g > 0.0f) { w += g * (hqWet[c][i] - w); d += g * (hqDry[c][i] - d); }
            }
        }

        if (stonedNow > 0 || dull > 0)   // zwei sanfte Tiefpaesse, 16 kHz bis 1,5 kHz
        {
            dull = std::abs (stonedNow - dull) < 1.0e-4f ? stonedNow : dull + (stonedNow - dull) * (1 - std::exp (-(float) m / (float) (0.02 * fs)));
            const float a = 1 - std::exp (-6.2831853f * 16000 * std::pow (0.094f, dull) / (float) fs), wetness = std::min (1.0f, 8 * dull);
            for (int c = 0; c < 2; ++c) for (int i = pos; i < pos + m; ++i) { auto& s = dullState[c]; s[0] += (wet[c][i] - s[0]) * a; s[1] += (s[0] - s[1]) * a; wet[c][i] += wetness * (s[1] - wet[c][i]); }
        }

        const float coef = moved ? smoothFast : smooth;
        for (int i = pos; i < pos + m; ++i)
        {
            mix += (mixNow - mix) * coef; gain += (gainNow - gain) * coef;
            if (std::abs (mixNow - mix) < 1.0e-5f) mix = mixNow;
            if (std::abs (gainNow - gain) < 1.0e-5f) gain = gainNow;
            float o[2];
            for (int c = 0; c < 2; ++c) o[c] = gain * (mix == 1.0f ? wet[c][i] : dry[c][i] + mix * (wet[c][i] - dry[c][i]));
            if (ch > 1) { io[0][i] = o[0]; io[1][i] = o[1]; } else io[0][i] = 0.5f * (o[0] + o[1]);
        }
    }
}
} // namespace pitchfork
