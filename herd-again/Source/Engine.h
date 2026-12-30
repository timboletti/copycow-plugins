// Der Klang von HERD-AGAIN. Zwei Baender (A und B), bis zu 24 Lesekoepfe. Jedes Echo hat seinen eigenen Kopf, deshalb kann
// PITCH hinten staerker werden als vorne. Tonhoehe durch echtes Schnellerlesen: Der Kopf wandert, springt an Anschlaegen zurueck und
// sucht sich sonst eine Stelle, an der die Welle gleich weiterlaeuft. Keine Grains.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "CowDsp.h"
#include "hoodsound.h"
#include "Tape.h"

namespace herd {

enum Knob { TimeA, TimeB, Repeats, Pitch, Speed, Dirt, Smear, HighCut, Wide, Duck, Mix, LowCut, AutoA, AutoB, Drunk, Stoned, Spaced, kKnobs };
inline const char* const kKnobNames[kKnobs] = { "TIME A", "TIME B", "REPEATS", "PITCH", "SPEED", "DIRT", "SMEAR", "HIGH CUT", "WIDE", "DUCK", "MIX", "LOW CUT", "AUTO A", "AUTO B", "DRUNK", "STONED", "SPACED OUT" };
// Schnitte nur in den Echos. LOW CUT ganz links und HIGH CUT ganz rechts sind aus
inline double lowCutHz (double v) { return 20 * std::pow (60.0, v); }
inline double highCutHz (double v) { return 300 * std::pow (20000.0 / 300, v); }
enum Mode { Sky, Pong, Moon, Ufo, kModes };
inline const char* const kModeNames[kModes] = { "SKY", "PONG", "MOON", "UFO" };
inline const char* const kModeKinds[kModes] = { "DUAL, A LEFT AND B RIGHT", "PING-PONG, LEFT AND RIGHT", "IN LINE, A RUNS INTO B", "CROSSED, A AND B SWAP" };
constexpr int kScales = 5; inline const char* const kScaleNames[kScales] = { "OFF", "MAJOR", "MINOR", "PENTA", "FIFTHS" };
constexpr int kNotes = 23; inline const char* const kNoteNames[kNotes] = { "1/64", "1/32T", "1/32", "1/16T", "1/32.", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "5/16", "1/2T", "1/4.", "7/16", "1/2", "5/8", "1/1T", "1/2.", "1/1", "1.5 BARS", "2 BARS" };
inline const double kNoteBeats[kNotes] = { 0.0625, 0.25 / 3, 0.125, 0.5 / 3, 0.1875, 0.25, 1.0 / 3, 0.375, 0.5, 2.0 / 3, 0.75, 1, 1.25, 4.0 / 3, 1.5, 1.75, 2, 2.5, 8.0 / 3, 3, 4, 6, 8 };
inline float timeFor (double beats) { int best = 0; for (int i = 1; i < kNotes; ++i) if (std::abs (kNoteBeats[i] - beats) < std::abs (kNoteBeats[best] - beats)) best = i; return (float) best / (float) (kNotes - 1); }
// Bis 1.7.0 ging TIME nur von 1/32 bis 1/2 und von 20 bis 1500 ms. Rechnet alte Reglerstellungen um
inline float timeFromV1 (float x, bool sync) { static const double b[11] = { 0.125, 0.5 / 3, 0.25, 1.0 / 3, 0.375, 0.5, 2.0 / 3, 0.75, 1, 1.5, 2 }; return sync ? timeFor (b[std::clamp ((int) std::lround (x * 10), 0, 10)]) : (float) (std::log (2 * std::pow (75.0, (double) x)) / std::log (400.0)); }
// LINK haengt B an A. GOLD ist der goldene Schnitt, da treffen sich die Echos nie. FLIP dreht um: A laenger macht B kuerzer
enum Link { LinkOff, Same, Dotted, Thirds, Golden, Flip, kLinks }; inline const char* const kLinkNames[kLinks] = { "OFF", "SAME", "3:4", "2:3", "GOLD", "FLIP" };
constexpr int kEchoes = 24;

struct Settings
{
    std::array<float, kKnobs> v { 0.7f, 0.8f, 0.55f, 0.5f, 0.5f, 0.25f, 0.1f, 1, 0.8f, 0, 0.5f, 0, 0.5f, 0.5f, 0, 0, 0 }; int mode = 0, scale = 0; std::array<bool, 2> loop {}, rev {}, half {};
    std::array<double, 2> nudge { 1, 1 }; int link = 0; bool drift = false, sync = true, dub = false, last = false, digi = false, stop = false, on = true, wet = false;   // wet: MIX steht ganz rechts
    float mood (Knob k) const { const float x = v[(size_t) k]; return x < 0.01f ? 0.0f : 2 * x; }   // DRUNK, STONED, SPACED OUT: 0 aus, 1 (Mitte) wie die Schalter bis 1.11.1, 2 ganz rechts
};
struct Clock { double beat = 0, bpm = 120; };
struct Echo { double t = 0; float g = 0, s = 0, p = 0; int d = 0, i = 0; bool r = false; };
using Echoes = std::array<Echo, kEchoes>;

inline int noteOf (float x) { return std::clamp ((int) std::lround (x * (kNotes - 1)), 0, kNotes - 1); }
inline double evenSeconds (const Settings& s, int d, double bpm)   // ohne AUTO
{
    auto of = [&] (Knob k) { const float x = s.v[(size_t) k]; return s.sync ? kNoteBeats[noteOf (x)] * 60 / bpm : 0.01 * std::pow (400.0, (double) x); }; double t = of (d && ! s.link ? TimeB : TimeA);
    if (d) { const double c = s.sync ? 60 / bpm : 0.35; switch (s.link) { case Dotted: t *= 0.75; break; case Thirds: t *= 2.0 / 3; break; case Golden: t *= 1.6180339887; break; case Flip: t = c * c / t; break; default: break; } }
    while (t > 8) t *= 0.5; return t;
}
inline double seconds (const Settings& s, int d, double bpm) { return std::max (0.012, evenSeconds (s, d, bpm) * s.nudge[(size_t) d]); }
// AUTO: links der Mitte gleitet die Zeit langsam hin und her, rechts springt sie im Takt auf halbe, doppelte und krumme Laengen. A und B laufen verschieden lang
inline double autoNudge (float v, int d, double beat)
{
    const double x = v * 2.0 - 1, z = std::abs (x); if (z < 0.04) return 1; if (x < 0) return std::pow (2.0, 0.25 * z * std::sin (2 * cow::pi * beat / (d ? 11 : 8)));
    uint32_t h = (uint32_t) (int64_t) std::floor (beat / (d ? 1.5 : 2) + 1.0e-5) * 2654435761u + (uint32_t) d * 7919u; auto roll = [&h] { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h; }; if ((double) (roll() >> 8) / 16777216.0 > z) return 1;
    static const double to[6] = { 0.5, 0.75, 1.5, 2, 2.0 / 3, 0.25 }; return to[roll() % 6];
}
inline double loopSeconds (const Settings& s, int d, double bpm) { double t = evenSeconds (s, d, bpm) * 4; while (t > 4.6) t *= 0.5; return std::max (t, 0.08); }

inline float snap (float s, int scale)
{
    static const int n[kScales] = { 0, 7, 7, 5, 2 }; static const float set[kScales][7] = { {}, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 3, 5, 7, 10 }, { 0, 7 } };
    if (scale <= 0) return s; const float o = std::floor (s / 12), f = s - o * 12; float b = 12; for (int k = 0; k < n[scale]; ++k) if (std::abs (f - set[scale][k]) < std::abs (f - b)) b = set[scale][k]; return o * 12 + b;
}
// Alle Echos fuer Klang und Bild. Jedes behaelt seinen Platz in der Liste, g = 0 heisst aus
inline double lay (const Settings& s, double bpm, Echoes& out)
{
    for (auto& e : out) e = {}; const double T[2] = { seconds (s, 0, bpm), seconds (s, 1, bpm) }; const float *v = s.v.data(), G = 0.3f + 0.66f * v[Repeats], bent = (v[Pitch] - 0.5f) * 24, wide = v[Wide], sp = v[Speed] * 2 - 1; const double warp = std::pow (2.0, sp * (sp < 0 ? 0.42 : 0.22)); double end = 0; const float stoned = s.mood (Stoned), spaced = s.mood (Spaced);
    auto put = [&] (int at, double t, float g, int i, int d, float p)
    {
        auto& e = out[(size_t) at]; float pitch = snap (bent * std::pow (std::min (1.0f, (float) i / 7), 1.35f) * (s.mode == Ufo ? 1.6f : 1.0f), s.scale); bool r = s.rev[(size_t) d];
        if (stoned > 0) { t *= 1 + 0.035 * i * stoned; pitch -= 0.35f * (float) i * stoned; g *= std::pow (0.96f, stoned); }
        // SPACED OUT faengt hinten an und holt sich immer fruehere Echos. Ab der Mitte sind alle dran, dann klettern noch andere um eine Quinte
        if (spaced > 0 && (float) i > (1 - spaced) * 9) { if (i % 3 == 0) r = ! r; if (i % 4 == 2) pitch += 12; if (i % 4 == 0 && spaced > 1 && (float) i > (2 - spaced) * 9) pitch += 7; }
        e = { std::max (0.012, t), g < 0.05f || t > 16 ? 0.0f : g, std::clamp (pitch, -26.0f, 26.0f), p * wide, d, i, r }; if (e.g > 0) end = std::max (end, e.t);
    };
    if (s.mode == Sky) for (int d = 0; d < 2; ++d) { double t = 0, w = 1; for (int k = 0; k < 8; ++k) { t += T[d] * w; w *= warp; put (d * 8 + k, t, std::pow (G, (float) k + 1), k + 1, d, d ? 0.85f : -0.85f); } }
    else if (s.mode == Pong) { double t = 0, w = 1; for (int k = 0; k < 16; ++k) { t += T[k & 1] * w; w *= warp; put (k, t, std::pow (G, (float) k * 0.8f + 0.8f), k + 1, k & 1 ? 0 : 1, k & 1 ? -1.0f : 1.0f); } }
    else if (s.mode == Moon) { for (int k = 1; k < 25; ++k) { const int a = k / 5, b = k % 5, i = a + b; put (k - 1, (a * T[0] + b * T[1]) * std::pow (warp, i * 0.45), std::pow (G, (float) i) * (a && b ? 0.8f : 1.0f), i, b > a ? 1 : 0, 0); } for (auto& e : out) if (e.g > 0) e.p = (float) (e.t / std::max (0.01, end) * 1.6 - 0.8) * wide; }
    else for (int c = 0; c < 2; ++c) { double t = 0, w = 1; for (int k = 0; k < 12; ++k) { t += T[(k + c) & 1] * w; w *= warp; const int d = (k + c) & 1; put (c * 12 + k, t, std::pow (G, (float) k * 0.85f + 1) * (c ? 0.8f : 1.0f), k + 1, d, d ? 0.95f : -0.95f); } }
    return end;
}

//==============================================================================
// Lesen zwischen den Samples: Sinc mit 48 Punkten. Beim Schnellerlesen (hoch pitchen) mit tieferer Grenze, sonst spiegeln sich die Hoehen
class Sinc
{
public:
    static constexpr int taps = 48, half = taps / 2, phases = 256, sets = 11;
    static const Sinc& get() { static const Sinc s; return s; }
    static int pick (double speed) { return speed < 1.06 ? 0 : std::min (sets - 1, (int) std::ceil (std::log2 (speed) * 4 - 0.1)); }
    void row (int set, double frac, float* c) const { const double p = frac * phases; const int i = std::min (phases - 1, (int) p); const float f = (float) (p - i), *a = t.data() + ((size_t) set * (phases + 1) + (size_t) i) * taps, *b = a + taps; for (int k = 0; k < taps; ++k) c[k] = a[k] + f * (b[k] - a[k]); }
    static float dot (const float* x, const float* c) { float s[8] {}; for (int k = 0; k < taps; k += 8) for (int q = 0; q < 8; ++q) s[q] += x[k + q] * c[k + q]; return s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7]; }
private:
    std::vector<float> t = std::vector<float> ((size_t) (sets * (phases + 1) * taps));
    static double bessel (double x) { double s = 1, y = 1; for (int k = 1; k < 40; ++k) { y *= x * x / (4.0 * k * k); s += y; } return s; }
    Sinc()
    {
        const double beta = 8.5, b0 = bessel (beta); for (int n = 0; n < sets; ++n) { const double fc = n == 0 ? 1.0 : 1.0 / std::pow (2.0, n / 4.0) - 0.075; for (int i = 0; i <= phases; ++i) { float* c = t.data() + (size_t) ((n * (phases + 1) + i) * taps); double sum = 0; std::array<double, taps> v;
            for (int k = 0; k < taps; ++k) { const double x = k - (half - 1) - (double) i / phases, w = x / half, y = std::abs (x) < 1.0e-9 ? fc : std::sin (cow::pi * fc * x) / (cow::pi * x); v[(size_t) k] = std::abs (w) >= 1 ? 0 : y * bessel (beta * std::sqrt (1 - w * w)) / b0; sum += v[(size_t) k]; } for (int k = 0; k < taps; ++k) c[k] = (float) (v[(size_t) k] / sum); } }
    }
};

// Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave, nach HAY-HAT. 22 Hz, denn auf dem Delay kann auch ein ganzer Song liegen. Laeuft nur mit, wenn die Platine etwas tut
struct RumbleCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 22 / sr); fade = (float) (1 / (0.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
        }
    }
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate; hood.prepare (sr); lowRest.prepare (sr); N = 1; while (N < (int) (13 * sr)) N *= 2; M = N - 1; step = sr > 150000 ? 16 : sr > 70000 ? 8 : 4; for (auto& t : tape) { t.m.assign ((size_t) (N + pad), 0); t.s.assign ((size_t) (N + pad), 0); t.low.assign ((size_t) (N / step + lowPad), 0); t.lowSum = 0; t.marks.fill (-1); t.numMarks = 0; t.fast = t.slow = t.fastH = t.slowH = 0; t.lastM = 0; t.since = 0; t.live = 1; t.phase = 0; }
        R = 1; while (R < (int) (1.5 * sr)) R *= 2; rawM.assign ((size_t) R, 0); rawS.assign ((size_t) R, 0); for (auto& l : loops) { l.m.assign ((size_t) (4.7 * sr) + 8, 0); l.s = l.m; l.on = false; }
        static const double ms[2][5] = { { 7.1, 13.1, 23.9, 41.9, 67.1 }, { 7.9, 14.3, 22.3, 44.3, 63.7 } }; for (size_t c = 0; c < 2; ++c) for (size_t k = 0; k < 5; ++k) { blur[c][k].b.assign ((size_t) (ms[c][k] * 0.001 * sr) + 1, 0); blur[c][k].p = 0; }
        for (auto& h : heads) h = Head(); w = 0; loud = 0; count = 0; env = 0; duck = 1; stopAt = -1; stopOff = 0; stopGain = 1; wasStop = false; mix = 0; full = 0; for (auto& d : levels) for (auto& l : d) l = 0; os.prepare (sr > 150000 ? 1 : sr > 70000 ? 2 : 3); sinc = &Sinc::get(); for (auto& c : core) { c.prepare (sr * os.factor); c.set (0); } bump = {}; dubLow = {}; soft = {}; magnet = 0; pre = 1; post = 1.25f; first = true; gate = gateTo = 1; pend = false; onset = -1; inFast = inSlow = 0; inSince = 0; crushLeft = 0; held = {}; toneLo = toneHi = {}; cuts = {}; cutsReady = false; duckTo = 1; mixTo = 0; lastNudge = { 1, 1 }; hopped = false; wetEnv = 0; noise = 22222; lastMode = -1; now.store (0);
    }
    copycow::HoodSound hood; RumbleCut lowRest;   // Platine unter der Plakette. begin und finish ruft der Prozessor
    static constexpr int kEvents = 64;
    struct Event { std::atomic<int64_t> at { 0 }; std::atomic<float> size { 0 }; std::atomic<int> kind { 0 }; };   // kind 0 und 1: Band A und B, 2: Eingang
    std::array<Event, kEvents> events; std::atomic<int> numEvents { 0 }; std::atomic<int64_t> now { 0 }; std::atomic<float> inLevel { 0 }, wetLevel { 0 }, duckNow { 1 }, loopPos[2] {}; std::atomic<int> stops { 0 }; std::atomic<double> autoNow[2] { 1.0, 1.0 }; double rate() const { return sr; }
    // Wie laut war es wann auf welchem Band? Damit leuchten die Kreise genau dann und so hell, wie ihr Echo klingt
    static constexpr int kLevels = 4096; std::array<std::array<std::atomic<float>, kLevels>, 2> levels {}; std::atomic<float> chunk[2] {};
    int levelShift() const { return step == 16 ? 10 : step == 8 ? 9 : 8; }
    float levelAt (int d, double from, double to) const
    {
        const int sh = levelShift(); const int64_t last = now.load() >> sh, a = std::max ((int64_t) 0, std::max ((int64_t) std::floor (from) >> sh, last - kLevels + 2)), b = std::min (last, (int64_t) std::floor (to) >> sh); float m = 0;
        if (to >= 0) for (int64_t k = a; k <= b; ++k) m = std::max (m, levels[(size_t) d][(size_t) (k & (kLevels - 1))].load (std::memory_order_relaxed)); return m;
    }

    void process (float* L, float* Rr, int n, const Settings& given, const Clock& clock, bool playing)
    {
        Settings s = given; s.drift = false; for (int d = 0; d < 2; ++d) { const float a = s.v[(size_t) (AutoA + d)]; const double q = autoNudge (a, d, clock.beat); s.nudge[(size_t) d] = q; if (a < 0.48f) s.drift = true; else if (std::abs (q - lastNudge[(size_t) d]) > 1.0e-9) hopped = true; lastNudge[(size_t) d] = q; autoNow[d].store (q, std::memory_order_relaxed); }
        const int64_t w0 = w; if ((count & 31) == 0) update (s, clock, playing); count += n;
        write (L, Rr, n, s, w0); std::array<float, 32> wl {}, wr {}, xl {}, xr {}; if (w - loud > N) for (auto& h : heads) { h.g = h.soft = h.jump ? 0 : h.want; h.D = h.T; clear (h); }   // Band komplett leer: nichts zu lesen
        else for (auto& h : heads) if (h.g > 0.00008f || h.want > 0) read (h, n, s, w0, wl.data(), wr.data(), xl.data(), xr.data()); mirror (w0, n); mark (n, w0);
        finish (L, Rr, n, s, wl.data(), wr.data(), xl.data(), xr.data()); w += n; now.store (w, std::memory_order_relaxed);
    }

private:
    static constexpr int pad = 64, lowPad = 512;
    struct Tape { std::vector<float> m, s, low; double lowSum = 0; std::array<int64_t, 64> marks {}; int numMarks = 0; float lastM = 0; double fastH = 0, slowH = 0, fast = 0, slow = 0, since = 0, live = 1, phase = 0; float len = 1; bool wrapped = false; };
    struct Loop { std::vector<float> m, s; int L = 1, k = -1; double p = 0, v = 1; float ym = 0, ys = 0, am = 0, as = 0; int c = 0; bool on = false; };
    struct Blur { std::vector<float> b; int p = 0; };
    // Ein Lesekopf: Abstand D (Sekunden) plus Wanderung off (Samples)
    // old: Stellen, die gerade ausklingen. Kommt mitten in einer Ueberblendung die naechste, laeuft die alte von ihrem Stand weiter, sonst knackt es
    struct Old { double delay = 0, inc = 0; float g = 0; int left = 0, len = 1; bool alike = false; float now() const { return left > 0 ? g * curve ((float) left / (float) len, alike) : 0; } };
    static float curve (float f, bool alike) { if (alike) return 0.5f - 0.5f * std::cos (3.14159265f * f); f = f * f * (3 - 2 * f); return std::sin (1.5707963f * f); }
    struct Head { std::array<Old, 5> old; std::array<float, 2> feed {}; double D = 0, T = 0, off = 0, inc = 0; float g = 0, soft = 0, want = 0, pan = 0, gl = 0.7f, gr = 0.7f, sw = 1, cut = 0.5f, smear = 0, dgl = 0, dgr = 0, dsw = 0, dcut = 0, dsm = 0, y1 = 0, y2 = 0, z1 = 0, z2 = 0, fb = 0, wob = 1; int fade = 0, fadeLen = 1, d = 0, i = 0; bool rev = false, jump = true, alike = false; int64_t passed = -1; };

    // Beide Spuren an einer Stelle zwischen zwei Samples. Die ersten Samples stehen hinter dem Ende noch einmal, darum geht es ohne Umbruch
    void at (const Tape& t, double x, int set, float& m, float& sd) const { const int64_t i = (int64_t) std::floor (x); alignas (32) float c[Sinc::taps]; sinc->row (set, x - (double) i, c); const size_t a = (size_t) ((i - (Sinc::half - 1)) & M); m = Sinc::dot (t.m.data() + a, c); sd = Sinc::dot (t.s.data() + a, c); }
    void at (const Loop& q, float& m, float& sd) const
    {
        const int i = (int) q.p; const double f = q.p - i; if (f < 1.0e-7) { m = q.m[(size_t) i]; sd = q.s[(size_t) i]; return; }
        alignas (32) float c[Sinc::taps], x[Sinc::taps], y[Sinc::taps]; sinc->row (0, f, c); int a = i - (Sinc::half - 1); while (a < 0) a += q.L; for (int k = 0; k < Sinc::taps; ++k) { x[k] = q.m[(size_t) a]; y[k] = q.s[(size_t) a]; if (++a >= q.L) a = 0; } m = Sinc::dot (x, c); sd = Sinc::dot (y, c);
    }
    // Rand spiegeln und die grobe Spur fuer die Suche nachziehen
    void mirror (int64_t from, int64_t n)
    {
        const int sh = levelShift(), mask = (1 << sh) - 1; for (size_t d = 0; d < 2; ++d) for (int64_t k = from; k < from + n; ++k) { const size_t i = (size_t) (k & M); auto& l = levels[d][(size_t) ((k >> sh) & (kLevels - 1))]; const float a = std::abs (tape[d].m[i]) + std::abs (tape[d].s[i]); if ((k & mask) == 0 || a > l.load (std::memory_order_relaxed)) l.store (a, std::memory_order_relaxed); }
        for (auto& t : tape) for (int64_t k = from; k < from + n; ++k) { const size_t i = (size_t) (k & M); if (i < (size_t) pad) { t.m[(size_t) N + i] = t.m[i]; t.s[(size_t) N + i] = t.s[i]; } if (((int) i & (step - 1)) == step - 1) { double q = 0; for (int z = 0; z < step; ++z) q += t.m[i - (size_t) z] + 0.7 * t.s[i - (size_t) z]; const size_t l = i / (size_t) step; t.low[l] = (float) (q / step); if (std::abs (q) > 1.0e-7) loud = k; if (l < (size_t) lowPad) t.low[(size_t) (N / step) + l] = t.low[l]; } }
    }
    static void clear (Head& h) { h.fade = 0; for (auto& o : h.old) o.left = 0; }
    void splice (Head& h, double newOff, double ms, bool alike) 
    {
        const int len = std::max (8, (int) (ms * 0.001 * sr)); const float in = h.fade > 0 ? rise (h) : 1; Old* free = &h.old[0];
        for (auto& o : h.old) { if (o.left > 0) { o.g = o.now(); o.left = o.len = std::min (o.left, len); o.alike = alike; } if (o.left == 0 || (free->left > 0 && o.g < free->g)) free = &o; }
        *free = { h.D * sr + h.off, h.inc, in, len, len, alike }; h.off = newOff; h.fadeLen = h.fade = len; h.alike = alike;
    }
    static float rise (const Head& h) { const float f = 1 - (float) h.fade / (float) h.fadeLen; return curve (f, h.alike); }
    // Sucht neben "goal" die Stelle, deren Welle am besten an die jetzige passt: erst grob ueber einen weiten Bereich, dann auf Bruchteile genau
    double similar (const Head& h, double goal, double reach) const
    {
        const auto& t = tape[(size_t) h.d]; const int W = std::min (lowPad - 8, (int) (0.036 * sr) / step) & ~7, range = (int) (reach * sr) / step, ring = N / step - 1; const double here = h.D * sr + h.off, there = h.D * sr + goal, ahead = std::min (0.010 * sr, std::min (here, there) - 96.0); if (ahead < 0) return goal;
        const int64_t e0 = (int64_t) std::floor (((double) w - here + ahead) / step), e1 = (int64_t) std::floor (((double) w - there + ahead) / step), newest = w / step - 1; const float* a = t.low.data() + (size_t) ((e0 - W) & ring); auto energy = [W] (const float* x) { float q[8] {}; for (int k = 0; k < W; k += 8) for (int z = 0; z < 8; ++z) q[z] += x[k + z] * x[k + z]; return q[0] + q[1] + q[2] + q[3] + q[4] + q[5] + q[6] + q[7]; };
        if (energy (a) < 1.0e-6f) return goal; float best = -2; int64_t lag = 0; double run = -1;
        for (int k = -range; k <= range; ++k) { const int64_t e = e1 - k; if (e > newest || ((double) w - (double) e * step + ahead) < 100) { run = -1; continue; } const float* b = t.low.data() + (size_t) ((e - W) & ring); if (run < 0 || (k & 63) == 0) run = energy (b); else run = std::max (0.0, run + (double) b[0] * b[0] - (double) b[W] * b[W]); float q[8] {}; for (int i = 0; i < W; i += 8) for (int z = 0; z < 8; ++z) q[z] += a[i + z] * b[i + z]; const float c = (q[0] + q[1] + q[2] + q[3] + q[4] + q[5] + q[6] + q[7]) / std::sqrt ((float) run + 1.0e-9f) * (1 - 0.02f * (float) std::abs (k) / (float) range); if (c > best) { best = c; lag = (int64_t) k * step; } }
        // fein: volle Rate, Scheitel der Aehnlichkeit durch drei Punkte
        const int F = (int) (0.012 * sr) & ~7, span = step + 2; const int64_t p0 = (int64_t) std::floor ((double) w - here), p1 = (int64_t) std::floor ((double) w - there) - lag; const double shift = ((double) w - here - (double) p0) - ((double) w - there - (double) lag - (double) p1); std::array<double, 40> v {};
        for (int k = -span; k <= span; ++k) { double x = 0, e = 1.0e-12; for (int i = 0; i < F; i += 2) { const size_t c = (size_t) ((p0 - i + (int64_t) ahead) & M), d = (size_t) ((p1 - k - i + (int64_t) ahead) & M); const double g = t.m[c] + 0.7 * t.s[c], u = t.m[d] + 0.7 * t.s[d]; x += g * u; e += u * u; } v[(size_t) (k + span)] = x / std::sqrt (e); }
        int top = 1; for (int k = 1; k < 2 * span; ++k) if (v[(size_t) k] > v[(size_t) top]) top = k; const double l = v[(size_t) top - 1], c = v[(size_t) top], q = v[(size_t) top + 1], den = l - 2 * c + q, frac = std::abs (den) > 1.0e-12 ? cow::clamp (0.5 * (l - q) / den, -0.5, 0.5) : 0; return goal + (double) lag + (top - span) + frac - shift;
    }
    void event (int64_t t, float size, int kind) { const int k = numEvents.load (std::memory_order_relaxed); auto& e = events[(size_t) (k % kEvents)]; e.at.store (t, std::memory_order_relaxed); e.size.store (size, std::memory_order_relaxed); e.kind.store (kind, std::memory_order_relaxed); numEvents.store (k + 1, std::memory_order_release); }
    void addMark (int d, int64_t t) { auto& q = tape[(size_t) d]; q.marks[(size_t) (q.numMarks++ & 63)] = t; q.since = 0; }

    void update (const Settings& s, const Clock& clock, bool playing)
    {
        searches = 0; const bool jump = first || s.mode != lastMode; lastMode = s.mode; lay (s, clock.bpm, echoes); const double t = (double) w / sr; for (int k : { (int) Dirt, (int) LowCut, (int) HighCut, (int) Smear }) { auto& q = soft[(size_t) k]; q += (s.v[(size_t) k] - q) * (first ? 1.0f : 0.08f); if (std::abs (q - s.v[(size_t) k]) < 1.0e-4f) q = s.v[(size_t) k]; } const float dirt = s.digi ? 0 : soft[Dirt];
        // LAST NOTE: Nach einer Pause kommt der letzte Ton nachtraeglich aufs Band
        const double gap = cow::clamp (std::min (seconds (s, 0, clock.bpm), seconds (s, 1, clock.bpm)) * 1.2, 0.12, 0.6);
        if (s.last && pend && (double) (w - onset) > gap * sr)
        {
            const int64_t a = std::max (onset - (int64_t) (0.004 * sr), w - R + 64); for (int64_t k = a; k < w; ++k) { const float g = std::min (1.0f, (float) (k - a) / 160.0f) * (1 - gate); for (int d = 0; d < 2; ++d) if (! loops[(size_t) d].on) { tape[(size_t) d].m[(size_t) (k & M)] += rawM[(size_t) (k & (R - 1))] * g; tape[(size_t) d].s[(size_t) (k & M)] += rawS[(size_t) (k & (R - 1))] * g; } }
            mirror (a / step * step, w - a / step * step); for (int d = 0; d < 2; ++d) if (! loops[(size_t) d].on) { addMark (d, a); event (a, 0.8f, d); } pend = false; gate = gateTo = 1;
            for (auto& h : heads) if (! loops[(size_t) h.d].on && h.D * sr + h.off < (double) (w - a) + 64) { clear (h); h.fade = h.fadeLen = (int) (0.006 * sr); h.alike = true; }   // steht schon mitten im neuen Ton: weich hinein
        }
        if (! s.last) { gateTo = 1; pend = false; }
        for (int d = 0; d < 2; ++d) { auto& l = loops[(size_t) d]; const bool want = s.loop[(size_t) d]; if (want && ! l.on) capture (d, loopSeconds (s, d, clock.bpm)); if (! want) l.on = false; loopPos[d].store (l.on ? (float) (l.p / l.L) : 0, std::memory_order_relaxed);
            // Rueckwaerts in Stuecken von einer TIME, im Takt des Songs
            auto& q = tape[(size_t) d]; q.len = (float) std::max (0.06 * sr, evenSeconds (s, d, clock.bpm) * sr); if (playing && s.sync) { const double b = q.len / sr * clock.bpm / 60, ph = (clock.beat / b - std::floor (clock.beat / b)) * q.len; double df = ph - q.phase; if (df > q.len / 2) df -= q.len; if (df < -q.len / 2) df += q.len; if (std::abs (df) > 96) q.phase = ph; } q.phase += 32; q.wrapped = q.phase >= q.len; if (q.wrapped) q.phase = std::fmod (q.phase, q.len); chunk[d].store ((float) (q.phase / sr), std::memory_order_relaxed); }
        // Letztes Echo jeder Seite laeuft zurueck aufs Band, damit es nach dem achten nicht einfach aufhoert
        const int lastA = s.mode == Sky ? 7 : s.mode == Pong ? 15 : s.mode == Moon ? 23 : 11, lastB = s.mode == Sky ? 15 : -1; feedBoth = s.mode != Sky;
        const float drunk = s.mood (Drunk), stoned = s.mood (Stoned); const double cutoff = s.digi ? 22000 : 14500 * std::pow (2.0, -dirt * 2.8);
        for (int k = 0; k < kEchoes; ++k)
        {
            auto& h = heads[(size_t) k]; const auto& e = echoes[(size_t) k]; h.want = e.g; if (e.g <= 0) { h.fb = 0; h.dgl = h.dgr = h.dsw = h.dsm = h.dcut = 0; /* sonst wandert das Filter beim Ausklingen weiter und schaukelt sich auf */ if (h.g < 0.0001f) { h.g = h.soft = 0; h.jump = true; } continue; }
            if (jump) h.jump = true; if (h.d != e.d && h.g > 0.0001f && ! h.jump) h.jump = true; const double lfo = t * (1.1 + e.i * 0.13) + k * 1.7;
            const double drift = drunk > 0 ? std::sin (lfo * 1.9) * 0.45 * drunk : 0, ratio = std::pow (2.0, (e.s + drift) / 12); const float pan = std::clamp (e.p + (drunk > 0 ? (float) std::sin (lfo) * 0.5f * drunk * s.v[Wide] : 0.0f), -1.0f, 1.0f); h.T = e.t + (drunk > 0 ? std::max (-e.t * 0.3, std::sin (lfo * 0.8 + e.i * 2) * 0.022 * drunk) : 0.0);
            const float glide = h.jump && h.g < 0.0001f ? 1.0f : h.jump ? 0.0f : 0.02f; h.pan += (pan - h.pan) * glide; const float nl = std::cos ((h.pan + 1) * 0.785398f), nr = std::sin ((h.pan + 1) * 0.785398f), ns = 0.7f * (1 - std::abs (h.pan)), nm = soft[Smear] * std::min (1.0f, (float) e.i / 5); h.i = e.i; h.wob = 1 + 0.25f * (float) e.i; h.fb = k == lastA || k == lastB ? 1.0f : 0.0f;
            const float nc = 1 - (float) std::exp (-2 * cow::pi * std::min (cutoff * std::pow (s.digi ? 0.965 : 0.87, e.i - 1) * (stoned > 0 ? std::pow (0.84, e.i * stoned) : 1.0), sr * 0.45) / sr);
            if (h.g < 0.0001f) { h.gl = nl; h.gr = nr; h.sw = ns; h.smear = nm; h.cut = nc; } h.dgl = (nl - h.gl) / 32; h.dgr = (nr - h.gr) / 32; h.dsw = (ns - h.sw) / 32; h.dsm = (nm - h.smear) / 32; h.dcut = (nc - h.cut) / 32;
            if (h.jump || (hopped && std::abs (h.T - h.D) > 0.0004) || (s.digi && std::abs (h.T - h.D) > (drunk > 0 || s.drift ? 0.03 : 0.0004)))   // DIGI, AUTO nach rechts und Moduswechsel springen, Tape zieht die Tonhoehe mit
            {
                if (h.g < 0.0001f) { h.D = h.T; h.d = e.d; h.off = 0; clear (h); h.jump = false; h.passed = -1; }
                else if (h.jump) h.want = 0; else if (h.fade == 0 || hopped) { splice (h, h.off, 12, false); h.D = h.T; h.passed = -1; }
            }
            if (h.want > 0) steer (h, e.r, ratio, s);
        }
        first = hopped = false;
    }
    void steer (Head& h, bool rev, double ratio, const Settings& s)
    {
        const auto& q = tape[(size_t) h.d]; const double base = h.D * sr;
        if (rev) { const double start = std::max (96.0, base - q.len) - base; if (h.rev != rev || q.wrapped) { splice (h, start, h.rev != rev ? 12 : 8, false); h.rev = true; } h.inc = 1 + ratio; return; }
        if (h.rev) { splice (h, 0, 12, false); h.rev = false; } h.inc = std::abs (ratio - 1) < 0.0003 ? 0 : 1 - ratio;
        const double nominal = (double) w - base; int64_t next = -1; for (int k = std::max (0, q.numMarks - 64); k < q.numMarks; ++k) { const int64_t m = q.marks[(size_t) (k & 63)]; if (m > h.passed && (double) m > nominal - 48) { next = m; break; } }
        if (next >= 0 && nominal + 32 + 0.003 * sr >= (double) next) { h.passed = next; if (std::abs (h.off) > 24) splice (h, 0, 3, false); return; }          // neuer Anschlag: puenktlich von vorn
        if (h.fade > 0) return;
        const double pos = nominal - h.off, limit = s.digi ? 0.03 * sr : std::min (0.35 * sr, base * 0.7), reach = std::min (0.040, base * 0.6 / sr);
        if (searches > 0) return;   // hoechstens eine Suche je 32 Samples, sonst gibt es Rechenspitzen
        if (h.inc < 0 && next >= 0 && pos + 0.02 * sr * ratio >= (double) next) { ++searches; splice (h, similar (h, h.off + 0.035 * sr, 0.02), 16, true); return; }       // schneller als das Original: vor dem naechsten Anschlag im Ausklang bleiben
        if (std::abs (h.off) > limit || (h.inc == 0 && std::abs (h.off) > 40)) { ++searches; const double low = std::max (110.0 - base, -reach * sr - 64); splice (h, std::max (low, similar (h, 0, reach)), 30, true); }
    }
    void capture (int d, double secs)
    {
        auto& l = loops[(size_t) d]; auto& q = tape[(size_t) d]; l.L = std::clamp ((int) std::lround (secs * sr), 256, (int) l.m.size() - 2); const int F = std::min (480, l.L / 4);
        for (int c = 0; c < 2; ++c) { auto& to = c ? l.s : l.m; const auto& from = c ? q.s : q.m; for (int i = 0; i < l.L; ++i) to[(size_t) i] = from[(size_t) ((w - l.L + i) & M)]; for (int i = 0; i < F; ++i) { const float e = (float) i / (float) F, x = e * e * (3 - 2 * e); auto& y = to[(size_t) (l.L - F + i)]; y = y * (1 - x) + from[(size_t) ((w - l.L - F + i) & M)] * x; } }
        l.p = 0; l.v = 1; l.k = -1; l.ym = l.ys = l.am = l.as = 0; l.c = 0; l.on = true;
    }
    void write (const float* L, const float* Rr, int n, const Settings& s, int64_t w0)
    {
        const double relF = std::exp (-1 / (0.012 * sr)), attS = 1 - std::exp (-1 / (0.03 * sr)), relS = 1 - std::exp (-1 / (0.11 * sr)); const float xf = (float) (1 / (0.006 * sr)), eU = 1 - (float) std::exp (-1 / (0.001 * sr)), eD = 1 - (float) std::exp (-1 / (0.35 * sr)), dS = 1 - (float) std::exp (-1 / (0.010 * sr)), gS = 1 - (float) std::exp (-1 / (0.002 * sr)); float peak = 0; cow::Coef half[2]; half[0].set (0.2 * sr, sr, 0.5412); half[1].set (0.2 * sr, sr, 1.3066); const double speedUp = 1 - std::exp (-1 / (0.07 * sr));
        for (int j = 0; j < n; ++j)
        {
            const float l = L[j], r = Rr[j], a = std::max (std::abs (l), std::abs (r)), mid = (l + r) * 0.5f, side = (l - r) * 0.5f; peak = std::max (peak, a); rawM[(size_t) ((w0 + j) & (R - 1))] = mid; rawS[(size_t) ((w0 + j) & (R - 1))] = side;
            env += (a - env) * (a > env ? eU : eD); duckTo += (1 - s.v[Duck] * std::min (1.0f, env * 4) * 0.97f - duckTo) * dS; duck += (duckTo - duck) * dS; ducks[(size_t) j] = duck;
            inFast = std::max ((double) a, inFast * relF); inSlow += (inFast - inSlow) * (inFast > inSlow ? attS : relS); if (++inSince > 0.07 * sr && inFast > 0.02 && inFast > inSlow * 1.9) { inSince = 0; onset = w0 + j; event (onset, std::min (1.0f, 0.35f + a), 2); if (s.last) { pend = true; gateTo = 0; } }
            gate += (gateTo - gate) * gS; const float gm = mid * gate, gs = side * gate; const size_t at_ = (size_t) ((w0 + j) & M);
            for (int d = 0; d < 2; ++d)
            {
                auto& t = tape[(size_t) d]; auto& q = loops[(size_t) d]; t.live = q.on ? std::max (0.0, t.live - xf) : std::min (1.0, t.live + xf); const float open = (float) (t.live * t.live * (3 - 2 * t.live)); float m = gm * open, sd = gs * open;
                if (q.on || t.live < 1)   // nach dem Abstellen noch kurz ausblenden
                {
                    const double goal = s.half[(size_t) d] ? 0.5 : 1.0; q.v += (goal - q.v) * speedUp; if (std::abs (goal - q.v) < 1.0e-6) { q.v = goal; if (goal == 1.0) q.p = std::min ((double) q.L - 1, std::floor (q.p + 1.0e-9)); } const int f = (int) q.p; const size_t a0 = (size_t) f; float lm, ls; at (q, lm, ls); m += lm * (1 - open); sd += ls * (1 - open);
                    float nm = gm, ns = gs; if (s.dub && q.v < 0.98) { double x = gm, y = gs, u, z; for (size_t c = 0; c < 2; ++c) { dubLow[(size_t) d][c].tick (x, half[c], x, u, z); dubLow[(size_t) d][c + 2].tick (y, half[c], y, u, z); } nm = (float) x; ns = (float) y; } q.am += nm; q.as += ns; ++q.c;
                    if (f != q.k) { if (s.dub) { q.ym += (q.m[a0] - q.ym) * 0.8f; q.ys += (q.s[a0] - q.ys) * 0.8f; q.m[a0] = q.ym * 0.9f + q.am / (float) q.c; q.s[a0] = q.ys * 0.9f + q.as / (float) q.c; } q.k = f; q.am = q.as = 0; q.c = 0; }
                    q.p += q.v; if (q.p >= q.L) q.p -= q.L;
                }
                t.m[at_] = m; t.s[at_] = sd;
            }
        }
        inLevel.store (peak, std::memory_order_relaxed); duckNow.store (duck, std::memory_order_relaxed);
        // TAPE STOP und Leiern: gemeinsame Bewegung aller Koepfe
        if (s.stop && ! wasStop) { stopAt = 0; stops.fetch_add (1); } wasStop = s.stop; const double tw = s.digi ? 0 : s.v[Dirt], depth = tw * tw * 2.2 * sr;
        for (int j = 0; j < n; ++j)
        {
            if (stopAt >= 0) { const double k = stopAt / sr; if (k < 0.55) { const double v = k / 0.55; stopOff += v; stopGain = 1 - std::pow (v, 6.0); } else if (k < 0.72) { stopGain = 0; stopOff = -0.24 * sr; } else if (k < 1.32) { const double v = (k - 0.72) / 0.6; stopOff = -0.24 * sr * (1 - v) * (1 - v); stopGain = std::min (1.0, v * 5); } else { stopAt = -2; stopOff = 0; stopGain = 1; } ++stopAt; }
            const double t = (double) (w0 + j) / sr; wob[(size_t) j] = depth > 0 ? (std::sin (t * 4.1) * 0.0011 + std::sin (t * 39) * 0.00009 + std::sin (t * 1.3) * 0.0016) * depth : 0; stopNow[(size_t) j] = stopOff; gainNow[(size_t) j] = (float) stopGain * ducks[(size_t) j];
        }
    }
    void read (Head& h, int n, const Settings& s, int64_t w0, float* wl, float* wr, float* xl, float* xr)
    {
        auto& t = tape[(size_t) h.d]; const float gc = 1 - (float) std::exp (-1 / ((h.jump ? 0.004 : 0.02) * sr)); const double up = 0.5 / sr, down = -0.9 / sr, dc = 1 / (0.2 * sr); const bool glide = ! s.digi || s.mood (Drunk) > 0 || s.drift; const double lim = N - 128, late = os.latency; const float slew = (float) (1 / (0.008 * sr)); float to[2]; for (int d = 0; d < 2; ++d) to[d] = h.fb > 0 && ! h.jump && (feedBoth || h.d == d) && ! loops[(size_t) d].on ? 1.0f : 0.0f;   // Ruecklauf aufs Band weich an und ab, ein Knacks dort kaeme mit jedem Echo wieder
        const double pull = glide ? cow::clamp ((h.T - h.D) * dc, down, up) * sr : 0; const int set = Sinc::pick (std::abs (1 - h.inc - pull)); std::array<int, 5> oldSet; for (size_t k = 0; k < 5; ++k) oldSet[k] = Sinc::pick (std::abs (1 - h.old[k].inc - pull));
        for (int j = 0; j < n; ++j)
        {
            h.soft += (h.want - h.soft) * gc; h.g += (h.soft - h.g) * gc; if (glide) h.D += cow::clamp ((h.T - h.D) * dc, down, up); h.gl += h.dgl; h.gr += h.dgr; h.sw += h.dsw; h.smear += h.dsm; h.cut += h.dcut;
            // late: das Wet wird spaeter noch gefiltert, dafuer liest der Kopf entsprechend frueher
            const double move = wob[(size_t) j] * h.wob + stopNow[(size_t) j] - late, x0 = (double) (w0 + j); auto place = [&] (double d) { return x0 - cow::clamp (d + move, 60.0, lim); };
            float m, sd; at (t, place (h.D * sr + h.off), set, m, sd); h.off += h.inc;
            if (h.fade > 0)
            {
                const float b = rise (h); m *= b; sd *= b; --h.fade;
                for (size_t k = 0; k < 5; ++k) if (auto& o = h.old[k]; o.left > 0) { float om, os_; at (t, place (o.delay), oldSet[k], om, os_); const float a = o.now(); m += om * a; sd += os_ * a; o.delay += o.inc; --o.left; }
            }
            m *= h.g; sd *= h.g; h.y1 += (m - h.y1) * h.cut; h.y2 += (h.y1 - h.y2) * h.cut; h.z1 += (sd - h.z1) * h.cut; h.z2 += (h.z1 - h.z2) * h.cut; const size_t q = (size_t) ((w0 + j) & M); for (int d = 0; d < 2; ++d) { float& f = h.feed[(size_t) d]; f += std::clamp (to[d] - f, -slew, slew); if (f > 0) { const float v = f * f * (3 - 2 * f); tape[(size_t) d].m[q] += h.y2 * v; tape[(size_t) d].s[q] += h.z2 * v; } }
            const float a = h.y2 * h.gl + h.z2 * h.sw, b = h.y2 * h.gr - h.z2 * h.sw, dry = 1 - h.smear * 0.75f; wl[j] += a * dry; wr[j] += b * dry; xl[j] += a * h.smear; xr[j] += b * h.smear;
        }
    }
    void mark (int n, int64_t w0)   // Anschlaege auf dem Band, auch aus Loops und Rueckkopplung
    {
        const double relF = std::exp (-1 / (0.012 * sr)), attS = 1 - std::exp (-1 / (0.03 * sr)), relS = 1 - std::exp (-1 / (0.11 * sr)), relH = 1 - std::exp (-1 / (0.06 * sr)); const int64_t back = (int64_t) (0.0025 * sr);
        for (int d = 0; d < 2; ++d) { auto& q = tape[(size_t) d]; for (int j = 0; j < n; ++j) { const size_t i = (size_t) ((w0 + j) & M); const double a = std::abs (q.m[i]) + std::abs (q.s[i]); q.fast = std::max (a, q.fast * relF); q.slow += (q.fast - q.slow) * (q.fast > q.slow ? attS : relS); const double hiss = std::abs (q.m[i] - q.lastM); q.lastM = q.m[i]; q.fastH = std::max (hiss, q.fastH * relF); q.slowH += (q.fastH - q.slowH) * (q.fastH > q.slowH ? attS : relH); if (++q.since > 0.07 * sr && ((q.fast > 0.008 && q.fast > q.slow * 1.9) || (q.fastH > 0.004 && q.fastH > q.slowH * 2.2 && q.fastH > q.fast * 0.15))) { addMark (d, w0 + j - back); event (w0 + j, (float) std::min (1.0, 0.35 + a), d); } } }
    }
    void finish (float* L, float* Rr, int n, const Settings& s, float* wl, float* wr, float* xl, float* xr)
    {
        for (size_t c = 0; c < 2; ++c) { float* x = c ? xr : xl; for (auto& a : blur[c]) { const int len = (int) a.b.size(); for (int j = 0; j < n; ++j) { float& b = a.b[(size_t) a.p]; const float d = b, v = x[j] + d * 0.64f; b = v; x[j] = d - v * 0.64f; if (++a.p >= len) a.p = 0; } } }
        const float tw = s.digi ? 0 : soft[Dirt], grit = soft[Dirt], amount = std::min (1.0f, tw * 8), drive = 1 + tw * 2.4f, makeup = 1.5f / std::pow (drive, 0.72f), steps = std::pow (2.0f, 13 - grit * 9.5f), hold = (1 + grit * grit * 15) * (float) (sr / 48000); const bool crush = s.digi && grit > 0.02f;
        const float lo = 1 - (float) std::exp (-2 * cow::pi * std::min (22000.0, sr * 0.45) / sr), hi = 1 - (float) std::exp (-2 * cow::pi * 25 / sr), mc = 1 - (float) std::exp (-1 / (0.02 * sr)), want = s.on ? s.v[Mix] : 0.0f; float peak = 0;
        // 12 dB je Oktave. Die Filter laufen immer mit, darum knackt das Einschalten nicht
        cow::Coef cutLow, cutHigh; cutLow.set (lowCutHz (soft[LowCut]), sr, 0.7071); cutHigh.set (std::min (highCutHz (soft[HighCut]), sr * 0.45), sr, 0.7071); const float useLow = std::min (1.0f, soft[LowCut] * 25), useHigh = std::min (1.0f, (1 - soft[HighCut]) * 25);
        if (! cutsReady) { cutWas = { cutLow, cutHigh }; useWas = { useLow, useHigh }; cutsReady = true; } auto between = [] (const cow::Coef& a, const cow::Coef& b, double t) { cow::Coef c; c.k = a.k + (b.k - a.k) * t; c.a1 = a.a1 + (b.a1 - a.a1) * t; c.a2 = a.a2 + (b.a2 - a.a2) * t; c.a3 = a.a3 + (b.a3 - a.a3) * t; return c; };
        // Band und Begrenzer laufen achtfach ueberabgetastet, damit nur Obertoene entstehen und nichts zurueckspiegelt
        cow::Coef belly; belly.set (85, sr, 0.9); for (int j = 0; j < n; ++j)
        {
            float x[2] = { wl[j] + xl[j] + xr[j] * 0.3f, wr[j] + xr[j] + xl[j] * 0.3f }; wetEnv += (std::max (std::abs (x[0]), std::abs (x[1])) - wetEnv) * 0.001f;
            if (tw > 0.01f) for (size_t c = 0; c < 2; ++c) { noise = noise * 1664525u + 1013904223u; x[c] += ((float) (noise >> 8) / 16777216.0f - 0.5f) * 0.02f * tw * tw * std::min (0.3f, wetEnv); double l, b, h; bump[c].tick (x[c], belly, l, b, h); x[c] += (float) b * 0.28f * std::min (1.0f, tw * 2); }   // leises Rauschen und der Bauch, den ein Tonkopf unten macht
            wl[j] = x[0]; wr[j] = x[1];
        }
        const float dm = (amount - magnet) / (float) (n * os.factor), dp = (drive - pre) / (float) (n * os.factor), dq = (makeup - post) / (float) (n * os.factor); float* chans[2] = { wl, wr }; juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n); auto big = os.os->processSamplesUp (block); const bool tapeOn = (amount > 0 || magnet > 0) && wetEnv > 1.0e-7f; float ms = magnet, ps = pre, qs = post;
        for (size_t c = 0; c < 2; ++c)
        {
            float* x = big.getChannelPointer (c); ms = magnet; ps = pre; qs = post; if (! tapeOn) core[c].reset();
            for (int j = 0; j < n * os.factor; ++j) { ms += dm; ps += dp; qs += dq; float y = x[j] * 1.25f; if (tapeOn) y += ((float) core[c].tick (x[j] * ps) * qs - y) * ms; const float m = std::abs (y); if (m > 0.9f) y = std::copysign (0.9f + 0.6f * std::tanh ((m - 0.9f) / 0.6f), y); x[j] = y; }
        }
        magnet = amount; pre = drive; post = makeup; os.os->processSamplesDown (block); for (int j = 0; j < n; ++j) { wl[j] = os.delay (0, wl[j]); wr[j] = os.delay (1, wr[j]); os.step(); }
        hood.wobble (wl, wr, n);   // BARN FIND und ANALOG leiern nur in den Echos
        for (int j = 0; j < n; ++j)
        {
            float l = wl[j], r = wr[j]; const double way = (double) (j + 1) / n; const auto cl = between (cutWas[0], cutLow, way), ch = between (cutWas[1], cutHigh, way); const float ul = useWas[0] + (useLow - useWas[0]) * (float) way, uh = useWas[1] + (useHigh - useWas[1]) * (float) way;
            if (crush) { if (--crushLeft <= 0) { crushLeft += hold; held[0] = std::round (l * steps) / steps; held[1] = std::round (r * steps) / steps; } l = held[0]; r = held[1]; }
            float* x[2] = { &l, &r }; for (size_t c = 0; c < 2; ++c) { toneLo[c] += (*x[c] - toneLo[c]) * lo; toneHi[c] += (toneLo[c] - toneHi[c]) * hi; double y = toneLo[c] - toneHi[c], p, b, h; cuts[c][0].tick (y, cl, p, b, h); y += (h - y) * ul; cuts[c][1].tick (y, ch, p, b, h); y += (p - y) * uh; *x[c] = (float) y * gainNow[(size_t) j]; }
            mixTo += (want - mixTo) * mc; mix += (mixTo - mix) * mc; if (std::abs (want - mix) < 1.0e-5f) mix = want; full += ((s.on && s.wet ? 1.0f : 0.0f) - full) * mc; if (full > 0.99999f) full = 1; const float dg = (1 - mix * mix) * (1 - full), wg = 1.3f * mix * (2 - mix); L[j] = L[j] * dg + l * wg; Rr[j] = Rr[j] * dg + r * wg; peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        }
        cutWas = { cutLow, cutHigh }; useWas = { useLow, useHigh }; wetLevel.store (s.on ? peak : 0, std::memory_order_relaxed);
    }

    double sr = 48000; int N = 1, M = 0, R = 1, lastMode = -1; int64_t w = 0, count = 0, onset = -1; std::array<Tape, 2> tape; std::array<Loop, 2> loops; std::vector<float> rawM, rawS; std::array<std::array<Blur, 5>, 2> blur; std::array<Head, kEchoes> heads; Echoes echoes;
    int step = 4, searches = 0; int64_t loud = 0; const Sinc* sinc = nullptr; cow::Resampler os; std::array<TapeCore, 2> core; std::array<cow::Svf, 2> bump; std::array<std::array<cow::Svf, 2>, 2> cuts; std::array<std::array<cow::Svf, 4>, 2> dubLow; std::array<float, kKnobs> soft {}; float magnet = 0, pre = 1, post = 1.25f;
    std::array<double, 32> wob {}, stopNow {}; std::array<float, 32> gainNow {}, ducks {}; std::array<float, 2> held {}, toneLo {}, toneHi {};
    std::array<cow::Coef, 2> cutWas; std::array<float, 2> useWas {}; bool cutsReady = false; float env = 0, duck = 1, duckTo = 1, mixTo = 0, gate = 1, gateTo = 1, mix = 0, full = 0, wetEnv = 0, crushLeft = 0; double inFast = 0, inSlow = 0, inSince = 0, stopAt = -1, stopOff = 0, stopGain = 1; uint32_t noise = 1; std::array<double, 2> lastNudge { 1, 1 }; bool hopped = false, feedBoth = false, pend = false, first = true, wasStop = false;
};
} // namespace herd
