// Saettigung ohne Aliasing: doppelte Abtastrate und Stammfunktion (ADAA erster Ordnung) zusammen.
// Die Datei liegt in NOSE-RING, TRI-MOO und MILKY-WAY gleich. Ohne Speicheranforderung, ohne weitere Abhaengigkeit.
// Alles kommt um Taps / 2 Samples spaeter heraus. Das trockene Signal muss gleich weit verzoegert werden, dafuer ist Delay da.
#pragma once
#include <cmath>
#include <cstring>

namespace clean2x {

template <int N> struct Delay { float z[N] = {}; int at = 0; void reset() { *this = Delay(); } float operator() (float x) { const float y = z[at]; z[at] = x; at = at + 1 == N ? 0 : at + 1; return y; } };

// Halbband-FIR, Kaiser 8, mindestens 80 dB. Taps = 4 k + 3
template <int Taps> struct HalfBand
{
    static constexpr int half = (Taps + 1) / 2, mid = (Taps - 3) / 4, latency = Taps / 2;
    struct Table { float h[half]; Table() { auto bessel = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= x / (2 * k) * (x / (2 * k)); s += t; } return s; }; double sum = 0, v[half]; for (int i = 0; i < half; ++i) { const double k = 2 * i - Taps / 2, r = k / (Taps / 2), a = 1.5707963267948966 * k; v[i] = std::sin (a) / a * bessel (8 * std::sqrt (r * r < 1 ? 1 - r * r : 0)); sum += v[i]; } for (int i = 0; i < half; ++i) h[i] = (float) (v[i] / sum); } };   // zwei Haelften mit je Summe 1
    static const Table& table() { static const Table t; return t; }
    const float* h = table().h; float in[2 * half] = {}, even[2 * half] = {}; Delay<mid + 1> odd; int at = 0;
    void reset() { std::memset (in, 0, sizeof in); std::memset (even, 0, sizeof even); odd.reset(); at = 0; }
    static float sum (const float* z, const float* h) { float s = 0; for (int i = 0; i < half; ++i) s += z[i] * h[i]; return s; }
    // shape (x) wird zweimal je Sample gerufen
    template <typename Shape> float process (float x, Shape&& shape)
    {
        at = at ? at - 1 : half - 1; in[at] = in[at + half] = x; const float a = shape (sum (in + at, h)), b = shape (in[at + mid]);
        even[at] = even[at + half] = a; const float o = odd (b); return 0.5f * (sum (even + at, h) + o);
    }
};

// tanh mit Stammfunktion
struct Tanh
{
    double u0 = 0, f0 = 0; static double area (double u) { const double a = std::fabs (u); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }
    float operator() (float v) { const double u = v, f = area (u), d = u - u0, y = std::fabs (d) < 1.0e-4 ? std::tanh (0.5 * (u + u0)) : (f - f0) / d; u0 = u; f0 = f; return (float) y; }
};

// Klangfarbe von einfachem ADAA bei einfacher Abtastrate (die Hoehen fallen wie cos (pi f / fs)), damit alte Presets gleich klingen
// und gleich laut bleiben. Laeuft auf der doppelten Rate, verzoegert zusammen mit Tanh um 1.5 Samples statt 0.5: lag
struct OldTone { static constexpr int lag = 1; float z[5] = {}; float operator() (float x) { const float y = 0.2731201f * (z[1] + z[2]) + 0.2861882f * (z[0] + z[3]) + -0.0593083f * (x + z[4]); for (int i = 4; i > 0; --i) z[i] = z[i - 1]; z[0] = x; return y; } };

// Was eine weiche Grenze abschneidet: bis knee nichts, darueber kommt das Signal hoechstens bis knee + soft
struct Excess
{
    double knee = 0.7, soft = 0.29, u0 = 0, f0 = 0;
    double over (double u) const { const double m = std::fabs (u) - knee; return m <= 0 ? 0 : std::copysign (m - soft * std::tanh (m / soft), u); }
    double area (double u) const { const double m = std::fabs (u) - knee; return m <= 0 ? 0 : 0.5 * m * m - soft * soft * Tanh::area (m / soft); }
    float operator() (float v) { const double u = v, f = area (u), d = u - u0, y = std::fabs (d) < 1.0e-4 ? over (0.5 * (u + u0)) : (f - f0) / d; u0 = u; f0 = f; return (float) y; }
};

} // namespace clean2x
