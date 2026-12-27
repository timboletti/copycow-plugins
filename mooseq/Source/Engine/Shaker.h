#pragma once
#include "Types.h"
#include "milkshake.h"

namespace copycow
{
/** What the modulators can move. Saved with automation: the order is final. */
enum Target { targetNote, targetVelocity, targetGate, targetSwing, targetChance, targetWild, targetMemory, numTargets };
inline constexpr std::array<const char*, numTargets + 2> targetNames
    { "NOTE", "VELOCITY", "GATE", "SWING", "CHANCE", "WILD", "MEMORY", "NEXT RATE", "NEXT DEPTH" };

/** All modulators at one step. */
struct Shake
{
    std::array<float, numTargets> offset {};                  // to add to the 0..1 position of a control
    std::array<float, milkshake::kMods> out {}, phase {};     // for the display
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
    Shake step (double number, double stepLength, double bpm, const milkshake::Settings&) noexcept;

    static bool isActive (const milkshake::Settings&) noexcept;

private:
    struct State { std::array<double, milkshake::kMods> phase {}; std::array<float, milkshake::kMods> hit {}, follow {}; float last = 0; };
    State state;
};
}
