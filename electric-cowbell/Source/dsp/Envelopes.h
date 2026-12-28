#pragma once
#include "Common.h"
namespace zap
{
// EG1, the sweep: a trigger empties the timing capacitor, recharging it carries the pitch
// from TUNE (at the hit) to TUNE +- RANGE, where it stays until the next hit.
struct SweepEg
{
    float v = 1.0f, dump = 0.0f;
    void trigger (double fs) { dump = (float) (0.0004 * fs); }
    float tick (float dt, float t95)
    {
        if (dump > 0) { dump -= 1; v *= 1.0f - std::min (1.0f, dt / 0.00006f); }
        else v += (1.0f - v) * std::min (1.0f, dt * 3.0f / t95);
        return v;
    }
};

// EG2, the hit: the trigger charges a capacitor to a level set by the strength of the hit, then it drains.
// A softer hit on a louder, still ringing one cannot charge it further, as on the hardware.
struct HitEg
{
    enum Stage { Idle, Charge, Decay } stage = Idle;
    float v = 0, peak = 0;
    void trigger (float strength) { peak = std::max (strength, v); stage = Charge; }
    void kill (float dt) { if (stage != Idle) { stage = Decay; v *= 1.0f - std::min (1.0f, dt / 0.0008f); if (v < 1e-4f) { v = 0; stage = Idle; } } }
    float tick (float dt, float t40)
    {
        switch (stage)
        {
            case Idle: return 0;
            case Charge: v += (peak * 1.03f - v) * std::min (1.0f, dt / 0.00025f); if (v >= peak) { v = peak; stage = Decay; } break;
            case Decay: v -= v * std::min (dt * 4.605f / t40, 1.0f); break;
        }
        if (stage == Decay && v < 1.0e-4f) { v = 0; stage = Idle; }
        return v;
    }
};
}
