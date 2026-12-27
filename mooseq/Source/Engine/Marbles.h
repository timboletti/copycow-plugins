#pragma once
#include "Types.h"

namespace copycow
{
/** The random numbers behind one step. They stay put while WILD is turned, so more
    WILD adds marbles instead of reshuffling them. */
struct Draw { float alter = 1, distance = 0, kind = 0, accent = 0.5f; };

/** 0 <= result < 1, always the same for the same arguments. */
float randomValue (uint32_t seed, uint32_t round, uint32_t step, uint32_t purpose) noexcept;

/** What a step turns into when the marbles roll over it. Pure function. */
Step rollMarble (const Steps&, int index, const Draw&, double wild) noexcept;

/** Rounds of 16 steps. MEMORY decides how much of the last round comes back. */
class Marbles
{
public:
    void restart (uint32_t newSeed) noexcept;
    void nextRound (uint32_t currentSeed, double memory) noexcept;
    Step get (const Steps& s, int index, double wild) const noexcept { return rollMarble (s, index, draws[(size_t) index], wild); }
    /** For CHANCE: a fresh value per step and round. */
    float dice (int index) const noexcept { return randomValue (seed, round, (uint32_t) index, 9); }
    /** For the ARP style DICE. */
    float melody (int index) const noexcept { return randomValue (seed, round, (uint32_t) index, 10); }
    uint32_t currentSeed() const noexcept { return seed; }

private:
    void roll (int index) noexcept;
    std::array<Draw, numSteps> draws {};
    uint32_t seed = 0, round = 0;
};
}
