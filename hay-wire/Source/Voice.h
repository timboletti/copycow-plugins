// Einfacher eingebauter Klang zum Vorhoeren: Saegezahn, Rechteck eine Oktave tiefer, Tiefpass mit Huellkurve
#pragma once
#include <array>
#include <cmath>

namespace hay
{
class Voices
{
public:
    void prepare (double sampleRate) { rate = (float) sampleRate; for (auto& v : voice) v = {}; }
    void on (int note, float velocity) { auto& v = voice[(size_t) (turn = (turn + 1) % count)]; v = {}; v.note = note; v.step = 440.0f * std::pow (2.0f, ((float) note - 69.0f) / 12.0f) / rate; v.gain = 0.12f + velocity * 0.3f; v.bright = 500.0f + 4200.0f * velocity * velocity; v.env = 1; v.held = true; }
    void off (int note) { for (auto& v : voice) if (v.note == note) v.held = false; }
    void silence() { for (auto& v : voice) v.held = false; }
    float next()
    {
        float sum = 0;
        for (auto& v : voice)
        {
            if (v.note < 0) continue;
            v.amp += (v.held ? 1.0f - v.amp : -v.amp) * (v.held ? 180.0f : 60.0f) / rate; v.env *= 1.0f - 9.0f / rate;
            if (! v.held && v.amp < 0.0005f) { v.note = -1; continue; }
            v.phase += v.step; if (v.phase >= 1) v.phase -= 1; v.sub += v.step * 0.5f; if (v.sub >= 1) v.sub -= 1;
            const float x = 0.62f * (2 * v.phase - 1 - blep (v.phase, v.step)) + 0.38f * ((v.sub < 0.5f ? 1.0f : -1.0f) + blep (v.sub, v.step * 0.5f) - blep (std::fmod (v.sub + 0.5f, 1.0f), v.step * 0.5f));
            const float g = std::tan (3.14159f * std::min (0.4f, (180.0f + v.bright * v.env) / rate)), k = 0.55f, a = 1 / (1 + g * (g + k)), hp = (x - (k + g) * v.s1 - v.s2) * a, bp = g * hp + v.s1; v.s1 = g * hp + bp; const float lp = g * bp + v.s2; v.s2 = g * bp + lp;
            sum += lp * v.amp * v.gain;
        }
        return std::tanh (sum * 1.2f) * 0.7f;
    }
private:
    static float blep (float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
    static constexpr int count = 10;
    struct V { int note = -1; float phase = 0, sub = 0.25f, step = 0, amp = 0, env = 0, gain = 0, bright = 0, s1 = 0, s2 = 0; bool held = false; };
    std::array<V, count> voice {}; int turn = 0; float rate = 44100;
};
} // namespace hay
