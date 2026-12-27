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

// Extended: resonant state-variable filter with a soft limit on the resonance.
struct ResoFilter
{
    float s1 = 0, s2 = 0, g = 0.1f, k = 1.0f;
    void reset() { s1 = s2 = 0; }
    void set (float hz, float res, float dt)
    {
        g = tanApprox (kPi * std::clamp (hz, 16.0f, 0.2f / dt) * dt);
        k = 1.7f * (1.0f - res) * (1.0f - res) + 0.045f;
    }
    float tick (float x, int type)
    {
        const float h = (x - (g + k) * s1 - s2) / (1.0f + g * (g + k));
        const float bp = g * h + s1; s1 = g * h + bp;
        const float lp = g * bp + s2; s2 = g * bp + lp;
        s1 = 2.5f * tanhFast (s1 * 0.4f);
        return type == 1 ? lp : type == 2 ? h : type == 3 ? bp * std::min (1.0f, 0.35f + k) * 1.4f : x;
    }
};
}
