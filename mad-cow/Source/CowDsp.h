// Gemeinsame Bausteine fuer den Klang von FAT-COW und MAD-COW. Alles in double, keine Speicheranforderung beim Rechnen.
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include <juce_dsp/juce_dsp.h>

namespace cow {

constexpr double pi = 3.14159265358979323846;
inline double clamp (double v, double a, double b) { return v < a ? a : v > b ? b : v; }
inline double db (double v) { return std::pow (10.0, v / 20.0); }

// Zustandsvariablenfilter (TPT), bleibt auch bei schneller Modulation stabil
struct Coef
{
    double g = 0, k = 1, a1 = 1, a2 = 0, a3 = 0;
    void set (double f, double sr, double q) { g = std::tan (pi * clamp (f / sr, 1.0e-5, 0.49)); k = 1.0 / q; a1 = 1.0 / (1.0 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
};
struct Svf
{
    double s1 = 0, s2 = 0;
    void tick (double x, const Coef& c, double& lp, double& bp, double& hp)
    {
        const double v3 = x - s2, v1 = c.a1 * s1 + c.a2 * v3, v2 = s2 + c.a2 * s1 + c.a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; lp = v2; bp = v1; hp = x - c.k * v1 - v2;
    }
};
// Linkwitz-Riley 24 dB: low + high ergibt wieder das ganze Signal (nur Phase gedreht)
struct Split
{
    // Beide Haelften zusammen sind ein Allpass, und den gibt schon das erste Filter her. Das spart ein Drittel, das Ergebnis ist dasselbe
    Svf a, b;
    void tick (double x, const Coef& q, double& low, double& high) { double l, h, t, u; a.tick (x, q, l, t, h); const double all = x - 2 * q.k * t; b.tick (l, q, low, t, u); high = all - low; }
    double allpass (double x, const Coef& q) { double l, h, t; a.tick (x, q, l, t, h); return x - 2 * q.k * t; }
};
// Shelf 1. Ordnung fuer die Hoehen und genau sein Gegenstueck
struct Shelf
{
    double s = 0;
    static double coef (double f, double sr) { const double g = std::tan (pi * clamp (f / sr, 1.0e-5, 0.49)); return g / (1 + g); }
    double tick (double x, double c, double gain) { const double v = (x - s) * c, lp = v + s; s = lp + v; return lp + gain * (x - lp); }
};
struct Lowpass1 { double s = 0; double tick (double x, double c) { const double v = (x - s) * c, lp = v + s; s = lp + v; return lp; } };

// Lautheit grob nach Gehoer: Baesse runter, Hoehen rauf
struct Ear
{
    Lowpass1 a, b; double tick (double x, double cl, double ch) { x -= a.tick (x, cl); return x + 0.6 * (x - b.tick (x, ch)); }
};

// Ueberabtastung mit linearer Phase. Die Verzoegerung wird auf ganze Samples aufgefuellt, damit Dry und Wet exakt passen.
struct Resampler
{
    std::unique_ptr<juce::dsp::Oversampling<float>> os; int factor = 1, latency = 0, pad = 0;
    std::array<std::array<float, 64>, 2> hold {}; int pos = 0;
    void prepare (int stages)
    {
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) stages, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false);
        os->initProcessing (32); os->reset(); factor = 1 << stages; const double l = os->getLatencyInSamples(); latency = (int) std::ceil (l - 1.0e-6); align (latency, 0); reset();
    }
    void reset() { os->reset(); for (auto& h : hold) h.fill (0); pos = 0; }
    // Auf eine gemeinsame Verzoegerung auffuellen (HQ an und aus gleich). used = Samples, die der Klangkern selbst schon verzoegert
    void align (int total, int used) { latency = total; pad = juce::jlimit (0, 63, juce::roundToInt ((total - os->getLatencyInSamples()) * factor) - used); }
    double own() const { return os->getLatencyInSamples(); }
    float delay (int ch, float x) { auto& h = hold[(size_t) ch]; h[(size_t) pos] = x; return h[(size_t) ((pos - pad) & 63)]; }
    void step() { pos = (pos + 1) & 63; }
};

// Verzoegerung um wenige Samples in der Ueberabtastung
struct Lag { std::array<double, 32> v {}; int pos = 0; double tick (double x, int by) { pos = (pos + 1) & 31; v[(size_t) pos] = x; return v[(size_t) ((pos - by) & 31)]; } };

// HQ umschalten ohne Knacken: kurz auf das unverzerrte Signal blenden, umbauen, einschwingen lassen, zurueck
struct QualityGate
{
    double open = 1; int wait = 0; bool hq = false;
    template <typename Change> double plan (bool want, bool started, int n, double sr, Change change)   // liefert den Zielwert fuer das Ende des Blocks
    {
        if (! started) { open = 1; wait = 0; if (want != hq) { hq = want; change(); } return open; }
        if (want != hq) { if (open <= 0) { hq = want; wait = (int) (0.03 * sr); change(); } else open = std::max (0.0, open - n / (0.008 * sr)); }
        else if (wait > 0) wait -= n; else open = std::min (1.0, open + n / (0.012 * sr));
        return open;
    }
};

// Schlafen, wenn nichts zu tun ist: eine Sekunde Stille, dann sind alle Filter leer. Oder ON ist aus und fertig ausgeblendet
struct Nap
{
    int still = 0; bool off = false; void reset() { still = 0; off = false; }
    static bool silent (const float* l, const float* r, int n) { float m = 0; for (int i = 0; i < n; ++i) m = std::max (m, std::max (std::abs (l[i]), std::abs (r[i]))); return m < 1.0e-8f; }
    bool rest (bool quiet, int n, double sr) { if (! quiet) { still = 0; return false; } if (still < (int) sr) { still += n; return false; } return true; }
};

// Zuletzt gehoertes Signal fuers Display
struct Tap
{
    static constexpr int size = 8192; std::array<std::atomic<float>, size> v {};
    void put (int at, double x) { v[(size_t) (at & (size - 1))].store ((float) x, std::memory_order_relaxed); }
    float get (int at) const { return v[(size_t) (at & (size - 1))].load (std::memory_order_relaxed); }
};

// Gleicht die Lautheit von Wet an Dry an, langsam und gleichmaessig
struct Matcher
{
    double in = 0, out = 0, gain = 1; void reset() { in = out = 0; gain = 1; }
    void add (double a, double b, double c) { in += (a * a - in) * c; out += (b * b - out) * c; }
    void update (double range, double glide) { const double want = in > 1.0e-9 && out > 1.0e-12 ? clamp (std::sqrt (in / out), 1.0 / range, range) : gain; gain += (want - gain) * glide; }
};
} // namespace cow
