#pragma once
#include <algorithm>
#include <cmath>

/*  How long one step can last with HOST SYNC. New in 1.14: 31 note values in one list.
    Up to 1.13 there were six (DIVISION) times straight, triplet or dotted (FEEL). Those two parameters still exist,
    so automation in older projects keeps working. New values go to the end of the project's parameter list, never in here:
    the host stores the position in this list. */
namespace fs
{
constexpr int kNumStepNotes = 31;
inline const char* const kStepNames[kNumStepNotes] = { "8 BARS", "6 BARS", "4 BARS", "3 BARS", "2 BARS", "1/1D", "5/4", "1/1", "7/8", "1/2D", "1/1T", "5/8", "1/2", "7/16", "1/4D", "1/2T",
    "5/16", "1/4", "7/32", "1/8D", "1/4T", "1/8", "1/16D", "1/8T", "1/16", "1/32D", "1/16T", "1/32", "1/32T", "1/64", "1/64T" };
inline const double kStepBeats[kNumStepNotes] = { 32, 24, 16, 12, 8, 6, 5, 4, 3.5, 3, 4 * (2.0 / 3.0), 2.5, 2, 1.75, 1.5, 2 * (2.0 / 3.0),
    1.25, 1, 0.875, 0.75, 2.0 / 3.0, 0.5, 0.375, 0.5 * (2.0 / 3.0), 0.25, 0.1875, 0.25 * (2.0 / 3.0), 0.125, 0.125 * (2.0 / 3.0), 0.0625, 0.0625 * (2.0 / 3.0) };
constexpr int kDefaultStepNote = 24;                              // 1/16

inline int stepNoteFor (double beats) noexcept
{
    int best = 0;
    for (int i = 1; i < kNumStepNotes; ++i) if (std::fabs (kStepBeats[i] - beats) < std::fabs (kStepBeats[best] - beats)) best = i;
    return best;
}

/** Step length from the two old parameters. */
inline double oldStepBeats (int division, int feel) noexcept
{
    static constexpr double f[] = { 1.0, 2.0 / 3.0, 1.5 };
    return 4.0 / (double) (1 << std::clamp (division, 0, 5)) * f[std::clamp (feel, 0, 2)];
}

/** MILK-SHAKE on RATE: doubles or halves the step, up to five times over the whole way, and keeps triplets and dotted notes.
    Same result as in 1.12 and 1.13 for every step length that existed then. */
inline double shakenStep (double beats, float offset) noexcept
{
    const bool triplet = std::fabs (std::remainder (std::log2 (beats * 1.5), 1.0)) < 1.0e-6, dotted = std::fabs (std::remainder (std::log2 (beats / 1.5), 1.0)) < 1.0e-6;
    const int now = (int) std::lround (std::log2 (4.0 / (triplet ? beats * 1.5 : dotted ? beats / 1.5 : beats)));
    const int to = now >= 0 && now <= 5 ? (int) std::lround (std::clamp ((float) now / 5.0f + offset, 0.0f, 1.0f) * 5.0f)
                                        : std::clamp (now + (int) std::lround (offset * 5.0f), std::min (0, now), std::max (5, now));
    return beats * std::exp2 ((double) (now - to));
}
} // namespace fs
