#pragma once
#include <algorithm>
#include <cmath>

namespace timeduck
{
/** Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave bei 20 Hz. Die Platine macht leises Rumpeln, das vorher nicht da war.
    Läuft nur mit, wenn die Platine etwas tut, und blendet weich ein. CLEAN mit NOISE 0 bleibt Bit für Bit gleich. */
class BoardLowCut
{
public:
    void prepare (double sampleRate) { *this = {}; g = std::tan (3.141592653589793 * 20.0 / sampleRate); fade = (float) (1.0 / (0.03 * sampleRate)); }
    bool active() const noexcept { return mix > 0.0f; }
    void process (float* left, float* right, int n, bool on) noexcept
    {
        constexpr double damp = 1.4142136;
        float* x[2] = { left, right };
        for (int j = 0; j < n; ++j)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c)
                if (x[c] != nullptr)
                {
                    auto* z = state[c];
                    const auto high = (x[c][j] - (damp + g) * z[0] - z[1]) / (1.0 + damp * g + g * g), band = g * high + z[0], low = g * band + z[1];
                    z[0] = g * high + band; z[1] = g * band + low;
                    x[c][j] += ((float) high - x[c][j]) * mix;
                }
        }
        if (mix <= 0.0f) for (auto& c : state) for (auto& v : c) v = 0.0;
    }
private:
    double state[2][2] = {}, g = 0.0;
    float mix = 0.0f, fade = 0.0f;
};
}
