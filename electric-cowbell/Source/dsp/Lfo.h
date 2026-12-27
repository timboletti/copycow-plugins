#pragma once
#include "Common.h"
namespace zap
{
// The channel's free-running relaxation LFO. The triangle is always there, whatever the wave switch says:
// S/H samples it at each hit.
struct Lfo
{
    float phase = 0.37f;
    void advance (float hz, float t) { phase += hz * t; phase -= std::floor (phase); }
    float triangle() const { return phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase; }
    float square() const { return phase < 0.5f ? 1.0f : -1.0f; }
};
struct Lfo2
{
    float phase = 0, rnd = 0; Rng rng { 0x51ed270bu };
    float tick (float hz, float dt, int wave)
    {
        phase += hz * dt; if (phase >= 1) { phase -= std::floor (phase); rnd = rng.bi(); }
        switch (wave)
        {
            case 0: return std::sin (2.0f * kPi * phase);
            case 1: return phase < 0.25f ? 4 * phase : phase < 0.75f ? 2 - 4 * phase : 4 * phase - 4;
            case 2: return 2 * phase - 1;
            case 3: return 1 - 2 * phase;
            case 4: return phase < 0.5f ? 1.0f : -1.0f;
            default: return rnd;
        }
    }
};
}
