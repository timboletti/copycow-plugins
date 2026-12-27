#pragma once
#include "Common.h"
namespace zap
{
// Triangle-core VCO after the 4069 integrator/comparator core: slightly lopsided slopes and rounded tips.
// The pseudo saw of mode E is the same core with its rise made very fast, which also shortens the cycle.
class Vco
{
public:
    float phase = 0.0f, skew = 0.5f; // skew: share of the rising slope (component tolerance)

    float tick (float hz, float dt, float saw, int wave)
    {
        float f = hz * dt;
        float rise = skew;
        if (saw > 0.0001f)
        {
            const float riseCycles = 12.0e-6f / dt * f;            // a 12 us rise, in cycles of the plain triangle
            const float len = 0.5f + riseCycles;                   // fall takes as long as before
            const float sr = std::clamp (riseCycles / len, 0.01f, 0.5f);
            rise += saw * (sr - rise);
            f /= 1.0f + saw * (len - 1.0f);
        }
        f = std::min (f, 0.45f);
        phase += f; if (phase >= 1.0f) phase -= 1.0f;
        if (wave == 0)
        {
            const float t = phase < rise ? -1.0f + 2.0f * phase / rise : 1.0f - 2.0f * (phase - rise) / (1.0f - rise);
            return t * (1.12f - 0.12f * t * t);
        }
        switch (wave)
        {
            case 1:  { const float x = phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase; return x * (1.5707f - x * x * (0.6459f - 0.0752f * x * x)); }
            case 2:  return (1.0f - 2.0f * phase + blep (phase, f)) * 0.8f;
            case 3:  { float p2 = phase + 0.5f; if (p2 >= 1) p2 -= 1; return ((phase < 0.5f ? 1.0f : -1.0f) + blep (phase, f) - blep (p2, f)) * 0.62f; }
            default: { float x = (phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase) * 2.6f; // two folds
                       for (int i = 0; i < 2; ++i)
                           x = x > 1 ? 2 - x : x < -1 ? -2 - x : x;
                       return x * 0.9f; }
        }
    }
private:
    static float blep (float p, float d)
    {
        if (p < d) { p /= d; return p + p - p * p - 1.0f; }
        if (p > 1.0f - d) { p = (p - 1.0f) / d; return p * p + p + p + 1.0f; }
        return 0.0f;
    }
};
}
