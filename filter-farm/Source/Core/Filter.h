#pragma once
#include "Pattern.h"

/*  Filter and saturation for one audio channel. No JUCE dependency.

    SVF:    trapezoidal (zero-delay) state-variable filter. All of its outputs are
            available at once, so filter types are *mixed*, not switched. That makes
            type changes click-free and lets Morph glide from one type to another.
            Damping rises with the level inside the filter: resonance limits itself
            instead of exploding, and each character gets its own overtones.
    Ladder: 4-pole zero-delay ladder with a saturating input stage. */
namespace fs
{
inline float softClip (float x) noexcept
{
    if (x >= 3.0f) return 1.0f;
    if (x <= -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

struct TypeMix
{
    float lp = 1, hp = 0, bp = 0, ladder = 0;

    static TypeMix of (int type) noexcept
    {
        switch (type)
        {
            case (int) FilterType::Highpass: return { 0, 1, 0, 0 };
            case (int) FilterType::Bandpass: return { 0, 0, 1, 0 };
            case (int) FilterType::Notch:    return { 1, 1, 0, 0 };
            case (int) FilterType::Ladder:   return { 0, 0, 0, 1 };
            default:                   return { 1, 0, 0, 0 };
        }
    }
    static TypeMix lerp (const TypeMix& a, const TypeMix& b, float t) noexcept
    {
        return { a.lp + (b.lp - a.lp) * t, a.hp + (b.hp - a.hp) * t,
                 a.bp + (b.bp - a.bp) * t, a.ladder + (b.ladder - a.ladder) * t };
    }
};

/** A filter character is a set of plain numbers, so switching it can be smoothed too. */
struct Character
{
    float damping;    // level-dependent damping: higher = tamer, thicker resonance
    float minK;       // damping left at full resonance: lower = sharper peak
    float asymmetry;  // even harmonics
    float hardness;   // 0 = soft saturation, 1 = hard clipping
    float ladderHeadroom;

    static Character of (int index) noexcept
    {
        switch (index)
        {
            case 1:  return { 0.45f, 0.080f, 0.22f, 0.00f, 1.2f };  // Warm
            case 2:  return { 0.16f, 0.035f, 0.08f, 0.35f, 0.9f };  // Acid
            case 3:  return { 1.30f, 0.055f, 0.40f, 0.85f, 0.6f };  // Grit
            default: return { 0.06f, 0.070f, 0.00f, 0.00f, 2.5f };  // Clean
        }
    }
    void approach (const Character& t, float c) noexcept
    {
        damping += (t.damping - damping) * c;       minK += (t.minK - minK) * c;
        asymmetry += (t.asymmetry - asymmetry) * c; hardness += (t.hardness - hardness) * c;
        ladderHeadroom += (t.ladderHeadroom - ladderHeadroom) * c;
    }
};

/** Everything the filter needs for one (non-oversampled) sample. */
struct Control
{
    float g = 0.1f, k = 1.0f, ladderK = 0.0f, bpGain = 1.0f, comp = 1.0f;
    float driveGain = 1.0f, driveComp = 1.0f, driveAmount = 0.0f;
    float gate = 1.0f, restDry = 1.0f;
    float wetMix = 1.0f, outGain = 1.0f;
    TypeMix mix;
};

class ChannelFilter
{
public:
    void reset() noexcept { resetSvf(); resetLadder(); dcX = dcY = 0; }
    void resetSvf() noexcept { ic1 = ic2 = 0; }
    void resetLadder() noexcept { s1 = s2 = s3 = s4 = 0; }
    void prepare (double rate) noexcept { dcR = 1.0f - (float) (6.2831853 * 6.0 / rate); reset(); }

    float saturate (float x, const Control& c, const Character& ch) noexcept
    {
        // Only the *difference* is DC-blocked, so with drive at 0 the signal is untouched.
        const float bias = ch.asymmetry, v = x * c.driveGain;
        const float soft = softClip (v + bias) - softClip (bias);
        const float hard = std::clamp (v + bias * 0.5f, -1.0f, 1.0f) - bias * 0.5f;
        const float diff = (soft + (hard - soft) * ch.hardness) * c.driveComp - x;
        dcY = diff - dcX + dcR * dcY;
        dcX = diff;
        return x + dcY * c.driveAmount;
    }

    float svf (float x, const Control& c, const Character& ch) noexcept
    {
        const float level = ic1 * ic1 * (ic1 > 0.0f ? 1.0f : 1.0f - ch.asymmetry);
        const float k = c.k + ch.damping * std::min (level, 4.0f);   // never below c.k > 0: always stable
        const float a1 = 1.0f / (1.0f + c.g * (c.g + k));
        const float band = a1 * (ic1 + c.g * (x - ic2));
        const float low = ic2 + c.g * band;
        ic1 = 2.0f * band - ic1;
        ic2 = 2.0f * low - ic2;
        const float high = x - k * band - low;
        return (c.mix.lp * low + c.mix.hp * high) * c.comp + c.mix.bp * band * c.bpGain;
    }

    float ladder (float x, const Control& c, const Character& ch) noexcept
    {
        const float b = 1.0f / (1.0f + c.g), G = c.g * b, G2 = G * G;
        const float S = b * (G2 * G * s1 + G2 * s2 + G * s3 + s4);
        float u = (x * (1.0f + 0.4f * c.ladderK) - c.ladderK * S) / (1.0f + c.ladderK * G2 * G2);
        u = ch.ladderHeadroom * softClip (u / ch.ladderHeadroom);
        const float y1 = stage (u, s1, G), y2 = stage (y1, s2, G), y3 = stage (y2, s3, G);
        return stage (y3, s4, G) * c.mix.ladder;
    }

    bool healthy() const noexcept { return std::isfinite (ic1 + ic2 + s1 + s2 + s3 + s4 + dcY); }

private:
    static float stage (float x, float& s, float G) noexcept
    {
        const float v = (x - s) * G, y = v + s;
        s = y + v;
        return y;
    }
    float ic1 = 0, ic2 = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, dcX = 0, dcY = 0, dcR = 0.999f;
};
} // namespace fs
