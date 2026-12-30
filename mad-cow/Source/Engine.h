// MAD-COW: Klang. Sub abzweigen, dann sechs Pedale in Reihe, am Ende DIRT. Alles bei doppelter Abtastrate, mit HQ bei vierfacher.
#pragma once
#include "CowDsp.h"

namespace mad {

constexpr int kSlots = 6;
enum Type { Ring, Smear, Crush, Moo, Zap, kTypes };
inline const char* const kTypeNames[kTypes] = { "RING", "SMEAR", "CRUSH", "MOO", "ZAP" };
inline const char* const kCharNames[kTypes] = { "FREQ", "PINCH", "BITS", "VOWEL", "TUNE" };

struct Pedal { int type = 0; float amount = 0.5f, character = 0.5f; bool on = true; };   // amount 0 = Signal geht unveraendert durch
struct Settings { Pedal pedal[kSlots]; float mad = 0.5f, dirt = 0.3f, sub = 0.35f, mix = 1, out = 0.5f; bool on = true, hq = false; };

inline double subHz (float v) { return 40 + v * 160; }
inline double ringHz (float v) { return 4 * std::pow (600.0, (double) v); }              // 4 Hz bis 2,4 kHz
inline double smearHz (float v) { return 60 * std::pow (45.0, (double) v); }             // 60 Hz bis 2,7 kHz
inline double crushBits (float v) { return 12 - 10.2 * v; }
inline double zapHz (float v) { return 36 * std::pow (28.0, (double) v); }               // 36 Hz bis 1 kHz
inline float strength (float amount, float madness) { return std::min (1.0f, amount * (0.3f + 1.4f * madness)); }
inline void vowel (double v, double* f) { static const double t[5][3] = { { 310, 870, 2250 }, { 470, 830, 2500 }, { 730, 1100, 2600 }, { 480, 1850, 2600 }, { 280, 2350, 3100 } }; const double p = cow::clamp (v, 0, 1) * 3.9999; const int i = (int) p; for (int k = 0; k < 3; ++k) f[k] = t[i][k] * std::pow (t[i + 1][k] / t[i][k], p - i); }

// Links und rechts zusammen. Auf dem Mac ein Vektor, der Windows-Compiler kennt den nicht und rechnet dasselbe einzeln
#if defined (__GNUC__) || defined (__clang__)
typedef double Pair __attribute__ ((vector_size (16)));
#else
struct Pair { double v[2]; double operator[] (int i) const { return v[i]; } };
inline Pair operator+ (Pair a, Pair b) { return { { a.v[0] + b.v[0], a.v[1] + b.v[1] } }; }
inline Pair operator- (Pair a, Pair b) { return { { a.v[0] - b.v[0], a.v[1] - b.v[1] } }; }
inline Pair operator* (double g, Pair a) { return { { g * a.v[0], g * a.v[1] } }; }
inline Pair operator* (Pair a, double g) { return g * a; }
#endif

// Ein Pedal kann alles, damit ein Wechsel nichts neu anlegen muss
class Unit
{
public:
    // Speicher fuer die hoechste Rate (384 kHz, tiefster ZAP-Ton 36 Hz = 10667 Samples). Danach fordert nichts mehr Speicher an
    static constexpr int lineSize = 16384, lineMask = lineSize - 1;
    void prepare (double rate) { for (auto& l : line) l.assign ((size_t) lineSize, 0.0f); build (rate, 1); }
    // more = wie viel schneller als ohne HQ gerechnet wird. Alles, was pro Sample zaehlt, wird darauf umgerechnet
    void build (double rate, int more) { fs = rate; every = more; count = 0; glide = 1 - std::pow (1 - 0.0008, 1.0 / more); dcStep = 1 - std::pow (1 - 0.0005, 1.0 / more); clear(); wet = wetNow = wetGoal = phase = delayNow = 0; write = 0; started = fresh = false; type = -1; }
    void clear() { reach = spareTime = 0; for (auto& s : ap) s = {}; for (auto& b : bp) for (auto& s : b) s = {}; for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f); held = {}; clock = 1; loop = {}; dcz = {}; }
    void plan (const Pedal& p, float madness, double k)
    {
        auto go = [&] (double& v, double w) { v += (w - v) * (started ? k : 1); };
        if (type < 0) type = p.type; const bool same = p.type == type; const double a = cow::clamp (strength (p.amount, madness) / 0.12, 0, 1), goal = p.on && same ? a * a * (3 - 2 * a) : 0; go (wetGoal, goal); if (goal == 0 && wetGoal < 1.0e-3) wetGoal = 0;
        if (! same && wetGoal == 0 && wet == 0) { type = p.type; clear(); fresh = true; }
        if (same) { if (fresh) { amount = strength (p.amount, madness); character = p.character; fresh = false; } go (amount, strength (p.amount, madness)); go (character, p.character); }
        started = true;
        switch (type)
        {
            case Ring:  ringStep = ringHz ((float) character) / fs; break;
            case Smear: { const double q = 0.35 + 2.6 * amount * amount + 0.4 * amount; const double w = 2 * cow::pi * smearHz ((float) character) / fs, al = std::sin (w) / (2 * q), a0 = 1 + al; a1 = -2 * std::cos (w) / a0; a2 = (1 - al) / a0; stages = 2 + 30 * amount;
                // Nur so viele Stufen rechnen, wie gebraucht werden, zwei mehr als Vorlauf. Neue fangen leer an und blenden ueber part ein
                { const int need = std::min (33, (int) stages + 3); if (need > reach) for (int i = reach; i < need; ++i) ap[(size_t) i] = {}; if (need >= reach) { reach = need; spareTime = 0; } else if (++spareTime > 1500) reach = need; } break; }
            case Crush: hold = std::min (1.0, 30000 * std::pow (0.022, amount) * every / fs); levels = std::pow (2.0, crushBits ((float) character) - 1); break;
            case Moo:   { double f[3]; vowel (character, f); const double q = 2.5 + 11 * amount; for (int i = 0; i < 3; ++i) form[i].set (f[i], fs, q); break; }
            case Zap:   delay = cow::clamp (fs / zapHz ((float) character), 8, lineSize - 192); feedback = 0.5 * amount + 0.46 * std::sqrt (amount); damp = cow::Shelf::coef (5000 + 7000 * character, fs); break;
            default: break;
        }
    }
    bool idle() const { return wet == 0 && wetGoal == 0; }
    void next (double step) { wet = wetNow = std::abs (wetGoal - wet) < 1.0e-5 ? wetGoal : wet + (wetGoal - wet) * step; phase += ringStep; if (phase >= 1) phase -= 1; sample = false; if (++count >= every) { count = 0; clock += hold; sample = clock >= 1; if (sample) clock -= std::floor (clock); }   // CRUSH tastet im selben Raster ab wie ohne HQ, sein Aliasing gehoert zum Klang
         delayNow += (delay - delayNow) * (delayNow == 0 ? 1 : glide); write = (write + 1) & lineMask; }
    // Beide Kanaele auf einmal. SMEAR hat bis zu 33 Stufen, da lohnt es sich, links und rechts in einem Rutsch zu rechnen
    void both (double* v)
    {
        if (type != Smear) { v[0] = tick (0, v[0]); v[1] = tick (1, v[1]); return; }
        const int n = (int) stages; const double part = stages - n; const Pair x { v[0], v[1] }; Pair now = x, last = x, y = x;
        for (int i = 0; i < reach; ++i) { auto& q = ap[(size_t) i]; const Pair o = a2 * now + q.a; q.a = a1 * (now - o) + q.b; q.b = now - a2 * o; now = o; if (i == n - 1) last = o; if (i == n) y = last + (o - last) * part; }
        y = x + (y - x) * wetNow; v[0] = y[0]; v[1] = y[1];
    }
    double tick (int c, double x)
    {
        const auto C = (size_t) c; double y = x;
        switch (type)
        {
            case Ring:  { const double o = std::sin (2 * cow::pi * (phase + 0.06 * c)); y = x * (1 - amount) + x * o * 1.35 * amount; break; }
            case Crush: { if (sample) held[C] = x; const double q = std::round (held[C] * levels) / levels; const double w = cow::clamp (amount * 5, 0, 1); y = x + (q - x) * w; break; }
            case Moo:   { double sum = 0; static const double g[] = { 1, 0.8, 0.45 }; for (size_t i = 0; i < 3; ++i) { double l, b, h; bp[C][i].tick (x, form[i], l, b, h); sum += (i & 1 ? -b : b) * form[i].k * g[i]; } y = x * (1 - amount) * 0.8 + sum * (1.4 + 2.4 * amount); break; }
            case Zap:   { const double d = cow::clamp (delayNow * (c ? 1.0035 : 1), 4, lineSize - 92), at = write - d + lineSize; const int i = (int) std::floor (at); const double f = at - i; auto rd = [&] (int k) { return (double) line[C][(size_t) ((i + k) & lineMask)]; };
                          const double p0 = rd (-1), p1 = rd (0), p2 = rd (1), p3 = rd (2), e = p1 + 0.5 * f * (p2 - p0 + f * (2 * p0 - 5 * p1 + 4 * p2 - p3 + f * (3 * (p1 - p2) + p3 - p0)));
                          double v = loop[C].tick (e, damp); v -= dcz[C].tick (v, dcStep); const double in = x * (1 - 0.45 * amount) + v * feedback; line[C][(size_t) write] = (float) std::tanh (in); y = in; break; }
            default: break;
        }
        return x + (y - x) * wetNow;
    }
private:
    typedef double Pair __attribute__ ((vector_size (16))); struct State { Pair a {}, b {}; };
    double fs = 96000, wet = 0, wetNow = 0, wetGoal = 0, amount = 0, character = 0, phase = 0, ringStep = 0, a1 = 0, a2 = 0, stages = 2, hold = 1, levels = 128, clock = 1, delay = 100, delayNow = 0, feedback = 0, damp = 0.5, glide = 0.0008, dcStep = 0.0005; int type = -1, write = 0, every = 1, count = 0, reach = 33, spareTime = 0; bool sample = true, started = false, fresh = false;
    std::array<State, 33> ap; std::array<std::array<cow::Svf, 3>, 2> bp; cow::Coef form[3]; std::array<double, 2> held {}; std::array<std::vector<float>, 2> line; std::array<cow::Lowpass1, 2> loop, dcz;
};

class Engine
{
public:
    cow::Resampler quality[2]; cow::Tap tap[kSlots + 2]; std::atomic<int> tapPos { 0 }; std::atomic<float> level { 0 };   // tap 0 = Eingang, 1..6 = nach jedem Pedal, 7 = Ausgang
    int latency() const { return total; }
    void prepare (double sampleRate)
    {
        sr = sampleRate; const int stages = sr <= 100000 ? 1 : 0; for (int q = 0; q < 2; ++q) quality[q].prepare (stages + q); total = std::max (quality[0].latency, quality[1].latency); for (auto& q : quality) q.align (total, 0);
        started = false; nap.reset(); for (auto& u : units) u.prepare (sr); match.reset(); for (auto& d : bypass) d.fill (0); bypassPos = 0; gate = {}; build();
    }
    // Alles, was von der Rechenrate abhaengt. Fordert keinen Speicher an, darf also im Betrieb laufen
    void build()
    {
        auto& rs = quality[gate.hq]; rs.reset(); fs = sr * rs.factor; for (auto& u : units) u.build (fs, gate.hq ? 2 : 1); split = {}; for (auto& e : ear) e = {}; match.in = match.out = 0; last = area = {}; peak = 0;
        cEarL = cow::Shelf::coef (80, fs); cEarH = cow::Shelf::coef (1500, fs);
    }
    void process (float* l, float* r, int n, const Settings& s)
    {
        if (nap.off && s.on) { nap.off = false; build(); gate.open = 0; gate.wait = (int) (0.03 * sr); }   // aus dem Schlaf: leer anfangen, kurz einschwingen, dann einblenden
        const bool asleep = nap.rest (cow::Nap::silent (l, r, n) && lastChange < 1.0e-7, n, sr) && gate.open >= 1; const double openBefore = started ? gate.open : 1, openAfter = gate.plan (s.hq, started, n, sr, [this] { build(); }); auto& rs = quality[gate.hq];
        const double k = started ? 1 - std::exp (-n / (0.005 * sr)) : 1; const G P = started ? Q : G(); auto go = [k] (double& v, double w) { v += (w - v) * k; if (std::abs (v - w) < 1.0e-6) v = w; };
        for (int i = 0; i < kSlots; ++i) units[i].plan (s.pedal[i], s.mad, k);
        go (subNow, s.sub); go (Q.sub, s.sub >= 0.03f ? 1 : 0); go (Q.mix, s.mix); go (Q.out, cow::db ((s.out - 0.5) * 24)); go (Q.on, s.on ? 1 : 0); go (Q.drive, cow::db (s.dirt * 34)); go (Q.dirt, cow::clamp (s.dirt / 0.06, 0, 1)); match.update (5, k * 0.05); go (Q.match, match.gain); coef.set (subHz ((float) subNow), fs, 0.70710678);
        const G A = started ? P : Q; started = true; float* io[] = { l, r }; float raw[2][32];
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { bypass[(size_t) c][(size_t) bypassPos] = io[c][i]; raw[c][i] = bypass[(size_t) c][(size_t) ((bypassPos - total) & 511)]; } bypassPos = (bypassPos + 1) & 511; }
        nap.off = nap.off || (! s.on && A.on <= 0 && Q.on <= 0);
        if (nap.off || (asleep && openAfter >= 1))
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) io[c][i] = nap.off ? raw[c][i] : 0.0f;
            const double hush = std::exp (-n / (1.2 * sr)), glideTo = 1 - std::exp (-1 / (0.0025 * fs)); match.in *= hush; match.out *= hush; for (int i = 0; i < n * rs.factor; ++i) for (auto& q : units) q.next (glideTo);   // RING und CRUSH laufen weiter
            peak = 0; level.store (0, std::memory_order_relaxed); return;
        }
        juce::dsp::AudioBlock<float> block (io, 2, (size_t) n); auto upBlock = rs.os->processSamplesUp (block); float* x[] = { upBlock.getChannelPointer (0), upBlock.getChannelPointer (1) }; const int m = n * rs.factor;
        const double step = 1 - std::exp (-1 / (0.0025 * fs)), matchC = 1 - std::exp (-1 / (1.2 * fs)); int tp = tapPos.load (std::memory_order_relaxed); double change = 0;
        for (int i = 0; i < m; ++i)
        {
            const double u = (double) (i + 1) / m; auto mixOf = [u] (double a, double b) { return a + (b - a) * u; }; const double sub = mixOf (A.sub, Q.sub), mix = mixOf (A.mix, Q.mix), out = mixOf (A.out, Q.out), drive = mixOf (A.drive, Q.drive), dirt = mixOf (A.dirt, Q.dirt), ag = mixOf (A.match, Q.match); const bool show = i % rs.factor == rs.factor - 1;
            for (auto& q : units) q.next (step); double earIn = 0, earOut = 0;
            double lows[2], highs[2], v2[2];
            for (int c = 0; c < 2; ++c) { double low, high; split[(size_t) c].tick (x[c][i], coef, low, high); lows[c] = low * sub; highs[c] = v2[c] = x[c][i] + (high - x[c][i]) * sub; }
            if (show) tap[0].put (tp, highs[0]); for (int q = 0; q < kSlots; ++q) { if (! units[q].idle()) units[q].both (v2); if (show) tap[q + 1].put (tp, v2[0]); }
            for (int c = 0; c < 2; ++c)
            {
                const auto C = (size_t) c; const double low = lows[c], high = highs[c]; double v = v2[c];
                // DIRT: tanh mit Anti-Aliasing
                const double z = v * drive, d = z - last[C], a = logcosh (z); const double sat = std::abs (d) > 1.0e-3 ? (a - area[C]) / d : std::tanh (0.5 * (z + last[C])); last[C] = z; area[C] = a; v += (sat - v) * dirt;
                earIn += ear[C].tick (high, cEarL, cEarH); earOut += ear[C + 2].tick (v, cEarL, cEarH); const double w = soft (v * ag), y = (low + high * (1 - mix) + w * mix) * out; if (c == 0) change = std::max (change, std::abs (w - high)); if (show && c == 0) tap[7].put (tp, low + high * (1 - mix) + w * mix); x[c][i] = rs.delay (c, (float) y);
            }
            rs.step(); match.add (earIn, earOut, matchC); if (show) ++tp;
        }
        rs.os->processSamplesDown (block); tapPos.store (tp, std::memory_order_relaxed); bool broken = false;
        for (int i = 0; i < n; ++i) { const double o = mixAt (A.on, Q.on, i, n) * mixAt (openBefore, openAfter, i, n); for (int c = 0; c < 2; ++c) { double y = io[c][i] * o + raw[c][i] * (1 - o); if (! std::isfinite (y)) { y = 0; broken = true; } io[c][i] = (float) cow::clamp (y, -8, 8); } }
        if (broken) prepare (sr); lastChange = change; peak = std::max (change, peak * std::exp (-n / (0.12 * sr))); level.store ((float) peak, std::memory_order_relaxed);
    }
private:
    struct G { double sub = 1, mix = 1, out = 1, on = 1, drive = 1, dirt = 0, match = 1; } Q;
    static double mixAt (double a, double b, int i, int n) { return a + (b - a) * (i + 1) / n; }
    static double logcosh (double z) { const double a = std::abs (z); return a + std::log1p (std::exp (-2 * a)); }
    static double soft (double v) { const double a = std::abs (v); if (a <= 0.8) return v; const double y = 0.8 + 0.6 * std::tanh ((a - 0.8) / 0.6); return v < 0 ? -y : y; }   // faengt Resonanzen ab
    cow::Nap nap; double lastChange = 0; cow::QualityGate gate; int total = 0; double sr = 44100, fs = 88200, subNow = 0.35, cEarL = 0, cEarH = 0, peak = 0; bool started = false; Unit units[kSlots]; std::array<cow::Split, 2> split; std::array<cow::Ear, 4> ear; cow::Matcher match; cow::Coef coef; std::array<double, 2> last {}, area {}; std::array<std::array<float, 512>, 2> bypass {}; int bypassPos = 0;
};
} // namespace mad
