#include "Marbles.h"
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

static int moveDegree (int from, float where, double wild, bool mayStay) noexcept
{
    // Little WILD: neighbouring chord notes. Lots of WILD: leaps.
    const int reach = 1 + (int) (wild * 4.0);
    std::array<int, numDegrees> targets {};
    int count = 0;
    for (int d = std::max (0, from - reach); d <= std::min (numDegrees - 1, from + reach); ++d)
        if (mayStay || d != from)
            targets[(size_t) count++] = d;
    return targets[(size_t) std::min (count - 1, (int) (where * (float) count))];
}

Step rollMarble (const Steps& steps, int index, const Draw& draw, double wild) noexcept
{
    auto s = steps[(size_t) index];
    if (s.locked || draw.alter >= wild)
        return s;

    if (s.degree < 0)
    {
        if (draw.kind > 0.6f)
            return s;                       // some holes stay holes, or the groove is gone

        int nearest = 0;
        for (int back = 1; back < numSteps; ++back)
            if (const int d = steps[(size_t) ((index - back + numSteps) % numSteps)].degree; d >= 0)
            {
                nearest = d;
                break;
            }
        s.degree = moveDegree (nearest, draw.distance, wild, true);
        s.velocity = 80;
        s.length = 100;
        s.chance = 100;
    }
    else if (draw.kind < 0.2 * wild)
    {
        s.degree = -1;
        return s;
    }
    else
    {
        s.degree = moveDegree (s.degree, draw.distance, wild, false);
    }

    s.velocity = std::clamp (s.velocity + (int) std::lround ((draw.accent - 0.5f) * 70.0 * wild), 1, 127);
    return s;
}

void Marbles::roll (int index) noexcept
{
    const auto i = (uint32_t) index;
    draws[(size_t) index] = { randomValue (seed, round, i, 1), randomValue (seed, round, i, 2),
                              randomValue (seed, round, i, 3), randomValue (seed, round, i, 4) };
}

void Marbles::restart (uint32_t newSeed) noexcept
{
    seed = newSeed;
    round = 0;
    for (int i = 0; i < numSteps; ++i)
        roll (i);
}

void Marbles::nextRound (uint32_t wantedSeed, double memory) noexcept
{
    if (wantedSeed != seed)
    {
        restart (wantedSeed);
        return;
    }
    ++round;
    for (int i = 0; i < numSteps; ++i)
        if (randomValue (seed, round, (uint32_t) i, 0) >= memory)
            roll (i);
}
}
