// HAY-WIRE, der Kern ohne JUCE: eine Kuh huepft ueber acht Heustapel.
// Prinzip "Stufen statt Schritte": jede Stufe hat einen Ton und eine Zahl von Wiederholungen.
// Alles folgt aus der Songposition und einem festen Zufallswert, dieselbe Stelle klingt immer gleich.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace hay
{
constexpr int kStacks = 8, kMaxHops = 8, kNotes = 10, kRoutes = 5, kSpeeds = 6, kHomes = 5, kScales = 5;
enum HopState { Normal, Loud, Silent };
enum Say { Nothing, Hic, Oops, Huh };
inline const char* kRouteNames[] = { "ONWARD", "BACKWARD", "THERE AND BACK", "ZIGZAG", "EVERY THIRD" };
inline const int kRouteLength[] = { 8, 8, 14, 8, 8 };
inline const int kRoute[kRoutes][14] = { { 0, 1, 2, 3, 4, 5, 6, 7 }, { 7, 6, 5, 4, 3, 2, 1, 0 }, { 0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 2, 1 }, { 0, 4, 1, 5, 2, 6, 3, 7 }, { 0, 3, 6, 1, 4, 7, 2, 5 } };
inline const char* kSpeedNames[] = { "1/32", "1/16 T", "1/16", "1/8 T", "1/8", "1/4" };
inline const int kSpeedTicks[] = { 3, 4, 6, 8, 12, 24 };       // Laenge eines Huepfers, 24 Ticks je Viertel
inline const int kHomeBars[] = { 0, 1, 2, 4, 8 };
inline const char* kKeys[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline const char* kScaleNames[] = { "MIN PENTA", "MINOR", "DORIAN", "PHRYGIAN", "MAJOR" };
inline const int kScaleSize[] = { 5, 7, 7, 7, 7 };
inline const int kScale[kScales][7] = { { 0, 3, 5, 7, 10 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 } };

struct Stack { int note = 0, hops = 1; bool hold = false, skip = false; int hop[kMaxHops] {}; };
struct Settings
{
    Stack stack[kStacks]; int route = 0, speed = 2, home = 3, key = 9, scale = 0, octave = 0; float wire = 0.1f, length = 0.5f, swing = 0.15f;
    float drunk = 0, stoned = 0, spaced = 0;      // 0 aus, 0,5 wie die Hebel bis 1.3.0, 1 voll
    bool run = true; uint32_t seed = 1; double barQuarters = 4;
    bool live (int k) const { return ! stack[k].skip; }
    double step() const { return kSpeedTicks[speed] / 24.0; }     // in Vierteln
    int total() const { int n = 0; for (auto& s : stack) if (! s.skip) n += s.hops; return n; }
};
struct State { int at = 0, hop = -1, order = 0, next = 0; bool wild = false; int say = Nothing; };
struct Hop
{
    int stack = 0, hop = 0, next = 0, slip = 0, say = Nothing, tie = 1;   // tie: so viele Huepfer dauert der Ton
    bool sounds = false, silent = false, loud = false, twice = false, fresh = false, wildNext = false, cameWild = false, spaced = false;
    double shift = 0;                                                     // Versatz in Vierteln, auch negativ
};

inline int wrap (int64_t v, int n) { const auto r = (int) (v % n); return r < 0 ? r + n : r; }
inline float dice (uint32_t seed, int64_t step, uint32_t salt)
{
    uint64_t x = (uint64_t) step * 0x9E3779B97F4A7C15ull ^ ((uint64_t) seed << 32 | (salt * 2654435761u)); x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull; x ^= x >> 27; x *= 0x94D049BB133111EBull; x ^= x >> 31;
    return (float) (x >> 40) / 16777216.0f;
}
inline int pitch (const Settings& s, int degree)
{
    degree = std::max (0, degree); const int n = kScaleSize[s.scale];
    return 36 + s.key - (s.key > 7 ? 12 : 0) + 12 * s.octave + kScale[s.scale][degree % n] + 12 * (degree / n);
}
inline int tieLength (const Stack& s, int hop) { int n = 0; while (hop + n < s.hops && s.hop[hop + n] != Silent) ++n; return std::max (1, n); }

// Staerke einer Laune: bis zur Mitte waechst der Grundwert, danach kommt der Zuschlag dazu
inline float dose (float amount, float base, float more) { return base * std::min (1.0f, amount * 2) + more * std::max (0.0f, amount * 2 - 1); }

// naechster Stapel
inline int route (const Settings& s, State& q, int from, int64_t k, bool plain = false)
{
    int on[kStacks], count = 0; for (int i = 0; i < kStacks; ++i) if (s.live (i)) on[count++] = i;
    q.wild = false; q.say = Nothing; if (count == 0) return from;
    const int* order = kRoute[s.route]; const int len = kRouteLength[s.route]; q.order = wrap (q.order, len); const float w = s.wire;
    if (! plain)
    {
        if (s.stoned > 0 && s.live (from) && dice (s.seed, k, 1) < dose (s.stoned, 0.14f, 0.3f)) { q.say = Huh; return from; }
        if (count > 1 && dice (s.seed, k, 2) < w * w * 0.75f + w * 0.15f)
        {
            int to = from; for (int t = 0; t < 8 && to == from; ++t) to = on[std::min (count - 1, (int) (dice (s.seed, k, 3u + (uint32_t) t) * (float) count))];
            if (to != from) { q.wild = true; for (int i = 0; i < len; ++i) if (order[i] == to) { q.order = i; break; } return to; }
        }
        if (s.drunk > 0)
        {
            const float z = dice (s.seed, k, 20);
            if (z < dose (s.drunk, 0.09f, 0.1f)) { q.say = Hic; for (int i = 0; i < len; ++i) { q.order = (q.order + len - 1) % len; if (s.live (order[q.order])) return order[q.order]; } }
            else if (z < dose (s.drunk, 0.17f, 0.18f)) { q.say = Oops; q.order = (q.order + 1) % len; }
        }
    }
    for (int i = 0; i < len; ++i) { q.order = (q.order + 1) % len; if (s.live (order[q.order])) return order[q.order]; }
    return from;
}
inline void goHome (const Settings& s, State& q) { q.order = kRouteLength[s.route] - 1; q.next = route (s, q, 0, 0, true); q.hop = -1; }

inline bool isHome (const Settings& s, int64_t k)
{
    if (k == 0) return true;
    if (s.home == 0) return false;
    const double span = kHomeBars[s.home] * s.barQuarters, u = s.step(); return std::floor ((double) k * u / span + 1.0e-6) != std::floor ((double) (k - 1) * u / span + 1.0e-6);
}

// ein Huepfer. k = laufende Nummer seit Songanfang
inline Hop advance (const Settings& s, State& q, int64_t k)
{
    Hop h; if (isHome (s, k)) goHome (s, q);
    if (s.total() == 0) { h.stack = q.at; h.silent = true; q.hop = -1; return h; }
    if (q.hop < 0 || q.hop >= s.stack[q.at].hops || ! s.live (q.at))
    {
        h.cameWild = q.wild; h.say = q.say; q.at = s.live (q.next) ? q.next : route (s, q, q.next, k, true); q.hop = 0; h.fresh = true; q.next = route (s, q, q.at, k);
    }
    const auto& a = s.stack[q.at]; const float w = s.wire; h.stack = q.at; h.hop = q.hop; h.next = q.next; h.wildNext = q.wild; h.spaced = s.spaced > 0;
    const bool lost = s.stoned > 0 && q.hop > 0 && dice (s.seed, k, 30) < dose (s.stoned, 0.1f, 0.22f);
    h.silent = lost || a.hop[q.hop] == Silent; h.sounds = ! h.silent && (! a.hold || q.hop == 0 || a.hop[q.hop - 1] == Silent); h.loud = a.hop[q.hop] == Loud;
    if (a.hold) h.tie = tieLength (a, q.hop);
    if (h.sounds && s.drunk > 0 && dice (s.seed, k, 31) < dose (s.drunk, 0.05f, 0.12f)) { h.slip = dice (s.seed, k, 32) < 0.5f ? -1 : 1; h.say = Oops; }
    h.twice = h.sounds && ! a.hold && dice (s.seed, k, 33) < std::max (0.0f, w - 0.3f) * 0.5f;
    const double u = s.step(), feel = std::min (u, 0.375);
    if (wrap (k, 2)) h.shift += s.swing * 0.5 * u;
    if (s.drunk > 0) h.shift += std::sin ((double) k * 1.9) * dose (s.drunk, 0.12f, 0.1f) * feel;
    if (s.stoned > 0) h.shift += dose (s.stoned, 0.17f, 0.15f) * feel;
    ++q.hop; return h;
}
// Zustand vor Huepfer k, so als waere der Song bis dahin durchgelaufen
inline State stateBefore (const Settings& s, int64_t k)
{
    State q; goHome (s, q); int64_t from = std::min<int64_t> (0, k);
    if (s.home > 0) { from = k; const int64_t most = (int64_t) (kHomeBars[s.home] * s.barQuarters / s.step()) + 2; for (int64_t i = 0; i < most && ! isHome (s, from) && from != 0; ++i) --from; }
    from = std::max (from, k - 200000); for (auto i = from; i < k; ++i) advance (s, q, i); return q;
}
constexpr double kLookAhead = 0.11;                                       // groesster Vorgriff in Vierteln (DRUNK spielt auch zu frueh)
} // namespace hay
