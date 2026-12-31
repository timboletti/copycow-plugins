#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace copycow
{
/** The built-in sound, the same soft pluck as in HAY-WIRE. */
class Voices
{
public:
    void prepare (double sampleRate) noexcept { rate = (float) sampleRate; for (auto& v : voices) v = {}; }
    void on (int note, float velocity) noexcept
    {
        auto& v = voices[(size_t) (turn = (turn + 1) % count)];
        const float bend = v.bend;
        v = {};
        v.bend = bend;
        v.note = note;
        const float hz = 440.0f * std::pow (2.0f, ((float) note - 69.0f) / 12.0f);
        v.step = hz / rate;
        v.gain = (0.13f + velocity * 0.18f) * std::min (1.0f, std::pow (330.0f / hz, 0.35f));
        v.base = 220.0f + hz * 1.6f;
        v.bright = 1500.0f * velocity * velocity;
        v.env = 1;
        v.held = true;
    }
    void off (int note) noexcept { for (auto& v : voices) if (v.note == note) v.held = false; }
    void silence() noexcept      { for (auto& v : voices) v.held = false; }
    /** Other pitch for one voice, in cents. 0 changes nothing at all. */
    void detune (int voice, float cents) noexcept { voices[(size_t) voice].bend = std::abs (cents) > 0 ? std::exp2 (cents / 1200.0f) : 1.0f; }
    static constexpr int count = 16;
    float next() noexcept
    {
        float sum = 0;
        for (auto& v : voices)
        {
            if (v.note < 0) continue;
            v.amp += (v.held ? (1.0f - v.amp) * 140.0f : -v.amp * 28.0f) / rate;
            v.env *= 1.0f - 7.0f / rate;
            v.pluck += (0.4f - v.pluck) * 5.0f / rate;
            if (! v.held && v.amp < 0.0005f) { v.note = -1; continue; }
            v.phase += v.step * v.bend;        if (v.phase >= 1) v.phase -= 1;
            v.sub += v.step * v.bend * 0.5f;   if (v.sub >= 1) v.sub -= 1;
            const float x = 0.5f * std::sin (6.2831853f * v.phase) + 0.42f * (4.0f * std::abs (v.phase - 0.5f) - 1.0f) + 0.2f * std::sin (6.2831853f * v.sub);
            const float g = std::tan (3.14159f * std::min (0.4f, (v.base + v.bright * v.env) / rate)), k = 1.4f, a = 1 / (1 + g * (g + k));
            const float hp = (x - (k + g) * v.s1 - v.s2) * a, bp = g * hp + v.s1;
            v.s1 = g * hp + bp;
            const float lp = g * bp + v.s2;
            v.s2 = g * bp + lp;
            sum += lp * v.amp * v.pluck * v.gain;
        }
        return std::tanh (sum) * 0.9f;
    }

private:
    struct Voice { int note = -1; float phase = 0, sub = 0.25f, step = 0, amp = 0, env = 0, gain = 0, bright = 0, base = 0, bend = 1, pluck = 1, s1 = 0, s2 = 0; bool held = false; };
    std::array<Voice, count> voices {};
    int turn = 0;
    float rate = 44100;
};

/** What is under the badge rumbles a little below the lowest note. This takes it away, 12 dB per octave below 24 Hz, and only
    works while there is something to take away: CLEAN without NOISE stays as it is, bit by bit. */
class LowCut
{
public:
    void prepare (double sampleRate) noexcept { *this = {}; g = std::tan (3.141592653589793 * 24 / sampleRate); fade = (float) (1 / (0.03 * sampleRate)); }
    void process (float* l, float* r, int n, bool on) noexcept
    {
        if (! on && mix <= 0) { state = {}; return; }
        static constexpr double damp = 1.4142136;
        float* const x[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (size_t c = 0; c < 2; ++c)
                if (x[c] != nullptr)
                {
                    auto& z = state[c];
                    const double high = (x[c][i] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), band = g * high + z[0], low = g * band + z[1];
                    z[0] = g * high + band;
                    z[1] = g * band + low;
                    x[c][i] += ((float) high - x[c][i]) * mix;
                }
        }
    }

private:
    std::array<std::array<double, 2>, 2> state {};
    double g = 0;
    float mix = 0, fade = 0;
};
}
