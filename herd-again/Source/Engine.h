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

namespace herd {

enum Knob { TimeA, TimeB, Repeats, Pitch, Speed, Dirt, Smear, Tone, Wide, Duck, Mix, kKnobs };
inline const char* const kKnobNames[kKnobs] = { "TIME A", "TIME B", "REPEATS", "PITCH", "SPEED", "DIRT", "SMEAR", "TONE", "WIDE", "DUCK", "MIX" };
enum Mode { Sky, Pong, Moon, Ufo, kModes };
inline const char* const kModeNames[kModes] = { "SKY", "PONG", "MOON", "UFO" };
inline const char* const kModeKinds[kModes] = { "DUAL, A LEFT AND B RIGHT", "PING-PONG, LEFT AND RIGHT", "IN LINE, A RUNS INTO B", "CROSSED, A AND B SWAP" };
constexpr int kScales = 5; inline const char* const kScaleNames[kScales] = { "OFF", "MAJOR", "MINOR", "PENTA", "FIFTHS" };
constexpr int kNotes = 11; inline const char* const kNoteNames[kNotes] = { "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "1/4.", "1/2" };
inline const double kNoteBeats[kNotes] = { 0.125, 1.0 / 6, 0.25, 1.0 / 3, 0.375, 0.5, 2.0 / 3, 0.75, 1, 1.5, 2 };
constexpr int kEchoes = 24;

struct Settings
{
    std::array<float, kKnobs> v { 0.7f, 0.8f, 0.55f, 0.5f, 0.5f, 0.25f, 0.1f, 0.5f, 0.8f, 0, 0.5f }; int mode = 0, scale = 0; std::array<bool, 2> loop {}, rev {}, half {};
    bool sync = true, link = false, dub = false, last = false, drunk = false, stoned = false, spaced = false, digi = false, stop = false, on = true;
};
struct Clock { double beat = 0, bpm = 120; };
struct Echo { double t = 0; float g = 0, s = 0, p = 0; int d = 0, i = 0; bool r = false; };
using Echoes = std::array<Echo, kEchoes>;

inline int noteOf (float x) { return std::clamp ((int) std::lround (x * (kNotes - 1)), 0, kNotes - 1); }
inline double seconds (const Settings& s, int d, double bpm) { const float x = s.v[(size_t) (d && ! s.link ? TimeB : TimeA)]; return s.sync ? std::min (4.0, kNoteBeats[noteOf (x)] * 60 / bpm) : 0.02 * std::pow (75.0, (double) x); }
inline double loopSeconds (const Settings& s, int d, double bpm) { double t = seconds (s, d, bpm) * 4; while (t > 4.6) t *= 0.5; return std::max (t, 0.08); }

inline float snap (float s, int scale)
{
    static const int n[kScales] = { 0, 7, 7, 5, 2 }; static const float set[kScales][7] = { {}, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 3, 5, 7, 10 }, { 0, 7 } };
    if (scale <= 0) return s; const float o = std::floor (s / 12), f = s - o * 12; float b = 12; for (int k = 0; k < n[scale]; ++k) if (std::abs (f - set[scale][k]) < std::abs (f - b)) b = set[scale][k]; return o * 12 + b;
}
// Alle Echos fuer Klang und Bild. Jedes behaelt seinen Platz in der Liste, g = 0 heisst aus
inline double lay (const Settings& s, double bpm, Echoes& out)
{
    for (auto& e : out) e = {}; const double T[2] = { seconds (s, 0, bpm), seconds (s, 1, bpm) }; const float *v = s.v.data(), G = 0.3f + 0.66f * v[Repeats], bent = (v[Pitch] - 0.5f) * 24, wide = v[Wide], sp = v[Speed] * 2 - 1; const double warp = std::pow (2.0, sp * (sp < 0 ? 0.42 : 0.22)); double end = 0;
    auto put = [&] (int at, double t, float g, int i, int d, float p)
    {
        auto& e = out[(size_t) at]; float pitch = snap (bent * std::pow (std::min (1.0f, (float) i / 7), 1.35f) * (s.mode == Ufo ? 1.6f : 1.0f), s.scale); bool r = s.rev[(size_t) d];
        if (s.stoned) { t *= 1 + 0.035 * i; pitch -= 0.35f * (float) i; g *= 0.96f; } if (s.spaced && i % 3 == 0) r = ! r; if (s.spaced && i % 4 == 2) pitch += 12;
        e = { std::max (0.012, t), g < 0.05f || t > 8 ? 0.0f : g, std::clamp (pitch, -26.0f, 26.0f), p * wide, d, i, r }; if (e.g > 0) end = std::max (end, e.t);
    };
    if (s.mode == Sky) for (int d = 0; d < 2; ++d) { double t = 0, w = 1; for (int k = 0; k < 8; ++k) { t += T[d] * w; w *= warp; put (d * 8 + k, t, std::pow (G, (float) k + 1), k + 1, d, d ? 0.85f : -0.85f); } }
    else if (s.mode == Pong) { double t = 0, w = 1; for (int k = 0; k < 16; ++k) { t += T[k & 1] * w; w *= warp; put (k, t, std::pow (G, (float) k * 0.8f + 0.8f), k + 1, k & 1 ? 0 : 1, k & 1 ? -1.0f : 1.0f); } }
    else if (s.mode == Moon) { for (int k = 1; k < 25; ++k) { const int a = k / 5, b = k % 5, i = a + b; put (k - 1, (a * T[0] + b * T[1]) * std::pow (warp, i * 0.45), std::pow (G, (float) i) * (a && b ? 0.8f : 1.0f), i, b > a ? 1 : 0, 0); } for (auto& e : out) if (e.g > 0) e.p = (float) (e.t / std::max (0.01, end) * 1.6 - 0.8) * wide; }
    else for (int c = 0; c < 2; ++c) { double t = 0, w = 1; for (int k = 0; k < 12; ++k) { t += T[(k + c) & 1] * w; w *= warp; const int d = (k + c) & 1; put (c * 12 + k, t, std::pow (G, (float) k * 0.85f + 1) * (c ? 0.8f : 1.0f), k + 1, d, d ? 0.95f : -0.95f); } }
    return end;
}

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate; N = 1; while (N < (int) (13 * sr)) N *= 2; M = N - 1; for (auto& t : tape) { t.m.assign ((size_t) N, 0); t.s.assign ((size_t) N, 0); t.marks.fill (-1); t.numMarks = 0; t.fast = t.slow = 0; t.since = 0; t.live = 1; t.phase = 0; }
        R = 1; while (R < (int) (1.5 * sr)) R *= 2; rawM.assign ((size_t) R, 0); rawS.assign ((size_t) R, 0); for (auto& l : loops) { l.m.assign ((size_t) (4.7 * sr) + 8, 0); l.s = l.m; l.on = false; }
        static const double ms[2][5] = { { 7.1, 13.1, 23.9, 41.9, 67.1 }, { 7.9, 14.3, 22.3, 44.3, 63.7 } }; for (size_t c = 0; c < 2; ++c) for (size_t k = 0; k < 5; ++k) { blur[c][k].b.assign ((size_t) (ms[c][k] * 0.001 * sr) + 1, 0); blur[c][k].p = 0; }
        for (auto& h : heads) h = Head(); w = 0; count = 0; env = 0; duck = 1; stopAt = -1; stopOff = 0; stopGain = 1; wasStop = false; mix = 0; first = true; gate = gateTo = 1; pend = false; onset = -1; inFast = inSlow = 0; inSince = 0; crushLeft = 0; held = {}; toneLo = toneHi = {}; wetEnv = 0; noise = 22222; lastMode = -1; now.store (0);
    }
    static constexpr int kEvents = 64;
    struct Event { std::atomic<int64_t> at { 0 }; std::atomic<float> size { 0 }; std::atomic<int> kind { 0 }; };   // kind 0 und 1: Band A und B, 2: Eingang
    std::array<Event, kEvents> events; std::atomic<int> numEvents { 0 }; std::atomic<int64_t> now { 0 }; std::atomic<float> inLevel { 0 }, wetLevel { 0 }, duckNow { 1 }, loopPos[2] {}; std::atomic<int> stops { 0 }; double rate() const { return sr; }

    void process (float* L, float* Rr, int n, const Settings& s, const Clock& clock, bool playing)
    {
        const int64_t w0 = w; if ((count & 31) == 0) update (s, clock, playing); count += n;
        write (L, Rr, n, s, w0); std::array<float, 32> wl {}, wr {}, xl {}, xr {}; for (auto& h : heads) if (h.g > 0.0004f || h.want > 0) read (h, n, s, w0, wl.data(), wr.data(), xl.data(), xr.data()); mark (n, w0);
        finish (L, Rr, n, s, wl.data(), wr.data(), xl.data(), xr.data()); w += n; now.store (w, std::memory_order_relaxed);
    }

private:
    struct Tape { std::vector<float> m, s; std::array<int64_t, 64> marks {}; int numMarks = 0; double fast = 0, slow = 0, since = 0, live = 1, phase = 0; float len = 1; bool wrapped = false; };
    struct Loop { std::vector<float> m, s; int L = 1, k = -1; double p = 0, v = 1; float ym = 0, ys = 0, am = 0, as = 0; int c = 0; bool on = false; };
    struct Blur { std::vector<float> b; int p = 0; };
    // Ein Lesekopf: Abstand D (Sekunden) plus Wanderung off (Samples)
    struct Head { double D = 0, T = 0, off = 0, inc = 0, oldDelay = 0, oldInc = 0; float g = 0, want = 0, pan = 0, gl = 0.7f, gr = 0.7f, sw = 1, cut = 0.5f, smear = 0, y1 = 0, y2 = 0, z1 = 0, z2 = 0, fb = 0, wob = 1; int fade = 0, fadeLen = 1, d = 0, i = 0; bool rev = false, jump = true, alike = false; int64_t passed = -1; };

    float at (const std::vector<float>& b, double x) const   // Hermite, 4 Punkte
    {
        const int64_t i = (int64_t) std::floor (x); const float f = (float) (x - (double) i), a = b[(size_t) ((i - 1) & M)], q = b[(size_t) (i & M)], c = b[(size_t) ((i + 1) & M)], e = b[(size_t) ((i + 2) & M)];
        const float c1 = 0.5f * (c - a), c2 = a - 2.5f * q + 2 * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (q - c); return ((c3 * f + c2) * f + c1) * f + q;
    }
    void splice (Head& h, double newOff, double ms, bool alike) { h.oldDelay = h.D * sr + h.off; h.oldInc = h.inc; h.off = newOff; h.fadeLen = h.fade = std::max (8, (int) (ms * 0.001 * sr)); h.alike = alike; }
    // Sucht neben "goal" die Stelle, deren Welle am besten an die jetzige passt
    double similar (const Head& h, double goal, double reach) const
    {
        const auto& b = tape[(size_t) h.d].m; const int step = std::max (1, (int) (sr / 12000)), W = (int) (0.011 * sr) / step, range = (int) (reach * sr) / step; const int64_t p0 = w - (int64_t) (h.D * sr + h.off); double best = -2; int64_t lag = 0; const int64_t g0 = w - (int64_t) (h.D * sr + goal);
        double ea = 1.0e-9; for (int k = 0; k < W; ++k) { const double a = b[(size_t) ((p0 - k * step) & M)]; ea += a * a; } if (ea < 1.0e-7) return goal;
        auto score = [&] (int64_t p1, int st, int width) { double x = 0, e = 1.0e-9; for (int k = 0; k < width; ++k) { const double a = b[(size_t) ((p0 - k * st) & M)], c = b[(size_t) ((p1 - k * st) & M)]; x += a * c; e += c * c; } return x / std::sqrt (e); };
        for (int k = -range; k <= range; ++k) { const int64_t p1 = g0 - k * step; if (p1 > w - 8) continue; const double q = score (p1, step, W); if (q > best || best < -1.5) { best = q; lag = k * step; } }
        const int64_t mid = lag; best = -1.0e9; for (int k = -step; k <= step; ++k) { const double q = score (g0 - mid - k, std::max (1, step / 2), W * 2); if (q > best) { best = q; lag = mid + k; } } return goal + (double) lag;
    }
    void event (int64_t t, float size, int kind) { const int k = numEvents.load (std::memory_order_relaxed); auto& e = events[(size_t) (k % kEvents)]; e.at.store (t, std::memory_order_relaxed); e.size.store (size, std::memory_order_relaxed); e.kind.store (kind, std::memory_order_relaxed); numEvents.store (k + 1, std::memory_order_release); }
    void addMark (int d, int64_t t) { auto& q = tape[(size_t) d]; q.marks[(size_t) (q.numMarks++ & 63)] = t; q.since = 0; }

    void update (const Settings& s, const Clock& clock, bool playing)
    {
        const bool jump = first || s.mode != lastMode; lastMode = s.mode; lay (s, clock.bpm, echoes); const double t = (double) w / sr; const float dirt = s.digi ? 0 : s.v[Dirt];
        // LAST NOTE: Nach einer Pause kommt der letzte Ton nachtraeglich aufs Band
        const double gap = cow::clamp (std::min (seconds (s, 0, clock.bpm), seconds (s, 1, clock.bpm)) * 1.2, 0.12, 0.6);
        if (s.last && pend && (double) (w - onset) > gap * sr)
        {
            const int64_t a = std::max (onset - (int64_t) (0.004 * sr), w - R + 64); for (int64_t k = a; k < w; ++k) { const float g = std::min (1.0f, (float) (k - a) / 160.0f) * (1 - gate); for (int d = 0; d < 2; ++d) if (! loops[(size_t) d].on) { tape[(size_t) d].m[(size_t) (k & M)] += rawM[(size_t) (k & (R - 1))] * g; tape[(size_t) d].s[(size_t) (k & M)] += rawS[(size_t) (k & (R - 1))] * g; } }
            for (int d = 0; d < 2; ++d) if (! loops[(size_t) d].on) { addMark (d, a); event (a, 0.8f, d); } pend = false; gate = gateTo = 1;
        }
        if (! s.last) { gateTo = 1; pend = false; }
        for (int d = 0; d < 2; ++d) { auto& l = loops[(size_t) d]; const bool want = s.loop[(size_t) d]; if (want && ! l.on) capture (d, loopSeconds (s, d, clock.bpm)); if (! want) l.on = false; loopPos[d].store (l.on ? (float) (l.p / l.L) : 0, std::memory_order_relaxed);
            // Rueckwaerts in Stuecken von einer TIME, im Takt des Songs
            auto& q = tape[(size_t) d]; q.len = (float) std::max (0.06 * sr, seconds (s, d, clock.bpm) * sr); if (playing && s.sync) { const double b = kNoteBeats[noteOf (s.v[(size_t) (d && ! s.link ? TimeB : TimeA)])], ph = (clock.beat / b - std::floor (clock.beat / b)) * q.len; double df = ph - q.phase; if (df > q.len / 2) df -= q.len; if (df < -q.len / 2) df += q.len; if (std::abs (df) > 96) q.phase = ph; } q.phase += 32; q.wrapped = q.phase >= q.len; if (q.wrapped) q.phase = std::fmod (q.phase, q.len); }
        // Letztes Echo jeder Seite laeuft zurueck aufs Band, damit es nach dem achten nicht einfach aufhoert
        const int lastA = s.mode == Sky ? 7 : s.mode == Pong ? 15 : s.mode == Moon ? 23 : 11, lastB = s.mode == Sky ? 15 : -1; feedBoth = s.mode != Sky;
        const double cutoff = s.digi ? 16000 : 11000 * std::pow (2.0, -dirt * 2.6);
        for (int k = 0; k < kEchoes; ++k)
        {
            auto& h = heads[(size_t) k]; const auto& e = echoes[(size_t) k]; h.want = e.g; if (e.g <= 0) { h.fb = 0; if (h.g < 0.0005f) { h.g = 0; h.jump = true; } continue; }
            if (jump) h.jump = true; if (h.d != e.d && h.g > 0.0005f && ! h.jump) h.jump = true; const double lfo = t * (1.1 + e.i * 0.13) + k * 1.7;
            const double drift = s.drunk ? std::sin (lfo * 1.9) * 0.45 : 0, ratio = std::pow (2.0, (e.s + drift) / 12); const float pan = std::clamp (e.p + (s.drunk ? (float) std::sin (lfo) * 0.5f * s.v[Wide] : 0.0f), -1.0f, 1.0f); h.T = e.t + (s.drunk ? std::max (-e.t * 0.3, std::sin (lfo * 0.8 + e.i * 2) * 0.022) : 0.0);
            const float glide = h.jump && h.g < 0.0005f ? 1.0f : h.jump ? 0.0f : 0.02f; h.pan += (pan - h.pan) * glide; h.gl = std::cos ((h.pan + 1) * 0.785398f); h.gr = std::sin ((h.pan + 1) * 0.785398f); h.sw = 0.7f * (1 - std::abs (h.pan)); h.smear = s.v[Smear] * std::min (1.0f, (float) e.i / 5); h.i = e.i; h.wob = 1 + 0.25f * (float) e.i; h.fb = k == lastA || k == lastB ? 1.0f : 0.0f;
            h.cut = 1 - (float) std::exp (-2 * cow::pi * std::min (cutoff * std::pow (s.digi ? 0.97 : 0.86, e.i) * (s.stoned ? std::pow (0.84, e.i) : 1.0), sr * 0.45) / sr);
            if (h.jump || (s.digi && std::abs (h.T - h.D) > (s.drunk ? 0.03 : 0.0004)))   // DIGI und Moduswechsel springen, Tape zieht die Tonhoehe mit
            {
                if (h.g < 0.0005f) { h.D = h.T; h.d = e.d; h.off = 0; h.fade = 0; h.jump = false; h.passed = -1; }
                else if (h.jump) h.want = 0; else if (h.fade == 0) { splice (h, h.off, 12, false); h.D = h.T; h.passed = -1; }
            }
            if (h.want > 0) steer (h, e.r, ratio, s);
        }
        first = false;
    }
    void steer (Head& h, bool rev, double ratio, const Settings& s)
    {
        const auto& q = tape[(size_t) h.d]; const double base = h.D * sr;
        if (rev) { const double start = std::max (8.0, base - q.len) - base; if (h.rev != rev || q.wrapped) { splice (h, start, h.rev != rev ? 12 : 8, false); h.rev = true; } h.inc = 1 + ratio; return; }
        if (h.rev) { splice (h, 0, 12, false); h.rev = false; } h.inc = std::abs (ratio - 1) < 0.0003 ? 0 : 1 - ratio;
        const double nominal = (double) w - base; int64_t next = -1; for (int k = std::max (0, q.numMarks - 64); k < q.numMarks; ++k) { const int64_t m = q.marks[(size_t) (k & 63)]; if (m > h.passed && (double) m > nominal - 48) { next = m; break; } }
        if (next >= 0 && nominal + 32 + 0.003 * sr >= (double) next) { h.passed = next; if (std::abs (h.off) > 24) splice (h, 0, 3, false); return; }          // neuer Anschlag: puenktlich von vorn
        if (h.fade > 0) return;
        const double pos = nominal - h.off, limit = s.digi ? 0.03 * sr : std::min (0.35 * sr, base * 0.7), reach = 0.012;
        if (h.inc < 0 && next >= 0 && pos + 0.02 * sr * ratio >= (double) next) { splice (h, similar (h, h.off + 0.035 * sr, 0.02), 14, true); return; }       // schneller als das Original: vor dem naechsten Anschlag im Ausklang bleiben
        if (std::abs (h.off) > limit || (h.inc == 0 && std::abs (h.off) > 40)) { const double low = std::max (12.0 - base, -reach * sr); splice (h, std::max (low, similar (h, 0, reach)), 16, true); }
    }
    void capture (int d, double secs)
    {
        auto& l = loops[(size_t) d]; auto& q = tape[(size_t) d]; l.L = std::clamp ((int) std::lround (secs * sr), 256, (int) l.m.size() - 2); const int F = std::min (480, l.L / 4);
        for (int c = 0; c < 2; ++c) { auto& to = c ? l.s : l.m; const auto& from = c ? q.s : q.m; for (int i = 0; i < l.L; ++i) to[(size_t) i] = from[(size_t) ((w - l.L + i) & M)]; for (int i = 0; i < F; ++i) { const float x = (float) i / (float) F; auto& y = to[(size_t) (l.L - F + i)]; y = y * (1 - x) + from[(size_t) ((w - l.L - F + i) & M)] * x; } }
        l.p = 0; l.v = 1; l.k = -1; l.ym = l.ys = l.am = l.as = 0; l.c = 0; l.on = true;
    }
    void write (const float* L, const float* Rr, int n, const Settings& s, int64_t w0)
    {
        const double relF = std::exp (-1 / (0.012 * sr)), attS = 1 - std::exp (-1 / (0.03 * sr)); const float xf = (float) (1 / (0.006 * sr)), eU = 1 - (float) std::exp (-1 / (0.001 * sr)), eD = 1 - (float) std::exp (-1 / (0.35 * sr)), dS = 1 - (float) std::exp (-1 / (0.018 * sr)), gS = 1 - (float) std::exp (-1 / (0.002 * sr)); float peak = 0; const double speedUp = 1 - std::exp (-1 / (0.07 * sr));
        for (int j = 0; j < n; ++j)
        {
            const float l = L[j], r = Rr[j], a = std::max (std::abs (l), std::abs (r)), mid = (l + r) * 0.5f, side = (l - r) * 0.5f; peak = std::max (peak, a); rawM[(size_t) ((w0 + j) & (R - 1))] = mid; rawS[(size_t) ((w0 + j) & (R - 1))] = side;
            env += (a - env) * (a > env ? eU : eD); duck += (1 - s.v[Duck] * std::min (1.0f, env * 4) * 0.97f - duck) * dS;
            inFast = std::max ((double) a, inFast * relF); inSlow += (inFast - inSlow) * attS; if (++inSince > 0.07 * sr && inFast > 0.02 && inFast > inSlow * 1.9) { inSince = 0; onset = w0 + j; event (onset, std::min (1.0f, 0.35f + a), 2); if (s.last) { pend = true; gateTo = 0; } }
            gate += (gateTo - gate) * gS; const float gm = mid * gate, gs = side * gate; const size_t at_ = (size_t) ((w0 + j) & M);
            for (int d = 0; d < 2; ++d)
            {
                auto& t = tape[(size_t) d]; auto& q = loops[(size_t) d]; t.live = q.on ? std::max (0.0, t.live - xf) : std::min (1.0, t.live + xf); float m = gm * (float) t.live, sd = gs * (float) t.live;
                if (q.on || t.live < 1)   // nach dem Abstellen noch kurz ausblenden
                {
                    q.v += ((s.half[(size_t) d] ? 0.5 : 1.0) - q.v) * speedUp; const int f = (int) q.p; const float h = (float) (q.p - f); const size_t a0 = (size_t) f, a1 = (size_t) (f + 1 < q.L ? f + 1 : 0); m += (q.m[a0] * (1 - h) + q.m[a1] * h) * (1 - (float) t.live); sd += (q.s[a0] * (1 - h) + q.s[a1] * h) * (1 - (float) t.live); q.am += gm; q.as += gs; ++q.c;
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
            const double t = (double) (w0 + j) / sr; wob[(size_t) j] = depth > 0 ? (std::sin (t * 4.1) * 0.0011 + std::sin (t * 39) * 0.00009 + std::sin (t * 1.3) * 0.0016) * depth : 0; stopNow[(size_t) j] = stopOff; gainNow[(size_t) j] = (float) stopGain * duck;
        }
    }
    void read (Head& h, int n, const Settings& s, int64_t w0, float* wl, float* wr, float* xl, float* xr)
    {
        auto& t = tape[(size_t) h.d]; const float gc = 1 - (float) std::exp (-1 / ((h.jump ? 0.004 : 0.02) * sr)); const double up = 0.5 / sr, down = -0.9 / sr, dc = 1 / (0.2 * sr); const float dry = 1 - h.smear * 0.75f; const bool glide = ! s.digi || s.drunk; const float lim = (float) N - 64; const bool feedA = h.fb > 0 && (feedBoth || h.d == 0) && ! loops[0].on, feedB = h.fb > 0 && (feedBoth || h.d == 1) && ! loops[1].on;
        for (int j = 0; j < n; ++j)
        {
            h.g += (h.want - h.g) * gc; if (glide) h.D += cow::clamp ((h.T - h.D) * dc, down, up); const double move = wob[(size_t) j] * h.wob + stopNow[(size_t) j]; const double x0 = (double) (w0 + j); auto place = [&] (double d) { return x0 - cow::clamp (d + move, 3.0, (double) lim); };
            double p = place (h.D * sr + h.off); float m = at (t.m, p), sd = at (t.s, p); h.off += h.inc;
            if (h.fade > 0) { const float f = (float) h.fade / (float) h.fadeLen; p = place (h.oldDelay); const float om = at (t.m, p), os = at (t.s, p), a = h.alike ? 0.5f - 0.5f * std::cos (3.14159265f * f) : std::sin (1.5707963f * f), b = h.alike ? 1 - a : std::cos (1.5707963f * f); m = m * b + om * a; sd = sd * b + os * a; h.oldDelay += h.oldInc; --h.fade; }
            m *= h.g; sd *= h.g; h.y1 += (m - h.y1) * h.cut; h.y2 += (h.y1 - h.y2) * h.cut; h.z1 += (sd - h.z1) * h.cut; h.z2 += (h.z1 - h.z2) * h.cut; const size_t q = (size_t) ((w0 + j) & M); if (feedA) { tape[0].m[q] += h.y2; tape[0].s[q] += h.z2; } if (feedB) { tape[1].m[q] += h.y2; tape[1].s[q] += h.z2; }
            const float a = h.y2 * h.gl + h.z2 * h.sw, b = h.y2 * h.gr - h.z2 * h.sw; wl[j] += a * dry; wr[j] += b * dry; xl[j] += a * h.smear; xr[j] += b * h.smear;
        }
    }
    void mark (int n, int64_t w0)   // Anschlaege auf dem Band, auch aus Loops und Rueckkopplung
    {
        const double relF = std::exp (-1 / (0.012 * sr)), attS = 1 - std::exp (-1 / (0.03 * sr)); const int64_t back = (int64_t) (0.0025 * sr);
        for (int d = 0; d < 2; ++d) { auto& q = tape[(size_t) d]; for (int j = 0; j < n; ++j) { const size_t i = (size_t) ((w0 + j) & M); const double a = std::abs (q.m[i]) + std::abs (q.s[i]); q.fast = std::max (a, q.fast * relF); q.slow += (q.fast - q.slow) * attS; if (++q.since > 0.07 * sr && q.fast > 0.008 && q.fast > q.slow * 1.9) { addMark (d, w0 + j - back); event (w0 + j, (float) std::min (1.0, 0.35 + a), d); } } }
    }
    void finish (float* L, float* Rr, int n, const Settings& s, float* wl, float* wr, float* xl, float* xr)
    {
        for (size_t c = 0; c < 2; ++c) { float* x = c ? xr : xl; for (auto& a : blur[c]) { const int len = (int) a.b.size(); for (int j = 0; j < n; ++j) { float& b = a.b[(size_t) a.p]; const float d = b, v = x[j] + d * 0.64f; b = v; x[j] = d - v * 0.64f; if (++a.p >= len) a.p = 0; } } }
        const float tw = s.digi ? 0 : s.v[Dirt], drive = 1 + tw * 2.4f, makeup = 1.25f / std::pow (drive, 0.72f), grit = s.v[Dirt], steps = std::pow (2.0f, 13 - grit * 9.5f), hold = (1 + grit * grit * 15) * (float) (sr / 48000), tone = s.v[Tone]; const bool crush = s.digi && grit > 0.02f;
        const float lo = 1 - (float) std::exp (-2 * cow::pi * std::min (tone < 0.5f ? 400 * std::pow (45.0, tone * 2.0) : 18000.0, sr * 0.45) / sr), hi = 1 - (float) std::exp (-2 * cow::pi * (tone > 0.5f ? 30 * std::pow (50.0, (tone - 0.5) * 2) : 30.0) / sr), mc = 1 - (float) std::exp (-1 / (0.02 * sr)), want = s.on ? s.v[Mix] : 0.0f; float peak = 0;
        for (int j = 0; j < n; ++j)
        {
            float l = (wl[j] + xl[j] + xr[j] * 0.3f) , r = (wr[j] + xr[j] + xl[j] * 0.3f); wetEnv += (std::max (std::abs (l), std::abs (r)) - wetEnv) * 0.001f;
            if (tw > 0.01f) { noise = noise * 1664525u + 1013904223u; const float h = ((float) (noise >> 8) / 16777216.0f - 0.5f) * 0.02f * tw * tw * std::min (0.3f, wetEnv); l = std::tanh ((l + h) * drive) * makeup; r = std::tanh ((r + h) * drive) * makeup; } else { l *= 1.25f; r *= 1.25f; }
            if (crush) { if (--crushLeft <= 0) { crushLeft += hold; held[0] = std::round (l * steps) / steps; held[1] = std::round (r * steps) / steps; } l = held[0]; r = held[1]; }
            float* x[2] = { &l, &r }; for (size_t c = 0; c < 2; ++c) { toneLo[c] += (*x[c] - toneLo[c]) * lo; toneHi[c] += (toneLo[c] - toneHi[c]) * hi; float y = toneLo[c] - toneHi[c]; const float m = std::abs (y); if (m > 0.9f) y = std::copysign (0.9f + 0.6f * std::tanh ((m - 0.9f) / 0.6f), y); *x[c] = y * gainNow[(size_t) j]; }   // weich begrenzt
            mix += (want - mix) * mc; if (std::abs (want - mix) < 1.0e-5f) mix = want; const float dg = 1 - mix * mix, wg = 1.3f * mix * (2 - mix); L[j] = L[j] * dg + l * wg; Rr[j] = Rr[j] * dg + r * wg; peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        }
        wetLevel.store (s.on ? peak : 0, std::memory_order_relaxed);
    }

    double sr = 48000; int N = 1, M = 0, R = 1, lastMode = -1; int64_t w = 0, count = 0, onset = -1; std::array<Tape, 2> tape; std::array<Loop, 2> loops; std::vector<float> rawM, rawS; std::array<std::array<Blur, 5>, 2> blur; std::array<Head, kEchoes> heads; Echoes echoes;
    std::array<double, 32> wob {}, stopNow {}; std::array<float, 32> gainNow {}; std::array<float, 2> held {}, toneLo {}, toneHi {};
    float env = 0, duck = 1, gate = 1, gateTo = 1, mix = 0, wetEnv = 0, crushLeft = 0; double inFast = 0, inSlow = 0, inSince = 0, stopAt = -1, stopOff = 0, stopGain = 1; uint32_t noise = 1; bool feedBoth = false, pend = false, first = true, wasStop = false;
};
} // namespace herd
