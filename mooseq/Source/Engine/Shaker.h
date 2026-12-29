#pragma once
#include "Types.h"

namespace copycow
{
/** What the modulators can move. Saved with automation: the order is final. */
enum Target { targetNote, targetVelocity, targetGate, targetSwing, targetChance, targetWild, targetOctave, targetMarbles, targetMemory, targetDrunk, targetStoned, targetSpaced, targetLength, numTargets,
              firstRate = numTargets, firstDepth = firstRate + milkshake::kMods, allTargets = firstDepth + milkshake::kMods };
inline constexpr std::array<const char*, allTargets> targetNames
    { "NOTE", "VELOCITY", "GATE", "SWING", "CHANCE", "WILD", "OCTAVE", "MARBLES", "MEMORY", "DRUNK", "STONED", "SPACED OUT", "LENGTH",
      "MOD1 RATE", "MOD2 RATE", "MOD3 RATE", "MOD4 RATE", "MOD5 RATE", "MOD6 RATE", "MOD7 RATE", "MOD8 RATE",
      "MOD1 DEPTH", "MOD2 DEPTH", "MOD3 DEPTH", "MOD4 DEPTH", "MOD5 DEPTH", "MOD6 DEPTH", "MOD7 DEPTH", "MOD8 DEPTH" };

/** All modulators at one step. */
struct Shake
{
    std::array<float, numTargets> offset {};                  // to add to the 0..1 position of a control
    std::array<float, milkshake::kMods> out {}, rate {}, depth {};   // for the display: the bare shape, and how far RATE and DEPTH are pushed
};

/** MILK-SHAKE for a step sequencer. The kit's engine runs continuously; here a value only
    counts when a step plays, so the modulators are worked out per step. Synced shapes,
    RANDOM, WANDER and DICE depend on the song position alone: every playback is the same,
    at any block size. HIT jumps when a key is pressed, FOLLOW follows how hard. */
class Shaker
{
public:
    void rest() noexcept                      { state = {}; }
    void key (int velocity) noexcept;
    /** The modulators at a step; moves on to the step after it. */
    Shake step (double number, double stepLength, double bpm, const Mods&) noexcept;

    static bool isActive (const Mods&) noexcept;

private:
    struct State { std::array<double, milkshake::kMods> phase {}; std::array<float, milkshake::kMods> hit {}, follow {}, last {}; };
    State state;
};
}
