#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace pitchfork
{
/** Ringpuffer mit fortlaufendem 64-bit-Index. Allokiert nur in prepare(). */
template <typename T>
struct Ring
{
    std::vector<T> data { T {} };
    int64_t mask = 0;
    void prepare (size_t minSize) { size_t p = 1; while (p < minSize) p <<= 1; data.assign (p, T {}); mask = (int64_t) p - 1; }
    void clear() { std::fill (data.begin(), data.end(), T {}); }
    T  operator[] (int64_t i) const { return data[(size_t) (i & mask)]; }
    T& operator[] (int64_t i)       { return data[(size_t) (i & mask)]; }
};

/** Gefensterter Sinc (32 Taps, Kaiser) mit Tiefpass-Baenken gegen Aliasing beim Hochpitchen. */
class SincReader
{
public:
    static constexpr int taps = 32, phases = 256, banks = 17; // Grenzfrequenz 2^(-k/4), reicht bis +48 HT
    static constexpr int ahead = taps / 2;                    // benoetigte Samples nach der Leseposition
    static const SincReader& get();

    float read (const Ring<float>& r, double pos, float ratio) const
    {
        const double fl = std::floor (pos);
        const auto i = (int64_t) fl;
        const double f = (pos - fl) * phases;
        if (ratio == 1.0f && f == 0.0) return r[i]; // unveraendert durchreichen
        const int k = bank (ratio);
        const int p = (int) f; const float t = (float) (f - p);
        const float* a = &table[(size_t) ((k * (phases + 1) + p) * taps)];
        const float* b = a + taps;
        // Fast immer liegen alle Werte am Stueck im Ring, dann kann der Compiler acht auf einmal rechnen
        const float* x = &r.data[(size_t) ((i - (ahead - 1)) & r.mask)]; float wrapped[taps];
        if (((i - (ahead - 1)) & r.mask) + taps > r.mask + 1) { for (int j = 0; j < taps; ++j) wrapped[j] = r[i - (ahead - 1) + j]; x = wrapped; }
        float s[8] {};
        for (int j = 0; j < taps; j += 8) for (int m = 0; m < 8; ++m) s[m] += x[j + m] * (a[j + m] + t * (b[j + m] - a[j + m]));
        return (s[0] + s[1]) + (s[2] + s[3]) + (s[4] + s[5]) + (s[6] + s[7]);
    }
private:
    SincReader();
    /** Wie ceil (4 * log2 (ratio)), nur ohne Logarithmus: zaehlt die Grenzen, die unter ratio liegen. */
    int bank (float ratio) const { int k = 0; while (k < banks - 1 && ratio > edge[k]) ++k; return k; }
    float edge[banks] {};
    std::vector<float> table;
};
} // namespace pitchfork
