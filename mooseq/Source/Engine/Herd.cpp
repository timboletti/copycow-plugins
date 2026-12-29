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
            case stairs:       return size < 3 ? wrap (turn, size) : wrap (floorDiv (turn, 3), size - 2) + wrap (turn, 3);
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

    /** Strength of a mood: up to the middle it fades in to `low`, from there it grows by `more`. The upper half is
        what the switches and WILD did up to 1.2. */
    double mood (double knob, double low, double more) noexcept { return knob < 0.5 ? 2.0 * knob * low : low + (2.0 * knob - 1.0) * more; }

    /** Where a step stands in the pattern. */
    struct Spot
    {
        int64_t round = 0, turn = 0;     // turn: notes since the figure began
        int64_t k = 0, pass = 0;         // the same with LENGTH
        int part = 0, figure = onward;
        bool first = false;              // the first note of its part
    };
    Spot spotAt (const ArpSettings& s, const Loop& l, int64_t round, int at, int length) noexcept
    {
        Spot p;
        const int index = l.index[(size_t) at];
        p.round = round;
        p.part = partOf (s, round, index);
        p.figure = figureOf (s, p.part);
        int begin = at;
        while (begin > 0 && partOf (s, round, l.index[(size_t) begin - 1]) == p.part)
            --begin;
        const int before = l.before[(size_t) at], since = before - l.before[(size_t) begin];
        p.first = since == 0;
        // Without RESTART the way through the herd goes on across parts and rounds
        p.turn = s.restart ? since : before + round * l.notes;
        const int notes = lengths[(size_t) length];
        p.pass = notes > 0 && p.figure != drawn ? floorDiv (p.turn, notes) : 0;
        p.k = p.turn - p.pass * notes;
        return p;
    }
    int lengthOf (const ArpSettings& s, const Shake& by) noexcept
    { return std::clamp (s.length + (int) std::lround (by.offset[targetLength] * (float) (lengths.size() - 1)), 0, (int) lengths.size() - 1); }

    /** SHUFFLE, STROLL and SPLIT with DICE depend on the note before. They are played through from a few rounds
        back, always from the same place, so that every spot in the song keeps its sound. */
    class Memory
    {
    public:
        Memory (const ArpSettings& settings, const Loop& loop, int herdSize, int climb, int lengthNow) noexcept
            : s (settings), l (loop), herd (herdSize), octaves (climb), size (herdSize * climb), length (lengthNow) {}

        struct Notes { int before = -1, now = -1, after = -1; };
        Notes play (int64_t round, int at) noexcept
        {
            Notes r;
            const int64_t block = floorDiv (round, 4) * 4;
            for (int64_t i = block - 4; ; ++i)
            {
                bool begins = i == block;
                for (int a = 0; a < l.length; ++a)
                {
                    const int index = l.index[(size_t) a];
                    if (s.belt[(size_t) index] == 0)
                        continue;
                    const int before = last;
                    last = tone (spotAt (s, l, i, a, length), index, begins);
                    begins = false;
                    if (i > round || (i == round && a > at))
                    {
                        r.after = last;
                        if (r.now < 0) r.now = before;       // WILD filled an empty place
                        return r;
                    }
                    if (i == round && a == at)               { r.before = before; r.now = last; }
                }
            }
        }

    private:
        /** 0..n-1 in a new order that doesn't begin with the note before. */
        void mix (int n, uint32_t key, uint32_t purpose, int before) noexcept
        {
            std::array<float, most> weight {};
            for (int i = 0; i < n; ++i)
            {
                const float w = randomValue (s.seed, key, (uint32_t) i, purpose);
                int at = i;
                for (; at > 0 && weight[(size_t) at - 1] > w; --at)
                {
                    weight[(size_t) at] = weight[(size_t) at - 1];
                    bag[(size_t) at] = bag[(size_t) at - 1];
                }
                weight[(size_t) at] = w;
                bag[(size_t) at] = i;
            }
            if (n > 1 && bag[0] == before)
                std::swap (bag[0], bag[1]);
            filled = n;
        }

        int tone (const Spot& p, int index, bool begins) noexcept
        {
            if (p.figure == choir || has (s.belt[(size_t) index], trough))
                return -1;
            if (size < 2)
                return 0;
            const auto key = [&] (int64_t turn) { return (uint32_t) (uint64_t) (s.restart ? p.round * 64 + turn : turn); };
            switch (p.figure)
            {
                case shuffle:
                {
                    if (size == 2)       // only one way not to repeat
                        return wrap (l.before[(size_t) placeOf (index)] + p.round * l.notes, 2);
                    const int i = wrap (p.k, size);
                    if (i == 0 || filled != size)
                        mix (size, key (p.turn - i), 20, last);
                    return bag[(size_t) i];
                }
                case stroll:
                {
                    if (p.k == 0 || begins || last < 0 || last >= size)
                        return std::min (size - 1, (int) (randomValue (s.seed, key (p.turn), 0, 22) * (float) size));
                    const int x = last + (randomValue (s.seed, key (p.turn), 0, 23) < 0.5f ? -1 : 1);
                    return x < 0 ? 1 : x >= size ? size - 2 : x;
                }
                case split:
                {
                    const int low = (size + 1) / 2, i = wrap (p.k, size), from = i < low ? 0 : low;
                    const int n = i < low ? low : size - low, k = i - from, way = i < low ? s.low : s.high;
                    if (way != wayDice)
                        return from + (way == wayDown ? n - 1 - k : k);
                    if (k == 0 || filled != n)
                        mix (n, key (p.turn - k), i < low ? 24 : 25, last - from);
                    return from + bag[(size_t) k];
                }
                default: return plain (s, p, index, herd, octaves);
            }
        }
        int placeOf (int index) const noexcept
        {
            int at = 0;
            while (at + 1 < l.length && l.index[(size_t) at] != index)
                ++at;
            return at;
        }

    public:
        /** All figures that don't need to know the note before. */
        static int plain (const ArpSettings& s, const Spot& p, int index, int herd, int octaves) noexcept
        {
            const int size = herd * octaves;
            if (p.figure == drawn)
                return std::min (size - 1, (int) s.drawing[(size_t) wrap (p.round, s.bars)][(size_t) index]);
            if (p.figure == diceOrder)
                return std::min (size - 1, (int) (randomValue (s.seed, (uint32_t) (uint64_t) p.round, (uint32_t) (uint64_t) p.k, 26) * (float) size));
            return walk (p.figure, p.k, size);
        }

    private:
        static constexpr int most = maxCows * 4;
        const ArpSettings& s;
        const Loop& l;
        const int herd, octaves, size, length;
        std::array<int, most> bag {};
        int filled = 0, last = -1;
    };
    bool needsMemory (int figure) noexcept { return figure == shuffle || figure == stroll || figure == split; }
}

int partOf (const ArpSettings& s, int64_t round, int index) noexcept
{
    const int bars = std::clamp (s.bars, 1, maxBars), parts = std::clamp (s.split, 1, 4);
    return wrap (round, bars) * parts + index * parts / numSteps;
}
int figureOf (const ArpSettings& s, int part) noexcept
{
    const int f = s.over >= 0 ? s.over : part == 0 ? s.order : s.figs[(size_t) part];
    return f >= 0 && f < numOrders ? f : onward;
}

int rungAt (const ArpSettings& s, const Loop& l, int herd, int64_t number) noexcept
{
    if (herd <= 0)
        return 0;
    const auto n = effective (s, l, number);
    const int at = wrap (number, l.length), climb = std::clamp (s.climb, 1, 4);
    const auto p = spotAt (s, l, floorDiv (n, l.length), at, std::clamp (s.length, 0, (int) lengths.size() - 1));
    if (p.figure == choir)
        return -1;
    return needsMemory (p.figure) && l.notes > 0 ? Memory (s, l, herd, climb, s.length).play (p.round, at).now
                                                 : Memory::plain (s, p, l.index[(size_t) at], herd, climb);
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

/** Nothing that happens by chance touches the first note of a round. */
static bool isAnchor (const ArpSettings& s, const Loop& l, int at) noexcept
{
    return s.steady && l.before[(size_t) at] == 0 && s.belt[(size_t) l.index[(size_t) at]] != 0;
}

double moodShift (const ArpSettings& s, const Loop& l, int64_t number, const Shake& by) noexcept
{
    const double drunk = std::clamp (s.drunk + by.offset[targetDrunk], 0.0, 1.0), stoned = std::clamp (s.stoned + by.offset[targetStoned], 0.0, 1.0);
    if ((drunk <= 0 && stoned <= 0) || isAnchor (s, l, wrap (number, l.length)))
        return 0.0;
    const double feel = std::min (1.0, 0.375 / s.stepLength);
    double shift = 0;
    if (drunk > 0)
    {
        const auto n = effective (s, l, number);
        shift = std::sin ((double) wrap (n, 4096) * 1.9 + (double) (s.seed % 97)) * mood (drunk, 0.13, 0.13) * (1.0 - 0.5 * s.swing) * feel;
        const double beat = (double) number * s.stepLength;
        if (std::abs (beat - std::round (beat)) < 1.0e-6)
            shift = std::abs (shift);
    }
    if (stoned > 0)
        shift += mood (stoned, 0.14, 0.14) * feel;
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
    r.anchor = isAnchor (s, l, at);
    const auto round = floorDiv (n, l.length);
    const int length = lengthOf (s, by);
    const auto spot = spotAt (s, l, round, at, length);
    r.part = spot.part;
    r.figure = spot.figure;
    r.pass = spot.pass;

    const auto chance = [&] (double knob, Target t) { return r.anchor ? 0.0f : std::clamp ((float) knob + by.offset[t], 0.0f, 1.0f); };
    const float wild = chance (s.wild, targetWild), drunk = chance (s.drunk, targetDrunk), stoned = chance (s.stoned, targetStoned), spaced = chance (s.spaced, targetSpaced);
    if (dice (s, n, 1) < wild * 0.55f * (r.foods == 0 ? 0.6f : 1.0f))
    {
        const auto was = r.foods;
        r.foods = swapped (dice (s, n, 2), dice (s, n, 14), was);
        r.swapped = r.foods != was;
    }
    const float marbles = chance (s.marbles, targetMarbles);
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
    std::array<uint8_t, maxCows> ranks {};
    const int size = lineUp (s, herd.size, ranks), climb = std::clamp (s.climb, 1, 4);
    const bool all = spot.figure == choir || has (r.foods, trough), remembers = needsMemory (spot.figure) && l.notes > 0;
    const auto played = remembers && ! all ? Memory (s, l, size, climb, length).play (round, at) : Memory::Notes {};
    if (stoned > 0)
    {
        double forgets = mood (stoned, 0.07, 0.16);
        if (spot.figure == shuffle)      // a gap must not leave the same note twice in a row
            forgets = wrap (spot.turn, 2) == 1 && played.before != played.after ? 2 * forgets : 0;
        if (dice (s, n, 4) < (float) forgets)
        {
            r.say = huh;                 // forgot it
            return;
        }
    }

    // --- whose turn
    int64_t turn = spot.k;
    if (stoned > 0 && ! remembers && spot.figure != drawn)
    {
        const int group = l.before[(size_t) at] / 4;
        if (dice (s, round * 8 + group, 5) < (float) mood (stoned, 0.16, 0.3))
        {
            turn -= l.before[(size_t) at] % 4;   // hangs on one cow for a while
            r.stuck = true;
        }
    }
    const int moved = (int) std::lround (by.offset[targetNote] * 4.0f);
    turn += moved;

    if (all)
        r.marble = false;                // nowhere to roll when everybody eats
    int place = spot.figure == choir ? size * walk (thereAndBack, turn, climb)
              : remembers ? wrap (std::max (0, played.now) + moved, size * climb)
              : spot.figure == drawn ? wrap (Memory::plain (s, spot, r.index, size, climb) + moved, size * climb)
              : spot.figure == diceOrder ? (length > 0 ? Memory::plain (s, spot, r.index, size, climb)
                                                       : std::min (size * climb - 1, (int) (dice (s, r.stuck ? n - l.before[(size_t) at] % 4 : n, 6) * (float) (size * climb))))
                    : walk (spot.figure, turn, size * climb);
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
    if (spot.figure == asPlayed)
        for (int i = 0; i < size; ++i)
            if (ranks[(size_t) i] == herd.pressed[(size_t) place]) { place = i; break; }

    if (drunk > 0 && spot.figure != shuffle && ! all && size > 1 && dice (s, n, 7) < (float) mood (drunk, 0.1, 0.25))
    {
        place = (place + (dice (s, n, 8) < 0.5f ? size - 1 : 1)) % size;
        r.say = dice (s, n, 9) < 0.5f ? hic : oops;
    }
    if (spaced > 0)
    {
        const float x = dice (s, n, 10), reach = (float) mood (spaced, 0.14, 0.36);
        if (x < reach)
        {
            octave += x < reach * 0.2f ? -1 : x < reach * 0.8f ? 1 : 2;
            r.say = x < reach * 0.35f ? wow : r.say;
        }
    }
    octave += (int) std::lround (by.offset[targetOctave] * 4.0f);

    // --- eating
    const auto bite = [&] (double when, double lasts, int cow, int pitch, float velocity, bool echo)
    {
        while (pitch > 127) pitch -= 12;
        while (pitch < 0)   pitch += 12;
        // The keys keep their dynamics: played at 100, the step sounds as served.
        const float v = std::clamp (velocity + by.offset[targetVelocity], 0.01f, 1.0f);
        if (r.count < Serving::most)
            r.bites[(size_t) r.count++] = { when, lasts, cow, pitch, std::clamp ((int) std::lround (v * 1.27f * (float) herd.velocity[(size_t) cow]), 1, 127), echo };
    };
    const double gate = std::clamp (s.gate + by.offset[targetGate], 0.01, 1.0);

    const float echoes = std::clamp ((float) s.spaced + by.offset[targetSpaced], 0.0f, 1.0f);   // the first note may ring on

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
        double noteLength = has (foods, turnip) ? std::max (1.9, gate) : gate;
        if (stoned > 0)
            noteLength *= 1.0 + 0.3 * std::min (1.0, 2.0 * stoned);

        r.mouths |= (uint8_t) (1u << cow);
        r.octave = up;
        if (has (foods, chili))
            for (int k = 0; k < 3; ++k)      // with TURNIP the last bite is the long one
                bite (k / 3.0, k == 2 && has (foods, turnip) ? noteLength - 0.6 : std::max (0.05, std::min (1.0, gate) / 3.0), cow, pitch, velocity * (1.12f - 0.2f * (float) k), false);
        else
            bite (0, noteLength, cow, pitch, velocity, false);

        if (echoes > 0 && ! all)
            for (int k = 1; k <= 3; ++k)     // dotted eighths, rising
                bite (0.75 * k / s.stepLength, noteLength * 0.7, cow, pitch + 12 * std::min (k - 1, 1), velocity * std::min (1.0f, 2.0f * echoes) * std::pow (0.42f + 0.22f * std::max (0.0f, 2.0f * echoes - 1.0f), (float) k), true);
    }
    if (r.mouths == 0)
        r.octave = 0;
}
}
