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

/** The same four characters for HQ. On top of the numbers above, each has its own way to saturate inside the ladder. */
struct HqCharacter
{
    Character base;       // saturation of DRIVE and damping of the state-variable filter
    float headroom;       // level at which every ladder stage saturates: lower = dirtier
    float edge;           // 0 = tanh, 1 = hard corner
    float bias;           // even harmonics
    float resonance;      // share of the self-oscillation point reached at 100 %. Below 1, so it always dies away
    float bass;           // how much low end is kept when resonance goes up
    float slope;          // 0 = 24 dB per octave, 1 = 18 dB
    float colour;         // input stage that works even with DRIVE at 0

    static HqCharacter of (int index) noexcept
    {
        switch (index)
        {
            case 1:  return { { 0.45f, 0.080f, 0.30f, 0.00f, 1.2f }, 0.90f, 0.00f, 0.30f, 0.960f, 0.50f, 0.0f, 1.0f };  // Warm
            case 2:  return { { 0.12f, 0.030f, 0.05f, 0.40f, 0.9f }, 0.42f, 0.25f, 0.04f, 0.995f, 0.15f, 0.8f, 0.8f };  // Acid
            case 3:  return { { 1.60f, 0.055f, 0.40f, 0.90f, 0.6f }, 0.24f, 0.70f, 0.35f, 0.985f, 0.40f, 0.0f, 1.0f };  // Grit
            default: return { { 0.04f, 0.070f, 0.00f, 0.00f, 2.5f }, 3.00f, 0.00f, 0.00f, 0.970f, 0.40f, 0.0f, 0.0f };  // Clean
        }
    }
    /** Makes HQ as loud as normal quality. Measured on saw waves at -20 and -12 dBFS over four cutoffs and five drive settings. */
    static float svfMatch (int index) noexcept
    {
        static constexpr float dB[] = { 0.0f, 0.1f, 0.4f, 1.6f };
        return std::pow (10.0f, 0.05f * dB[std::clamp (index, 0, 3)]);
    }
    static float ladderMatch (int index, float resonance) noexcept
    {
        static constexpr float dB[4][5] = { { 0.0f, 0.0f, 0.0f, 0.0f, -0.3f }, { 0.0f, -0.4f, -0.5f, -0.4f, -0.2f },
                                            { 0.2f, 2.0f, 3.1f, 3.8f, 3.7f },  { 1.0f, 1.7f, 1.9f, 2.3f, 2.8f } };
        const auto& row = dB[std::clamp (index, 0, 3)];
        const float x = std::clamp (resonance, 0.0f, 1.0f) * 4.0f;
        const int i = std::min (3, (int) x);
        return std::pow (10.0f, 0.05f * (row[i] + (row[i + 1] - row[i]) * (x - (float) i)));
    }
    void approach (const HqCharacter& t, float c) noexcept
    {
        base.approach (t.base, c);
        headroom += (t.headroom - headroom) * c;    edge += (t.edge - edge) * c;    bias += (t.bias - bias) * c;
        resonance += (t.resonance - resonance) * c; bass += (t.bass - bass) * c;    slope += (t.slope - slope) * c;
        colour += (t.colour - colour) * c;
        settle();
    }
    /** The bias flattens the curve around zero. Undoing that keeps quiet signals, and with them tuning and resonance, exact. */
    void settle() noexcept
    {
        const float d = 1.0e-3f, slopeAtBias = (shape (bias + d) - shape (bias - d)) / (2.0f * d);
        offset = shape (bias); gain = 1.0f / slopeAtBias;
    }
    float shape (float x) const noexcept
    {
        const float soft = softClip (x);
        return soft + (std::clamp (x, -1.0f, 1.0f) - soft) * edge;
    }
    float bend (float x) const noexcept { return (shape (x + bias) - offset) * gain; }

    float offset = 0.0f, gain = 1.0f;
};

/** Coefficients of the HQ ladder. The stages are one-pole filters with a feedback delay of 1.5 samples; this solves
    for the coefficient that puts the resonance exactly on the cutoff, and for the feedback at which it would self-oscillate. */
struct LadderTuning
{
    float g, k;
    static LadderTuning at (float hz, float rate) noexcept
    {
        const float w = 6.2831853f * hz / rate, phi = 0.78539816f - 0.375f * w;
        const float half = std::sin (0.5f * w), g = 2.0f * std::cos (phi + 0.5f * w) * half / std::sin (phi + w);
        const float h2 = g * g / (g * g + 4.0f * (1.0f - g) * half * half);     // squared gain of one stage at the cutoff
        return { g, 1.0f / (h2 * h2 * std::cos (0.5f * w)) };
    }
};

/** Everything the filter needs for one (non-oversampled) sample. */
struct Control
{
    float g = 0.1f, k = 1.0f, ladderK = 0.0f, bpGain = 1.0f, comp = 1.0f;
    float driveGain = 1.0f, driveComp = 1.0f, driveAmount = 0.0f;
    float gate = 1.0f, restDry = 1.0f;
    float wetMix = 1.0f, outGain = 1.0f;
    float hqG = 0.1f, hqK = 0.0f, hqSvf = 1.0f, hqLadder = 1.0f;     // HQ only: ladder tuning, feedback, level match
    TypeMix mix;
};

class ChannelFilter
{
public:
    void reset() noexcept { resetSvf(); resetLadder(); dcX = dcY = 0; }
    void resetSvf() noexcept { ic1 = ic2 = 0; }
    void resetLadder() noexcept { s1 = s2 = s3 = s4 = 0; h1 = h2 = h3 = h4 = hOld = t1 = t2 = t3 = t4 = hdcX = hdcY = 0; }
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

    /** Input stage of the HQ characters. Clean leaves the signal alone. */
    static float colour (float x, const HqCharacter& ch) noexcept
    {
        if (ch.colour < 1.0e-4f) return x;
        return x + ch.colour * (ch.headroom * ch.bend (x / ch.headroom) - x);
    }

    /** 4-pole ladder after Huovilainen (DAFx 2004): every stage saturates, so overtones build up from stage to stage
        and strong resonance is held back inside the filter. The states never leave +-3 times the headroom. */
    float hqLadder (float x, const Control& c, const HqCharacter& ch) noexcept
    {
        const float feedback = 0.5f * (h4 + hOld);                       // half a sample more delay keeps the tuning exact
        hOld = h4;
        const float in = ch.bend (x * (1.0f + ch.bass * c.hqK) / ch.headroom - c.hqK * feedback);
        h1 += c.hqG * (in - t1); t1 = ch.shape (h1);
        h2 += c.hqG * (t1 - t2); t2 = ch.shape (h2);
        h3 += c.hqG * (t2 - t3); t3 = ch.shape (h3);
        h4 += c.hqG * (t3 - t4); t4 = ch.shape (h4);
        const float y = (h4 + (h3 - h4) * ch.slope) * ch.headroom;
        hdcY = y - hdcX + dcR * hdcY;                                    // the bias must not turn into DC
        hdcX = y;
        return hdcY * c.mix.ladder;
    }

    bool healthy() const noexcept { return std::isfinite (ic1 + ic2 + s1 + s2 + s3 + s4 + dcY + h1 + h2 + h3 + h4 + hdcY); }

private:
    static float stage (float x, float& s, float G) noexcept
    {
        const float v = (x - s) * G, y = v + s;
        s = y + v;
        return y;
    }
    float h1 = 0, h2 = 0, h3 = 0, h4 = 0, hOld = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0, hdcX = 0, hdcY = 0;     // HQ ladder
    float ic1 = 0, ic2 = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, dcX = 0, dcY = 0, dcR = 0.999f;
};
} // namespace fs
