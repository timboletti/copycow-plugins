// Kleine eingebaute Drumsounds zum Vorhoeren, abschaltbar mit SOUND.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace graze {
class Drums
{
public:
    void prepare (double sr) { rate = (float) sr; reset(); }
    void reset() { for (auto& v : voices) v = {}; }
    void trigger (int lane, float velocity) { voices[lane] = { 0, velocity, 0, 0, 0, 0, true }; }

    float next()
    {
        float out = 0;
        for (int l = 0; l < 5; ++l)
        {
            auto& v = voices[l];
            if (! v.active) continue;
            const float t = (float) v.n / rate, g = v.gain, in = std::min (1.0f, t / 0.0008f);   // kurzer Anstieg gegen Knacken
            float s = 0, len = 0.2f;
            switch (l)
            {
                case 0: len = 0.40f; s = osc (v.a, 46.0f + 110.0f * std::exp (-t * 32.0f)) * std::exp (-t * 10.0f); break;
                case 1: len = 0.22f; s = band (v, noise(), 1900.0f) * 1.5f * std::exp (-t * 24.0f) + osc (v.a, 185.0f) * 0.45f * std::exp (-t * 38.0f); break;
                case 2: { const float d = g > 0.8f ? 32.0f : 80.0f; len = g > 0.8f ? 0.18f : 0.08f; s = high (v, noise(), 8000.0f) * 0.5f * std::exp (-t * d); break; }
                case 3: len = 0.25f; s = osc (v.a, 215.0f + 115.0f * std::exp (-t * 30.0f)) * 0.7f * std::exp (-t * 20.0f); break;
                case 4: len = 0.25f; s = (sq (v.a, 562.0f) + sq (v.b, 845.0f)) * 0.14f * std::exp (-t * 20.0f); break;
            }
            if (t > len * 0.9f) s *= std::max (0.0f, (len - t) / (len * 0.1f));
            out += s * g * in;
            if (t >= len) v.active = false;
            ++v.n;
        }
        return std::tanh (out * 0.6f);
    }

private:
    struct Voice { int n = 0; float gain = 0, a = 0, b = 0, z1 = 0, z2 = 0; bool active = false; };
    float osc (float& p, float hz) { p += hz / rate; p -= std::floor (p); return std::sin (p * 6.2831853f); }
    float sq (float& p, float hz) { return std::tanh (osc (p, hz) * 4.0f); }
    float noise() { seed = seed * 1664525u + 1013904223u; return (float) (int32_t) seed / 2147483648.0f; }
    float band (Voice& v, float in, float hz)
    {
        const float f = 2.0f * std::sin (3.1415927f * hz / rate);
        v.z2 += f * v.z1; const float h = in - v.z2 - 0.8f * v.z1; v.z1 += f * h; return v.z1;
    }
    float high (Voice& v, float in, float hz)
    {
        const float k = 1.0f - std::exp (-6.2831853f * std::min (hz, rate * 0.4f) / rate); v.z1 += k * (in - v.z1); return in - v.z1;
    }
    Voice voices[5];
    float rate = 44100;
    uint32_t seed = 420;
};
}
