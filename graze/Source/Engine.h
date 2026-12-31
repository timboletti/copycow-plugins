// GRAZE: Pattern-Logik ohne JUCE. Rein rechnerisch, keine Speicheranforderung.
// Weide aus 8 x 8 Feldern, in jeder Ecke ein Genre. Je weiter unten, desto voller, nach rechts gebrochener.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "PresetData.h"

namespace graze {

// Reihenfolge und Noten wie die elf Fader der TR-8S: BD SD LT MT HT RS HC CH OH CC RC
constexpr int kLanes = 11, kSteps = 16, kPads = 8, kCrash = 9;
inline constexpr const char* kLaneNames[kLanes] = { "KICK", "SNARE", "LO TOM", "MID TOM", "HI TOM", "RIM", "CLAP", "CL HAT", "OP HAT", "CRASH", "RIDE" };
inline constexpr int kLaneNotes[kLanes] = { 36, 38, 43, 47, 50, 37, 39, 42, 46, 49, 51 };

inline float clamp01 (float v) { return std::min (1.0f, std::max (0.0f, v)); }
inline int roundInt (float v) { return (int) std::floor (v + 0.5f); }
inline int wrap (int64_t v, int n) { return (int) (((v % n) + n) % n); }

struct Settings
{
    float density[kLanes] {}, chaos = 0, swing = 0, roam = 0, human = 0, range = 0.4f, speed = 0.6f;   // chaos, roam, human: nur noch fuer Projekte bis 2.3
    float tipsy = 0, stoned = 0, spaced = 0;   // GROOVE: die Regler DRUNK, STONED, SPACED OUT. Nur wie gespielt wird
    float sway = 0, leap = 0;               // COW WALK: wie sehr sie torkelt, wie oft sie auf ein fernes Feld springt
    int loop = 0, steps = 16;
    int corner[4] = { 0, 7, 1, 6 };     // Genre oben links, oben rechts, unten links, unten rechts
    float x = 0, y = 1;                 // Ausgangspunkt der Kuh
    bool drunk = false, euclid = false, fill = false, on = true;
    bool lane[kLanes] = { true, true, true, true, true, true, true, true, true, true, true };
    int shift[kLanes] {};               // SHIFT: Versatz je Spur in Schritten, + = spaeter
    int8_t lock[kLanes][kSteps] {};     // 0 automatisch, 1 fest an, 2 fest aus
    float level[kLanes] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };   // LEVEL, Mitte = 1
    bool barwise = false;               // STEPS wird gerade moduliert: das Pattern beginnt in jedem Takt neu
};

// Welcher Schritt, welche Runde ist das 16tel g?
inline int stepOf (const Settings& s, int64_t g, int length) { return wrap (s.barwise ? wrap (g, 16) : g, length); }
inline int64_t roundOf (const Settings& s, int64_t g) { return (int64_t) std::floor ((double) g / (s.barwise ? 16 : s.steps)); }

struct Pos { float x = 0, y = 0; };
struct Cell { float v = 0; bool hit = false; };
struct Hit { bool on = false; float velocity = 0; double delayPpq = 0, delaySeconds = 0; bool again = false, gone = false, echo = false; };   // again: stolpert, gone: vergessen

// Fester Zufall je Songposition: gleicher Songabschnitt klingt immer gleich
inline float rnd (int64_t a, int b, int c)
{
    uint64_t h = (uint64_t) a * 0x9E3779B97F4A7C15ull ^ ((uint64_t) (b + 1) * 0xC2B2AE3D27D4EB4Full) ^ ((uint64_t) (c + 7) * 0x165667B19E3779F9ull);
    h ^= h >> 30; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 27; h *= 0x94D049BB133111EBull; h ^= h >> 31;
    return (float) ((h >> 40) / 16777216.0);
}
// Zufall fuer die Felder, Bit fuer Bit wie in design/make_presets.js
inline double dice (int a, int b, int c)
{
    uint32_t h = (uint32_t) (a + 11) * 374761393u ^ (uint32_t) (b + 7) * 668265263u ^ (uint32_t) (c + 3) * 1274126177u;
    h = (h ^ (h >> 13)) * 1274126177u; h = (h ^ (h >> 15)) * 2246822519u; return (h ^ (h >> 16)) / 4294967296.0;
}

//==============================================================================
struct Pad
{
    int corner[4] = { -1, -1, -1, -1 }, i = -1, j = -1;
    double v[kLanes][kSteps] {};

    // Felder 0-2 und 5-7 gehoeren ganz einer Ecke, 3 und 4 sind Grenzland: dort bringt jede Spur ihr eigenes Genre mit
    static double own (int t) { return std::max (0.0, std::min (1.0, (t - 2) / 3.0)); }
    static int from (int i, int j, int lane) { return (dice (lane, 91, i * 8 + j) < own (i) ? 1 : 0) + (dice (lane, 57, i * 8 + j) < own (j) ? 2 : 0); }

    void make (const int (&c)[4], int pi, int pj)
    {
        if (pi == i && pj == j && std::equal (c, c + 4, corner)) return;
        i = pi; j = pj; std::copy (c, c + 4, corner); const double x = i / 7.0;
        for (int l = 0; l < kLanes; ++l)
        {
            const auto& d = kGenreData[corner[from (i, j, l)]][l]; bool used = false; for (int t = 0; t < kSteps; ++t) used = used || d[0][t] != '0' || d[1][t] != '0';
            for (int t = 0; t < kSteps; ++t)
            {
                const double s = d[0][t] - '0', k = d[1][t] - '0'; double w = s == k ? s : dice (l, t, 400 + i) * 0.5 + 0.25 < x ? k : s;
                if (w < 8.5) w = std::max (0.0, w > 0 ? w + (dice (i * 8 + j, l, t) - 0.5) * 2.4 : used && dice (i * 8 + j, l, t + 50) > 0.93 ? 3.4 + x : 0.0);
                v[l][t] = w;
            }
        }
        // Zwei Schritte je Feld werden zur eigenen Betonung, damit auch die sparsamen Felder oben verschieden sind
        uint8_t list[kLanes * kSteps]; int n = 0; for (int l = 0; l < kLanes; ++l) for (int t = 0; t < kSteps; ++t) if (v[l][t] > 2.6 && v[l][t] < 8.5) list[n++] = (uint8_t) (l * 16 + t);
        for (int k = 0; k < 2 && n; ++k) { const int q = list[(int) (dice (i, j, 700 + k) * n)]; v[q / 16][q % 16] = 8.7; }
    }
    void make (const Settings& s, Pos p) { make (s.corner, padIndex (p.x), padIndex (p.y)); }
    static int padIndex (float v) { return std::min (kPads - 1, std::max (0, (int) (v * (float) kPads))); }
};
inline double limit (int row, double density) { return 8.6 - row / 7.0 * 4.2 - (density - 0.5) * 11.0; }   // je tiefer die Kuh steht, desto mehr waechst

//==============================================================================
// WANDER: RANGE = wie weit, SPEED = wie schnell, SWAY = wie torkelig, LOOP = nach so vielen Takten wieder zu Hause
constexpr int kLoopBars[6] = { 0, 1, 2, 4, 8, 16 };
inline double wanderRate (const Settings& s) { return 0.02 * std::pow (40.0, (double) s.speed); }   // Phase je Viertel

// Mit LOOP geht die Kuh hin und denselben Weg zurueck, der Beat wiederholt sich also
inline double loopPpq (const Settings& s, double ppq)
{
    const double len = kLoopBars[s.loop] * 4.0; if (len <= 0) return ppq;
    const double t = ppq - std::floor (ppq / len) * len; return std::min (t, len - t);
}

inline Pos cowAt (const Settings& s, double phase)
{
    if (! s.drunk) return { s.x, s.y };
    const double r = s.range * 0.6, wobble = 0.9 * std::max (s.roam, s.sway);
    // startet immer genau am Ausgangspunkt
    const double fx = std::sin (phase * 0.7) + 0.4 * std::sin (phase * 1.7) + wobble * (0.6 * std::sin (phase * 5.3) + 0.4 * std::sin (phase * 11.9));
    const double fy = std::sin (phase * 0.9) + 0.4 * std::sin (phase * 1.3) + wobble * (0.6 * std::sin (phase * 4.7) + 0.4 * std::sin (phase * 13.1));
    return { clamp01 ((float) (s.x + r * fx)), clamp01 ((float) (s.y + r * fy)) };
}

//==============================================================================
// EUCLID: nach rechts verdrehen sich die Spuren, nach unten werden sie verschieden lang
inline int laneLength (const Settings& s, Pos p, int lane)
{
    static constexpr float shorter[kLanes] = { 0, 0, 3, 4, 5, 2, 0, 1, 3, 0, 5 };
    return s.euclid ? std::max (3, s.steps - roundInt (shorter[lane] * p.y)) : s.steps;
}
inline int euclidHits (const Settings& s, Pos p, int lane)
{
    static constexpr double much[kLanes] = { 0.9, 0.5, 0.5, 0.5, 0.5, 1, 0.4, 2, 0.9, 0.25, 1.6 };
    const double d = clamp01 (s.density[lane] + (s.fill ? 0.2f : 0.0f)); const int n = laneLength (s, p, lane);
    return std::min (n, (int) std::floor (d * d * n * much[lane] + 0.5));
}

// loop = wievielter Durchlauf, bestimmt den Zufall fuer CHAOS
inline Cell cellAt (const Settings& s, const Pad& pad, Pos p, int lane, int step, int64_t loop)
{
    const int lock = s.lock[lane][step];
    const float z = rnd (loop, lane, step) * 2.0f - 1.0f;
    if (s.euclid)
    {
        static constexpr float turn[kLanes] = { 0, 8, 11, 9, 7, 3, 4, 0, 2, 0, 6 };
        const int n = laneLength (s, p, lane), k = euclidHits (s, p, lane), i = wrap (step - s.shift[lane] - roundInt (turn[lane] * p.x), n);
        bool hit = (i * k) % n < k;
        const float v = hit ? (i ? 5.5f : 8.5f) : 2.0f;
        if (std::abs (z) > 1.0f - s.chaos * 0.6f) hit = ! hit;
        if (lock == 1) return { 8.0f, step < n };
        return { v, lock != 2 && hit && step < n };
    }
    const int source = s.shift[lane] != 0 && step < s.steps ? wrap (step - s.shift[lane], s.steps) : step;   // feste Schritte bleiben stehen
    const double v = pad.v[lane][source] + (double) z * s.chaos * 5.0;
    if (lock == 1) return { (float) std::max (v, 7.0), true };
    if (lock == 2) return { (float) v, false };
    const double d = std::round (clamp01 (s.density[lane] + (s.fill && s.density[lane] > 0.03f ? 0.25f : 0.0f)) * 1.0e4) / 1.0e4;
    return { (float) v, d > 0.03 && v > 0.6 && v >= limit (pad.j, d) - 1.0e-9 };
}

// Die Crash kommt nur alle vier Durchlaeufe, ausser sie ist festgehalten oder gleichmaessig verteilt
inline bool crashRests (const Settings& s, int step, int64_t loop) { return ! s.euclid && s.lock[kCrash][step] != 1 && wrap (loop, 4) != 0; }

// Was spielt Spur "lane" auf dem 16tel "g" (gezaehlt ab Songanfang)?
inline Hit hitAt (const Settings& s, const Pad& pad, Pos p, int lane, int64_t g)
{
    Hit h;
    if (! s.on || ! s.lane[lane]) return h;
    const int n = laneLength (s, p, lane), step = stepOf (s, g, n);
    const int64_t loop = roundOf (s, g);
    const auto c = cellAt (s, pad, p, lane, step, loop); const int lock = s.lock[lane][step]; const bool one = lane == 0 && step == 0;
    if (! c.hit || (lane == kCrash && crashRests (s, step, loop)))
    {
        // SPACED OUT: Echo drei und sechs Schritte spaeter, nur wo sonst nichts ist. Kick und Crash haben keins
        if (s.spaced <= 0 || lock == 2 || lane == 0 || lane == kCrash) return h;
        for (int back : { 3, 6 })
        {
            const int64_t q = g - back;
            if (! cellAt (s, pad, p, lane, stepOf (s, q, n), roundOf (s, q)).hit || rnd (g, lane, 310 + back) >= s.spaced * (back == 3 ? 0.55f : 0.35f)) continue;
            h.on = h.echo = true; h.velocity = back == 3 ? 0.5f : 0.3f; h.delayPpq = wrap (g, 2) == 1 ? s.swing * 0.125 : 0.0; h.delaySeconds = 0.006; return h;
        }
        return h;
    }
    // STONED vergisst Schlaege, in jeder Runde andere. Die Kick auf der Eins und feste Schritte nie
    if (s.stoned > 0 && lock != 1 && ! one && rnd (g, lane, 301) < s.stoned * (lane == 0 ? 0.22f : 0.42f)) { h.gone = true; return h; }
    h.on = true;
    h.velocity = std::min (1.0f, std::max (0.25f, c.v / 9.0f)) * (1.0f - rnd (g, lane, 101) * s.human * 0.4f);
    h.delayPpq = wrap (g, 2) == 1 ? s.swing * 0.125 : 0.0;
    h.delaySeconds = rnd (g, lane, 202) * s.human * 0.022;
    if (s.tipsy > 0 || s.stoned > 0)
    {
        // DRUNK torkelt um den Schlag herum und stolpert, STONED schleppt hinterher
        const double ms = s.tipsy * ((rnd (g, lane, 302) - 0.5) * 62 + std::sin ((double) wrap (g, 4096) * 0.55) * 16) + s.stoned * (lane == 0 ? 14.0 : 24.0 + 22.0 * rnd (g, lane, 303));
        h.delaySeconds += ms * (one ? 0.0003 : 0.001); h.velocity *= 1.0f - 0.12f * s.stoned * rnd (g, lane, 304); h.again = lane != kCrash && rnd (g, lane, 305) < s.tipsy * 0.22f;
    }
    return h;
}

// Wie weit neben dem Raster, in Vierteln. Nie frueher als knapp ein 16tel
inline double offGrid (const Hit& h, double bpm) { return std::max (-0.24, h.delayPpq + h.delaySeconds * bpm / 60.0); }

// Die Kuh laeuft fliessend, der Beat wechselt erst auf dem naechsten Schlag
struct Stepper
{
    Pos held; Pad pad; bool fresh = true, away = false;   // away: gerade auf ein fernes Feld gesprungen
    void restart() { fresh = true; }
    // LEAP: ab und zu fuer einen Schlag auf ein weit entferntes Feld, nie auf der Eins
    void jump (const Settings& s, int64_t g)
    {
        const auto q = (int64_t) std::floor ((double) g / 4.0); away = false; if (s.leap <= 0 || s.euclid || wrap (q, 4) == 0 || rnd (q, 5, 77) >= s.leap * 0.28f) return; away = true;
        held = { ((float) ((Pad::padIndex (held.x) + 3 + (int) (rnd (q, 6, 78) * 3)) % kPads) + 0.5f) / kPads, ((float) ((Pad::padIndex (held.y) + 2 + (int) (rnd (q, 7, 79) * 4)) % kPads) + 0.5f) / kPads };
    }
    void step (const Settings& s, Pos now, int64_t g) { if (fresh || wrap (stepOf (s, g, s.steps), 4) == 0) { held = now; jump (s, g); } fresh = false; pad.make (s, held); }
};
} // namespace graze
