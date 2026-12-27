// FAT-COW: Verzerrer mit Gedaechtnis. DIODE und TAPE nur mit HQ, der Preamp (GLUE CALF) immer.
// DIODE: Diodenklipper als Schaltung (Widerstand, Kondensator, zwei Diodenzweige) in Wellendigitaltechnik mit chowdsp_wdf (BSD).
// TAPE:  magnetische Hysterese nach Jiles und Atherton, beschrieben in J. Chowdhury, "Real-time Physical Modelling for
//        Analog Tape Machines", DAFx 2019. Eigene Umsetzung mit eigenem Loesungsweg, kein uebernommener Code.
#pragma once
#include <cmath>
#include <chowdsp_wdf/chowdsp_wdf.h>

namespace fat {

// Zwei Diodenzweige gegeneinander, jeder mit eigenen Werten (Bibliothek: nur gleiche Paare)
template <typename Next> class DiodeBranches final : public chowdsp::wdft::RootWDF
{
public:
    struct Side { double is = 1.0e-9, vt = 0.05; };
    explicit DiodeBranches (Next& n) : next (n) { n.connectToParent (this); calcImpedance(); }
    void set (Side up, Side down) { side[0] = up; side[1] = down; calcImpedance(); }
    void calcImpedance() override { for (int i = 0; i < 2; ++i) logs[i] = std::log (next.wdf.R * side[i].is / side[i].vt); }
    void incident (double x) noexcept { wdf.a = x; }
    double reflected() noexcept
    {
        const int k = wdf.a < 0; const double v = side[k].vt, u = std::abs (wdf.a) / v, w = chowdsp::Omega::omega4 (logs[k] + u) - chowdsp::Omega::omega4 (logs[k] - u);
        return wdf.b = wdf.a - (k ? -2 : 2) * v * w;
    }
    chowdsp::wdft::WDFMembers<double> wdf;
private:
    Side side[2]; double logs[2] {}; const Next& next;
};

struct DiodeSpec { double is[2], vt[2], ohm, farad, volt; double corner() const { return 1 / (2 * 3.14159265358979 * ohm * farad); } };
inline const DiodeSpec& diodeSpec (int cow)
{
    static const DiodeSpec s[3] = {
        { { 2.52e-9, 2.52e-9 }, { 0.0453, 0.0453 }, 2200, 15.0e-9, 0.62 },     // CALF: ein Paar Siliziumdioden, rund
        { { 1.0e-18, 1.0e-18 }, { 0.0480, 0.0480 }, 4700, 5.2e-9, 1.60 },      // COW:  Leuchtdioden, klippen spaet und hart
        { { 2.52e-9, 2.0e-7 },  { 0.0906, 0.0310 }, 3300, 13.0e-9, 1.10 } };   // BULL: oben zwei Dioden in Reihe, unten eine aus Germanium
    return s[cow];
}
class DiodeCircuit
{
public:
    void prepare (double sampleRate) { rate = sampleRate; c.prepare (rate); set (cow); }
    void set (int newCow) { cow = newCow; const auto& s = diodeSpec (cow); volt = s.volt; vs.setResistanceValue (s.ohm); c.setCapacitanceValue (s.farad); root.set ({ s.is[0], s.vt[0] }, { s.is[1], s.vt[1] }); c.reset(); }
    double tick (double z) noexcept
    {
        vs.setVoltage (z * volt); root.incident (node.reflected()); node.incident (root.reflected()); return chowdsp::wdft::voltage<double> (c) / volt;
    }
private:
    double rate = 176400, volt = 1; int cow = 0;
    chowdsp::wdft::ResistiveVoltageSourceT<double> vs { 2200 }; chowdsp::wdft::CapacitorT<double> c { 10.0e-9, 176400 };
    chowdsp::wdft::WDFParallelT<double, decltype (vs), decltype (c)> node { vs, c }; DiodeBranches<decltype (node)> root { node };
};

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

// GLUE CALF: Transistor-Preamp mit Uebertrager. Zwei gegenphasige, unsymmetrische Stufen mit Koppelkondensatoren, dahinter ein
// Eisenkern. Dessen Fluss folgt dem Integral der Spannung, tiefe Toene saettigen ihn darum frueher als hohe.
class Preamp
{
public:
    void prepare (double sampleRate) { constexpr double w = 6.283185307179586; hp = 1 - std::exp (-w * 1.5 / sampleRate); leak = std::exp (-w * 3 / sampleRate); turn = w * 150 / sampleRate; charge = 1 - std::exp (-1 / (0.025 * sampleRate)); reset (0); }
    void reset (double offset) { shift = lean (offset); c1 = first (offset, std::min (0.35, shift)); c2 = flux = 0; }   // Kondensator schon auf Ruhelage geladen, sonst rumst es bei BIAS
    static double still (double z) { return second (first (z, 0)); }                // Kennlinie ohne Gedaechtnis, fuer die erwartete Lautheit
    double tick (double z) noexcept
    {
        shift += (lean (z) - shift) * charge;      // laute Stellen verschieben den Arbeitspunkt
        double a = first (z, std::min (0.35, shift)); c1 += (a - c1) * hp; a -= c1; double b = second (a); c2 += (b - c2) * hp; b -= c2;
        flux = flux * leak + b * turn; const double f2 = flux * flux, pull = 0.30 * flux * f2 / (1 + 0.12 * f2);   // Magnetisierungsstrom steigt steil, sobald der Kern voll ist
        flux -= pull * turn; return b - 0.30 * pull;
    }
private:
    static double stage (double x, double lean) { const double b = std::tanh (lean); return (std::tanh (x + lean) - b) / (1 - b * b); }
    static double lean (double z) { return std::max (0.0, std::abs (z) - 0.8) * 0.12; }
    static double first (double z, double more) { return -stage (0.8 * z, 0.62 + more); }
    static double second (double a) { return -stage (1.3 * a, 0.06) / 1.04; }
    double hp = 0, leak = 0, turn = 0, charge = 0, c1 = 0, c2 = 0, flux = 0, shift = 0;
};
} // namespace fat
