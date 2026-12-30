#pragma once
#include <algorithm>
#include <cmath>

namespace pitchfork
{
/** Tiefschnitt hinter der Platine: 12 dB je Oktave bei 22 Hz, nimmt nur das Rumpeln weg.
    Ist die Platine aus, bleibt das Signal Bit fuer Bit gleich. An und aus blendet in 30 ms. */
struct RumbleCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0;
    void prepare (double fs) { *this = {}; g = std::tan (3.14159265358979323846 * 22 / fs); fade = (float) (1 / (0.03 * fs)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }
        constexpr double damp = 1.4142135623730951; float* x[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c)
            {
                if (x[c] == nullptr) continue;
                double* z = s[c]; const double hp = (x[c][i] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), band = g * hp + z[0], low = g * band + z[1];
                z[0] = g * hp + band; z[1] = g * band + low; x[c][i] += ((float) hp - x[c][i]) * mix;
            }
        }
    }
};
} // namespace pitchfork
