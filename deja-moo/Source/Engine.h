// Der Klang von DEJA-MOO. Jeder Anschlag wird aufgenommen, jedes Echo spielt ihn als Ganzes in eigener Tonhoehe ab, wie ein Sampler.
// Was ein Echo tut, steht auf einer Murmel: Tonhoehe, Zeit, Ort, Lautstaerke, Loch und Splitter. Die Murmeln liegen in einem Ring, den DEJA MOO
// neu wuerfelt, wiederholt oder mischt. Idee nach dem DEJA-VU-Regler von Mutable Instruments Marbles, kein fremder Code. Keine Grains.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "CowDsp.h"
#include "hoodsound.h"

namespace deja {

enum Knob { Timing, Spread, Notes, DejaMoo, Length, Jitter, Bias, Repeats, Tone, Wide, Mix, Glide, Rattle, Holes, kKnobs };
inline const char* const kKnobNames[kKnobs] = { "TIME", "SPREAD", "NOTES", "DEJA MOO", "LENGTH", "JITTER", "BIAS", "REPEATS", "TONE", "WIDE", "MIX", "GLIDE", "RATTLE", "HOLES" };
constexpr int kNotes = 11; inline const char* const kNoteNames[kNotes] = { "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "1/4.", "1/2" };
inline const double kNoteBeats[kNotes] = { 0.125, 1.0 / 6, 0.25, 1.0 / 3, 0.375, 0.5, 2.0 / 3, 0.75, 1, 1.5, 2 };
constexpr int kScales = 4; inline const char* const kScaleNames[kScales] = { "MINOR", "MAJOR", "PENTA", "SUS" };
enum Kind { Free, Scale, Chord, Octaves }; enum Zone { New, Same, Shuffle };
constexpr int kMarbles = 16, kEchoes = 14; constexpr double kFarthest = 16;   // Sekunden bis zum letzten Echo

struct Settings { std::array<float, kKnobs> v { 0.5f, 0.5f, 0.375f, 0.5f, 4.0f / 15, 0, 0.5f, 0.45f, 0, 0.8f, 0.5f, 0, 0, 0 }; int scale = 2; bool sync = true, on = true, keepTones = false, keepBeat = false; int hood = 0; float noise = 0; };   // hood, noise: Platine unter der Plakette
// Tonhoehe, Zeit, Ort, Lautstaerke, je 0 bis 1. q: ab welcher Stellung von HOLES sie faellt, e und f: ab wo und in wie viele Stuecke RATTLE sie zerspringen laesst.
// hole: von Hand gesetzt, -1 = HOLES entscheidet, 0 = nie ein Loch, 1 = immer
struct Marble { float a = 0.5f, b = 0.5f, c = 0.5f, d = 0.5f, q = 1, e = 1, f = 0, hole = -1; };
using Ring = std::array<Marble, kMarbles>;
struct Dice { uint32_t s = 1; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) / 16777216.0f; } Marble marble() { Marble m; m.a = next(); m.b = next(); m.c = next(); m.d = next(); extras (m); return m; }
    // Loch und Splitter haengen an den vier Grundwerten: so klingen alte Projekte und Presets gleich, und jede Murmel faellt oder zerspringt immer an derselben Stelle
    static void extras (Marble& m) { Dice d; d.s = ((uint32_t) (m.a * 65535) * 2654435761u) ^ ((uint32_t) (m.b * 65535) * 40503u) ^ ((uint32_t) (m.c * 65535) << 13) ^ (uint32_t) (m.d * 65535) ^ 0x9e3779b9u; if (d.s == 0) d.s = 1; for (int i = 0; i < 4; ++i) d.next(); m.q = d.next(); m.e = d.next(); m.f = d.next(); } };
inline bool isHole (float holes, const Marble& m) { return m.hole < -0.5f ? m.q < holes * 0.85f : m.hole > 0.5f; }
inline int bitsOf (float rattle, const Marble& m) { return m.e < rattle * 0.75f ? std::min (4, 2 + (int) (m.f * 3)) : 1; }
// Toene von t (Tonhoehe, Ort), Rhythmus von r (Zeit, Lautstaerke, Loch, Splitter)
inline Marble blend (const Marble& t, const Marble& r) { Marble m = r; m.a = t.a; m.c = t.c; return m; }

inline int noteOf (float x) { return std::clamp ((int) std::lround (x * (kNotes - 1)), 0, kNotes - 1); }
inline double seconds (const Settings& s, double bpm) { return s.sync ? std::min (4.0, kNoteBeats[noteOf (s.v[Timing])] * 60 / bpm) : 0.06 * std::pow (20.0, (double) s.v[Timing]); }
inline int lengthOf (const Settings& s) { return 1 + (int) std::lround (s.v[Length] * (kMarbles - 1)); }
inline int repeatsOf (const Settings& s) { return 1 + (int) std::lround (s.v[Repeats] * (kEchoes - 1)); }
inline float freshness (const Settings& s) { return std::clamp ((0.47f - s.v[DejaMoo]) / 0.47f, 0.0f, 1.0f); }    // Anteil neu gewuerfelter Echos
inline float shuffling (const Settings& s) { return std::clamp ((s.v[DejaMoo] - 0.53f) / 0.47f, 0.0f, 1.0f); }    // Anteil Spruenge im Muster
inline int zoneOf (const Settings& s) { return freshness (s) > 0 ? New : shuffling (s) > 0 ? Shuffle : Same; }
inline int kindOf (const Settings& s) { return std::clamp ((int) (s.v[Notes] * 4), 0, 3); }   // vier gleich breite Felder
inline double glideOf (const Settings& s, double bpm) { return s.v[Glide] < 0.01f ? 0 : s.v[Glide] * 0.9 * std::min (seconds (s, bpm) * 1.4, 0.5); }   // Sekunden von Ton zu Ton
inline float panOf (const Settings& s, const Marble& m) { return std::clamp ((m.c * 2 - 1) * 1.25f, -1.0f, 1.0f) * s.v[Wide]; }
// Halbtoene gegen das Original
inline float pitchOf (const Settings& s, const Marble& m)
{
    const float x = (m.a - 0.5f) * 2, p = std::clamp (std::copysign (std::pow (std::abs (x), 1.2f), x) * s.v[Spread] * 24 + (s.v[Bias] - 0.5f) * 24, -24.0f, 24.0f); const int k = kindOf (s); if (k < Scale) return std::abs (p) < 0.02f ? 0.0f : p;
    static const float notes[kScales][7] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 }, { 0, 3, 5, 7, 10, 10, 10 }, { 0, 2, 5, 7, 10, 10, 10 } }, chords[kScales][3] = { { 0, 3, 7 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 5, 7 } };
    const float o = std::floor (p / 12), f = p - o * 12; float best = 12; auto test = [&] (float n) { if (std::abs (f - n) < std::abs (f - best)) best = n; }; if (k == Scale) for (float n : notes[s.scale]) test (n); else if (k == Chord) for (float n : chords[s.scale]) test (n); else test (0); return std::clamp (o * 12 + best, -24.0f, 24.0f);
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
    static constexpr int kHits = 16, kVoices = 96, kShown = kEchoes * 4;
    // Fuers Bild: jeder Anschlag mit allen Echos, die er bekommen hat
    struct Shown { std::atomic<float> t { 0 }, g { 0 }, s { 0 }, p { 0 }; std::atomic<int> k { 0 }, part { 0 }, parts { 1 }; std::atomic<bool> hole { false }; };
    struct Hit { std::atomic<int64_t> at { 0 }; std::atomic<float> size { 0 }; std::atomic<int> count { 0 }; std::array<Shown, kShown> echo; };
    copycow::HoodSound hood; LowCut low;
    std::array<Hit, kHits> hits; std::atomic<int> numHits { 0 }; std::atomic<int64_t> now { 0 }; std::atomic<float> wetLevel { 0 }, inLevel { 0 }; double rate() const { return sr; }

    // Der Ring gehoert dem Klang, das Fenster darf jederzeit lesen und einzelne Murmeln tauschen
    Marble marble (int k) const { const auto& m = ring[(size_t) k]; auto f = std::memory_order_relaxed; return { m[0].load (f), m[1].load (f), m[2].load (f), m[3].load (f), m[4].load (f), m[5].load (f), m[6].load (f), m[7].load (f) }; }
    void setMarble (int k, const Marble& m) { auto& q = ring[(size_t) k]; auto f = std::memory_order_relaxed; q[0].store (m.a, f); q[1].store (m.b, f); q[2].store (m.c, f); q[3].store (m.d, f); q[4].store (m.q, f); q[5].store (m.e, f); q[6].store (m.f, f); q[7].store (m.hole, f); }
    // Neu gewuerfelt, aber behalten, was TONES oder BEAT festhaelt. Von Hand gesetzte Loecher bleiben
    static Marble fresh (const Settings& s, const Marble& old, Marble m) { if (old.hole > 0.5f) m.hole = 1; if (s.keepTones) m = blend (old, m); if (s.keepBeat) m = blend (m, old); return m; }
    Ring getRing() const { Ring r; for (int k = 0; k < kMarbles; ++k) r[(size_t) k] = marble (k); return r; }
    void setRing (const Ring& r) { home = r; for (int k = 0; k < kMarbles; ++k) setMarble (k, r[(size_t) k]); restart.store (true); }
    Ring getHome() const { return home; } void putHome (const Ring& r) { home = r; for (int k = 0; k < kMarbles; ++k) setMarble (k, r[(size_t) k]); }   // fuer UNDO: ohne von vorn anzufangen
    void keep() { home = getRing(); }        // das gerade gehoerte Muster wird das gespeicherte

    void prepare (double sampleRate)
    {
        sr = sampleRate; N = 1; while (N < (int) ((kFarthest + 5) * sr)) N *= 2; M = N - 1; mid.assign ((size_t) (N + pad), 0); side = mid; loud.assign ((size_t) (N / block), 0); wide = loud; hood.prepare (sr); low.prepare (sr); w = 0; now.store (0); sinc = &Sinc::get(); for (auto& v : voices) v.on = false; for (auto& t : takes) t = {}; take = 0; dice.s = 0x5eed1234u; next = 0; lastPitch = 0; wasPlaying = false;
        for (int k = 0; k < kMarbles; ++k) setMarble (k, home[(size_t) k]); fast = slow = peak = 0; since = 1.0e9; mix = 0; first = true; squeeze = 1; crushLeft = 0; held = {}; tone = 0;
    }

    // hoechstens 32 Samples
    void process (float* L, float* R, int n, const Settings& s, double bpm, bool playing)
    {
        if (playing && ! wasPlaying) next = 0; wasPlaying = playing; if (restart.exchange (false)) next = 0; const int64_t w0 = w; float top = 0; for (int j = 0; j < n; ++j) top = std::max ({ top, std::abs (L[j]), std::abs (R[j]) }); inLevel.store (top, std::memory_order_relaxed);
        for (int j = 0; j < n; ++j) { const size_t i = (size_t) ((w0 + j) & M); mid[i] = (L[j] + R[j]) * 0.5f; side[i] = (L[j] - R[j]) * 0.5f; const size_t b = i / block; if (i % block == 0) loud[b] = wide[b] = 0; loud[b] = std::max ({ loud[b], std::abs (mid[i]), std::abs (side[i]) }); wide[b] = std::max (wide[b], std::abs (side[i])); if (i < (size_t) pad) { mid[(size_t) N + i] = mid[i]; side[(size_t) N + i] = side[i]; } }
        listen (L, R, n, s, bpm); std::array<float, 32> wl {}, wr {}; for (auto& v : voices) if (v.on) play (v, n, w0, wl.data(), wr.data());
        hood.begin (s.on ? s.hood : 0, s.on ? s.noise : 0.0f, n); hood.wobble (wl.data(), wr.data(), n); finish (L, R, n, s, wl.data(), wr.data()); hood.finish (L, R, n); low.run (L, R, n, hood.active());   // es leiern nur die Echos
        w += n; now.store (w, std::memory_order_relaxed);
    }

private:
    static constexpr int pad = 64, block = 64;
    struct Take { int64_t at = 0, start = 0; double end = 0, fadeIn = 1, fadeOut = 1; };                                                  // eine Aufnahme: vom Anschlag bis zum naechsten
    struct Voice { bool on = false; int take = 0; int64_t at = 0; double p = 0, r = 1, from = 1, glide = 0, age = 0; float gl = 0, gr = 0, gs = 0; };

    // Anschlaege finden. Haelt ein Ton oder eine Flaeche an, wird weich in lange Stuecke geteilt
    void listen (const float* L, const float* R, int n, const Settings& s, double bpm)
    {
        const double relF = std::exp (-1 / (0.012 * sr)), attS = 1 - std::exp (-1 / (0.03 * sr)), relS = 1 - std::exp (-1 / (0.11 * sr)), relP = std::exp (-1 / (1.5 * sr)), soft = cow::clamp (seconds (s, bpm) * 2, 0.35, 1.2) * sr;
        for (int j = 0; j < n; ++j)
        {
            const double a = std::max (std::abs (L[j]), std::abs (R[j])); fast = std::max (a, fast * relF); slow += (fast - slow) * (fast > slow ? attS : relS); peak = std::max (a, peak * relP); ++since;
            if (since > 0.07 * sr && fast > 0.01 && fast > slow * 1.9) hit (w + j, false, (float) fast, s, bpm); else if (since > soft && fast > 0.01 && fast > peak * 0.4) hit (w + j, true, (float) fast, s, bpm);
        }
    }
    void hit (int64_t t, bool soft, float size, const Settings& s, double bpm)
    {
        since = 0; peak = std::max (peak * 0.5, (double) size); const double pre = (soft ? 0.03 : 0.0025) * sr; auto& last = takes[(size_t) take]; if ((double) t < last.end) { last.end = soft ? (double) t + 0.03 * sr : (double) t - pre; last.fadeOut = (soft ? 0.06 : 0.006) * sr; }
        take = (take + 1) % (int) takes.size(); auto& q = takes[(size_t) take]; q.at = t; q.start = std::max<int64_t> (0, t - (int64_t) pre); q.end = (double) t + 3.0 * sr; q.fadeIn = (soft ? 0.06 : 0.0015) * sr; q.fadeOut = 0.25 * sr; for (auto& v : voices) if (v.on && v.take == take) v.on = false;
        // Der Reihe nach Murmeln ziehen, jede wird ein Echo
        const int length = lengthOf (s), reps = repeatsOf (s); const double T = seconds (s, bpm); const float fresh = freshness (s), jump = shuffling (s); const double glide = glideOf (s, bpm); next %= length;
        const int e = numHits.load (std::memory_order_relaxed); auto& h = hits[(size_t) (e % kHits)]; int count = 0;
        for (int i = 1; i <= reps; ++i)
        {
            const int first = next; int k = first; next = (next + 1) % length; if (jump > 0 && dice.next() < jump) k = std::min (length - 1, (int) (dice.next() * (float) length)); if (fresh > 0 && dice.next() < fresh) setMarble (k, Engine::fresh (s, marble (k), dice.marble())); Marble m = marble (k);
            if (k != first && (s.keepTones || s.keepBeat)) { const Marble stay = marble (first); m = s.keepTones && s.keepBeat ? stay : s.keepBeat ? blend (m, stay) : blend (stay, m); k = first; }   // SHUFFLE mischt nur, was nicht festgehalten ist
            const bool hole = isHole (s.v[Holes], m); const int parts = hole ? 1 : bitsOf (s.v[Rattle], m);
            const float semis = pitchOf (s, m), pan = panOf (s, m), g0 = std::pow (0.07f, (float) i / ((float) reps + 1.5f)) * (0.55f + 0.55f * m.d); const double begin = std::max (0.05, i * T + (m.b * 2 - 1) * s.v[Jitter] * 0.62 * T); const float slide = glide > 0.002 ? lastPitch : semis; if (! hole) lastPitch = semis;
            for (int part = 0; part < parts; ++part)
            {
                const double when = begin + part * T / parts; if (when > kFarthest) break; const float g = hole ? 0.0f : g0 * std::pow (0.78f, (float) part), from = part ? semis : slide;
                if (! hole) { auto& v = voice(); v = {}; v.on = true; v.take = take; v.r = std::pow (2.0, semis / 12.0); v.from = std::pow (2.0, from / 12.0); v.glide = part ? 0 : glide * sr; v.p = (double) q.start; v.at = t + (int64_t) std::lround (when * sr - (double) (t - q.start) / v.from); v.gl = std::cos ((pan + 1) * 0.785398f) * g * 1.3f; v.gr = std::sin ((pan + 1) * 0.785398f) * g * 1.3f; v.gs = 0.7f * (1 - std::abs (pan)) * g * 1.3f; }
                auto& z = h.echo[(size_t) count++]; auto f = std::memory_order_relaxed; z.t.store ((float) when, f); z.g.store (g, f); z.s.store (semis, f); z.p.store (pan, f); z.k.store (k, f); z.part.store (part, f); z.parts.store (parts, f); z.hole.store (hole, f);
            }
        }
        h.at.store (t, std::memory_order_relaxed); h.size.store (std::clamp (0.45f + size, 0.5f, 1.0f), std::memory_order_relaxed); h.count.store (count, std::memory_order_relaxed); numHits.store (e + 1, std::memory_order_release);
    }
    Voice& voice()   // freie Stimme, sonst die aelteste, die schon am leisesten ist
    {
        Voice* best = nullptr; double least = 1.0e9; for (auto& v : voices) { if (! v.on) return v; const double x = (double) (v.gl + v.gr) * (v.age > 0 ? 1.0 / (1 + v.age / sr * 4) : 3.0); if (x < least) { least = x; best = &v; } } return *best;
    }
    void play (Voice& v, int n, int64_t w0, float* l, float* r)
    {
        if (v.at >= w0 + n) return; const auto& q = takes[(size_t) v.take]; const int set = Sinc::pick (std::max (v.r, v.from)); const double longest = 2.8 * sr;
        // Was liegt dort auf dem Band? Stille wird nicht gerechnet, die Seite nur, wenn es eine gibt
        float most = 0, sides = 0; { const int64_t a = ((int64_t) std::floor (v.p) - Sinc::half) & M; const int len = (int) (std::max (v.r, v.from) * n) + Sinc::taps + 2; for (int64_t b = a / block; b <= (a + len) / block; ++b) { const size_t i = (size_t) (b & (N / block - 1)); most = std::max (most, loud[i]); sides = std::max (sides, wide[i]); } } const bool quiet = most < 1.0e-7f, mono = sides == 0;
        for (int j = (int) std::max<int64_t> (0, v.at - w0); j < n; ++j)
        {
            const double x = std::min ({ 1.0, v.age / q.fadeIn, (q.end - v.p) / q.fadeOut, ((double) (w0 + j) - 26 - v.p) / (0.01 * sr), (longest - v.age) / (0.5 * sr) }); if (x <= 0 && v.age > 0) { v.on = false; return; }
            const float a = (float) (x >= 1 ? 1.0 : x * x * (3 - 2 * x)); const int64_t i = (int64_t) std::floor (v.p); alignas (32) float c[Sinc::taps]; float m = 0, d = 0; const double part = v.p - (double) i; const size_t at = (size_t) ((i - (Sinc::half - 1)) & M);
            if (quiet) {} else if (part < 1.0e-7 && set == 0) { m = mid[(size_t) (i & M)]; d = side[(size_t) (i & M)]; } else { sinc->row (set, part, c); m = Sinc::dot (mid.data() + at, c); if (! mono) d = Sinc::dot (side.data() + at, c); }
            l[j] += (m * v.gl + d * v.gs) * a; r[j] += (m * v.gr - d * v.gs) * a; v.p += v.glide > 1 && v.age < v.glide ? v.from + (v.r - v.from) * v.age / v.glide : v.r; ++v.age;
        }
    }
    void finish (float* L, float* R, int n, const Settings& s, float* l, float* r)
    {
        const float mc = 1 - (float) std::exp (-1 / (0.02 * sr)), want = s.on ? s.v[Mix] : 0.0f, att = 1 - (float) std::exp (-1 / (0.0004 * sr)), rel = 1 - (float) std::exp (-1 / (0.12 * sr)); float top = 0; if (first) { tone = s.v[Tone]; first = false; }
        for (int j = 0; j < n; ++j)
        {
            tone += (s.v[Tone] - tone) * mc; if (std::abs (tone - s.v[Tone]) < 1.0e-5f) tone = s.v[Tone];
            // Begrenzer regelt die Lautstaerke, statt zu zerren
            const float a = std::max (std::abs (l[j]), std::abs (r[j])), goal = a > 0.8f ? (0.8f + 0.35f * std::tanh ((a - 0.8f) / 0.9f)) / a : 1.0f; squeeze += (goal - squeeze) * (goal < squeeze ? att : rel); l[j] *= squeeze; r[j] *= squeeze;
            if (tone > 0.001f)   // erst weniger Bits, dann auch weniger Samples
            {
                const float steps = std::pow (2.0f, 15 - tone * 11.5f), hold = std::max (1.0f, (1 + tone * tone * 20) * (float) (sr / 48000)), k = std::min (1.0f, tone * 25);
                if (--crushLeft <= 0) { crushLeft += hold; held[0] = std::round (l[j] * steps) / steps; held[1] = std::round (r[j] * steps) / steps; } l[j] += (held[0] - l[j]) * k; r[j] += (held[1] - r[j]) * k;
            }
            mix += (want - mix) * mc; if (std::abs (want - mix) < 1.0e-5f) mix = want; const float dry = 1 - mix * mix, wet = 1.3f * mix * (2 - mix); L[j] = L[j] * dry + l[j] * wet; R[j] = R[j] * dry + r[j] * wet; top = std::max (top, std::max (std::abs (l[j]), std::abs (r[j])));
        }
        wetLevel.store (s.on ? top : 0, std::memory_order_relaxed);
    }

    double sr = 48000; int N = 1, M = 0; int64_t w = 0; std::vector<float> mid, side, loud, wide; const Sinc* sinc = nullptr; std::array<Take, 256> takes; std::array<Voice, kVoices> voices; int take = 0, next = 0;
    std::array<std::array<std::atomic<float>, 8>, kMarbles> ring {}; Ring home; std::atomic<bool> restart { false }; Dice dice; float lastPitch = 0; double fast = 0, slow = 0, peak = 0, since = 0; bool wasPlaying = false, first = true;
    float mix = 0, tone = 0, squeeze = 1, crushLeft = 0; std::array<float, 2> held {};
};
} // namespace deja
