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

    /** WILD: something on top, something else, or nothing at all. */
    Foods swapped (float x, float how, Foods from) noexcept
    {
        static constexpr Food pot[] = { marble, marble, chili, chili, apple, apple, salt, turnip, pumpkin, trough };
        const auto f = pot[std::min (9, (int) (x * 10.0f))];
        if (from != 0 && how < 0.15f)
            return 0;
        return from != 0 && how < 0.55f && ! has (from, f) ? with (from, f) : bit (has (from, f) ? marble : f);
    }
}

/** MARBLES. Every place has draws that stay from round to round as long as MEMORY remembers them.
    Worked out backwards from the round, so that the same place in the song sounds the same. */
struct Draw { float alter, distance, kind, accent; };
static Draw rolled (const ArpSettings& s, int64_t round, int index, float memory) noexcept
{
    int64_t since = round;
    if (memory > 0.995f)
        since = 0;
    else
        for (int back = 0; back < 48 && since > 0 && randomValue (s.seed, (uint32_t) since, (uint32_t) index, 9) < memory; ++back)
            --since;
    const auto draw = [&] (uint32_t purpose) { return randomValue (s.seed, (uint32_t) since, (uint32_t) index, purpose); };
    return { draw (10), draw (11), draw (12), draw (13) };
}

Loop loopOf (const ArpSettings& s) noexcept
{
    Loop l;
    l.length = 0;
    for (int i = 0; i < numSteps; ++i)
    {
        const bool full = s.belt[(size_t) i] != 0;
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
    r.number = number;
    r.index = l.index[(size_t) at];
    r.foods = s.belt[(size_t) r.index];
    r.swapped = r.stuck = r.marble = false;
    r.say = nothing;
    r.mouths = 0;
    r.octave = r.count = 0;

    const float wild = std::clamp ((float) s.wild + by.offset[targetWild], 0.0f, 1.0f);
    if (dice (s, n, 1) < wild * 0.55f * (r.foods == 0 ? 0.6f : 1.0f))
    {
        const auto was = r.foods;
        r.foods = swapped (dice (s, n, 2), dice (s, n, 14), was);
        r.swapped = r.foods != was;
    }
    const auto round = floorDiv (n, l.length);
    const float marbles = std::clamp ((float) s.marbles + by.offset[targetMarbles], 0.0f, 1.0f);
    Draw draw {};
    if (marbles > 0.0f)
    {
        draw = rolled (s, round, r.index, std::clamp ((float) s.memory + by.offset[targetMemory], 0.0f, 1.0f));
        r.marble = draw.alter < marbles;
        if (r.marble && r.foods == 0)
        {
            if (draw.kind > 0.6f)  r.marble = false;     // some holes stay holes, or the groove is gone
            else                   r.foods = bit (hay);
        }
        else if (r.marble && draw.kind < 0.2f * marbles)
            r.foods = 0;                                 // knocked off the belt
    }
    if (herd.size <= 0 || r.foods == 0)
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
    // Without RESTART the way through the herd goes on across the rounds
    int64_t turn = l.before[(size_t) at] + (s.restart ? 0 : round * l.notes);
    if (s.stoned)
    {
        const int group = l.before[(size_t) at] / 4;
        if (dice (s, round * 8 + group, 5) < 0.16f + 0.3f * wild)
        {
            turn -= l.before[(size_t) at] % 4;   // hangs on one cow for a while
            r.stuck = true;
        }
    }
    turn += std::lround (by.offset[targetNote] * 4.0f);

    const int climb = std::clamp (s.climb, 1, 4);
    const bool all = s.order == choir || has (r.foods, trough);
    if (all)
        r.marble = false;                // nowhere to roll when everybody eats
    int place = s.order == diceOrder ? std::min (size * climb - 1, (int) (dice (s, r.stuck ? n - l.before[(size_t) at] % 4 : n, 6) * (float) (size * climb)))
              : s.order == choir ? size * walk (thereAndBack, turn, climb)
                    : walk (s.order, turn, size * climb);
    int octave = place / size;
    place %= size;
    if (r.marble && ! all)
    {
        // Few marbles: the cow next door. Lots of them: anywhere
        const int span = size * std::max (2, climb), from = place + size * octave, reach = 1 + (int) (marbles * (float) (span - 1));
        const int low = std::max (0, from - reach), high = std::min (span - 1, from + reach);
        int to = low + std::min (high - low - 1, (int) (draw.distance * (float) (high - low)));
        if (high > low)
        {
            to += to >= from ? 1 : 0;        // never the note that was there
            octave = to / size;
            place = to % size;
        }
    }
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
        const Foods foods = r.foods | treats[(size_t) cow];
        float velocity = r.index % 4 == 0 ? 0.74f : r.index % 2 == 0 ? 0.64f : 0.58f;
        if (all)                  velocity *= 0.85f;
        if (has (foods, marble) && ! all)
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
        if (has (foods, marble) && all)
            up += (int) (dice (s, n * maxCows + cow, 12) * 2.0f);
        if (has (foods, apple))   ++up;
        if (has (foods, pumpkin)) --up;
        if (r.marble)             velocity = std::clamp (velocity + (draw.accent - 0.5f) * 0.6f * marbles, 0.2f, 1.0f);
        if (has (foods, salt))    velocity = 1.0f;
        const int pitch = herd.note[(size_t) cow] + 12 * up;
        double length = has (foods, turnip) ? std::max (1.9, gate) : gate;
        if (s.stoned)
            length *= 1.3;

        r.mouths |= (uint8_t) (1u << cow);
        r.octave = up;
        if (has (foods, chili))
            for (int k = 0; k < 3; ++k)      // with TURNIP the last bite is the long one
                bite (k / 3.0, k == 2 && has (foods, turnip) ? length - 0.6 : std::max (0.05, std::min (1.0, gate) / 3.0), cow, pitch, velocity * (1.12f - 0.2f * (float) k), false);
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
