// BUCK-IT, der Klang. Alles bis zur Endstufe laeuft mit 4- oder 8-facher Abtastrate (DRAG WAV 16-fach) in 64 Bit.
// Ohne Latenz: Es wird "ahead" Samples vorausgerechnet und je Sample ein Schnappschuss gemerkt. Kommt ein Schlag,
// geht es zum Schnappschuss von jetzt zurueck und das kurze Stueck entsteht neu. Der Schlag sitzt damit genau auf seinem Sample.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Curves.h"

namespace buck
{
enum Knob { Tune, Sweep, Decay, Snap, Hold, Click, Attack, Shape, Drive, Boom, Comp, Rumble, Vary, Out, kKnobs };
enum Circuit { Skin, Punch, Hard, Metal, Rubber, Dust, Moo, Hoof, kCircuits };
inline const char* const kCircuitNames[kCircuits] = { "SKIN", "PUNCH", "HARD", "METAL", "RUBBER", "DUST", "MOO", "HOOF" };
inline const char* const kShapeNames[kCircuits] = { "SLAP", "DIODES", "FOLD", "CLANG", "BOUNCE", "CRACKLE", "GROWL", "DIRT" };
constexpr int kLowest = 24, kTuneRange = 24;
constexpr double kPi = 3.14159265358979323846;

struct Settings
{
    std::array<float, kKnobs> v { .29f, .5f, .45f, .5f, .1f, .3f, .5f, .3f, .2f, 0, 0, 0, 0, .75f };
    int circuit = Punch, curve = 0; float low = 0, mid = 0, midHz = 400, high = 0; bool eq = true, hq = true, on = true; float level = .75f, mix = 1;   // mix: DRY/WET fuer DRIVE, BOOM, COMP und RUMBLE. level und on gehoeren zum Ausgang, Presets lassen sie in Ruhe
};

// Umrechnungen, auch fuers Display
inline double sweepSemis (float x) { return 84 * std::pow ((double) x, 1.2); }
inline double snapSeconds (float x) { return .006 * std::pow (20.0, (double) x); }
inline double holdSeconds (float x) { return .28 * std::pow ((double) x, 1.5); }
inline double decaySeconds (float x, int c) { return .12 * std::pow (30.0, (double) x) * (c == Skin ? .7 : 1.0); }
inline double gainOf (float x) { return x < .001f ? 0.0 : std::pow (x / .75, 2.4094); }
inline double noteHz (double n) { return 440 * std::pow (2.0, (n - 69) / 12); }
// Je runder, desto laenger steht der Ton, bevor er faellt. Gemessen an echten Kicks
inline double bend (int c) { static const double b[kCircuits] = { 1.25, 1.9, 1.9, 1.55, 1.6, 1.45, 1, 1.35 }; return b[c]; }
inline double levelAt (double t, double hold, double t60, int c) { const double x = (t - hold) / t60; return x <= 0 ? 1.0 : std::exp (-6.9 * std::pow (x, bend (c))); }
inline double sweepAt (double t, double st, double snap, float shape, int c)
{
    if (c == Moo) { const double k = .0012 + snap * .15; return st * .36 * (t < k ? 1.0 : std::exp (-(t - k) / .0012)); }
    double s = st * (.76 * std::exp (-t / (snap * .15)) + .24 * std::exp (-t / snap)); if (c == Skin) s *= .5;
    if (c == Rubber) s += (3 + 11 * shape) * std::sin (2 * kPi * (13 * t - 9 * t * t * std::exp (-t))) * std::exp (-t / (.09 + .12 * shape));
    if (c == Dust) s += shape * .35 * std::sin (2 * kPi * 5.3 * t); return s;
}

// Punkte gerade verbinden. "i" merkt sich, wo es zuletzt war
template <int N> inline double follow (const float (&p)[N][2], int n, double ms, int& i) { if (ms <= p[0][0]) return p[0][1]; if (i > 0 && ms < p[i][0]) i = 0; while (i + 1 < n && ms >= p[i + 1][0]) ++i; if (i + 1 >= n) return p[n - 1][1]; return p[i][1] + (p[i + 1][1] - p[i][1]) * (ms - p[i][0]) / (p[i + 1][0] - p[i][0]); }
inline const Curve* curveOf (const Settings& s);
// Gemessene Kurven gibt es fuer die Schaltungen, deren Ton aus einer Tonhoehe und einer Huellkurve entsteht
inline bool canFollow (int c) { return c == Skin || c == Punch || c == Hard || c == Metal || c == Dust; }
#ifndef BUCK_CURVES
inline const Curve* curveOf (const Settings& s) { return s.curve > 0 && s.curve < kNumCurves && canFollow (s.circuit) ? &kCurves[s.curve] : nullptr; }
#endif

//==============================================================================
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    void shelf (double hz, double dB, double sr, bool high)
    {
        const double A = std::pow (10.0, dB / 40), w = 2 * kPi * hz / sr, c = std::cos (w), r = 2 * std::sqrt (A) * std::sin (w) / 1.4, m = A - 1, l = A + 1, h = high ? -1 : 1, a0 = l + h * m * c + r;
        b0 = A * (l - h * m * c + r) / a0; b1 = h * 2 * A * (m - h * l * c) / a0; b2 = A * (l - h * m * c - r) / a0; a1 = -h * 2 * (m + h * l * c) / a0; a2 = (l + h * m * c - r) / a0;
    }
    void peak (double hz, double dB, double sr) { const double A = std::pow (10.0, dB / 40), w = 2 * kPi * hz / sr, al = std::sin (w) / 1.6, a0 = 1 + al / A; b0 = (1 + al * A) / a0; b1 = a1 = -2 * std::cos (w) / a0; b2 = (1 - al * A) / a0; a2 = (1 - al / A) / a0; }
    double dB (double hz, double sr) const { const double w = 2 * kPi * hz / sr, c = std::cos (w), d = std::cos (2 * w), s = std::sin (w), q = std::sin (2 * w); return 10 * std::log10 (((b0 + b1 * c + b2 * d) * (b0 + b1 * c + b2 * d) + (b1 * s + b2 * q) * (b1 * s + b2 * q)) / ((1 + a1 * c + a2 * d) * (1 + a1 * c + a2 * d) + (a1 * s + a2 * q) * (a1 * s + a2 * q)) + 1e-30); }
    double run (double x, double* z) const { const double y = x * b0 + z[0]; z[0] = x * b1 - y * a1 + z[1]; z[1] = x * b2 - y * a2; return y; }
};
struct Tone { Biquad low, mid, high; void set (const Settings& s, double sr) { low.shelf (95, s.eq ? s.low : 0, sr, false); mid.peak (s.midHz, s.eq ? s.mid : 0, sr); high.shelf (3200, s.eq ? s.high : 0, sr, true); } double dB (double hz, double sr) const { return low.dB (hz, sr) + mid.dB (hz, sr) + high.dB (hz, sr); } };

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate, int force = 0)
    {
        sr = sampleRate; forced = force; setFactor (force ? force : 8); const double len[4] = { .0437, .0611, .0797, .1019 };
        for (int i = 0; i < 4; ++i) { line[i].assign ((size_t) std::lround (len[i] * sr), 0.0f); at[i] = 0; } reset();
    }
    void reset()
    {
        for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f); std::fill (ld, ld + 4, 0.0); std::fill (rq, rq + 4, 0.0); rumbling = false; duck = 0; rum = now.v[Rumble]; rz[0] = rz[1] = rz[2] = rz[3] = rz[4] = rz[5] = 0;
        s = {}; s.out = loud; for (auto& k : s.smooth) k = -1; std::fill (ring.begin(), ring.end(), 0.0); snaps.assign ((size_t) kSnaps, s); head = 0; eqNow = { now.eq ? now.low : 0, now.eq ? now.mid : 0, now.eq ? now.high : 0, std::log (now.midHz) }; dirty = true; tick = 0; quiet = 0; outSmooth = s.out;
        for (int i = 0; i < ahead; ++i) advance();
    }
    void set (const Settings& n) { const bool hq = n.hq; now = n; loud = n.on ? gainOf (n.v[Out]) * gainOf (n.level) : 0; if (forced == 0 && (hq ? 8 : 4) != os && ! busy()) { setFactor (hq ? 8 : 4); reset(); } dirty = true; }
    bool busy() const { return s.v.alive || std::abs (s.boom[0]) + std::abs (s.boom[1]) > 1e-4 || rumbling; }
    int factor() const { return os; }
    double lastGr() const { return s.gr; }
    double lean = 1;                                          // Verstimmung aus der Platine als Faktor, genau 1 heisst aus

    // Gilt fuer das naechste Sample, das process liefert
    void trigger (double note, float velocity) { rewind(); start (note, velocity); for (int i = 0; i < ahead; ++i) advance(); }
    void slide (double note) { if (! s.v.alive) { trigger (note, 1); return; } rewind(); s.v.want = noteHz (note); for (int i = 0; i < ahead; ++i) advance(); }

    void process (float* l, float* r, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            advance(); double x = 0; const int64_t c = (tick - 1 - ahead) * os; const int half = (int) fir.size() - 1;   // Mitte des Filters
            if (silent()) x = 0; else { const double* p = ring.data() + ((c - half) & mask); const double* f = full.data(); const int len = (int) full.size(); double a[8] {}; for (int k = 0; k < len; k += 8) for (int j = 0; j < 8; ++j) a[j] += f[k + j] * p[k + j]; x = a[0] + a[1] + a[2] + a[3] + a[4] + a[5] + a[6] + a[7]; }
            x = finish (x); l[i] = (float) x; if (r != nullptr) r[i] = (float) x;
        }
    }

private:
    static constexpr int kSnaps = 128;
    struct Voice
    {
        bool alive = false; int c = 0, n = 0; double t = 0, vel = 1, f0 = 50, want = 0, st = 0, snap = .03, hold = 0, t60 = .3, click = 0, shape = 0, am = 0, am1 = 0, dam = 0, f = 1, fn = 1, df = 0, en = 0, de = 0, e1 = 0, e2 = 0, cn = 1;
        double p1 = 0, p2 = 0, p3 = 0, sa = 0, sb = 0, hiss = 0, crack = 0, z1 = 0, z2 = 0, m[5] {}, ma[5] { 1, .7, .55, .42, .35 };
        double c1 = 0, c2 = 0, kick = 1, tone = 0, vd = 0;   // MOO: Spannung und ihr Tempo
        double ph = .25, pn = 0, fm = 1, be = 1, te = 1, bl = 0, tl = 0, hfl = 0, k1 = 0, k2 = 0, n1 = .5, n2 = .5, bright = 0; uint32_t seed = 1;   // HOOF
        const Curve* real = nullptr; double rs = 1, rt = 1, ra = 1; int ip = 0, ia = 0;   // gemessene Kurve, gestaucht und gestreckt von SWEEP, SNAP und DECAY
    };
    struct State
    {
        Voice v; double tail = 0, last = 0, last2 = 0, sinceHit = 1e9, smooth[5] {}, hpD = 0, hpxD = 0, bias1 = 0, bias2 = 0, hp = 0, hpx = 0, d1 = 0, dx = 0, dy = 0, boom[2] {}, choke = 0, bf = 50, det = 0, gr = 0, gg = 1, gd = 0, z[6] {}, out = 1; uint32_t hits = 420, cn = 0;
    };

    void setFactor (int f)
    {
        os = f; fs = sr * os; { static const double c[6] = { .002, .1, .5, .04, .05, .005 }; for (int i = 0; i < 6; ++i) hk[i] = 1 - std::pow (1 - c[i], 48000 / fs); } const int half = os * 20; fir.assign ((size_t) half + 1, 0.0); double sum = 0; auto bes = [] (double x) { double a = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= x * x / (4.0 * k * k); a += t; } return a; };
        const double cut = std::min (.46, 20500 / sr) / os * 2;   // linearphasig, -90 dB, bis knapp 20 kHz gerade
        for (int i = 0; i <= half; ++i) { const double x = (double) i / half; fir[(size_t) i] = (i ? std::sin (kPi * cut * i) / (kPi * i) : cut) * bes (9 * std::sqrt (std::max (0.0, 1 - x * x))) / bes (9); sum += fir[(size_t) i] * (i ? 2 : 1); }
        for (auto& q : fir) q /= sum; full.assign ((size_t) (half * 2 + 8), 0.0); for (int i = -half; i <= half; ++i) full[(size_t) (i + half)] = fir[(size_t) std::abs (i)]; ahead = 21; size_t need = 1; while (need < (size_t) (os * 80)) need <<= 1; ring.assign (need * 2, 0.0); mask = (int64_t) need - 1;
    }
    void push (double x) { const size_t i = (size_t) (head++ & mask); ring[i] = x; ring[i + (size_t) mask + 1] = x; }
    bool silent() const { return quiet > sr / 25 + 64; }
    void rewind() { tick -= ahead; head = tick * os; s = snaps[(size_t) (tick & (kSnaps - 1))]; }
    void advance()
    {
        snaps[(size_t) (tick & (kSnaps - 1))] = s;
        // Stille kostet nichts
        if (! s.v.alive && s.tail == 0 && std::abs (s.boom[0]) + std::abs (s.boom[1]) < 3e-5 && std::abs (s.last2) < 1e-5 && s.gr < .02 && std::abs (s.bias1) + std::abs (s.bias2) < 1e-4) { if (++quiet > sr / 25) { s.hp = s.hpx = s.hpD = s.hpxD = s.boom[0] = s.boom[1] = 0; s.gr = s.gd = s.det = s.bias1 = s.bias2 = 0; s.gg = 1; for (auto& z : s.z) z = 0; if (dirty || quiet < sr / 25 + 2) { settle(); control(); } for (int i = 0; i < os; ++i) push (0); ++tick; return; } } else quiet = 0;
        control(); for (int i = 0; i < os; ++i) push (step()); ++tick;
    }

    // tanh als Bruch, Abweichung unter 0.0001. Die echte Funktion kostete ein Viertel der Rechenzeit
    static double tanhq (double x) { x = x > 4.97 ? 4.97 : x < -4.97 ? -4.97 : x; const double q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28))); }
    static double sinq (double p) { return sine (p - std::floor (p)); }
    // Kennlinie der beiden Dioden, einmal ausgerechnet und dann nachgeschlagen
    struct DiodeTable { static constexpr int N = 4096; std::vector<double> y; DiodeTable() : y (N + 3) { double v = 0; for (int i = 0; i < N + 3; ++i) y[(size_t) i] = solve (-4.4 + 8.8 * (i - 1) / N, v); } double at (double x) const { const double q = (x + 4.4) * (N / 8.8), c = q < 0 ? 0 : q > N - .001 ? N - .001 : q; const int i = (int) c; const double t = c - i, a = y[(size_t) i], b = y[(size_t) i + 1], d = y[(size_t) i + 2], e = y[(size_t) i + 3]; return b + .5 * t * (d - a + t * (2 * a - 5 * b + 4 * d - e + t * (3 * (b - d) + e - a))); } };
    // Sinus einer Phase von 0 bis 1, Reihe auf der Viertelwelle, genauer als 24 Bit
    static double sine (double p) { double x = p > .75 ? p - 1 : p > .25 ? .5 - p : p; x *= 2 * kPi; const double q = x * x; return x * (1 + q * (-1.0 / 6 + q * (1.0 / 120 + q * (-1.0 / 5040 + q * (1.0 / 362880 + q * (-1.0 / 39916800 + q / 6227020800.0)))))); }
    static double rnd (uint32_t& q) { q = q * 1664525u + 1013904223u; return (double) (int32_t) q / 2147483648.0; }
    static double clamp (double x) { return std::min (1.0, std::max (0.0, x)); }

    // In der Stille muss nichts gleiten: der naechste Schlag beginnt genau mit dem, was eingestellt ist
    void settle() { const int k[4] = { Drive, Boom, Comp, Attack }; for (int i = 0; i < 4; ++i) s.smooth[i] = now.v[(size_t) k[i]]; s.smooth[4] = now.mix; s.out = loud; eqNow = { now.eq ? now.low : 0, now.eq ? now.mid : 0, now.eq ? now.high : 0, std::log (now.midHz) }; }
    // Regler gleiten in rund 3 ms, die Filter folgen
    void control()
    {
        const double target[5] = { now.v[Drive], now.v[Boom], now.v[Comp], now.v[Attack], now.mix }, k = smoothK;
        for (int i = 0; i < 5; ++i) { if (s.smooth[i] < 0) s.smooth[i] = target[i]; const double d = target[i] - s.smooth[i]; if (std::abs (d) > 1e-5) s.smooth[i] += d * k; else s.smooth[i] = target[i]; }
        if (dirty && ((tick & 15) == 0 || silent()))
        {
            bool still = true; auto go = [&still] (double& a, double b, double e) { if (std::abs (b - a) > e) { a += (b - a) * .12; still = false; } else a = b; };
            go (eqNow.a, now.eq ? now.low : 0, .01); go (eqNow.b, now.eq ? now.mid : 0, .01); go (eqNow.c, now.eq ? now.high : 0, .01); go (eqNow.d, std::log (now.midHz), .0005);
            Settings q; q.low = (float) eqNow.a; q.mid = (float) eqNow.b; q.high = (float) eqNow.c; q.midHz = (float) std::exp (eqNow.d); tone.set (q, fs); toneOut.set (q, sr); eqUsed = q.low != 0 || q.mid != 0 || q.high != 0; if (! eqUsed) for (auto& z : s.z) z = 0; if (still) dirty = false;
        }
        auto& v = s.v; if (v.alive) { if (v.want > 0) { v.f0 += (v.want - v.f0) * (1 - std::exp (-1 / (.03 * sr))); if (std::abs (v.want - v.f0) < .002) { v.f0 = v.want; v.want = 0; } } s.bf = v.f0 * lean; }
        if (const double d = s.smooth[0]; d != dvFor) { dvFor = d; dv[0] = std::tanh (d * .22); dv[1] = std::tanh (d * .12); dv[2] = -1 / std::tanh (.55 + .55 * (1 + d * 1.6));
            auto rest = [] (double u) { return u > 0 ? u / std::sqrt (1 + u * u) : tanhq (u); }; dv[3] = (rest (-(rest (d * .22) - dv[0]) * (1 + d * 1.6) + d * .12) - dv[1]) * dv[2]; }   // Ruhespannung, sonst knackst der Anfang leise
        s.out += (loud - s.out) * .002; const double B = s.smooth[1]; if (B != boomFor || s.bf != noteFor) { boomFor = B; noteFor = s.bf; const double o = 2 * kPi * s.bf / fs, r = std::exp (-6.9 / ((.22 + 1.3 * B) * fs)); bc = std::cos (o) * r; bs = std::sin (o) * r; bg = (1 - r) * 2 * B * (2.2 + 2.6 * B); }
        if (fsFor != fs) { fsFor = fs; noise = std::sqrt (fs / 768000);   // gefiltertes Rauschen klingt so bei jeder Rate gleich laut
            crackle = std::pow (.93, 96000 / fs); gate = 1 - std::exp (-1 / (.03 * fs)); chokeStep = std::pow (.985, 48000 / fs); smoothK = 1 - std::exp (-1 / (.003 * sr)); }
    }

    void start (double note, float velocity)
    {
        const auto& k = now.v; const double y = k[Vary]; auto r = [&] (double a) { return rnd (s.hits) * y * a; }; const double old = s.v.alive ? s.last : 0; Voice v; v.alive = true; v.c = now.circuit;
        v.vel = .25 + .75 * velocity; v.f0 = s.bf = noteHz (note + r (.45)); v.st = sweepSemis ((float) clamp (k[Sweep] + r (.05))); v.snap = snapSeconds ((float) clamp (k[Snap] + r (.08))); v.hold = holdSeconds (k[Hold]);
        v.t60 = decaySeconds ((float) clamp (k[Decay] + r (.07)), v.c); v.click = clamp (k[Click] * (.7 + .3 * velocity + r (.4))); v.shape = clamp (k[Shape] + r (.12)); v.seed = s.hits * 2654435761u + 1; rnd (s.hits);
        if ((v.real = curveOf (now)) != nullptr) { const auto& q = *v.real; v.rs = v.st / sweepSemis (q.sweep); v.rt = 1000 * snapSeconds (q.snap) / v.snap; v.ra = 1000 * decaySeconds (q.decay, v.c) / v.t60; }
        s.v = v; s.tail += old; s.sinceHit = 0; s.choke = 1; s.cn = 0;
    }

    //==========================================================================
    double voice()
    {
        auto& v = s.v; const double t = v.t, S = v.shape; v.t += 1 / fs; const int c = v.c; static const double rise[kCircuits] = { .0006, .0003, .0002, .0003, .0010, .0035, .0003, .0003 }, len[kCircuits] = { .006, .005, .003, .012, .008, .006, .004, .004 };
        const bool block = (v.n++ & 7) == 0; if (block)   // Huellkurven alle 8 Schritte (mindestens 44 kHz), dazwischen gerade verbunden
        {
            auto env = [&] (double x) { if (v.real) return follow (v.real->a, v.real->na, (x <= .012 ? x : std::max (.012, x - v.hold)) * v.ra, v.ia); const double u = std::min (1.0, x / rise[c]); return u * u * (3 - 2 * u) * levelAt (x, v.hold, v.t60, c); }; v.am = v.n == 1 ? 0 : v.am1; v.am1 = env (t + 8 / fs); v.dam = (v.am1 - v.am) / 8; const double u = t + 8 / fs;
            if (t > .02 && v.am1 < 2e-5 && (c != Moo || std::abs (v.c1) + std::abs (v.c2) / (6.3 * v.f0) < 2e-5)) { v.alive = false; return 0; }
            auto freq = [&] (double x) { if (v.real) return std::pow (2.0, follow (v.real->p, v.real->np, x * v.rt, v.ip) * v.rs / 12); return std::pow (2.0, sweepAt (x, v.st, v.snap, (float) S, c) / 12); }; v.f = v.n == 1 ? freq (0) : v.fn; v.fn = freq (u); v.df = (v.fn - v.f) / 8; v.cn = std::exp (-t / len[c]);
            auto bendy = [&] (double x) { return c == Punch ? 1 + .22 * std::exp (-x / .018) : c == Metal ? S * 5.5 * std::exp (-x / (.035 + v.t60 * .10)) : c == Rubber ? (.45 + 1.5 * S) * std::exp (-x / (.07 + v.t60 * .16)) : 0; }; v.e1 = v.n == 1 ? bendy (0) : v.en; v.en = c == Dust ? std::pow (v.am1, .35) * std::min (1.0, v.am1 * 60) : bendy (u); v.de = (v.en - v.e1) / 8;
            v.e2 = c == Rubber ? std::exp (-t / (.04 + v.t60 * .1)) : 0;
            if (c == Skin) { static const double mt[5] = { .075, .05, .042, .032, .026 }; for (int i = 0; i < 5; ++i) v.ma[i] *= std::exp (-8 / fs / (mt[i] * (1.25 - .7 * S))); }
        }
        const double am = v.am, f = (v.f + .5 * v.df) * v.f0 * lean / fs; double x = 0; const auto sn = [] (double p) { return sine (p); }; auto turn = [] (double& p, double d) { const double now = p; p += d; if (p >= 1) p -= 1; else if (p < 0) p += 1; return now; };
        switch (c)
        {
            case Skin:   // Kreismembran mit ihren Eigentoenen, dazu die Luft im Kessel. Das Fell verklingt mit dem Bauch, sonst wuerde es bei kurzem DECAY abgeschnitten
            {
                static const double ratio[5] = { 1.594, 2.136, 2.296, 2.653, 2.918 }; double hi = 0; const double a = turn (v.p1, f), b = turn (v.p2, 176 / fs); for (int i = 0; i < 5; ++i) if (v.ma[i] > 1e-5) hi += sn (turn (v.m[i], f * ratio[i])) * v.ma[i];
                x = sn (a) * am + hi * std::min (1.0, am * 25) * (.18 + .45 * S) * std::min (1.0, t / .0009) + .2 * sn (b) * v.cn; x = tanhq (x * 1.25) * .98; break;
            }
            case Punch:  // Dreieck-Oszillator durch zwei Dioden gegeneinander, die Kennlinie wird bei jedem Schritt geloest
            {
                const double u = turn (v.p1, f), tri = u < .25 ? 4 * u : u < .75 ? 2 - 4 * u : 4 * u - 4, soft = tri * (1.5 - .5 * tri * tri); x = diodes (tri * (.9 + 3.2 * S) + .06); x = ((1 - S) * soft + S * (x - .05) * 1.55) * am * v.e1 * .84; break;
            }
            case Hard: { const double a = turn (v.p1, f), g = 1.05 + S * 3.4 * (.25 + .75 * am), q = 1.3 + 1.6 * S; x = sinq (.25 * g * sn (a)); x = tanhq (x * q) / tanhq (q) * am; break; }
            case Metal: { const double a = turn (v.p1, f), b = turn (v.p2, f * 1.414), d = turn (v.p3, f * 2.756); x = sinq (a + v.e1 / (2 * kPi) * sinq (b + .4 / (2 * kPi) * v.e1 * sn (d))) * am; break; }
            case Rubber: { const double q = v.e1; v.sa = sn (v.p1); v.sb = sn (v.p2); const double a = sinq (v.p1 + f * (1 + q * v.sb)), b = sinq (v.p2 + f * 1.5 * (1 + q * v.sa)); turn (v.p1, f * (1 + q * .5 * (v.sb + b))); turn (v.p2, f * 1.5 * (1 + q * .5 * (v.sa + a))); x = am * (v.sa * (.92 - S * .2) + v.sb * (.16 + S * .4) * v.e2); break; }
            case Dust: { x = sn (turn (v.p1, f)) * am; const double q = rnd (v.seed) * noise; v.hiss += (q - v.hiss) * std::min (1.0, 21000 / fs); if (std::abs (rnd (v.seed)) < 26 * S / fs) v.crack = rnd (v.seed) * .5; v.crack *= crackle; x += S * S * (v.hiss * .5 + v.crack) * v.e1; break; }
            case Moo: x = moo (v, t); break;
            default: x = hoof (v, t); break;
        }
        v.am += v.dam; v.f += v.df; v.e1 += v.de;
        if (c < Moo && v.click > .002 && t < len[c] * 12) x += clickAt (v, t, c);
        return x * v.vel;
    }
    double clickAt (Voice& v, double t, int c) const
    {
        static const double imp[6] = { .55, .9, 1.15, .35, .3, .2 }, noi[6] = { .7, .8, 1.0, 1.1, .8, .4 }, hz[6] = { 1700, 3400, 5200, 2700, 1300, 1000 }, q[6] = { .8, .7, .9, 5, 7, .7 }; const double g = std::tan (kPi * hz[c] / fs), r = 1 / q[c], h = 1 / (1 + r * g + g * g);
        const double w = rnd (v.seed) * std::sqrt (fs / 96000), hp = (w - (r + g) * v.z1 - v.z2) * h, bp = g * hp + v.z1; v.z1 = g * hp + bp; const double lp = g * bp + v.z2; v.z2 = g * bp + lp;
        const double pw = .0004, p = t < pw ? std::sin (kPi * t / pw) : 0; return v.click * v.click * 1.6 * (imp[c] * p + noi[c] * 2.2 * (q[c] > 2 ? bp * r * 2.2 : bp) * std::min (1.0, t / .0002) * v.cn);
    }
    // Strom durch Vorwiderstand = Strom durch zwei Siliziumdioden, Newton mit gutem Startwert
    static double diodes (double in) { static const DiodeTable t; return t.at (in); }
    static double solve (double in, double& v)
    {
        constexpr double Is = 2.52e-9, nVt = .0453, R = 4700, R2 = 47000; for (int i = 0; i < 60; ++i) { const double e = std::exp (std::min (30.0, std::abs (v) / nVt)), sh = (v < 0 ? -1 : 1) * (e - 1 / e) * .5, ch = (e + 1 / e) * .5, F = (in - v) / R - v / R2 - 2 * Is * sh, d = -1 / R - 1 / R2 - 2 * Is / nVt * ch, dv = F / d; v -= std::max (-.1, std::min (.1, dv)); if (std::abs (dv) < 1e-10) break; } return v;
    }
    // Der Schwingkreis der 808 (Bridged-T) als Schwingungsgleichung, je Schritt energieerhaltend geloest.
    // Ein Transistor schliesst zu Beginn einen Widerstand kurz: hoeherer Ton, mehr Anschlag. Unter einer Diodenstrecke leitet er spaeter wieder etwas: der Ton seufzt.
    double moo (Voice& v, double t)
    {
        const double w0 = 2 * kPi * v.f0 * lean;
        if (v.n == 1) { const double k = .0012 + v.snap * .15, u = std::pow (2.0, v.st * .36 / 12), q = std::sin (w0 * u * k) / u, r = std::cos (w0 * u * k); v.kick = 1.0 / std::sqrt (q * q + r * r); }
        const double u = v.f, below = -v.c1 - .30, leak = below > 0 ? below / (.12 + below) : 0, w2 = w0 * w0 * u * u * (1 + v.shape * 1.1 * leak), al = t < v.hold ? .3 : 6.9 / v.t60, h = 1 / fs, T = .0011;
        const double push = t < T ? .5 - .5 * std::cos (2 * kPi * t / T) : 0; v.c2 += h * (push * v.kick * w0 * 2 / T - w2 * v.c1 - 2 * al * v.c2); v.c1 += h * v.c2;
        const double tf = std::min (1.0, 2 * kPi * v.f0 * (3 + 60 * v.click) / fs); v.tone += (v.c1 + push * .55 * v.click - v.tone) * tf; return tanhq (v.tone * 1.05);
    }
    // Die zweite Kick aus Plaits (Emilie Gillet, MIT), hier mit eigenen Reglern
    double hoof (Voice& a, double t) const
    {
        if (a.n == 1) a.bright = 4 * a.f0 * std::pow (2.0, (.35 + .65 * a.click) * 9);
        const double dt = a.shape * std::max (0.0, 1 - 8 * a.f0 / 48000); a.pn += (rnd (a.seed) * .5 * noise - a.pn) * hk[0] * 2;
        if (t < .0013) a.ph = .25; else { a.ph += std::min (.5, (a.f + .5 * a.df) * a.f0 * lean / fs); a.ph -= std::floor (a.ph); } if (t > .001) a.te *= 1 - 1 / (.005 * fs); a.tl += (a.te - a.tl) * hk[1]; a.bl += (a.am - a.bl) * hk[1];
        double u = a.ph + a.pn * dt; u -= std::floor (u); const double tr = (u < .5 ? u : 1 - u) * 4 - 1, si = 2 * tr / (1 + std::abs (tr)), body = si + (1 - dt) * (std::sin (2 * kPi * (u + .75)) - si), z = (body - .6) * a.bl, vca = 3 * z / (2 + std::abs (z)) + a.bl * .3;
        const double e = (t < .001 ? 0 : 1) - a.k1; a.k1 += e * (e > 0 ? hk[2] : hk[1]); a.k2 += (a.k1 - a.k2) * hk[3]; a.n1 += (rnd (a.seed) * .5 * noise + .5 - a.n1) * hk[4] * 2; a.n2 += (a.n1 - a.n2) * hk[5];
        const double x = -vca - ((a.k1 - a.k2) * 1.3 + (a.n1 - a.n2)) * a.tl * a.click * 1.5; a.tone += (x - a.tone) * std::min (1.0, a.bright / fs); return a.tone * .86;
    }

    //==========================================================================
    double step()
    {
        double x = s.v.alive ? voice() : 0; s.last = x + s.tail; x += s.tail; s.tail *= chokeStep; if (std::abs (s.tail) < 1e-7) s.tail = 0; const double t = s.sinceHit; s.sinceHit += 1 / fs;
        // Der trockene Weg fuer DRY/WET nimmt dieselben Filter, damit beide in Phase bleiben
        double dry = x - s.hpxD + (1 - 2 * kPi * 9 / fs) * s.hpD; s.hpxD = x; s.hpD = dry;
        // DRIVE: zwei Transistorstufen. Jede verschiebt unter Last ihren Arbeitspunkt, darum zerrt der Anschlag anders als der Bauch
        if (const double d = s.smooth[0]; d > 0)
        {
            const double m = std::min (1.0, d * 5), g1 = 1 + d * d * 9, g2 = 1 + d * 1.6; auto stage = [this] (double in, double g, double& bias, double lift) { const double u = g * in + lift - bias, y = u > 0 ? u / std::sqrt (1 + u * u) : tanhq (u); bias += (std::max (0.0, u - .6) * .30 - bias) * gate; return y; };
            const double a = stage (x, g1, s.bias1, d * .22) - dv[0], b = stage (-a, g2, s.bias2, d * .12) - dv[1]; x += (b * dv[2] - dv[3] - x) * m;
        }
        // Gleichanteil weg
        const double y0 = x - s.hpx + (1 - 2 * kPi * 9 / fs) * s.hp; s.hpx = x; s.hp = y0; x = y0;
        // ATTACK kennt den Schlag und muss ihn nicht erst suchen
        const double T = s.smooth[3] * 2 - 1; if (T > .01 || T < -.01) { const double d = std::exp (-t / .022), g = T > 0 ? 1 + T * .22 - T * .62 * (1 - d) : 1 + T * .8 * d; x *= g; dry *= g; }
        // BOOM: Schwingkreis auf der Note der Kick, von ihr selbst angestossen und darum immer in Phase
        if (s.choke > 0) { if (t > .004) s.choke = 0; s.boom[0] *= chokeStep; s.boom[1] *= chokeStep; }
        if (s.smooth[1] > .001 || std::abs (s.boom[0]) + std::abs (s.boom[1]) > 1e-6) { const double re = s.boom[0] * bc - s.boom[1] * bs + x * bg, im = s.boom[0] * bs + s.boom[1] * bc; s.boom[0] = re; s.boom[1] = im; x = x * (1 - s.smooth[1] * .15) + 1.05 * tanhq (re); }
        // COMP: stark gepresste Kopie zum Original, nach rechts immer dichter und lauter
        if (const double c = s.smooth[2]; c > .002)
        {
            const double a = std::abs (x); s.det = a > s.det ? a : s.det * (1 - 1 / (.02 * fs)); if ((s.cn++ & 7) == 0) { const double o = 8.685889638 * std::log (s.det + 1e-6) + 26, cr = 5.0 / 6, g = o > 3 ? o * cr : o > -3 ? cr * (o + 3) * (o + 3) / 12 : 0; s.gr += (g - s.gr) * (g > s.gr ? 8 / (.004 * fs) : 8 / (.05 * fs)); s.gd = (std::exp (-s.gr * .1151292546) - s.gg) / 8; }
            s.gg += s.gd; x = x * (1 - .25 * c) + x * s.gg * 7.2 * c * .85;
        } else { s.gr = 0; s.gg = 1; }
        if (s.smooth[4] < 1) x = dry + (x - dry) * s.smooth[4];
        if (eqUsed) x = tone.high.run (tone.mid.run (tone.low.run (x, s.z), s.z + 2), s.z + 4); return s.last2 = clip (x * s.out);
    }
    static double clip (double x) { const double a = std::abs (x); return a < .78 ? x : (x < 0 ? -1 : 1) * (.78 + .12 * tanhq ((a - .78) / .12)); }

    // Auf normaler Rate: RUMBLE und der Ausgang
    double finish (double x)
    {
        const double want = loud; outSmooth += (want - outSmooth) * .002; rum += (now.v[Rumble] - rum) * .0008; const double e = std::abs (x) / std::max (.05, outSmooth); duck = e > duck ? duck + (e - duck) * .03 : duck * (1 - 1 / (.085 * sr));
        if (rum > .0005 || rumbling)
        {
            const double fb = .5 + .4 * now.v[Rumble]; double a[4], sum = 0; for (int j = 0; j < 4; ++j) { ld[j] += (line[j][(size_t) at[j]] - ld[j]) * std::min (1.0, .06 * 48000 / sr); a[j] = ld[j]; sum += a[j]; } sum *= .5; const bool feed = now.v[Rumble] > .001f; rumbling = false;
            for (int j = 0; j < 4; ++j) { line[j][(size_t) at[j]] = (float) ((feed ? x / std::max (.05, outSmooth) * .5 : 0) + (a[j] - sum) * fb); if (++at[j] >= (int) line[j].size()) at[j] = 0; if (std::abs (a[j]) > 1e-4) rumbling = true; }
            const double k = 1 - std::exp (-2 * kPi * 120 / sr); rq[0] += ((a[0] - a[1] + a[2] + a[3]) * 1.15 - rq[0]) * k; rq[1] += (rq[0] - rq[1]) * k; rq[2] += (std::tanh (rq[1] * 4.5) - rq[2]) * k * 1.5; rq[3] += (rq[2] - rq[3]) * (2 * kPi * 28 / sr);
            double R = (rq[2] - rq[3]) * std::pow (std::max (0.0, rum), .8) * .95 * (1 - .88 * std::min (1.0, duck * 1.7)); R = toneOut.high.run (toneOut.mid.run (toneOut.low.run (R, rz), rz + 2), rz + 4); x = clip (x + R * outSmooth * s.smooth[4]);
        }
        return x;
    }

    Settings now; State s; std::vector<State> snaps; std::vector<double> ring, fir, full; double sr = 48000, fs = 384000, bc = 1, bs = 0, bg = 0, gate = .001, crackle = .9, chokeStep = .985, outSmooth = 1, rum = 0, duck = 0; double boomFor = -1, noteFor = -1, fsFor = -1, smoothK = 0, noise = 1, loud = 1, dv[4] {}, dvFor = -1; int quiet = 0, os = 8, ahead = 21, forced = 0; int64_t head = 0, tick = 0, mask = 0; bool dirty = true, rumbling = false, eqUsed = false;
    struct EqNow { double a, b, c, d; } eqNow { 0, 0, 0, 5.99 }; Tone tone, toneOut; std::vector<float> line[4]; int at[4] {}; double hk[6] {}, ld[4] {}, rq[4] {}, rz[6] {};
};
}
