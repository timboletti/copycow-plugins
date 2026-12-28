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
}
