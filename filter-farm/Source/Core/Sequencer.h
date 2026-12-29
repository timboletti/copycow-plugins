#pragma once
#include "Pattern.h"

/*  Position-locked step sequencer. No JUCE dependency.

    The current step is always calculated from a musical position, never by
    counting samples. Loops, jumps, tempo changes and offline bounces therefore
    land on the right step by construction. */
namespace fs
{
enum class Direction : int { Forward = 0, Reverse, PingPong, Random, Drunk };

struct SequencerSettings
{
    double stepBeats = 0.25;   // length of one step in quarter notes
    float  swing = 0.5f;       // 0.5 = straight, 0.75 = maximum
    int    length = 16;
    Direction direction = Direction::Forward;
    uint64_t seed = 1;
    double barBeats = 0;          // not 0: the pattern starts over every so many beats (used while LENGTH is being modulated)
    uint32_t playMask = 0xffff;   // steps that take part at all; the others are left out of the count

    bool operator== (const SequencerSettings& o) const
    {
        return same (stepBeats, o.stepBeats) && same (swing, o.swing) && length == o.length
            && direction == o.direction && seed == o.seed && same (barBeats, o.barBeats) && playMask == o.playMask;
    }
};

inline int wrap (int64_t n, int len) noexcept { auto m = (int) (n % len); return m < 0 ? m + len : m; }

/** Position inside a cycle of `len` steps, for each playing direction. `pass` changes on each host loop. */
inline int directedPosition (int64_t n, uint64_t pass, const SequencerSettings& s, int len) noexcept
{
    if (len == 1) return 0;

    switch (s.direction)
    {
        case Direction::Reverse:  return len - 1 - wrap (n, len);
        case Direction::PingPong:
        {
            const int period = 2 * len - 2, p = wrap (n, period);
            return p < len ? p : period - p;
        }
        case Direction::Random:
        {
            // Never the same step twice in a row: pick an offset from an independent anchor.
            const auto pick = [&] (int64_t k) { return std::min (len - 1, (int) (hash01 (s.seed, (uint64_t) k, pass * 2 + 101) * (float) len)); };
            const int here = pick (n);
            return (len > 2 && (n & 1) && (here == pick (n - 1) || here == pick (n + 1)))
                     ? [&] { for (int d = 1; d < len; ++d) { const int c = (here + d) % len; if (c != pick (n - 1) && c != pick (n + 1)) return c; } return here; }()
                     : here;
        }
        case Direction::Drunk:
        {
            // Random walk that returns to step 1 every 64 steps, so it stays position-locked.
            const int into = wrap (n, 64);
            const auto block = (uint64_t) ((n - into) / 64);
            int pos = 0;
            for (int i = 1; i <= into; ++i)
            {
                const float r = hash01 (s.seed, block * 64 + (uint64_t) i, pass * 2 + 77);
                pos += r < 0.50f ? 1 : r < 0.80f ? -1 : r < 0.92f ? 2 : 0;
                pos = wrap (pos, len);
            }
            return pos;
        }
        case Direction::Forward:
        default: return wrap (n, len);
    }
}

/** Number of steps in one cycle: the length, minus muted steps if they are skipped. */
inline int cycleLength (const SequencerSettings& s) noexcept
{
    const int len = std::clamp (s.length, 1, kNumSteps);
    int count = 0;
    for (int i = 0; i < len; ++i) count += (s.playMask >> i) & 1u ? 1 : 0;
    return count > 0 ? count : len;      // everything muted: keep counting normally
}

/** Maps a running step counter to a pattern step. */
inline int directedStep (int64_t n, uint64_t pass, const SequencerSettings& s) noexcept
{
    const int len = std::clamp (s.length, 1, kNumSteps), cycle = cycleLength (s);
    int k = directedPosition (n, pass, s, cycle);
    if (cycle == len) return k;
    for (int i = 0; i < len; ++i)
        if ((s.playMask >> i) & 1u) { if (k == 0) return i; --k; }
    return 0;
}

class Sequencer
{
public:
    struct Slot { int64_t index = 0; double start = 0, end = 0; };

    /** Finds the (swung) step slot containing a position given in beats. */
    static Slot locate (double beats, const SequencerSettings& s) noexcept
    {
        const double pos = beats / s.stepBeats;
        const auto pair = (int64_t) std::floor (pos * 0.5);
        const double base = 2.0 * (double) pair, split = base + 2.0 * (double) s.swing;
        Slot r;
        if (pos < split) { r.index = pair * 2;     r.start = base;  r.end = split; }
        else             { r.index = pair * 2 + 1; r.start = split; r.end = base + 2.0; }
        r.start *= s.stepBeats; r.end *= s.stepBeats;
        return r;
    }

    void restart() noexcept { valid = false; pass = 0; origin = 0; carry = false; }
    /** The host jumped back. `runOn` lets the pattern continue instead of starting over with the bar,
        so odd cycle lengths keep shifting against the loop. */
    void nextPass (bool runOn = false) noexcept
    {
        if (runOn && valid) { continueFrom = slot.index - origin + 1; carry = true; }
        else if (! runOn) ++pass;
        valid = false;
    }
    void requestResync() noexcept { resync = true; valid = false; }

    /** True if the next call of advance() starts something new. */
    bool due (double beats) const noexcept { return ! valid || beats < slot.start || beats >= slot.end; }

    /** Returns true when a new step begins at this position. */
    bool advance (double beats, const SequencerSettings& s) noexcept
    {
        if (valid && beats >= slot.start && beats < slot.end && s == settings)
            return false;

        const bool layoutChanged = valid && ! (s == settings);
        const auto oldIndex = slot.index;
        const auto oldStep = step;
        const bool wasValid = valid;
        settings = s;
        slot = locate (beats, s);
        if (resync) { origin = slot.index; resync = false; carry = false; }
        if (carry)  { origin = slot.index - continueFrom; carry = false; }
        auto count = slot.index - origin;
        if (s.barBeats > 0) count = slot.index - locate (std::floor (slot.start / s.barBeats + 1.0e-6) * s.barBeats + 1.0e-6, s).index;
        step = directedStep (count, pass, s);
        valid = true;

        // A live tweak of swing or length must not retrigger the step that is already sounding.
        if (layoutChanged && wasValid && slot.index == oldIndex && step == oldStep) return false;
        return true;
    }

    bool shouldPlay (float chance) const noexcept
    {
        if (chance >= 0.9999f) return true;
        return hash01 (settings.seed + 9001, (uint64_t) (slot.index - origin), pass) < chance;
    }

    double progress (double beats) const noexcept
    {
        const double len = slot.end - slot.start;
        return len > 0 ? std::clamp ((beats - slot.start) / len, 0.0, 1.0) : 0.0;
    }

    int  currentStep() const noexcept { return step; }
    Slot currentSlot() const noexcept { return slot; }

private:
    SequencerSettings settings;
    Slot slot;
    int64_t origin = 0, continueFrom = 0;
    uint64_t pass = 0;
    int step = 0;
    bool valid = false, resync = false, carry = false;
};
} // namespace fs
