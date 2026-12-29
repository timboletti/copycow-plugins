#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include "milkshake.h"

namespace copycow
{
using std::size_t;

struct MidiIn
{
    enum class Type : uint8_t { noteOn, noteOff, sustain, allNotesOff };
    Type type = Type::noteOn;
    int sample = 0;
    int channel = 1;   // 1..16
    int note = 0;      // 0..127, unused for sustain / allNotesOff
    int value = 0;     // velocity 1..127, or sustain 0..127
};

struct MidiOut
{
    int sample = 0;
    bool isOn = false;
    int note = 0;
    int velocity = 0;
};

/** Everything the engine needs to know about the host for one block. */
struct HostBlock
{
    int numSamples = 0;
    double sampleRate = 44100.0;
    double bpm = 120.0;
    bool playing = false;
    double ppq = 0.0;          // position of sample 0 in quarter notes
    bool looping = false;
    double loopStart = 0.0;
    double loopEnd = 0.0;
};

inline constexpr int numSteps = 16;
inline constexpr int maxCows = 6;

/** What lies on the belt decides how a note sounds. Saved as numbers: only ever append. */
enum Food : uint8_t { empty, hay, apple, pumpkin, turnip, chili, salt, marble, trough, numFoods };
inline constexpr std::array<const char*, numFoods> foodNames { "EMPTY", "HAY", "APPLE", "PUMPKIN", "TURNIP", "CHILI", "SALT", "MARBLE", "TROUGH" };
inline constexpr std::array<const char*, numFoods> foodHints { "REST", "PLAIN NOTE", "OCTAVE UP", "OCTAVE DOWN", "LONG NOTE", "THREE FAST BITES", "LOUD", "SURPRISE FROM YOUR CHORD", "ALL COWS AT ONCE" };
/** Several foods can share a place: one bit each, 0 is an empty place. */
using Foods = uint8_t;
constexpr Foods bit (Food f) noexcept               { return f == empty ? Foods (0) : Foods (1u << (f - 1)); }
constexpr bool has (Foods all, Food f) noexcept     { return (all & bit (f)) != 0; }
/** HAY only fills a place that has nothing else, APPLE and PUMPKIN replace each other. */
constexpr Foods with (Foods all, Food f) noexcept
{
    if (f == empty)   return 0;
    if (f == hay)     return bit (hay);
    if (f == apple)   all &= Foods (~bit (pumpkin));
    if (f == pumpkin) all &= Foods (~bit (apple));
    return Foods ((all & ~bit (hay)) | bit (f));
}
constexpr Foods without (Foods all, Food f) noexcept { return Foods (all & ~bit (f)); }
using Belt = std::array<Foods, numSteps>;

/** Whose turn it is. Runs over the herd as it stands, then CLIMB takes it up by octaves. */
enum Order { onward, backward, thereAndBack, outIn, inOut, leader, asPlayed, diceOrder, choir, stairs, split, stroll, shuffle, drawn, numOrders };
inline constexpr std::array<const char*, numOrders> orderNames { "UP", "DOWN", "UP DOWN", "OUT IN", "IN OUT", "PEDAL", "AS PLAYED", "DICE", "CHORD", "STAIRS", "SPLIT", "STROLL", "SHUFFLE", "DRAW" };
/** The ones to choose from. IN OUT and AS PLAYED left with 1.3.0 and only go on in old projects. */
inline constexpr std::array<int, 12> figures { onward, backward, thereAndBack, outIn, leader, stairs, split, stroll, shuffle, diceOrder, choir, drawn };

/** LENGTH: after so many notes a figure starts again. 0: never. */
inline constexpr std::array<int, 9> lengths { 0, 2, 3, 4, 5, 6, 8, 12, 16 };
inline constexpr int maxBars = 4, maxParts = 16;
enum Way { wayUp, wayDown, wayDice, numWays };

using Mods = milkshake::Settings;

struct ArpSettings
{
    double stepLength = 0.25;  // in quarter notes
    double gate = 0.5;         // 0..1 of a step
    double swing = 0.0;        // 0..1, delays every second step by up to half a step
    double wild = 0.0;         // 0..1, swaps food
    double drunk = 0.0, stoned = 0.0, spaced = 0.0;   // 0..1
    double marbles = 0.0;      // 0..1, share of the notes the marbles knock somewhere else
    double memory = 0.7;       // 0..1, how much of the last round comes back
    int climb = 1;
    int order = onward;        // the figure of the first part
    std::array<uint8_t, maxParts> figs {};   // of all the others; [0] is not used
    int bars = 1, split = 1;   // rounds until the parts repeat, and parts per round: 1, 2 or 4
    int length = 0;            // position in lengths
    int low = wayUp, high = wayDown;   // SPLIT
    std::array<std::array<uint8_t, numSteps>, maxBars> drawing {};   // DRAW: rung per place, for every bar
    int over = -1;             // a figure held down replaces all others
    int stutter = 0;           // 1..4: the steps from stutterFrom on again and again
    int64_t stutterFrom = 0;
    bool steady = true;        // chance leaves the first note of a round alone. Off in projects from before 1.3
    bool hold = false;
    bool skip = false;         // leave out empty places: loops shorter than 16
    bool jam = false;          // without any key the herd plays a chord of its own
    bool keep = false;         // plays the round starting at keepFrom again and again
    int64_t keepFrom = 0;
    bool restart = true;       // every part begins anew. Off: the way goes on across the rounds
    uint32_t seed = 1;
    Belt belt { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    std::array<uint8_t, maxCows> line { 0, 1, 2, 3, 4, 5 };   // who stands where: rank by pitch, left to right
    uint8_t asleep = 0;        // one bit per rank
    Mods mods;                 // MILK-SHAKE
};

/** Musical divisions. The order is saved with automation: only ever append. */
struct Division { const char* name; double quarters; };
inline constexpr std::array<Division, 21> divisions {{
    { "1/1D",  6.0 },        { "1/1",  4.0 },    { "1/1T",  8.0 / 3.0 },
    { "1/2D",  3.0 },        { "1/2",  2.0 },    { "1/2T",  4.0 / 3.0 },
    { "1/4D",  1.5 },        { "1/4",  1.0 },    { "1/4T",  2.0 / 3.0 },
    { "1/8D",  0.75 },       { "1/8",  0.5 },    { "1/8T",  1.0 / 3.0 },
    { "1/16D", 0.375 },      { "1/16", 0.25 },   { "1/16T", 1.0 / 6.0 },
    { "1/32D", 0.1875 },     { "1/32", 0.125 },  { "1/32T", 1.0 / 12.0 },
    { "1/64D", 0.09375 },    { "1/64", 0.0625 }, { "1/64T", 1.0 / 24.0 } }};
inline constexpr int defaultDivision = 13; // 1/16
}
