#pragma once
#include "Types.h"
#include "Shaker.h"

/** The music, as pure functions of the step number: the herd is the chord, the belt the pattern.
    The same place in the song always sounds the same. */
namespace copycow
{
/** Evenly spread 0..1, the same for the same numbers. */
float randomValue (uint32_t seed, uint32_t round, uint32_t step, uint32_t purpose) noexcept;

/** The held chord, lowest note first. */
struct Herd
{
    int size = 0;
    std::array<uint8_t, maxCows> note {}, velocity {}, pressed {};   // pressed: ranks in the order of the keys
};

enum Say { nothing, hic, oops, huh, zzz, wow };

/** One note. Times count in steps from the moment the step is due. */
struct Bite { double at = 0, length = 0.5; int cow = 0, pitch = 60, velocity = 100; bool echo = false; };

/** What a step serves. */
struct Serving
{
    static constexpr int most = 40;
    int64_t number = 0;                  // of the step, counted from the start of the song
    int index = 0;                       // place on the belt
    Foods foods = 0;                     // what is eaten, after WILD
    bool swapped = false, stuck = false;
    bool marble = false;                 // knocked by a marble
    int say = nothing, octave = 0;
    uint8_t mouths = 0;                  // who eats, one bit per rank
    int part = 0, figure = onward;       // of the pattern
    int64_t pass = 0;                    // LENGTH: how often the figure has begun
    bool anchor = false;                 // the first note of the round, left alone by chance
    int count = 0;
    std::array<Bite, most> bites;
};

/** Treats handed to single cows by hand. They come on top of what is on the belt. */
using Treats = std::array<Foods, maxCows>;

struct Loop
{
    std::array<uint8_t, numSteps> index {}, before {};   // place on the belt; notes before it
    int length = numSteps, notes = 0;
};
Loop loopOf (const ArpSettings&) noexcept;

/** Who stands where: ranks from left to right. Returns their number. */
int lineUp (const ArpSettings&, int herdSize, std::array<uint8_t, maxCows>&) noexcept;

/** With KEEP the song step is mapped into the kept round. */
int64_t effective (const ArpSettings&, const Loop&, int64_t number) noexcept;

/** How far DRUNK and STONED move a step, in steps. Never early on a beat, so that a song
    loop can't lose its first note. */
double moodShift (const ArpSettings&, const Loop&, int64_t number, const Shake& = {}) noexcept;

/** The part of the pattern a place in a round belongs to. */
int partOf (const ArpSettings&, int64_t round, int index) noexcept;
int figureOf (const ArpSettings&, int part) noexcept;
/** Where the figure of a step stands on the ladder: rank in the line plus herd size times octave, before any
    chance or food. -1 if the whole chord plays. */
int rungAt (const ArpSettings&, const Loop&, int herdSize, int64_t number) noexcept;

void serve (const ArpSettings&, const Loop&, const Herd&, const Treats&, const Shake&, int64_t number, Serving&) noexcept;
}
