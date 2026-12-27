#pragma once
#include "Types.h"

namespace copycow
{
/** Tracks which keys are down. Separate per channel, so the same pitch arriving
    on two channels is only released once both have let go. */
class HeldNotes
{
public:
    void handle (const MidiIn&) noexcept;
    void clear() noexcept;
    /** HOLD: released keys keep playing until the first key of a new chord. */
    void setLatch (bool) noexcept;

    int size() const noexcept                 { return count; }
    /** Pitches in ascending order. */
    int note (int index) const noexcept       { return sorted[(size_t) index]; }
    /** Which of the sorted pitches was pressed first, second, ... */
    int pressed (int turn) const noexcept     { return byTime[(size_t) turn]; }
    int velocity (int index) const noexcept   { return velocities[(size_t) note (index)]; }
    bool contains (int pitch) const noexcept  { return down[(size_t) pitch] != 0 || sustained[(size_t) pitch] != 0 || latched[(size_t) pitch]; }

private:
    void rebuild() noexcept;
    bool anyKeyDown() const noexcept;

    std::array<uint16_t, 128> down {};       // one bit per channel: key is down
    std::array<uint16_t, 128> sustained {};  // released, but pedal is holding it
    std::array<uint8_t, 128> velocities {};
    std::array<uint8_t, 128> sorted {};
    std::array<uint8_t, 128> byTime {};
    std::array<uint32_t, 128> pressedAt {};
    uint32_t presses = 0;
    std::array<bool, 128> latched {};
    uint16_t pedal = 0;
    bool latch = false;
    int count = 0;
};
}
