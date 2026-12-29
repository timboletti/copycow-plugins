#include "Shaker.h"
#include "Herd.h"

namespace copycow
{
using namespace milkshake;

bool Shaker::isActive (const Mods& s) noexcept
{
    for (auto& slot : s.slot)
        for (int t = 0; t < allTargets; ++t)
            if (std::abs (amount (slot, t)) >= 0.004f)
                return true;
    return false;
}

void Shaker::key (int velocity) noexcept
{
    state.hit.fill (1.0f);
    state.follow.fill ((float) velocity / 127.0f);
}

Shake Shaker::step (double number, double stepLength, double bpm, const Mods& settings) noexcept
{
    const auto clamp01 = [] (float x) { return std::min (1.0f, std::max (0.0f, x)); };
    const auto random = [] (double place, int i) { return 2.0f * randomValue (0x6d6f6f, (uint32_t) (int64_t) place, (uint32_t) i, 11) - 1.0f; };

    Shake r;
    const double ppq = number * stepLength, seconds = stepLength * 60.0 / bpm;
    for (int i = 0; i < kMods; ++i)
    {
        const auto n = (size_t) i;
        const auto& s = settings.slot[i];
        // Every modulator can move all others and itself. Later ones act one step later
        float faster = 0, push = 0;
        for (int j = 0; j < kMods; ++j)
        {
            const float v = (j < i ? r.out[(size_t) j] : state.last[(size_t) j]) * (float) settings.slot[j].range;
            faster += amount (settings.slot[j], firstRate + i) * v;
            push   += amount (settings.slot[j], firstDepth + i) * v;
        }
        const float rate = clamp01 (s.rate + faster * 0.5f);
        r.rate[n] = rate - s.rate;
        r.depth[n] = push;

        const double beats = kNoteBeats[noteIndex (rate)], period = s.sync ? beats * 60.0 / bpm : 1.0 / rateHz (rate);
        const double position = s.sync ? ppq / beats : state.phase[n];
        const double cycle = std::floor (position + 1.0e-7);
        const float x = clamp01 ((float) (position - cycle));

        float v = 0;
        switch (s.shape)
        {
            case Sine:     v = std::sin (6.2831853f * x); break;
            case Triangle: v = x < 0.25f ? 4 * x : x < 0.75f ? 2 - 4 * x : 4 * x - 4; break;
            case SawUp:    v = 2 * x - 1; break;
            case SawDown:  v = 1 - 2 * x; break;
            case Square:   v = x < 0.5f ? 1.0f : -1.0f; break;
            case Random:   v = random (cycle, i); break;
            case Wander:   { const float a = random (cycle, i), b = random (cycle + 1, i); v = a + (b - a) * (0.5f - 0.5f * std::cos (3.1415927f * x)); break; }
            case Follow:   v = state.follow[n]; break;
            case Hit:      v = state.hit[n]; break;
            case Dice:     v = random (number, i + kMods); break;
            default: break;
        }

        for (int t = 0; t < numTargets; ++t)
        {
            float a = amount (s, t);
            a = std::min (1.0f, std::max (-1.0f, t == s.target ? a + push : a * std::max (0.0f, 1 + push)));
            if (std::abs (a) >= 0.004f)
                r.offset[(size_t) t] += v * a * (isUnipolar (s.shape) ? 1.0f : 0.5f) * (float) s.range;
        }
        r.out[n] = v;

        const auto fall = (float) std::exp (-3.0 * seconds / period);   // 95 % gone after one period
        state.hit[n] *= fall;
        state.follow[n] *= fall;
        state.phase[n] = std::fmod (state.phase[n] + seconds / period, 1.0e6);
    }
    state.last = r.out;
    return r;
}
}
