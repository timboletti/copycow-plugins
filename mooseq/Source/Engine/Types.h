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
inline constexpr int numDegrees = 6;

/** One step. A degree is a place in the held chord, not a pitch: 0 is its lowest
    note; past the top note it carries on an octave higher. */
struct Step
{
    int degree = 0;        // 0..numDegrees-1, or -1 for a rest
    int velocity = 100;    // 1..127
    int length = 100;      // percent of GATE, 5..200
    int chance = 100;      // percent, 0..100
    bool locked = false;   // marbles and RANDOM leave it alone

    bool operator== (const Step& o) const noexcept
    { return degree == o.degree && velocity == o.velocity && length == o.length && chance == o.chance && locked == o.locked; }
    bool operator!= (const Step& o) const noexcept { return ! (*this == o); }

    uint32_t pack() const noexcept
    {
        return (uint32_t) (degree + 1) | (uint32_t) velocity << 4 | (uint32_t) length << 11
             | (uint32_t) chance << 19 | (locked ? 1u << 26 : 0u);
    }
    static Step unpack (uint32_t v) noexcept
    {
        return { (int) (v & 15u) - 1, (int) (v >> 4 & 127u), (int) (v >> 11 & 255u), (int) (v >> 19 & 127u), (v >> 26 & 1u) != 0 };
    }
};
using Steps = std::array<Step, numSteps>;

struct ArpSettings
{
    double stepLength = 0.25;  // in quarter notes
    double gate = 0.5;         // 0..1 of a step
    double swing = 0.0;        // 0..1, delays every second step by up to half a step
    bool hold = false;
    bool marble = false;
    double wild = 0.0;         // 0..1, share of steps the marbles take over
    double memory = 0.0;       // 0..1, how much of the last round is repeated
    int style = 0;             // the ARP knob, see Styles.h
    bool skip = false;         // leave out steps that are off: loops shorter than 16
    uint32_t seed = 1;
    Steps steps {};
    milkshake::Settings mods;  // MILK-SHAKE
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
