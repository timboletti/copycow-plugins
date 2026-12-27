// Eingebaute Drumsounds, komplett gerechnet, keine Samples. Je Spur ein Klang nach Art der 808 oder der 909.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace graze {
class Drums
{
public:
    void prepare (double sr) { rate = (float) sr; reset(); dcCoeff = std::exp (-6.2831853f * 12.0f / rate); }
    void reset() { for (auto& v : voices) v = {}; dcIn = dcOut = 0; }
    void trigger (int lane, float velocity, bool nine)
    {
        auto& v = voices[lane]; const float tail = v.active ? v.last : 0.0f;
        v = {}; v.gain = velocity; v.nine = nine; v.active = true; v.tail = tail;                       // tail: alter Ausklang wird weich uebergeben
        if (lane == 7 && voices[8].active) voices[8].choke = 1;                                         // geschlossene Hi-Hat stoppt die offene
    }

    float next()
    {
        const float n = noise(); metalStep(); float out = 0;
        for (int l = 0; l < 11; ++l)
        {
            auto& v = voices[l]; if (! v.active) continue;
            const float t = (float) v.n / rate; float s = v.nine ? nine (l, v, t, n) : eight (l, v, t, n);
            s *= std::min (1.0f, t / 0.0004f) * v.gain;
            if (v.choke > 0) { v.choke *= std::exp (-1.0f / (0.006f * rate)); s *= v.choke; if (v.choke < 0.002f) v.active = false; }
            if (std::abs (v.tail) > 1.0e-5f) { s += v.tail; v.tail *= std::exp (-1.0f / (0.0015f * rate)); }
            const float len = length (l, v.nine); if (t > len - 0.02f) s *= std::max (0.0f, (len - t) / 0.02f);
            v.last = s; out += s; if (t >= len) v.active = false; ++v.n;
        }
        const float y = out - dcIn + dcCoeff * dcOut; dcIn = out; dcOut = y;                            // Gleichanteil weg
        return std::tanh (y * 0.75f);
    }

private:
    struct Voice { int n = 0; float gain = 0, tail = 0, last = 0, choke = 0; float p[4] {}, f1 = 0, f2 = 0, g1 = 0, g2 = 0; bool nine = false, active = false; };

    static float length (int l, bool nine)
    {
        static constexpr float a[11] = { 1.1f, 0.35f, 0.7f, 0.55f, 0.45f, 0.09f, 0.45f, 0.12f, 0.6f, 1.8f, 0.6f }, b[11] = { 0.55f, 0.35f, 0.6f, 0.5f, 0.42f, 0.1f, 0.4f, 0.14f, 0.6f, 2.0f, 1.4f };
        return nine ? b[l] : a[l];
    }
    static float env (float t, float tau) { return std::exp (-t / tau); }

    float eight (int l, Voice& v, float t, float n)
    {
        switch (l)
        {
            case 0: { const float s = osc (v.p[0], 47.0f + 55.0f * env (t, 0.008f) + 5.0f * env (t, 0.09f)); return std::tanh ((s * env (t, 0.30f) + 0.35f * env (t, 0.0012f)) * 1.35f) * 0.95f; }
            case 1: return (osc (v.p[0], 182.0f + 40.0f * env (t, 0.006f)) * env (t, 0.055f) * 0.55f + osc (v.p[1], 334.0f) * env (t, 0.032f) * 0.38f) + high (v, n, 1800.0f, 0.9f) * env (t, 0.058f) * 0.42f;
            case 2: case 3: case 4:
            {
                static constexpr float hz[3] = { 86.0f, 122.0f, 172.0f }, tau[3] = { 0.17f, 0.13f, 0.10f }; const int i = l - 2;
                return osc (v.p[0], hz[i] * (1.0f + 0.16f * env (t, 0.045f))) * env (t, tau[i]) * 0.72f + band (v, n, 700.0f, 0.8f) * env (t, 0.03f) * 0.10f;
            }
            case 5: return std::tanh ((osc (v.p[0], 1690.0f) * 0.7f + osc (v.p[1], 465.0f) * 0.8f) * env (t, 0.0085f) * 1.6f) * 0.5f;
            case 6: return band (v, n, 1050.0f, 0.42f) * clap (t, 0.075f) * 1.5f;
            case 7: return high (v, metal, 7600.0f, 0.75f) * env (t, 0.020f) * 1.25f;
            case 8: return high (v, metal, 7200.0f, 0.75f) * env (t, 0.13f) * 0.95f;
            case 9: { const float h = high (v, metal, 5200.0f, 0.8f); return h * (0.55f * env (t, 0.05f) + 0.45f * env (t, 0.42f)) * 0.85f; }
            default: return band (v, sq (v.p[0], 541.0f) + sq (v.p[1], 803.0f), 900.0f, 0.9f) * (0.6f * env (t, 0.015f) + 0.4f * env (t, 0.11f)) * 0.25f;   // Kuhglocke
        }
    }
    float nine (int l, Voice& v, float t, float n)
    {
        switch (l)
        {
            case 0: { const float s = osc (v.p[0], 49.0f + 190.0f * env (t, 0.011f) + 55.0f * env (t, 0.045f)); return std::tanh ((s * std::min (1.0f, env (std::max (0.0f, t - 0.05f), 0.095f)) + band (v, n, 3000.0f, 0.8f) * env (t, 0.004f) * 0.45f) * 1.8f) * 0.92f; }
            case 1: return (tri (v.p[0], 186.0f + 110.0f * env (t, 0.012f)) * 0.62f + tri (v.p[1], 330.0f + 60.0f * env (t, 0.012f)) * 0.30f) * env (t, 0.048f) + high (v, n, 1100.0f, 0.8f) * (0.65f * env (t, 0.075f) + 0.5f * env (t, 0.012f)) * 0.48f;
            case 2: case 3: case 4:
            {
                static constexpr float hz[3] = { 84.0f, 124.0f, 176.0f }, tau[3] = { 0.15f, 0.12f, 0.095f }; const int i = l - 2; const float f = hz[i] * (1.0f + 0.55f * env (t, 0.035f));
                return (osc (v.p[0], f) * 0.72f + osc (v.p[1], f * 1.5f) * 0.22f * env (t, 0.05f) + osc (v.p[2], f * 2.3f) * 0.12f * env (t, 0.02f)) * env (t, tau[i]) * 0.85f + band (v, n, 1400.0f, 0.8f) * env (t, 0.014f) * 0.2f;
            }
            case 5: return std::tanh ((osc (v.p[0], 222.0f) * 0.5f + osc (v.p[1], 503.0f) * 0.9f + osc (v.p[2], 1005.0f) * 0.7f) * env (t, 0.0105f) * 2.2f) * 0.5f;
            case 6: return band (v, n, 1250.0f, 0.55f) * clap (t, 0.055f) * 1.55f + high2 (v, n, 3500.0f) * clap (t, 0.03f) * 0.10f;
            case 7: return high (v, n * 0.55f + metal * 0.75f, 8200.0f, 0.7f) * env (t, 0.024f) * 0.66f;
            case 8: return high (v, n * 0.60f + metal * 0.70f, 7600.0f, 0.7f) * env (t, 0.15f) * 0.56f;
            case 9: return high (v, n * 0.80f + metal * 0.50f, 4600.0f, 0.75f) * (0.5f * env (t, 0.06f) + 0.5f * env (t, 0.5f)) * 0.42f;
            default: return band (v, metal * 1.1f + n * 0.15f, 5200.0f, 0.55f) * (0.45f * env (t, 0.03f) + 0.4f * env (t, 0.33f)) * 0.62f + osc (v.p[0], 3420.0f) * env (t, 0.09f) * 0.05f;
        }
    }

    // vier schnelle Schlaege, dann der Raum
    static float clap (float t, float room)
    {
        if (t < 0.033f) { const float q = t - 0.011f * std::floor (t / 0.011f); return env (q, 0.0042f); }
        return env (t - 0.033f, 0.012f) * 0.45f + env (t - 0.033f, room) * 0.55f;
    }
    float osc (float& p, float hz) { p += hz / rate; p -= std::floor (p); return std::sin (p * 6.2831853f); }
    float tri (float& p, float hz) { p += hz / rate; p -= std::floor (p); return 4.0f * std::abs (p - 0.5f) - 1.0f; }
    // Rechteck mit geglaetteten Kanten, damit nichts scharf spiegelt
    float sq (float& p, float hz)
    {
        const float d = hz / rate; p += d; p -= std::floor (p); float s = p < 0.5f ? 1.0f : -1.0f; float q = p + 0.5f; q -= std::floor (q); return s + blep (p, d) - blep (q, d);
    }
    static float blep (float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1.0f; } if (t > 1.0f - d) { t = (t - 1.0f) / d; return t * t + t + t + 1.0f; } return 0; }
    void metalStep() { static constexpr float hz[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f }; metal = 0; for (int i = 0; i < 6; ++i) metal += sq (mp[i], hz[i] * 1.72f); metal *= 0.30f; }
    float noise() { seed = seed * 1664525u + 1013904223u; return (float) (int32_t) seed / 2147483648.0f; }

    // Zustandsfilter, bleibt bei jeder Abtastrate stabil
    void svf (float& a, float& b, float in, float hz, float damp, float& lo, float& bp, float& hi)
    {
        const float g = std::tan (3.1415927f * std::min (hz, rate * 0.45f) / rate), k = 2.0f * damp, h = 1.0f / (1.0f + g * (g + k));
        hi = (in - (g + k) * a - b) * h; bp = g * hi + a; a = g * hi + bp; lo = g * bp + b; b = g * bp + lo;
    }
    float band (Voice& v, float in, float hz, float damp) { float l, b, h; svf (v.f1, v.f2, in, hz, damp, l, b, h); return b * 2.0f * damp; }
    float high (Voice& v, float in, float hz, float damp) { float l, b, h; svf (v.f1, v.f2, in, hz, damp, l, b, h); return h; }
    float high2 (Voice& v, float in, float hz) { float l, b, h; svf (v.g1, v.g2, in, hz, 0.8f, l, b, h); return h; }

    Voice voices[11];
    float rate = 44100, metal = 0, mp[6] {}, dcIn = 0, dcOut = 0, dcCoeff = 0.998f;
    uint32_t seed = 420;
};
}
