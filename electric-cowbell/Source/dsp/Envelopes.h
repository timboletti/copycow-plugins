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
    enum Stage { Idle, Charge, Hold, Decay, Release } stage = Idle;
    float v = 0, peak = 0, holdLeft = 0;
    void trigger (float strength) { peak = std::max (strength, v); stage = Charge; }
    void release() { if (stage != Idle) stage = Release; }
    void kill (float dt) { if (stage != Idle) { stage = Decay; v *= 1.0f - std::min (1.0f, dt / 0.0008f); if (v < 1e-4f) { v = 0; stage = Idle; } } }
    float tick (float dt, float attack, float hold, float t40, float rel, float curve)
    {
        switch (stage)
        {
            case Idle: return 0;
            case Charge:
                v += (peak * 1.03f - v) * std::min (1.0f, dt / (0.00025f + attack * 0.285f));
                if (v >= peak) { v = peak; holdLeft = hold; stage = Hold; }
                break;
            case Hold:
                holdLeft -= dt; if (holdLeft <= 0) stage = Decay; break;
            case Decay:
            {
                float k = dt * 4.605f / t40;
                if (curve != 0.0f) // bend: + slow first, then fast; - the other way round
                {
                    const float r = v / std::max (peak, 1e-4f);
                    k *= curve > 0 ? 1.0f + curve * (3.0f * (1.0f - r) - 0.75f * r) : 1.0f - curve * (3.0f * r - 0.6f * (1.0f - r));
                }
                v -= v * std::min (k, 1.0f); break;
            }
            case Release: v -= v * std::min (dt * 4.605f / rel, 1.0f); break;
        }
        if (stage >= Decay && v < 1.0e-4f) { v = 0; stage = Idle; }
        return v;
    }
};
}
