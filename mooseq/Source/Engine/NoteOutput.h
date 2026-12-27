#pragma once
#include "Types.h"

namespace copycow
{
/** The only place that emits notes. Guarantees that every note-on gets exactly one
    note-off and that a pitch is never started twice without a release in between.

    Release times live on a running musical clock that ignores host jumps, so a
    loop boundary doesn't cut notes and tempo changes stretch them correctly. */
class NoteOutput
{
public:
    static constexpr int capacity = 2048;

    void beginBlock() noexcept                       { numEvents = 0; }
    void noteOn (int sample, int note, int velocity, double releaseAt) noexcept;
    void noteOff (int sample, int note) noexcept;
    void releaseAll (int sample) noexcept;

    /** Pitch with the earliest release time, or -1. */
    int nextRelease() const noexcept;
    double releaseTime (int note) const noexcept     { return releaseAt[(size_t) note]; }
    bool isSounding (int note) const noexcept        { return sounding[(size_t) note]; }
    int numSounding() const noexcept                 { return soundingCount; }

    int size() const noexcept                        { return numEvents; }
    const MidiOut& operator[] (int i) const noexcept { return events[(size_t) i]; }

private:
    std::array<MidiOut, capacity> events {};
    std::array<double, 128> releaseAt {};
    std::array<bool, 128> sounding {};
    int numEvents = 0;
    int soundingCount = 0;
};
}
