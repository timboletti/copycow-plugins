// GRAZE: Pattern-Logik ohne JUCE. Rein rechnerisch, keine Speicheranforderung.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "PresetData.h"

namespace graze {

constexpr int kLanes = 5, kSteps = 16;
inline float clamp01 (float v) { return std::min (1.0f, std::max (0.0f, v)); }
inline int roundInt (float v) { return (int) std::floor (v + 0.5f); }
inline int wrap (int64_t v, int n) { return (int) (((v % n) + n) % n); }

struct Settings
{
    float density[kLanes] {}, chaos = 0, swing = 0, roam = 0, human = 0, range = 0.4f, speed = 0.6f;   // roam = Regler DRUNK
    int loop = 0;
    int steps = 16;
    float x = 0, y = 1;                 // Ausgangspunkt der Kuh
    bool drunk = false, euclid = false, fill = false, on = true;
    bool lane[kLanes] = { true, true, true, true, true };   // Spur an/aus
    int shift[kLanes] {};               // SHIFT: Versatz je Spur in Schritten, + = spaeter
    int8_t lock[kLanes][kSteps] {};     // 0 automatisch, 1 fest an, 2 fest aus
};

struct Pos { float x = 0, y = 0; };
struct Cell { float v = 0; bool hit = false; };
struct Hit { bool on = false; float velocity = 0; double delayPpq = 0, delaySeconds = 0; };

// Fester Zufall je Position: gleicher Songabschnitt klingt immer gleich
inline float rnd (int64_t a, int b, int c)
{
    uint64_t h = (uint64_t) a * 0x9E3779B97F4A7C15ull ^ ((uint64_t) (b + 1) * 0xC2B2AE3D27D4EB4Full) ^ ((uint64_t) (c + 7) * 0x165667B19E3779F9ull);
    h ^= h >> 30; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 27; h *= 0x94D049BB133111EBull; h ^= h >> 31;
    return (float) ((h >> 40) / 16777216.0);
}

// WANDER: RANGE = wie weit, SPEED = wie schnell, DRUNK = wie wackelig, LOOP = nach so vielen Takten wieder zu Hause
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
    const double r = s.range * 0.6, wobble = 0.9 * s.roam;
    // startet immer genau am Ausgangspunkt
    const double fx = std::sin (phase * 0.7) + 0.4 * std::sin (phase * 1.7) + wobble * (0.6 * std::sin (phase * 5.3) + 0.4 * std::sin (phase * 11.9));
    const double fy = std::sin (phase * 0.9) + 0.4 * std::sin (phase * 1.3) + wobble * (0.6 * std::sin (phase * 4.7) + 0.4 * std::sin (phase * 13.1));
    return { clamp01 ((float) (s.x + r * fx)), clamp01 ((float) (s.y + r * fy)) };
}

inline void weights (Pos p, int (&n)[4], float (&w)[4])
{
    const float X = p.x * 2.0f; const int i = std::min (1, (int) X); const float a = X - (float) i, b = p.y;
    n[0] = i; n[1] = i + 1; n[2] = i + 3; n[3] = i + 4;
    w[0] = (1 - a) * (1 - b); w[1] = a * (1 - b); w[2] = (1 - a) * b; w[3] = a * b;
}

inline int laneLength (const Settings& s, Pos p, int lane)
{
    static constexpr float shorter[kLanes] = { 0, 0, 1, 3, 5 };
    return s.euclid ? std::max (3, s.steps - roundInt (shorter[lane] * p.y)) : s.steps;
}

inline int euclidHits (const Settings& s, Pos p, int lane)
{
    const float d = clamp01 (s.density[lane] + (s.fill ? 0.2f : 0.0f));
    return roundInt (d * d * (float) laneLength (s, p, lane));
}

// loop = wievielter Durchlauf, bestimmt den Zufall fuer CHAOS
inline Cell cellAt (const Settings& s, Pos p, int lane, int step, int64_t loop)
{
    const int lock = s.lock[lane][step];
    const float z = rnd (loop, lane, step) * 2.0f - 1.0f;
    if (s.euclid)
    {
        static constexpr float turn[kLanes] = { 0, 8, 4, 6, 14 };
        const int n = laneLength (s, p, lane), k = euclidHits (s, p, lane), i = wrap (step - s.shift[lane] - roundInt (turn[lane] * p.x), n);
        bool hit = (i * k) % n < k;
        const float v = hit ? (i ? 5.5f : 8.5f) : 2.0f;
        if (std::abs (z) > 1.0f - s.chaos * 0.6f) hit = ! hit;
        if (lock == 1) return { 8.0f, step < n };
        return { v, lock != 2 && hit && step < n };
    }
    // doppelt genau, weil viele Schwellen exakt auf einem Schlag liegen
    const double X = (double) p.x * 2.0, y = p.y; const int i = std::min (1, (int) X); const double a = X - i;
    const int n[4] = { i, i + 1, i + 3, i + 4 }; const double w[4] = { (1 - a) * (1 - y), a * (1 - y), (1 - a) * y, a * y };
    const int source = s.shift[lane] != 0 && step < s.steps ? wrap (step - s.shift[lane], s.steps) : step;   // feste Schritte bleiben stehen
    double v = 0, top = 0;
    for (int t = 0; t < kSteps; ++t)
    {
        double sum = 0;
        for (int q = 0; q < 4; ++q) sum += kSpots[n[q]].v[lane][t] * w[q];
        if (t == source) v = sum;
        top = std::max (top, sum);
    }
    static constexpr double full[kLanes] = { 9, 9, 9, 6, 6 };
    v = v * full[lane] / (top > 0 ? top : 1.0) + (double) z * s.chaos * 6.0;
    if (lock == 1) return { (float) std::max (v, 7.0), true };
    if (lock == 2) return { (float) v, false };
    const double d = std::round (clamp01 (s.density[lane] + (s.fill ? 0.35f : 0.0f)) * 1.0e4) / 1.0e4;
    return { (float) v, v > 0.6 && v >= (lane > 2 ? 6.4 : 9.4) * (1.0 - d) };
}

// Was spielt Spur "lane" auf dem 16tel "g" (gezaehlt ab Songanfang)?
inline Hit hitAt (const Settings& s, Pos p, int lane, int64_t g)
{
    Hit h;
    if (! s.on || ! s.lane[lane]) return h;
    const int n = laneLength (s, p, lane);
    const int64_t loop = (int64_t) std::floor ((double) g / s.steps);
    const auto c = cellAt (s, p, lane, wrap (g, n), loop);
    if (! c.hit) return h;
    h.on = true;
    h.velocity = std::min (1.0f, std::max (0.25f, c.v / 9.0f)) * (1.0f - rnd (g, lane, 101) * s.human * 0.4f);
    h.delayPpq = wrap (g, 2) == 1 ? s.swing * 0.125 : 0.0;
    h.delaySeconds = rnd (g, lane, 202) * s.human * 0.022;
    return h;
}

inline void applyPreset (Settings& s, const Preset& q)
{
    for (int i = 0; i < kLanes; ++i) s.density[i] = q.knob[i];
    s.chaos = q.knob[5]; s.swing = q.knob[6]; s.roam = q.knob[7]; s.range = 0.4f; s.speed = 0.6f; s.loop = 0; s.steps = q.steps; s.human = q.human;
    s.x = q.x; s.y = q.y; s.drunk = q.drunk; s.euclid = q.euclid;
    for (auto& x : s.shift) x = 0;
    for (auto& l : s.lock) for (auto& c : l) c = 0;
    for (int i = 0; i < q.nLocks; ++i) s.lock[q.lock[i][0]][q.lock[i][1]] = 1;
}
} // namespace graze
