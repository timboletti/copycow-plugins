#pragma once
#include "Common.h"
namespace zap
{
// WIDTH: the 4069 state-variable filter used as a second-order low-pass. Its integrators are unequal,
// which spreads the poles about 4:1 and leaves no resonance; the upper one reacts more strongly to control voltage.
struct WidthFilter
{
    float a = 0, b = 0, g1 = 0.1f, g2 = 0.1f;
    void reset() { a = b = 0; }
    void set (float baseHz, float cvOct, float dt)
    {
        const float f1 = std::min (baseHz * exp2Fast (cvOct), 0.21f / dt);
        const float f2 = std::min (4.0f * baseHz * exp2Fast (cvOct * 1.12f), 0.21f / dt);
        const float t1 = tanApprox (kPi * std::max (f1, 5.0f) * dt), t2 = tanApprox (kPi * std::max (f2, 5.0f) * dt);
        g1 = t1 / (1.0f + t1); g2 = t2 / (1.0f + t2);
    }
    float tick (float x)
    {
        float v = (tanhFast (x) - a) * g1; const float y = v + a; a = y + v;
        v = (y - b) * g2; const float z = v + b; b = z + v;
        return z;
    }
};
}
