#pragma once
#include <array>
#include "milkshake.h"

/*  What MILK-SHAKE can move in FILTER-FARM: own targets first, then RATE of all eight modulators, then DEPTH of all eight.
    New own targets go directly before MOD1 RATE. Files store targets by name, so they keep working. */
namespace fs
{
enum ModTarget : int { mtCutoff = 0, mtResonance, mtDrive, mtMorph, mtGlide, mtRelease, mtMix, mtOutput,
                       mtInput, mtRate, mtSwing, mtLength, kNumOwnTargets };            // second line: new in 1.12
constexpr int kNumOldTargets = 8;                                                      // own targets up to 1.11
constexpr int kNumTargets = kNumOwnTargets + 2 * milkshake::kMods;

inline const char* const kTargetNames[kNumTargets]  = { "CUTOFF", "RESONANCE", "DRIVE", "MORPH", "GLIDE TIME", "RELEASE", "MIX", "OUTPUT", "INPUT", "RATE", "SWING", "LENGTH",
    "MOD1 RATE", "MOD2 RATE", "MOD3 RATE", "MOD4 RATE", "MOD5 RATE", "MOD6 RATE", "MOD7 RATE", "MOD8 RATE",
    "MOD1 DEPTH", "MOD2 DEPTH", "MOD3 DEPTH", "MOD4 DEPTH", "MOD5 DEPTH", "MOD6 DEPTH", "MOD7 DEPTH", "MOD8 DEPTH" };
inline const char* const kTargetIds[kNumTargets]    = { "Cutoff", "Resonance", "Drive", "Morph", "Glide", "Release", "Mix", "Output", "Input", "Rate", "Swing", "Length",
    "Mod1Rate", "Mod2Rate", "Mod3Rate", "Mod4Rate", "Mod5Rate", "Mod6Rate", "Mod7Rate", "Mod8Rate",
    "Mod1Depth", "Mod2Depth", "Mod3Depth", "Mod4Depth", "Mod5Depth", "Mod6Depth", "Mod7Depth", "Mod8Depth" };
constexpr int rateOf (int mod)  { return kNumOwnTargets + mod; }
constexpr int depthOf (int mod) { return kNumOwnTargets + milkshake::kMods + mod; }

/** Factory settings: everything prepared, all depths at 0. */
inline milkshake::Settings defaultModulation()
{
    using namespace milkshake;
    struct D { int shape, target; double beats; };
    static const D d[kMods] = { { Sine, mtCutoff, 4 }, { Wander, mtMorph, 8 }, { Hit, mtDrive, 0.5 }, { Random, mtResonance, 0.5 },
                                { Wander, mtGlide, 2 }, { Sine, mtMix, 1 }, { Hit, mtRelease, 1 }, { Dice, mtOutput, 1 } };
    Settings s;
    for (int i = 0; i < kMods; ++i) { s.slot[i].shape = d[i].shape; s.slot[i].target = d[i].target; s.slot[i].rate = rateForBeats (d[i].beats); }
    return s;
}

inline bool isActive (const milkshake::Slot& s)
{
    for (int t = 0; t < kNumTargets; ++t) if (std::fabs (milkshake::amount (s, t)) > 0.004f) return true;
    return false;
}

/** What the engine gets: a modulator that is switched off has no effect at all, not even when another
    one pushes its depth. Its settings stay as they are in the parameters. */
inline void silence (milkshake::Settings& s, const std::array<bool, milkshake::kMods>& on)
{
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        if (on[(size_t) i]) continue;
        s.slot[i].depth = 0.0f;
        for (auto& e : s.slot[i].extra) e = 0.0f;
        for (auto& other : s.slot)
        {
            if (other.target == depthOf (i)) other.depth = 0.0f;
            other.extra[depthOf (i)] = 0.0f;
        }
    }
}

/** RANDOM button of the drawer: 2 to 5 modulators on different targets, mostly in time. Levels, step rate and length are left alone. */
inline milkshake::Settings randomModulation (uint64_t seed)
{
    using namespace milkshake;
    Rng r (seed * 1231 + 7);
    int pool[] = { mtCutoff, mtResonance, mtDrive, mtMorph, mtGlide, mtRelease, mtMix, -1 };       // -1: the rate of another modulator
    for (int i = 7; i > 0; --i) std::swap (pool[i], pool[r.integer (i + 1)]);
    const int count = 2 + r.integer (4);
    if (std::find (pool, pool + count, (int) mtCutoff) == pool + count && r.chance (0.6f)) std::swap (pool[0], *std::find (pool, pool + 8, (int) mtCutoff));
    for (int i = 0; i < 8; ++i) if (pool[i] < 0) pool[i] = rateOf (i < count ? (i + 1) % count : 0);      // one that is active
    static constexpr double plain[] = { 8, 4, 3, 2, 1.5, 4.0 / 3, 1, 0.75, 2.0 / 3, 0.5, 1.0 / 3, 0.25 }, odd[] = { 12, 6, 5, 3.5, 2.5, 1.75, 1.25, 0.875, 0.375 };
    Settings s;
    for (int i = 0; i < kMods; ++i)
    {
        auto& m = s.slot[i];
        m.shape = r.integer (kNumShapes);
        m.target = pool[i];
        m.sync = r.chance (0.75f);
        m.rate = m.sync ? rateForBeats (r.chance (0.25f) ? odd[r.integer (9)] : plain[r.integer (12)]) : r.range (0.25f, 0.70f);
        float d = r.range (0.2f, 0.75f);
        if (m.target == mtMix || m.target == mtDrive) d *= 0.6f;
        m.depth = i < count ? (r.chance (0.35f) ? -d : d) : 0.0f;
    }
    return s;
}
} // namespace fs
