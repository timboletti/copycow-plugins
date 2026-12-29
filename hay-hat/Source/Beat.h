// Der Sequencer: aus Muster und Reglern werden Schlaege. Dieselbe Rechnung fuer Ton, Bild und DRAG MIDI, ohne JUCE.
#pragma once
#include <functional>
#include "Engine.h"

namespace hay
{
constexpr int kSteps = 16;
struct Cell { float v = 0; int n = 1; float dec = 1; bool operator== (const Cell& o) const { return v == o.v && n == o.n && dec == o.dec; } };   // Lautstaerke 0 = aus, n = Roll, dec = Laenge
struct Pattern { std::array<std::array<Cell, kSteps>, 2> c {}; bool operator== (const Pattern& o) const { return c == o.c; } };
constexpr float kSoft = .4f, kNormal = .72f, kAccent = 1;
inline Cell cellOf (char k) { if (k == 'x') return { kNormal, 1, 1 }; if (k == 'X') return { kAccent, 1, 1 }; if (k == 'o') return { kSoft, 1, 1 }; if (k >= '2' && k <= '4') return { kNormal, k - '0', 1 }; return {}; }

inline const char* const kFills[] = { "ROLL", "TRIPLETS", "OPEN UP", "BREAK", "STUTTER" }; constexpr int kEvery[] = { 0, 8, 4, 2, 1 };
struct Rate { int steps; const char* name; }; inline const Rate kRates[] = { { 3, "3 STEPS" }, { 4, "1 BEAT" }, { 8, "2 BEATS" }, { 16, "1 BAR" }, { 32, "2 BARS" }, { 64, "4 BARS" }, { 128, "8 BARS" } };
inline const char* const kShapes[] = { "SINE", "SAW UP", "SAW DOWN", "SQUARE", "RANDOM", "DRIFT" };

struct Groove { double swing = 0, human = 0, graze = 0, drunk = 0, stoned = 0, spaced = 0; int rate = 5, shape = 0, fill = 0, every = 0, openType = 0, grazeOn = 1; bool choke = false, held = false; };
struct Event { int h = 0; double p = 0; float v = 0, tune = 0, dec = 1, pan = 0, mv = 0; double lf = 0; bool acc = false, echo = false; };   // p: Platz in Sechzehnteln ab Taktanfang

inline double hash (int64_t a, int b, int c, int d) { uint32_t h = (uint32_t) (a + 11) * 374761393u ^ (uint32_t) (b + 7) * 668265263u ^ (uint32_t) (c + 3) * 2246822519u ^ (uint32_t) (d + 1) * 3266489917u; h = (h ^ (h >> 15)) * 2246822519u; h = (h ^ (h >> 13)) * 3266489917u; return (double) (h ^ (h >> 16)) / 4294967296.0; }
inline double lfoAt (const Groove& g, double step) { return lfo (g.shape, step / kRates[g.rate].steps); }
inline bool filling (const Groove& g, int64_t bar, int s) { const int e = kEvery[g.every]; return g.held || (e && ((bar + 1) % e + e) % e == 0 && s >= 8); }

struct Events
{
    static constexpr int kMax = 96; std::array<Event, kMax> e; int n = 0; void add (const Event& x) { if (n < kMax) e[(size_t) n++] = x; } const Event* begin() const { return e.data(); } const Event* end() const { return e.data() + n; }
};
// Frueher als eine halbe Schrittlaenge kommt nie etwas, darauf verlaesst sich der Prozessor
constexpr double kEarly = .5;
inline void events (const Pattern& P, const Groove& v, int64_t bar, int s, Events& res)
{
    Events out; const int q = s % 8; bool straight = false; auto add = [&out] (int h, float vel, int r, double at) { for (int j = 0; j < r; ++j) { Event e; e.h = h; e.p = at + (double) j / r; e.v = vel * (r > 1 ? .62f + .38f * (float) (j + 1) / (float) r : 1.0f); e.acc = vel > .95f && j == 0; out.add (e); } };
    auto cell = [&] (int i) { for (int h = 0; h < 2; ++h) { const auto& c = P.c[(size_t) h][(size_t) i]; if (c.v <= 0 || (h && P.c[0][(size_t) i].v > 0 && v.choke && v.openType != kRide)) continue; const int from = out.n; add (h, c.v, c.n, s); for (int j = from; j < out.n; ++j) out.e[(size_t) j].dec = c.dec; } };
    if (filling (v, bar, s)) switch (v.fill)
    {
        case 0: { static const int r[8] = { 1, 1, 1, 2, 2, 2, 3, 4 }; add (Closed, .5f + (float) q * .07f, r[q], s); break; }
        case 1: straight = true; for (int k = 0; k < 6; ++k) { const double at = s - q + k * 4.0 / 3; if ((int) std::floor (at + 1e-6) == s) add (k % 3 == 2 ? Open : Closed, k % 3 ? .72f : 1.0f, 1, at); } break;
        case 2: add (q % 2 ? Closed : Open, q % 2 ? .55f : .7f + (float) q * .05f, 1, s); break;
        case 3: if (q == 5) add (Closed, .8f, 1, s); if (q == 6) add (Closed, .8f, 2, s); if (q == 7) add (Open, 1, 1, s); break;
        default: cell (8 + q % 3); if (q % 3 == 0 && out.n == 0) add (Closed, 1, 1, s);
    }
    else cell (s);
    // DRUNK, STONED und SPACED OUT wandern ueber mehrere Takte, absichtlich in krummen Laengen, damit sich nichts sofort wiederholt
    const double z = (double) bar * 16 + s; res.n = 0;
    for (int i = 0; i < out.n; ++i)
    {
        Event e = out.e[(size_t) i]; auto r = [&] (int k) { return hash (bar, s, e.h * 8 + i, k); };
        if (v.graze > .01 && v.grazeOn != (e.h ? 0 : 2)) { e.mv = (float) (lfoAt (v, (double) bar * 16 + e.p) * v.graze * (e.h ? -1 : 1)); e.dec *= std::pow (e.h ? 2.4f : 2.8f, e.mv); }
        if (! straight && s % 2) e.p = s + v.swing * .36 + (e.p - s) * (1 - v.swing * .36); e.p += (r (1) - .5) * .16 * v.human; e.v *= (float) (1 - r (2) * .45 * v.human);
        if (v.drunk > 0) { const double a = v.drunk * 1.5; e.p += a * (.09 * std::sin (z * 2.1) + .08 * std::sin (z * .37) + (r (3) - .5) * .1); e.v *= (float) (1 - std::min (.7, a * .4) * (.5 * r (4) + .25 + .25 * std::sin (z * .53))); e.tune += (float) (a * (1.5 * std::sin (z * .29) + (r (5) - .5) * 2)); e.mv += (float) (a * .25 * std::sin (z * .21)); }
        if (v.stoned > 0) { const double a = v.stoned * 1.4; if (r (6) < .15 * a && ! e.acc) continue; const double w = std::sin (z * .1122), u = std::sin (z * .0731 + 1); e.p += a * (.13 + .045 * (s % 4) + .06 * w); e.dec *= (float) (1 + a * (.5 + .3 * u)); e.tune -= (float) (a * (3 - 1.8 * w)); e.mv += (float) (a * .4 * u); e.v *= (float) (1 - .08 * a); }
        res.add (e);
        if (v.spaced > .01 && (! e.h || e.acc)) for (int k = 1; k < 5; ++k)
        {
            const double x = e.v * std::min (1.0, v.spaced * 2.2) * std::pow (.38 + .37 * v.spaced, k); if (x <= .05) continue; Event c = e; c.echo = true; c.p = e.p + 3 * k; c.v = (float) x; c.dec = e.dec * .7f; c.pan = (float) (std::sin (z * .157 + k * 2.5) * std::min (1.0, v.spaced * 1.6)); c.mv = (float) std::max (-1.0, std::min (1.0, e.mv + v.spaced * .8 * std::sin (z * .0982 + k))); c.tune = e.tune + (float) (k * (1.5 + 1.1 * std::sin (z * .0817))); res.add (c);
        }
    }
    for (int i = 0; i < res.n; ++i) { auto& e = res.e[(size_t) i]; e.lf = ((double) bar * 16 + e.p) / kRates[v.rate].steps; }
}

//==============================================================================
// Runs, erst offen, dann zu: Gewicht je Schritt, wer zuerst kommt, wenn BUSY steigt | Accents | leise | Roll-Neigung | Bewegung im DECAY
struct Run { const char* name; const char* hint; float w[kSteps]; std::function<bool (int)> accent, soft; float roll; std::function<float (int)> move; };
constexpr int kRuns = 5;
inline const Run& runOf (int h, int i)
{
    static const Run r[2][kRuns] = { {
        { "OFFBEAT", "BETWEEN KICKS", { .1f, .1f, 1, .35f, .1f, .1f, 1, .5f, .1f, .1f, 1, .35f, .1f, .2f, 1, .5f }, [] (int s) { return s % 4 == 2; }, [] (int s) { return s % 4 != 2; }, .12f, [] (int s) { return s % 4 == 2 ? 1.0f : .6f; } },
        { "PUSH", "AHEAD OF BEAT", { .15f, .1f, .3f, .95f, .1f, .15f, 1, .2f, .15f, .1f, .6f, 1, .1f, .2f, .95f, .2f }, [] (int s) { return s == 6 || s == 14; }, [] (int s) { return s % 4 == 1; }, .15f, [] (int s) { return s == 14 ? 1.5f : .9f; } },
        { "LAZY", "FEW AND LONG", { .1f, .05f, .45f, .1f, .1f, .05f, .55f, .2f, .1f, .05f, 1, .15f, .1f, .2f, .75f, .4f }, [] (int s) { return s == 10; }, [] (int s) { return s % 2 == 1; }, .1f, [] (int s) { return s == 10 ? 1.7f : .9f; } },
        { "DRIVE", "DENSE", { .35f, .2f, 1, .45f, .3f, .2f, 1, .45f, .35f, .2f, 1, .45f, .3f, .25f, 1, .6f }, [] (int s) { return s % 8 == 6; }, [] (int s) { return s % 2 || s % 4 == 0; }, .3f, [] (int s) { return s % 4 == 2 ? .8f : .5f; } },
        { "ANSWER", "LATE REPLY", { .1f, .05f, .25f, .1f, .1f, .05f, .6f, .1f, .15f, .1f, 1, .3f, .7f, .45f, .5f, .95f }, [] (int s) { return s == 10 || s == 15; }, [] (int s) { return s == 13; }, .35f, [] (int s) { return s == 15 ? 1.6f : .8f; } } }, {
        { "JACK", "STRAIGHT 16THS", { .95f, .5f, .8f, .7f, .95f, .45f, .8f, .8f, .95f, .5f, .8f, .7f, .95f, .6f, .8f, .9f }, [] (int s) { return s % 4 == 2 || s == 7; }, [] (int s) { return s % 2 == 1; }, .3f, [] (int s) { return s % 4 == 3 ? 1.7f : 1.0f; } },
        { "ROLLER", "WITH ROLLS", { 1, .8f, .9f, .85f, .95f, .8f, .9f, .85f, 1, .8f, .9f, .85f, .95f, .8f, .9f, .9f }, [] (int s) { return s % 3 == 0 && s < 15; }, [] (int s) { return s % 3 == 1; }, .25f, [] (int s) { const float a = std::sin ((float) s / 16 * 6.283f); return 1 + .9f * a * a; } },
        { "SKIP", "WITH GAPS", { .95f, .2f, .75f, .85f, .15f, .6f, .9f, .8f, .3f, .85f, .8f, .55f, .15f, .7f, .9f, .85f }, [] (int s) { return s == 3 || s == 6 || s == 14; }, [] (int s) { return s % 4 == 1 || s == 11; }, .5f, [] (int s) { return s % 5 == 3 ? 1.8f : .9f; } },
        { "TRAP", "FAST ROLLS", { 1, .1f, .9f, .2f, 1, .1f, .9f, .3f, 1, .15f, .9f, .3f, 1, .3f, .9f, .5f }, [] (int s) { return s % 8 == 0; }, [] (int s) { return s % 2 == 1; }, 1.1f, [] (int) { return .85f; } },
        { "THREES", "IN THREES", { 1, .35f, .7f, .95f, .35f, .7f, .95f, .35f, .7f, .95f, .35f, .7f, .95f, .5f, .9f, .6f }, [] (int s) { return s % 3 == 0 && s < 13; }, [] (int s) { return s % 3 == 2; }, .35f, [] (int s) { return s % 3 == 0 ? 1.6f : .8f; } } } };
    return r[h][i];
}
// Gleicher Wurf (seed) bei jeder Drehung an BUSY, darum kommen Schlaege nur dazu oder gehen weg
inline std::array<Cell, kSteps> runCells (int h, int style, float busy, int seed)
{
    const auto& R = runOf (h, style); auto r = [&] (int s, int k) { return (float) hash (seed, s, style + h * 8, k); }; const float need = 1.05f - busy * .95f; std::array<Cell, kSteps> out {}; bool any = false; int best = 0;
    for (int s = 0; s < kSteps; ++s)
    {
        if (R.w[s] > R.w[best]) best = s; if (R.w[s] + (r (s, 0) - .5f) * .4f < need) continue; int l = R.accent (s) ? 2 : R.soft (s) ? 3 : 1; if (r (s, 1) < .14f) l = l == 3 ? 1 : 3;
        const float p = R.roll * busy * busy * (s % 4 == 3 ? .55f : s > 12 ? .4f : .1f); const int n = r (s, 2) < p ? (r (s, 3) < .6f ? 2 : r (s, 3) < .85f ? 3 : 4) : 1; if (n > 1 && l == 3) l = 1;
        out[(size_t) s] = { (l == 2 ? kAccent : l == 1 ? kNormal : kSoft) * (.92f + .08f * r (s, 5)), n, R.move (s) * (.85f + .3f * r (s, 4)) }; any = true;
    }
    if (! any) out[(size_t) best] = { kAccent, 1, 1 }; return out;
}
} // namespace hay
