#pragma once
#include <array>
#include "milkshake.h"

/*  What MILKSHAKE can move in FILTER-FARM. Do not reorder or extend this list after a public release:
    automation of the target parameters stores the position in it. */
namespace fs
{
enum ModTarget : int { mtCutoff = 0, mtResonance, mtDrive, mtMorph, mtGlide, mtRelease, mtMix, mtOutput, kNumOwnTargets };
constexpr int kNumTargets = kNumOwnTargets + 2;     // plus NEXT RATE and NEXT DEPTH

inline const char* const kTargetNames[kNumTargets]  = { "CUTOFF", "RESONANCE", "DRIVE", "MORPH", "GLIDE TIME", "RELEASE", "MIX", "OUTPUT", "NEXT RATE", "NEXT DEPTH" };
inline const char* const kTargetIds[kNumTargets]    = { "Cutoff", "Resonance", "Drive", "Morph", "Glide", "Release", "Mix", "Output", "NextRate", "NextDepth" };
/** The host parameter behind each own target. */
inline const char* const kTargetParams[kNumOwnTargets] = { "cutoffOffset", "resOffset", "driveOffset", "morph", "glide", "release", "mix", "output" };

/** Factory settings: everything prepared, all depths at 0. */
inline milkshake::Settings defaultModulation()
{
    using namespace milkshake;
    struct D { int shape, target, note; };
    static const D d[kMods] = { { Sine, mtCutoff, 3 }, { Wander, mtMorph, 2 }, { Hit, mtDrive, 11 }, { Random, mtResonance, 11 },
                                { Wander, mtGlide, 5 }, { Sine, mtMix, 8 }, { Hit, mtRelease, 8 }, { Dice, mtOutput, 8 } };
    Settings s;
    for (int i = 0; i < kMods; ++i) { s.slot[i].shape = d[i].shape; s.slot[i].target = d[i].target; s.slot[i].rate = (float) d[i].note / 15.0f; }
    return s;
}

inline bool isActive (const milkshake::Slot& s)
{
    for (int t = 0; t < kNumTargets; ++t) if (std::fabs (milkshake::amount (s, t)) > 0.004f) return true;
    return false;
}

/** What the engine gets: a modulator that is switched off has no effect at all, not even when its
    left neighbour pushes its depth. Its settings stay as they are in the parameters. */
inline void silence (milkshake::Settings& s, const std::array<bool, milkshake::kMods>& on)
{
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        if (on[(size_t) i]) continue;
        s.slot[i].depth = 0.0f;
        for (auto& e : s.slot[i].extra) e = 0.0f;
        auto& left = s.slot[(i + milkshake::kMods - 1) % milkshake::kMods];
        if (left.target == kNumOwnTargets + 1) left.depth = 0.0f;
        left.extra[kNumOwnTargets + 1] = 0.0f;
    }
}

/** RANDOM button of the drawer: 2 to 5 modulators on different targets, mostly in time. Output level is left alone. */
inline milkshake::Settings randomModulation (uint64_t seed)
{
    using namespace milkshake;
    Rng r (seed * 1231 + 7);
    int pool[] = { mtCutoff, mtResonance, mtDrive, mtMorph, mtGlide, mtRelease, mtMix, kNumOwnTargets };
    for (int i = 7; i > 0; --i) std::swap (pool[i], pool[r.integer (i + 1)]);
    const int count = 2 + r.integer (4);
    if (std::find (pool, pool + count, (int) mtCutoff) == pool + count && r.chance (0.6f)) std::swap (pool[0], *std::find (pool, pool + 8, (int) mtCutoff));
    if (pool[count - 1] == kNumOwnTargets) std::swap (pool[count - 1], pool[0]);      // NEXT RATE needs an active neighbour
    Settings s;
    for (int i = 0; i < kMods; ++i)
    {
        auto& m = s.slot[i];
        m.shape = r.integer (kNumShapes);
        m.target = pool[i];
        m.sync = r.chance (0.75f);
        m.rate = m.sync ? (float) (2 + r.integer (12)) / 15.0f : r.range (0.25f, 0.70f);
        float d = r.range (0.2f, 0.75f);
        if (m.target == mtMix || m.target == mtDrive) d *= 0.6f;
        m.depth = i < count ? (r.chance (0.35f) ? -d : d) : 0.0f;
    }
    return s;
}
} // namespace fs
