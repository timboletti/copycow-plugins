// MILK-SHAKE inside the Cowbell: turns the parameters into modulator settings and moves the engine's copy of the state.
// Works on a grid of 32 samples that does not depend on the host's block size. The parameters themselves never change.
#pragma once
#include "Engine.h"
#include "milkshake.h"
namespace zap
{
static_assert (kMods == milkshake::kMods, "eight modulators");
constexpr int kTargetParam[kOwnTargets / 2] = { pTune, pDecay, pWidth, pSwRange, xMix, xNoise, xFM, pPan };
constexpr int targetIndex (int t) { return chParam (t / (kOwnTargets / 2), kTargetParam[t % (kOwnTargets / 2)]); }
constexpr bool isPitchTarget (int t) { return t < kOwnTargets && t % (kOwnTargets / 2) == 0; }
constexpr float kTuneSemis = 72.0f; // TUNE from end to end

inline milkshake::Slot modSlot (const State& s, int m)
{
    milkshake::Slot k; k.shape = (int) std::lround (s.mod (m, mShape)); k.sync = s.mod (m, mSync) > 0.5f; k.rate = s.mod (m, mRate); k.depth = s.mod (m, mDepth); k.target = (int) std::lround (s.mod (m, mTarget)); k.range = s.modRange (m);
    for (int t = 0; t < kTargets; ++t) k.extra[t] = s.mod (m, mCell + t);
    if (! s.modOn (m)) { k.depth = 0; for (auto& x : k.extra) x = 0; } // switched off: no effect, the settings stay in the parameters
    return k;
}
inline bool modActive (const milkshake::Slot& k) { for (int t = 0; t < kTargets; ++t) if (std::fabs (milkshake::amount (k, t)) > 0.004f) return true; return false; }

class Modulation
{
public:
    static constexpr int Grid = 32;
    milkshake::Engine mod;
    std::atomic<float> live[kOwnTargets] {}; // for the display: where each target is right now, 0..1

    void prepare (double sampleRate) { fs = sampleRate; uint32_t bits = 0; for (int t = 0; t < kOwnTargets; ++t) if (isPitchTarget (t)) bits |= 1u << t; mod.prepare (kOwnTargets, bits); left = 0; peak = 0; on = false; }

    // once per block, instead of Engine::setState
    void begin (Engine& e, const State& s, const milkshake::Transport& t)
    {
        base = s; transport = t; pos = 0; bool any = false, own = false; unsigned mask = 0;
        for (int m = 0; m < kMods; ++m) { auto& k = set.slot[m]; k = modSlot (s, m); any |= modActive (k); for (int i = 0; i < kOwnTargets; ++i) if (std::fabs (milkshake::amount (k, i)) > 0.004f) { own = true; mask |= 1u << i; } }
        if (! any || ! own) // nothing to move: exactly the plain engine
        {
            if (on) { mod.reset(); e.ch[0].setQuick (false); e.ch[1].setQuick (false); } 
            on = false; left = 0; e.setState (s); return;
        }
        if (! on) { on = true; left = 0; peak = 0; }
        for (int c = 0; c < 2; ++c) e.ch[c].setQuick (((mask >> (c * kOwnTargets / 2)) & 255u) != 0);
        apply (e);
    }
    void render (Engine& e, float* L, float* R, int n)
    {
        if (! on) { e.render (L, R, n); return; }
        while (n > 0)
        {
            if (left == 0) { step (e, Grid); left = Grid; peak = 0; }
            const int k = std::min (left, n); e.render (L, R, k);
            for (int i = 0; i < k; ++i) peak = std::max ({ peak, std::fabs (L[i]), std::fabs (R[i]) });
            L += k; R += k; n -= k; left -= k; pos += k;
        }
    }
    // right before a hit sounds: HIT and DICE have to be there from its first sample
    void hit (Engine& e) { if (! on) return; mod.hit(); step (e, 1); e.ch[0].snapPitch(); e.ch[1].snapPitch(); }

private:
    void step (Engine& e, int samples)
    {
        auto t = transport; t.ppq += (double) pos * t.bpm / 60.0 / fs;
        mod.process (samples / fs, set, t, std::min (1.0f, peak * 2.5f)); apply (e); // one hit peaks around 0.3 to 0.4: this lets FOLLOW use its whole range
    }
    void apply (Engine& e)
    {
        State s = base;
        for (int t = 0; t < kOwnTargets; ++t)
        {
            const int i = targetIndex (t); const auto& d = defOf (i); const float n = toNorm (d, base.v[i]);
            if (isPitchTarget (t)) { const float st = mod.semitones (t); if (st != 0) s.ch (channelOf (i), pPedal) += st; live[t].store (std::clamp (n + st / kTuneSemis, 0.0f, 1.0f), std::memory_order_relaxed); continue; }
            const float o = mod.offset (t); if (o != 0) s.v[i] = fromNorm (d, n + o);
            live[t].store (std::clamp (n + o, 0.0f, 1.0f), std::memory_order_relaxed);
        }
        e.setState (s);
    }
    double fs = 48000; State base; milkshake::Settings set; milkshake::Transport transport; int left = 0; int64_t pos = 0; float peak = 0; bool on = false;
};
}
