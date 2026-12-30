#include "Interpolation.h"

namespace pitchfork
{
static double bessel0 (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / 2 / k) * (x / 2 / k); s += t; } return s; }

SincReader::SincReader() : table ((size_t) (banks * (phases + 1) * taps))
{
    for (int k = 0; k < banks; ++k)
    {   // groesstes Verhaeltnis, fuer das die Bank k noch gilt
        float e = std::exp2 ((float) k * 0.25f);
        while (std::ceil (4.0f * std::log2 (e)) > (float) k) e = std::nextafter (e, 0.0f);
        while (std::ceil (4.0f * std::log2 (std::nextafter (e, 100.0f))) <= (float) k) e = std::nextafter (e, 100.0f);
        edge[k] = e;
    }
    constexpr double pi = 3.14159265358979323846;
    for (int k = 0; k < banks; ++k)
        for (int p = 0; p <= phases; ++p)
        {
            const double fc = 0.94 * std::pow (2.0, -k / 4.0);
            float* h = &table[(size_t) ((k * (phases + 1) + p) * taps)];
            double sum = 0;
            for (int j = 0; j < taps; ++j)
            {
                const double x = j - (ahead - 1) - p / (double) phases, w = x / ahead;
                const double win = std::abs (w) < 1 ? bessel0 (8 * std::sqrt (1 - w * w)) / bessel0 (8) : 0;
                const double s = std::abs (x) < 1e-9 ? fc : std::sin (pi * fc * x) / (pi * x);
                h[j] = (float) (s * win); sum += s * win;
            }
            for (int j = 0; j < taps; ++j) h[j] /= (float) sum;
        }
}
const SincReader& SincReader::get() { static const SincReader s; return s; }
} // namespace pitchfork
