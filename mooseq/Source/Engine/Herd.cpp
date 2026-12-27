#include "Herd.h"
#include <algorithm>
#include <cmath>

namespace copycow
{
float randomValue (uint32_t seed, uint32_t round, uint32_t step, uint32_t purpose) noexcept
{
    uint64_t x = ((uint64_t) seed << 32 | round) + 0x9e3779b97f4a7c15ull * (step * 16u + purpose + 1u);
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    x ^= x >> 31;
    return (float) (x >> 40) / 16777216.0f;
}

namespace
{
    int64_t floorDiv (int64_t a, int64_t b) noexcept { const auto q = a / b; return a % b < 0 ? q - 1 : q; }
    int wrap (int64_t a, int b) noexcept             { return (int) (a - floorDiv (a, b) * b); }

    float dice (const ArpSettings& s, int64_t number, uint32_t purpose) noexcept
    { return randomValue (s.seed, (uint32_t) (uint64_t) number, purpose, 5); }

    /** Place number `turn` in the walk over `size` places. */
    int walk (int order, int64_t turn, int size) noexcept
    {
        if (size < 2)
            return 0;
        const int last = size - 1;
        switch (order)
        {
            case backward:     return last - wrap (turn, size);
            case thereAndBack: { const int i = wrap (turn, 2 * last); return i <= last ? i : 2 * last - i; }
            case outIn:        { const int i = wrap (turn, size); return i % 2 ? last - i / 2 : i / 2; }
            case inOut:        { const int i = last - wrap (turn, size); return i % 2 ? last - i / 2 : i / 2; }
            case leader:       { const int i = wrap (turn, 2 * last); return i % 2 ? 1 + i / 2 : 0; }
            default:           return wrap (turn, size);
        }
    }

    Food swapped (float x, Food from) noexcept
    {
        static constexpr Food pot[] = { marble, marble, chili, apple, apple, salt, turnip, pumpkin, hay, empty };
        const auto f = pot[std::min (9, (int) (x * 10.0f))];
        return f == from ? marble : f;
    }
}

Loop loopOf (const ArpSettings& s) noexcept
{
    Loop l;
    l.length = 0;
    for (int i = 0; i < numSteps; ++i)
    {
        const bool full = s.belt[(size_t) i] != empty;
        if (s.skip && ! full)
            continue;
        l.index[(size_t) l.length] = (uint8_t) i;
        l.before[(size_t) l.length++] = (uint8_t) l.notes;
        l.notes += full ? 1 : 0;
    }
    if (l.length == 0)
        l.length = 1;                    // index[0] is an empty place
    return l;
}

int lineUp (const ArpSettings& s, int size, std::array<uint8_t, maxCows>& ranks) noexcept
{
    int n = 0;
    for (const auto r : s.line)
        if (r < size && n < size)
            ranks[(size_t) n++] = r;
    return n;
}

int64_t effective (const ArpSettings& s, const Loop& l, int64_t number) noexcept
{
    return s.keep ? s.keepFrom + wrap (number, l.length) : number;
}

double moodShift (const ArpSettings& s, const Loop& l, int64_t number) noexcept
{
    if (! s.drunk && ! s.stoned)
        return 0.0;
    const double feel = std::min (1.0, 0.375 / s.stepLength);
    double shift = 0;
    if (s.drunk)
    {
        const auto n = effective (s, l, number);
        shift = std::sin ((double) wrap (n, 4096) * 1.9 + (double) (s.seed % 97)) * (0.13 + 0.13 * s.wild) * (1.0 - 0.5 * s.swing) * feel;
        const double beat = (double) number * s.stepLength;
        if (std::abs (beat - std::round (beat)) < 1.0e-6)
            shift = std::abs (shift);
    }
    if (s.stoned)
        shift += (0.14 + 0.14 * s.wild) * feel;
    return shift;
}

void serve (const ArpSettings& s, const Loop& l, const Herd& herd, const Treats& treats, const Shake& by, int64_t number, Serving& r) noexcept
{
    const auto n = effective (s, l, number);
    const int at = wrap (number, l.length);
    r.index = l.index[(size_t) at];
    r.food = (Food) s.belt[(size_t) r.index];
    r.swapped = r.stuck = false;
    r.say = nothing;
    r.mouths = 0;
    r.octave = r.count = 0;

    const float wild = std::clamp ((float) s.wild + by.offset[targetWild], 0.0f, 1.0f);
    if (dice (s, n, 1) < wild * 0.55f * (r.food == empty ? 0.6f : 1.0f))
    {
        const auto was = r.food;
        r.food = swapped (dice (s, n, 2), was);
        r.swapped = r.food != was;
    }
    if (herd.size <= 0 || r.food == empty)
        return;
    if (dice (s, n, 3) >= 1.0f + by.offset[targetChance])
        return;
    if (s.stoned && dice (s, n, 4) < 0.07f + 0.16f * wild)
    {
        r.say = huh;                     // forgot it
        return;
    }

    // --- whose turn
    std::array<uint8_t, maxCows> ranks {};
    const int size = lineUp (s, herd.size, ranks);
    int64_t turn = floorDiv (n, l.length) * l.notes + l.before[(size_t) at];
    if (s.stoned)
    {
        const auto group = floorDiv (turn, 4);
        if (dice (s, group, 5) < 0.16f + 0.3f * wild)
        {
            turn = group * 4;            // hangs on one cow for a while
            r.stuck = true;
        }
    }
    turn += std::lround (by.offset[targetNote] * 4.0f);

    const int climb = std::clamp (s.climb, 1, 4);
    const bool all = s.order == choir;
    int place = s.order == diceOrder ? std::min (size * climb - 1, (int) (dice (s, turn, 6) * (float) (size * climb)))
              : all ? size * walk (thereAndBack, turn, climb)
                    : walk (s.order, turn, size * climb);
    int octave = place / size;
    place %= size;
    if (s.order == asPlayed)
        for (int i = 0; i < size; ++i)
            if (ranks[(size_t) i] == herd.pressed[(size_t) place]) { place = i; break; }

    if (s.drunk && ! all && size > 1 && dice (s, n, 7) < 0.1f + 0.25f * wild)
    {
        place = (place + (dice (s, n, 8) < 0.5f ? size - 1 : 1)) % size;
        r.say = dice (s, n, 9) < 0.5f ? hic : oops;
    }
    if (s.spaced)
    {
        const float x = dice (s, n, 10), reach = 0.14f + 0.36f * wild;
        if (x < reach)
        {
            octave += x < reach * 0.2f ? -1 : x < reach * 0.8f ? 1 : 2;
            r.say = x < reach * 0.35f ? wow : r.say;
        }
    }
    octave += (int) std::lround (by.offset[targetOctave] * 4.0f);

    // --- eating
    const auto bite = [&] (double when, double length, int cow, int pitch, float velocity, bool echo)
    {
        while (pitch > 127) pitch -= 12;
        while (pitch < 0)   pitch += 12;
        // The keys keep their dynamics: played at 100, the step sounds as served.
        const float v = std::clamp (velocity + by.offset[targetVelocity], 0.01f, 1.0f);
        if (r.count < Serving::most)
            r.bites[(size_t) r.count++] = { when, length, cow, pitch, std::clamp ((int) std::lround (v * 1.27f * (float) herd.velocity[(size_t) cow]), 1, 127), echo };
    };
    const double gate = std::clamp (s.gate + by.offset[targetGate], 0.01, 1.0);

    for (int i = all ? 0 : place; i < (all ? size : place + 1); ++i)
    {
        int cow = ranks[(size_t) i], up = octave;
        const auto food = treats[(size_t) cow] != empty ? treats[(size_t) cow] : r.food;
        float velocity = r.index % 4 == 0 ? 0.74f : r.index % 2 == 0 ? 0.64f : 0.58f;
        if (all)                  velocity *= 0.85f;
        if (food == marble && ! all)
        {
            cow = ranks[(size_t) std::min (size - 1, (int) (dice (s, n, 11) * (float) size))];
            up = std::min (std::max (2, climb) - 1, (int) (dice (s, n, 12) * (float) std::max (2, climb)));
            velocity = 0.45f + 0.5f * dice (s, n, 13);
        }
        if (s.asleep >> cow & 1)
        {
            r.say = r.say == nothing ? zzz : r.say;
            continue;                    // her turn is a rest
        }
        if (food == apple)   ++up;
        if (food == pumpkin) --up;
        if (food == salt)    velocity = 1.0f;
        const int pitch = herd.note[(size_t) cow] + 12 * up;
        double length = food == turnip ? std::max (1.9, gate) : gate;
        if (s.stoned)
            length *= 1.3;

        r.mouths |= (uint8_t) (1u << cow);
        r.octave = up;
        if (food == chili)
            for (int k = 0; k < 3; ++k)
                bite (k / 3.0, std::max (0.05, std::min (1.0, gate) / 3.0), cow, pitch, velocity * (1.12f - 0.2f * (float) k), false);
        else
            bite (0, length, cow, pitch, velocity, false);

        if (s.spaced && ! all)
            for (int k = 1; k <= 3; ++k)     // dotted eighths, rising
                bite (0.75 * k / s.stepLength, length * 0.7, cow, pitch + 12 * std::min (k - 1, 1), velocity * std::pow (0.42f + 0.22f * wild, (float) k), true);
    }
    if (r.mouths == 0)
        r.octave = 0;
}
}
