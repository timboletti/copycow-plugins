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
        v = {};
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
            v.phase += v.step;        if (v.phase >= 1) v.phase -= 1;
            v.sub += v.step * 0.5f;   if (v.sub >= 1) v.sub -= 1;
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
    static constexpr int count = 16;
    struct Voice { int note = -1; float phase = 0, sub = 0.25f, step = 0, amp = 0, env = 0, gain = 0, bright = 0, base = 0, pluck = 1, s1 = 0, s2 = 0; bool held = false; };
    std::array<Voice, count> voices {};
    int turn = 0;
    float rate = 44100;
};
}
