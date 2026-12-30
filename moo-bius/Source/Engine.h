// Der Klang von MOO-BIUS. Eine einzige Kette fuer alle vier Zonen: Allpass-Kette, Kamm-Delay, Frequency Shifter, Rueckkopplung.
// PHASE: der Allpass arbeitet. FLANGE: das Delay arbeitet. SHIFT: beide sind durchsichtig, dafuer ist die Verschiebung gross.
// RING: hoch und runter zugleich verschoben. TWIST faehrt stufenlos hindurch, es wird nirgends zwischen Effekten ueberblendet.
// Weil ein Frequency Shifter mit 0,2 Hz die Phase aller Frequenzen gleich schnell dreht, steigen die Kerben endlos (Barberpole).
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include "CowDsp.h"
#include "hoodsound.h"
#if defined (__aarch64__) || defined (_M_ARM64)
 #include <arm_neon.h>
#else
 #include <emmintrin.h>
#endif

namespace moo {

enum Knob { Twist, Speed, Feedback, Mix, Wide, Tune, Follow, Drunk, Stoned, Spaced, kKnobs };
inline const char* const kKnobNames[kKnobs] = { "TWIST", "SPEED", "FEEDBACK", "MIX", "WIDE", "TUNE", "FOLLOW", "DRUNK", "STONED", "SPACED OUT" };
inline const char* const kZones[4] = { "PHASE", "FLANGE", "SHIFT", "RING" };
constexpr int kLowest = 24, kHighest = 84;                                       // TUNE: fuenf Oktaven, in Ableton C0 bis C5

struct Settings { std::array<float, kKnobs> v { 0, 0.62f, 0.4f, 0.5f, 0.15f, 0.42f, 0, 0, 0, 0 }; bool sync = false, on = true; int key = -1; float bend = 0, noise = 0; int hood = 0; };   // key: gespielte MIDI-Note, -1 = der Regler gilt

inline double zone (const Settings& s) { return s.v[Twist] * 3.0; }
inline bool ringing (const Settings& s) { return zone (s) > 2.5; }
inline double swing (const Settings& s) { const double x = s.v[Speed] * 2.0 - 1; return std::abs (x) < 0.03 ? 0 : x; }       // -1 bis 1, die Mitte steht still
inline double snapped (double hz, double bpm) { const double b = 60 / bpm; return std::pow (2.0, std::round (std::log2 (hz * b))) / b; }
inline double speedHz (const Settings& s, double bpm, double most) { const double x = swing (s); if (x == 0) return 0; double f = std::pow (std::abs (x), 2.2) * most; if (s.sync) f = snapped (f, bpm); return x < 0 ? -f : f; }
// Verschiebung in Hz. Bis FLANGE langsam, dann bis 150 Hz
inline double shiftMost (const Settings& s) { return 5 * std::pow (30.0, cow::clamp (zone (s) - 1, 0, 1)); }
inline double shiftHz (const Settings& s, double bpm) { return speedHz (s, bpm, shiftMost (s)); }
inline double wanderHz (const Settings& s, double bpm) { return speedHz (s, bpm, 5); }                                         // bei RING wandert damit der Ton
inline double wanderDepth (const Settings& s) { return std::pow (std::abs (swing (s)), 1.5) * 9; }                             // Halbtoene
// TUNE: bei PHASE stufenlos, sonst auf Noten. Eine MIDI-Note geht vor
inline double noteOf (const Settings& s) { const double free = s.key >= 0 ? s.key : kLowest + (kHighest - kLowest) * (double) s.v[Tune], snap = std::round (free); return free + (snap - free) * cow::clamp (zone (s) * 3, 0, 1) + s.bend; }
inline double toneOf (const Settings& s) { return 440 * std::pow (2.0, (noteOf (s) - 69) / 12); }
// Abstand der Wiederholungen bei SPACED OUT, rechts anderthalbmal so lang. Mit SYNC die Notenlaenge, die am naechsten liegt
inline double spacedSeconds (const Settings& s, double bpm) { constexpr double free = 0.31; if (! s.sync) return free; double best = 60 / bpm; for (double b : { 0.5, 0.25, 0.125 }) if (std::abs (std::log (b * 60 / bpm / free)) < std::abs (std::log (best / free))) best = b * 60 / bpm; return std::min (best, 0.75); }
inline int wideSemis (const Settings& s) { return (int) std::lround (s.v[Wide] * 12); }                                        // bei RING ist rechts um ganze Halbtoene hoeher

//==============================================================================
// Zwei Kanaele auf einmal. Rechnet dasselbe wie einzeln, nur nebeneinander: halb so viel Arbeit
struct Two
{
#if defined (__aarch64__) || defined (_M_ARM64)
    float64x2_t v; static Two load (const double* p) { return { vld1q_f64 (p) }; } static Two all (double x) { return { vdupq_n_f64 (x) }; } void store (double* p) const { vst1q_f64 (p, v); }
    Two operator+ (Two o) const { return { vaddq_f64 (v, o.v) }; } Two operator- (Two o) const { return { vsubq_f64 (v, o.v) }; } Two operator* (Two o) const { return { vmulq_f64 (v, o.v) }; } Two operator/ (Two o) const { return { vdivq_f64 (v, o.v) }; }
    bool anyAbove (double x) const { return vgetq_lane_f64 (v, 0) > x || vgetq_lane_f64 (v, 1) > x; }
#else
    __m128d v; static Two load (const double* p) { return { _mm_loadu_pd (p) }; } static Two all (double x) { return { _mm_set1_pd (x) }; } void store (double* p) const { _mm_storeu_pd (p, v); }
    Two operator+ (Two o) const { return { _mm_add_pd (v, o.v) }; } Two operator- (Two o) const { return { _mm_sub_pd (v, o.v) }; } Two operator* (Two o) const { return { _mm_mul_pd (v, o.v) }; } Two operator/ (Two o) const { return { _mm_div_pd (v, o.v) }; }
    bool anyAbove (double x) const { return _mm_movemask_pd (_mm_cmpgt_pd (v, _mm_set1_pd (x))) != 0; }
#endif
};
// 16 Werte mal 16 Gewichte, die Gewichte aus zwei Reihen gemischt
inline double sixteen (const float* x, const float* a, const float* b, float g)
{
#if defined (__aarch64__) || defined (_M_ARM64)
    float32x4_t s = vdupq_n_f32 (0); for (int k = 0; k < 16; k += 4) { const auto p = vld1q_f32 (a + k); s = vaddq_f32 (s, vmulq_f32 (vld1q_f32 (x + k), vaddq_f32 (p, vmulq_n_f32 (vsubq_f32 (vld1q_f32 (b + k), p), g)))); } return vaddvq_f32 (s);
#else
    const __m128 h = _mm_set1_ps (g); __m128 s = _mm_setzero_ps(); for (int k = 0; k < 16; k += 4) { const auto p = _mm_loadu_ps (a + k); s = _mm_add_ps (s, _mm_mul_ps (_mm_loadu_ps (x + k), _mm_add_ps (p, _mm_mul_ps (_mm_sub_ps (_mm_loadu_ps (b + k), p), h)))); } float o[4]; _mm_storeu_ps (o, s); return (double) o[0] + o[1] + o[2] + o[3];
#endif
}

// Hilbert-Paar aus zwei Allpass-Zweigen, 90 Grad zwischen etwa 25 Hz und fast der halben Samplerate. Koeffizienten: elliptisches Halbband nach Valenzuela und Constantinides
struct Hilbert
{
    static constexpr int count = 12; std::array<double, count> a {};
    void design (double low, double rate)
    {
        const double k0 = std::tan ((1 - 2 * low / rate) * cow::pi / 4), k = k0 * k0, ks = std::pow (1 - k * k, 0.25), e = 0.5 * (1 - ks) / (1 + ks), e4 = e * e * e * e, q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4))); const int order = count * 2 + 1;
        for (int c = 1; c <= count; ++c)
        {
            double num = 0, den = 0.5; for (int i = 0; i < 40; ++i) { num += (i & 1 ? -1 : 1) * std::pow (q, i * (i + 1)) * std::sin ((2 * i + 1) * c * cow::pi / order); if (i > 0) den += (i & 1 ? -1 : 1) * std::pow (q, i * i) * std::cos (2 * i * c * cow::pi / order); }
            const double w = std::pow (num * std::pow (q, 0.25) / den, 2), x = std::sqrt ((1 - w * k) * (1 - w / k)) / (1 + w); a[(size_t) (c - 1)] = (1 - x) / (1 + x);
        }
    }
};
// Ringspeicher mit Zwischenwerten: weit weg Sinc mit 16 Punkten, nah dran kubisch, ganz nah linear. Die Bereiche gehen weich ineinander ueber
struct Tape
{
    static constexpr int taps = 16, phases = 512; std::vector<float> v; int M = 0, w = 0; const float* weights = nullptr;
    static const std::vector<float>& table()
    {
        static const std::vector<float> t = [] { std::vector<float> r ((size_t) ((phases + 1) * taps)); auto bessel = [] (double x) { double s = 1, y = 1; for (int k = 1; k < 40; ++k) { y *= x * x / (4.0 * k * k); s += y; } return s; };
            for (int p = 0; p <= phases; ++p) { double sum = 0; for (int k = 0; k < taps; ++k) { const double x = k - 7 - (double) p / phases, u = x / 8, y = std::abs (u) >= 1 ? 0 : (std::abs (x) < 1.0e-9 ? 1.0 : std::sin (cow::pi * x) / (cow::pi * x)) * bessel (7 * std::sqrt (1 - u * u)) / bessel (7); r[(size_t) (p * taps + taps - 1 - k)] = (float) y; sum += y; } for (int k = 0; k < taps; ++k) r[(size_t) (p * taps + k)] /= (float) sum; } return r; }(); return t;
    }
    void prepare (int least) { weights = table().data(); int n = 1024; while (n < least + 64) n *= 2; v.assign ((size_t) (n + taps), 0); M = n - 1; w = 0; }
    void put (double x) { w = (w + 1) & M; v[(size_t) w] = (float) x; if (w < taps) v[(size_t) (w + M + 1)] = (float) x; }   // die ersten 16 noch einmal ans Ende, dann liegt jedes Fenster am Stueck
    double at (int back) const { return v[(size_t) ((w - back) & M)]; }
    // Verzoegerung in Samples, 0 = eben geschrieben
    double read (double d) const
    {
        d = std::max (0.0, d); const int i = (int) d; const double f = d - i; auto lin = [&] { return at (i) + f * (at (i + 1) - at (i)); };
        auto cub = [&] { const double a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2), c1 = 0.5 * (c - a), c3 = 1.5 * (b - c) + 0.5 * (e - a), c2 = a - b + c1 - c3; return ((c3 * f + c2) * f + c1) * f + b; };
        auto sinc = [&] { const double p = f * phases; const int q = std::min (phases - 1, (int) p); const float g = (float) (p - q), *a = weights + q * taps; return sixteen (v.data() + ((w - i - 8) & M), a, a + taps, g); };
        if (d >= 14) return sinc(); if (d >= 9) { const double u = (d - 9) / 5; return cub() * (1 - u) + sinc() * u; } if (d >= 2) return cub(); if (d >= 1) return lin() * (2 - d) + cub() * (d - 1); return lin();
    }
};

// Waerme: nach jeder zweiten Stufe gibt es bei Pegel leicht nach, dazu ein Hauch gerader Obertoene am Eingang
inline double soft (double x) { const double u = 0.08 * x * x; return u < 0.05 ? x * (1 - u * (0.5 - u * (0.375 - u * (0.3125 - u * 0.2734375)))) : x / std::sqrt (1 + u); }   // leise als Reihe, das spart die Wurzel
inline Two soft (Two x)
{
    const auto one = Two::all (1), u = Two::all (0.08) * x * x; if (u.anyAbove (0.0499999)) { double a[2]; x.store (a); a[0] = soft (a[0]); a[1] = soft (a[1]); return Two::load (a); }
    return x * (one - u * (Two::all (0.5) - u * (Two::all (0.375) - u * (Two::all (0.3125) - u * Two::all (0.2734375)))));
}
// tanh als Kettenbruch, bis 2,2 auf sieben Stellen genau. Darueber das echte
inline double bent (double x) { const double q = x * x; return q > 4.84 ? std::tanh (x) : x * (34459425 + q * (4729725 + q * (135135 + q * (990 + q)))) / (34459425 + q * (16216200 + q * (945945 + q * (13860 + q * 45)))); }
// Sinus und Cosinus eines Umlaufs von 0 bis 1, auf neun Stellen genau und viel schneller als std::sin
inline void turn (double ph, double& s, double& c) { const int k = (int) (ph * 4 + 0.5); const double r = (ph - k * 0.25) * 2 * cow::pi, q = r * r, a = r * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))), b = 1 - q / 2 * (1 - q / 12 * (1 - q / 30 * (1 - q / 56 * (1 - q / 90)))); switch (k & 3) { case 0: s = a; c = b; break; case 1: s = b; c = -a; break; case 2: s = -a; c = -b; break; default: s = -b; c = a; } }
inline Two tube (Two x, double warm) { const auto q = x * x; return warm == 0 ? soft (x) : soft (x) + Two::all (0.035 * warm) * q / (Two::all (1) + q); }   // warm nur bis FLANGE: danach wuerde aus dem Gleichanteil ein Fremdton
// Die acht Stufen liegen wie in echten Pedalen nicht alle auf einer Frequenz. Angaben in Oktaven, die Mitte bleibt auf TUNE
constexpr double kSpread[8] = { -1.15, 1.15, -0.7, 0.7, -0.35, 0.35, -0.1, 0.1 };

// Sanfter Tiefschnitt hinter der Platine, 25 Hz mit 12 dB je Oktave. Laeuft nur mit, wenn sie etwas tut, und blendet weich ein. Vorlage: HAY-HAT
struct LowCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (cow::pi * 25 / sr); fade = (float) (1 / (0.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j) { mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade); for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; } }
    }
};

class Engine
{
public:
    copycow::HoodSound hood; LowCut low;
    // Fuers Bild: wo die Kerben gerade stehen (Umlaeufe, links und rechts) und wie laut der Effekt ist
    std::atomic<float> phaseL { 0 }, phaseR { 0 }, wetLevel { 0 }, inLevel { 0 }; std::atomic<int> beats { 0 };
    int latency() const { return over ? rs.latency : 0; }

    void prepare (double sampleRate)
    {
        base = sampleRate; over = base < 60000; if (over) { rs.prepare (1); sr = base * 2; } else sr = base;
        hil.design (30, sr); { const double w = std::tan (cow::pi * 150 / sr), q2 = std::sqrt (2.0) * w, n = 1 / (1 + q2 + w * w); b0 = n; b1 = 2 * (w * w - 1) * n; b2 = (1 - q2 + w * w) * n; low1 = low2 = 0; split = false; quiet = 0; widest = 0; } for (auto& c : ch) { c = {}; c.comb.prepare ((int) (0.04 * sr)); c.loop.prepare ((int) (0.1 * sr)); c.space.prepare ((int) (1.2 * sr)); }
        for (auto& d : dryLine) d.fill (0); dryPos = 0; lanes = {}; hood.prepare (base); low.prepare (base); turnFast = 1 - std::exp (-16 / (0.012 * sr)); turnSlow = 1 - std::exp (-16 / (0.06 * sr)); att = 1 - std::exp (-1 / (0.005 * sr)); rel = 1 - std::exp (-1 / (0.17 * sr)); dc = std::exp (-2 * cow::pi * 6 / sr); slowDc = std::exp (-2 * cow::pi * 0.4 / sr); lastNote = -1; lastStoned = -1; mixAt = -1; rest = 0; asleep = false; for (size_t j = 0; j < 8; ++j) spreadBy[j] = std::pow (2.0, kSpread[j]); t = 0; env = 0; wander = 0; count = 0; fresh = true; level = 0; phaseL = 0; phaseR = 0; wetLevel = 0; inLevel = 0;
    }

    // hoechstens 32 Samples
    void process (float* L, float* R, int n, const Settings& s, double bpm, double beat, bool playing)
    {
        want (s, bpm, beat, playing, n); float* x[2] = { L, R }; std::array<std::array<float, 32>, 2> wet; const int late = latency();
        for (size_t c = 0; c < 2; ++c) std::copy (x[c], x[c] + n, wet[c].begin());
        float *w[2] = { wet[0].data(), wet[1].data() };
        float loud = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) loud = std::max (loud, std::abs (x[c][i])); doze (loud, n);
        if (asleep) { for (int c = 0; c < 2; ++c) std::fill (w[c], w[c] + n, 0.0f); sleepOn (over ? n * 2 : n); }
        else if (over)
        {
            juce::dsp::AudioBlock<float> b (w, 2, (size_t) n); auto up = rs.os->processSamplesUp (b); float* u[2] = { up.getChannelPointer (0), up.getChannelPointer (1) }; core (u[0], u[1], n * 2);
            for (int i = 0; i < n * 2; ++i) { for (int c = 0; c < 2; ++c) u[c][i] = rs.delay (c, u[c][i]); rs.step(); } rs.os->processSamplesDown (b);
        }
        else core (w[0], w[1], n);
        const double k = 1 - std::exp (-1 / (0.01 * base)); float top = 0, in = 0;
        for (int i = 0; i < n; ++i)
        {
            mix += (mixGoal - mix) * k; if (std::abs (mixGoal - mix) < 1.0e-6) mix = mixGoal; ringGain += (ringGoal - ringGain) * k; if (! juce::exactlyEqual (mix, mixAt)) { mixAt = mix; mixDry = mix == 0 ? 1 : std::cos (mix * cow::pi / 2); mixWet = mix == 0 ? 0 : std::sin (mix * cow::pi / 2); } const double d = mixDry, e = mixWet * ringGain;
            for (size_t c = 0; c < 2; ++c) { auto& z = dryLine[c]; z[(size_t) dryPos] = x[c][i]; const float dry = z[(size_t) ((dryPos - late) & 127)]; in = std::max (in, std::abs (dry)); top = std::max (top, std::abs (wet[c][(size_t) i])); x[c][i] = (float) (dry * d + wet[c][(size_t) i] * e); } dryPos = (dryPos + 1) & 127;
        }
        hood.begin (s.on ? s.hood : 0, s.on ? s.noise : 0.0f, n); hood.wobble (L, R, n); hood.finish (L, R, n); low.run (L, R, n, hood.active());   // Platine unter der Plakette, auf allem
        wetLevel.store (s.on ? top * (float) std::min (1.0, mix * 2) : 0, std::memory_order_relaxed); inLevel.store (in, std::memory_order_relaxed); phaseL.store ((float) ch[0].ph, std::memory_order_relaxed); phaseR.store ((float) ch[1].ph, std::memory_order_relaxed);
    }

private:
    struct Chan { Tape comb, loop, space; double ph = 0, inc = 0, d = 0, f0 = -1, open = -1, outX = 0, outY = 0; };
    struct Smooth { double twist = 0, hz = 0, most = 5, fb = 0, wide = 0, note = 60, away = 0.31, still = 0, follow = 0, wob = 0, dep = 0, drunk = 0, stoned = 0, spaced = 0; };

    // Alles, was fuer jeden Kanal gleich laeuft, liegt nebeneinander: links, rechts, Bass, frei
    struct Lanes { double z[8][4] {}, a[8][4] {}, h[Hilbert::count][4][4] {}, last[4] {}, lp[4] {}, dcX[4] {}, dcY[4] {}; void copy (int from, int to) { for (int j = 0; j < 8; ++j) { z[j][to] = z[j][from]; a[j][to] = a[j][from]; } for (auto& s : h) for (auto& m : s) m[to] = m[from]; for (double* m : { last, lp, dcX, dcY }) m[to] = m[from]; } } lanes;

    // Stille: ist alles verklungen, ruht die Kette. Nur die Umlaeufe gehen weiter, damit nach der Pause nichts versetzt ist
    void doze (float in, int n) { if (in > 1.0e-7f) { rest = 0; asleep = false; return; } if (asleep) return; rest = heard > 1.0e-7 ? 0 : rest + n; heard = 0; asleep = rest > (int) (1.3 * base); }
    void sleepOn (int n) { for (int k = 0; k < n; ++k) if (! (count++ & 15)) { coef(); env *= std::pow (1 - rel, 16); for (auto& c : ch) { c.ph += c.inc * 16; c.ph -= std::floor (c.ph); } } }
    void want (const Settings& s, double bpm, double beat, bool playing, int n)
    {
        goal.twist = zone (s); goal.hz = shiftHz (s, bpm); goal.most = shiftMost (s); goal.fb = s.v[Feedback]; goal.wide = s.v[Wide]; goal.note = noteOf (s); goal.away = spacedSeconds (s, bpm); goal.still = swing (s) == 0 ? 1 : 0; goal.follow = s.v[Follow]; goal.wob = wanderHz (s, bpm); goal.dep = wanderDepth (s);
        goal.drunk = s.v[Drunk]; goal.stoned = s.v[Stoned]; goal.spaced = s.v[Spaced]; mixGoal = s.on ? s.v[Mix] : 0; ringGoal = (1 + 0.35 * cow::clamp (goal.twist - 2, 0, 1)) * std::pow (1 - std::pow (goal.fb * 0.92, 2), 0.25);   // viel Rueckkopplung wird sonst zu laut
        if (fresh) { now = goal; mix = mixGoal; ringGain = ringGoal; fresh = false; }
        // Im Takt und beim Abspielen haengen langsame Umlaeufe an der Songposition: dieselbe Stelle klingt jedes Mal gleich
        const double perBeat = goal.hz * 60 / bpm; locked = playing && s.sync && goal.twist <= 2 && std::abs (perBeat) > 0 && std::abs (perBeat) <= 2.001 && goal.drunk == 0 && goal.stoned == 0 && goal.follow < 0.01; if (locked) { lockAt = beat * perBeat; lockStep = goal.hz / sr; lockDone = 0; }
        juce::ignoreUnused (n);
    }
    void coef()   // alle 16 Samples
    {
        const double fast = turnFast, slow = turnSlow; auto go = [] (double& a, double b, double k) { a += (b - a) * k; if (std::abs (b - a) < 1.0e-9) a = b; };
        go (now.twist, goal.twist, fast); go (now.hz, goal.hz, fast); go (now.most, goal.most, fast); go (now.fb, goal.fb, fast); go (now.wide, goal.wide, fast); go (now.note, goal.note, fast); go (now.away, goal.away, slow); go (now.still, goal.still, slow); go (now.follow, goal.follow, fast); go (now.wob, goal.wob, fast); go (now.dep, goal.dep, fast); go (now.drunk, goal.drunk, slow); go (now.stoned, goal.stoned, slow); go (now.spaced, goal.spaced, slow);
        const double T = now.twist, u = std::min (1.0, T), dl = T < 1 ? T : std::max (0.0, 2 - T), sh = cow::clamp (T - 1, 0, 1), rg = std::max (0.0, T - 2), drunkOn = now.drunk > 0 ? 1 : 0; if (! juce::exactlyEqual (now.note, lastNote)) { lastNote = now.note; lastTone = 440 * std::pow (2.0, (now.note - 69) / 12); } const double tone = lastTone; t += 16 / sr; q = 1 - rg; warm = 1 - sh;
        hold = now.still * q; fb = now.fb * 0.945 * (1 - now.spaced * 0.3);
        // STONED haengt immer wieder fest, wird dumpfer, und bei RING sackt der Ton ab
        const bool st = now.stoned > 0; const double hang = st ? 1 - now.stoned * 0.94 * cow::clamp (0.5 + 1.4 * std::sin (t * 0.9), 0, 1) : 1, sag = st ? now.stoned * (0.5 + 0.5 * std::sin (t * 0.37)) : 0;
        if (! juce::exactlyEqual (now.stoned, lastStoned)) { lastStoned = now.stoned; lk = now.stoned < 1.0e-4 ? 1 : 1 - std::exp (-2 * cow::pi * std::min (sr * 0.45, 19000 * std::pow (0.05, now.stoned)) / sr); }
        ld = 1 + sh * std::max (0.0, sr / tone - 1.76); wander += now.wob * hang * 16 / sr; wander -= std::floor (wander); const double saw = wander < 0.92 ? wander / 0.92 * 2 - 1 : 1 - (wander - 0.92) / 0.08 * 2;
        const double e = std::min (1.0, env);
        // Ohne WIDE und DRUNK sind rechts und der Bass-Kanal gleich, dann ruht der dritte. Danach erst wieder in einer Pause, sonst knackt es
        if (now.wide > 0 || now.drunk > 0) { if (! split) { split = true; auto &a = ch[1], &b = ch[2]; lanes.copy (1, 2); b.comb = a.comb; b.loop = a.loop; b.ph = a.ph; b.inc = a.inc; b.d = a.d; b.f0 = a.f0; b.open = a.open; low1 = low2 = 0; } quiet = 0; }
        else if (split) { quiet = widest < 1.0e-7 ? quiet + 1 : 0; widest = 0; if (quiet * 16 > 0.5 * sr) split = false; }
        for (int n = 0; n < 3; ++n)
        {
            auto& c = ch[(size_t) n]; const int i = n == 1 ? 1 : 0; const double dr = drunkOn == 0 ? 0 : now.drunk * (std::sin (t * 1.31 + i * 2) + std::sin (t * 0.47 + i) + 0.5 * std::sin (t * 3.7 + i * 3)) * 0.5;
            const double top = sr * 0.47, f0 = std::min (top, tone * 4 * (drunkOn == 0 ? 1 : std::pow (2.0, dr * 1.4))), open = u * u; if (! juce::exactlyEqual (c.f0, f0) || ! juce::exactlyEqual (c.open, open)) { c.f0 = f0; c.open = open; auto& other = ch[(size_t) (n == 0 ? 1 : 0)]; if (n > 0 && juce::exactlyEqual (other.f0, f0) && juce::exactlyEqual (other.open, open)) for (auto& a : lanes.a) a[n] = a[n == 0 ? 1 : 0]; else for (size_t j = 0; j < 8; ++j) { const double fj = std::min (top, f0 * spreadBy[j]), g = std::tan (cow::pi * (open == 0 ? fj : open == 1 ? top : fj * std::pow (top / fj, open)) / sr); lanes.a[j][n] = (g - 1) / (g + 1); } } c.d = cow::clamp ((sr / tone - 1.76) * dl * (1 + dr * 0.3), 0, 0.039 * sr);
            double F = now.hz * hang * (1 + dr * 1.2) + (now.hz < 0 ? -1 : 1) * now.follow * e * now.most * 0.7; if (i) F *= 1 - 2 * now.wide;
            if (rg > 0) { const double ring = tone * std::pow (2.0, (now.dep * saw + dr * 2.5 - sag * 5 + (i ? std::round (now.wide * 12) : 0)) / 12 + now.follow * e * 2), sign = F < 0 ? -1 : 1; F = sign * std::pow (std::max (0.05, std::abs (F)), 1 - rg) * std::pow (std::min (ring, sr * 0.2), rg); }
            c.inc = F / sr; if (locked) { double off = (lockAt + lockDone) * (i ? 1 - 2 * now.wide : 1) - c.ph; off -= std::round (off); c.inc += off * 0.0006; }
        }
        if (locked) lockDone += lockStep * 16;
    }
    void core (float* L, float* R, int n)
    {
        // Gleichstrom raus: in der Schleife nur ganz tief (slowDc), sonst verstimmt es die Resonanz
        const float* x[3] = { L, R, R }; auto& s = lanes; const Two gLow = Two::all (slowDc);
        for (int k = 0; k < n; ++k)
        {
            if (! (count++ & 15)) coef(); const double a = std::abs (L[k]) + std::abs (R[k]); env += (a - env) * (a > env ? att : rel); double v[4] {}, out[4] {}, I[4], Q[4];
            const size_t used = split ? 3 : 2;
            for (size_t i = 0; i < used; ++i)
            {
                auto& c = ch[i]; v[i] = x[i][k]; if (fb > 1.0e-6) v[i] += fb * bent (c.loop.read (ld - 1) * 1.5) / 1.5; if (now.spaced > 1.0e-4) v[i] += now.spaced * 0.62 * bent (ch[i ? 0 : 1].space.read (now.away * sr * (i ? 1.5 : 1)));   // SPACED OUT: springt auf die andere Seite und laeuft neu durch
            }
            for (size_t i = 0; i < used; i += 2)
            {
                auto y = tube (Two::load (v + i), warm); for (size_t j = 0; j < 8; ++j) { const auto g = Two::load (s.a[j] + i), o = g * y + Two::load (s.z[j] + i); (y - g * o).store (s.z[j] + i); y = j & 1 ? soft (o) : o; } y.store (v + i);
            }
            for (size_t i = 0; i < used; ++i) { auto& c = ch[i]; c.comb.put (v[i]); if (c.d > 1.0e-6) v[i] = c.comb.read (c.d); }
            for (size_t i = 0; i < used; i += 2)
            {
                Two y[2] = { Two::load (v + i), Two::load (v + i) }; for (size_t c = 0; c < Hilbert::count; ++c) { auto& h = s.h[c]; const auto in = y[c & 1], h0 = Two::load (h[0] + i), h2 = Two::load (h[2] + i), o = Two::all (hil.a[c]) * (in + Two::load (h[3] + i)) - Two::load (h[1] + i); h0.store (h[1] + i); in.store (h[0] + i); h2.store (h[3] + i); o.store (h[2] + i); y[c & 1] = o; }
                Two::load (s.last + i).store (I + i); y[1].store (s.last + i); y[0].store (Q + i);
            }
            for (size_t i = 0; i < used; ++i) { auto& c = ch[i]; c.ph += c.inc; c.ph -= std::floor (c.ph); double si, co; turn (c.ph, si, co); const double y1 = I[i] * co + q * Q[i] * si; out[i] = y1 + (v[i] - y1) * hold; }
            for (size_t i = 0; i < used; i += 2) { const auto p = Two::load (s.lp + i), y = p + (Two::load (out + i) - p) * Two::all (lk), o = y - Two::load (s.dcX + i) + gLow * Two::load (s.dcY + i); y.store (s.lp + i); y.store (s.dcX + i); o.store (s.dcY + i); o.store (out + i); }
            for (size_t i = 0; i < used; ++i) ch[i].loop.put (out[i]);
            // WIDE und DRUNK duerfen den Bass nicht auseinanderziehen: unter etwa 120 Hz laeuft rechts wie links. Nur bei RING nicht, da ist WIDE ein Intervall
            if (split) { const double gap = out[1] - out[2], hp = b0 * gap + low1; low1 = -2 * b0 * gap - b1 * hp + low2; low2 = b0 * gap - b2 * hp; widest = std::max (widest, std::abs (out[1]) + std::abs (out[2])); out[1] = out[2] + hp + (gap - hp) * (1 - q); }
            heard = std::max (heard, std::abs (out[0]) + std::abs (out[1])); for (size_t i = 0; i < 2; ++i) { ch[i].space.put (out[i]); auto& c = ch[i]; const double o = out[i] - c.outX + dc * c.outY; c.outX = out[i]; c.outY = o; (i ? R : L)[k] = (float) o; }
        }
    }

    double base = 48000, sr = 96000; bool over = true; cow::Resampler rs; Hilbert hil; std::array<Chan, 3> ch;   // links, rechts und rechts ohne Eigenleben: daraus kommt der Bass, siehe core()
    Smooth now, goal; std::array<std::array<float, 128>, 2> dryLine {}; int dryPos = 0; unsigned count = 0;
    double warm = 1, b0 = 0, b1 = 0, b2 = 0, low1 = 0, low2 = 0; double t = 0, env = 0, wander = 0, q = 1, hold = 0, fb = 0, lk = 1, ld = 1, mix = 0, mixGoal = 0, ringGain = 1, ringGoal = 1, level = 0, lockAt = 0, lockStep = 0, lockDone = 0; double turnFast = 0, turnSlow = 0, att = 0, rel = 0, dc = 0, slowDc = 0, lastNote = -1, lastTone = 440, lastStoned = -1, mixAt = -1, mixDry = 1, mixWet = 0, heard = 0, widest = 0; std::array<double, 8> spreadBy {}; int quiet = 0, rest = 0; bool asleep = false; bool split = false, fresh = true, locked = false;
};
} // namespace moo
