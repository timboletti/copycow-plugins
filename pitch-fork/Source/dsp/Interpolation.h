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
        const int k = ratio <= 1.0f ? 0 : std::min (banks - 1, (int) std::ceil (4.0f * std::log2 (ratio)));
        const int p = (int) f; const float t = (float) (f - p);
        const float* a = &table[(size_t) ((k * (phases + 1) + p) * taps)];
        const float* b = a + taps;
        float s = 0;
        for (int j = 0; j < taps; ++j) s += r[i - (ahead - 1) + j] * (a[j] + t * (b[j] - a[j]));
        return s;
    }
private:
    SincReader();
    std::vector<float> table;
};
} // namespace pitchfork
