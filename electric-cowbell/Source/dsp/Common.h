#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace zap
{
constexpr float kPi = 3.14159265358979f;

// 2^x, relative error < 3e-6
inline float exp2Fast (float x)
{
    x = std::clamp (x, -60.0f, 60.0f);
    const int32_t t = (int32_t) x; const float fl = (float) (t - (x < (float) t));
    const float f = x - fl;
    const float p = 1.0f + f * (0.69314697f + f * (0.24022842f + f * (0.05550327f + f * (0.00961540f + f * 0.00150615f))));
    const int32_t bits = ((int32_t) fl + 127) << 23;
    float s; std::memcpy (&s, &bits, 4);
    return s * p;
}
inline float tanhFast (float x)
{
    x = std::clamp (x, -4.0f, 4.0f);
    const float x2 = x * x;
    return std::clamp (x * (10395.0f + x2 * (1260.0f + x2 * 21.0f)) / (10395.0f + x2 * (4725.0f + x2 * (210.0f + x2))), -1.0f, 1.0f);
}
inline float tanApprox (float x) { const float x2 = x * x; return x * (1.0f + x2 * (0.33333f + x2 * (0.13333f + x2 * 0.054f))); }

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float bi()  { return (float) (int32_t) next() * (1.0f / 2147483648.0f); }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
};

struct Smooth
{
    float z = 0, target = 0, k = 1;
    void prepare (double fs, double ms) { k = (float) (1.0 - std::exp (-1000.0 / (ms * fs))); }
    void snap (float v) { z = target = v; }
    float tick() { z += k * (target - z); return z; }
};

// 2:1 half-band decimator, 31 taps (~80 dB)
class HalfBand
{
public:
    static constexpr int N = 31, C = 15;
    HalfBand()
    {
        double sum = 0;
        for (int i = 0; i < N; ++i)
        {
            const int n = i - C;
            const double w = 0.42 - 0.5 * std::cos (2 * M_PI * (i + 1) / (N + 1)) + 0.08 * std::cos (4 * M_PI * (i + 1) / (N + 1));
            const double h = n == 0 ? 0.5 : (n % 2 == 0 ? 0.0 : std::sin (M_PI * n / 2) / (M_PI * n));
            c[i] = (float) (h * w); sum += c[i];
        }
        for (auto& x : c) x = (float) (x / sum);
        reset();
    }
    void reset() { std::memset (z, 0, sizeof z); pos = 0; }
    float process (float a, float b)
    {
        push (a); push (b);
        const float* p = z + pos; // newest last
        float y = c[C] * p[C];
        for (int i = 0; i < C; i += 2) y += c[i] * (p[i] + p[N - 1 - i]);
        return y;
    }
private:
    void push (float x) { z[pos] = z[pos + N] = x; if (++pos == N) pos = 0; }
    float c[N], z[2 * N]; int pos = 0;
};
}
