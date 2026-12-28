// Bandmodell aus FAT-COW: magnetische Hysterese nach Jiles und Atherton, beschrieben in J. Chowdhury, "Real-time Physical
// Modelling for Analog Tape Machines", DAFx 2019. Eigene Umsetzung mit eigenem Loesungsweg, kein uebernommener Code.
#pragma once
#include <algorithm>
#include <cmath>

namespace herd {

// Zwei Schichten Band: oben vom Vormagnetisierungston glattgebuegelt, in der Tiefe erreicht er das Material kaum, dort bleibt
// die Hysterese stehen. a = Form, k = Koerzitivkraft, c = umkehrbarer Anteil, alpha = Kopplung, deep = Anteil der Tiefe.
struct TapeSpec { double a, k, c, alpha, bias, skew, deep; };
inline const TapeSpec& tapeSpec (int cow)
{
    static const TapeSpec s[3] = { { 0.32, 0.20, 0.45, 0.02, 0.22, 0.0, 0.40 }, { 0.28, 0.32, 0.35, 0.02, 0.36, 0.14, 0.55 }, { 0.20, 0.60, 0.25, 0.02, 0.55, 0.22, 0.70 } };
    return s[cow];
}
class Langevin   // coth x - 1/x als Tabelle, das spart viel Rechenzeit
{
public:
    static const Langevin& get() { static const Langevin l; return l; }
    static double exact (double x) { return std::abs (x) < 1.0e-2 ? x / 3 - x * x * x / 45 : 1 / std::tanh (x) - 1 / x; }
    double operator() (double x) const noexcept
    {
        const double b = std::abs (x); double y;
        if (b >= range) y = 1 - 1 / b; else { const double p = b * per; const int i = (int) p; y = v[i] + (v[i + 1] - v[i]) * (p - i); }
        return x < 0 ? -y : y;
    }
private:
    static constexpr int range = 20, per = 128; double v[range * per + 2]; Langevin() { for (int i = 0; i < range * per + 2; ++i) v[i] = exact ((double) i / per); }
};
class TapeCore
{
public:
    void prepare (double sampleRate) { const double w = 2 * 3.14159265358979 / std::max (4.0, std::floor (sampleRate / 96000 + 0.5)); cw = std::cos (w); sw = std::sin (w); reset(); }
    void set (int cow) { spec = &tapeSpec (cow); reset(); }
    void reset() { layer[0] = layer[1] = {}; bs = 0; bc = 1; turn = 0; }
    double tick (double z) noexcept
    {
        const double s = bs * cw + bc * sw; bc = bc * cw - bs * sw; bs = s; if (++turn == 4096) { turn = 0; const double q = 1 / std::sqrt (bs * bs + bc * bc); bs *= q; bc *= q; }
        const double h = z + spec->skew; return (1 - spec->deep) * step (layer[0], h + spec->bias * bs) + spec->deep * step (layer[1], h);
    }
private:
    struct Layer { double h = 0, m = 0, frozen = 0; };
    double step (Layer& l, double to) const noexcept
    {
        const auto& s = *spec; const double dh = to - l.h, way = std::abs (dh), sign = dh < 0 ? -1 : 1; const int parts = way < 2 * s.a ? 1 : std::min (4, 1 + (int) (way / (2 * s.a)));
        for (int i = 0; i < parts; ++i)
        {
            const double man = curve ((l.h + dh * (i + 0.5) / parts + s.alpha * l.m) / s.a), gap = man - l.frozen;
            if (gap * sign > 0)   // nur in Laufrichtung magnetisieren, der Weg zaehlt, nicht die Zeit. Stabil bei jeder Schrittweite
            { const double q = way / parts / std::max (0.05 * s.k, s.k - sign * s.alpha * gap); l.frozen += gap * (1 - 1 / (1 + q * (1 + q * (0.5 + q / 6)))); }
            l.m = s.c * man + (1 - s.c) * l.frozen;
        }
        l.h = to; return l.m;
    }
    const Langevin& curve = Langevin::get(); const TapeSpec* spec = &tapeSpec (0); Layer layer[2]; double bs = 0, bc = 1, cw = 0, sw = 1; int turn = 0;
};
} // namespace herd
