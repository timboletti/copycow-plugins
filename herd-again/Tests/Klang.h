// Klangqualitaet in Zahlen: Hoehen, gespiegelte Toene, Klirren neben den Obertoenen, gepitchte Dauertoene
#pragma once
#include "CowTests.h"
namespace klang
{
struct Spectrum { std::vector<double> e; double bin = 1; double sum (double lo, double hi) const { double s = 1.0e-20; for (int k = jmax (0, (int) (lo / bin)); k < jmin ((int) e.size(), (int) (hi / bin) + 1); ++k) s += e[(size_t) k]; return s; } };
inline Spectrum spectrum (const Sound& a, double sr, double from, int ch = 0, int order = 16)
{
    const int n = 1 << order, i0 = (int) (from * sr); std::vector<float> d ((size_t) n * 2, 0.0f); for (int i = 0; i < n && i0 + i < a.getNumSamples(); ++i) { const double w = 2 * MathConstants<double>::pi * i / n; d[(size_t) i] = a.getSample (ch, i0 + i) * (float) (0.35875 - 0.48829 * std::cos (w) + 0.14128 * std::cos (2 * w) - 0.01168 * std::cos (3 * w)); }
    dsp::FFT f (order); f.performFrequencyOnlyForwardTransform (d.data()); Spectrum s; s.bin = sr / n; for (int k = 0; k < n / 2; ++k) s.e.push_back ((double) d[(size_t) k] * d[(size_t) k]); return s;
}
// Anteil, der weder Ton noch Oberton ist, in dB unter dem Ton
inline double dirt (const Spectrum& s, double f, bool harmonics, double width = 40, double hi = 20000) { double good = 0; const double all = s.sum (60, hi); for (double g = f; g < hi; g += f) { good += s.sum (g - width, g + width); if (! harmonics) break; } return 10 * std::log10 (jmax (1.0e-14, (all - good) / s.sum (f - width, f + width))); }
}
