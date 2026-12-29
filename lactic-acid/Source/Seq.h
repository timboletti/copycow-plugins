// Muster, die fuenf Rezepte (STYLE) und was in einem Schritt passiert. Kein JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace acid
{
constexpr int kSteps = 16, kTop = 14, kPatterns = 4, kScales = 8, kStyles = 5;   // kTop: hoechste Stufe im Bild
struct Scale { const char* name; int n; int s[12]; };
inline const Scale kScale[kScales] = { { "MINOR", 7, { 0, 2, 3, 5, 7, 8, 10 } }, { "PHRYGIAN", 7, { 0, 1, 3, 5, 7, 8, 10 } }, { "MIN PENTA", 5, { 0, 3, 5, 7, 10 } }, { "DORIAN", 7, { 0, 2, 3, 5, 7, 9, 10 } }, { "HARM MINOR", 7, { 0, 2, 3, 5, 7, 8, 11 } }, { "BLUES", 6, { 0, 3, 5, 6, 7, 10 } }, { "MAJOR", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "CHROMATIC", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } } };
inline const char* const kKeyNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline const char* const kStyleNames[kStyles] = { "CLASSIC", "ROLLING", "ANSWER", "HYPNO", "WILD" };

// Gewichte statt an/aus: NOTES, ACCENTS und SLIDES decken nur auf. Unter 0 ist immer an, ueber 1 immer aus
struct Step { float w = 2, wa = 2, ws = 2; bool h = false; };
struct Pattern { std::array<int, kSteps> t {}; std::array<Step, kSteps> s {}; int P = kSteps, R = kSteps, sh = 0; uint32_t seed = 0; bool hand = false; };
using Bank = std::array<Pattern, kPatterns>;

inline int wrap (int64_t a, int b) { return (int) (((a % b) + b) % b); }
struct Rng   // gleicher Wurf, gleiche Line
{
    explicit Rng (uint32_t seed) : a (seed) {}
    double operator() () { a += 0x6D2B79F5u; uint32_t t = (a ^ (a >> 15)) * (1 | a); t = (t + (t ^ (t >> 7)) * (61 | t)) ^ t; return (double) (t ^ (t >> 14)) / 4294967296.0; }
    int pick (std::initializer_list<int> l) { return *(l.begin() + (int) ((*this)() * (double) l.size())); }
    uint32_t a;
};
inline double dice (int64_t n, int k, uint32_t seed) { Rng r ((uint32_t) n * 2654435761u ^ (uint32_t) k * 40503u ^ seed); r(); return r(); }   // haengt nur am Schritt: Export klingt wie das Hoeren

inline std::array<float, kSteps> rank (const std::array<double, kSteps>& a)
{
    std::array<int, kSteps> o; for (int i = 0; i < kSteps; ++i) o[(size_t) i] = i; std::stable_sort (o.begin(), o.end(), [&] (int x, int y) { return a[(size_t) x] < a[(size_t) y]; });
    std::array<float, kSteps> r {}; for (int k = 0; k < kSteps; ++k) r[(size_t) o[(size_t) k]] = ((float) k + 0.5f) / kSteps; return r;
}

// Ein Wurf wird nach Rezept gekocht. O: Toene je Oktave der Skala
inline Pattern cook (int style, uint32_t seed, int O)
{
    Rng R (seed); auto cl = [] (int v) { return std::clamp (v, 0, kTop); }; Pattern p; p.seed = seed; auto& t = p.t; std::array<double, kSteps> w {}, a {}, z {}; std::array<bool, kSteps> h {};
    auto line = [&] (int n) { std::array<int, kSteps> q {}; int v = 0; for (int i = 0; i < n; ++i) { const double x = R(); v = i == 0 || x < .38 ? 0 : x < .56 ? O : x < .68 ? cl (v + R.pick ({ -1, 1, 2 })) : cl (R.pick ({ 1, 2, 3, 4, O - 1, O + 1, O + 2 })); q[(size_t) i] = v; } return q; };
    auto each = [] (auto f) { for (int i = 0; i < kSteps; ++i) f (i, (size_t) i); }; auto next = [&] (int i) { return t[(size_t) ((i + 1) % kSteps)]; };
    if (style == 1)      // ROLLING: Grundton rollt, die Kick bleibt frei
    {
        const int c = R.pick ({ 2, 3, 4, O - 1 }); each ([&] (int i, size_t k) { t[k] = i > 11 && R() < .7 ? cl (R.pick ({ c, c - 1, c + 1 })) : i % 4 == 3 && R() < .35 ? O : R() < .12 ? c : 0; });
        each ([&] (int i, size_t k) { w[k] = i % 4 == 0 ? 2 + R() : i % 4 == 2 ? R() * .5 : R(); }); each ([&] (int i, size_t k) { a[k] = R() + (i % 4 == 2 ? 0 : .6); }); each ([&] (int i, size_t k) { z[k] = R() + (next (i) != t[k] ? 0 : .8); });
    }
    else if (style == 2) // ANSWER: acht fragen, acht antworten
    {
        const auto m = line (8); const int d = R.pick ({ -2, 2, 3, -1 }); double e[8], f[8], g[8]; for (int i = 0; i < 8; ++i) e[i] = i ? R() + (i % 2 ? .2 : 0) : -1; for (auto& x : f) x = R(); for (auto& x : g) x = R();
        for (int i = 0; i < 8; ++i) { const size_t k = (size_t) i, n = k + 8; t[k] = m[k]; t[n] = i == 7 ? 0 : i > 3 ? cl (m[k] + d) : m[k]; w[k] = e[i]; w[n] = e[i] + .01 + (i == 6 ? -.5 : 0); a[k] = f[i]; a[n] = f[i] + .01; z[k] = g[i]; z[n] = i > 4 ? g[i] - .4 : g[i] + .3; }
    }
    else if (style == 3) // HYPNO: kurze Melodie kreist gegen den Takt
    {
        p.P = R.pick ({ 3, 5, 5, 6, 7 }); const int c[5] = { 0, R.pick ({ 2, 3, 4 }), R.pick ({ 1, 2, O }), 0, R.pick ({ 4, 3, O }) }; each ([&] (int i, size_t k) { t[k] = c[(i % p.P) % 5]; }); const int s = R.pick ({ 3, 5, 7 }), o = R.pick ({ 0, 0, 2 });
        each ([&] (int i, size_t k) { w[k] = ((i * s + o) % 16) / 16.0 + (i ? 0 : -1); }); each ([&] (int i, size_t k) { a[k] = (i * 3 % 16) / 16.0 + R() * .1; }); each ([&] (int, size_t k) { z[k] = R(); }); each ([&] (int i, size_t k) { h[k] = i > 0 && R() < .3; });
    }
    else if (style == 4) // WILD
    {
        each ([&] (int, size_t k) { t[k] = (int) (R() * (kTop + 1)); }); each ([&] (int, size_t k) { w[k] = R(); }); each ([&] (int, size_t k) { a[k] = R(); }); each ([&] (int i, size_t k) { z[k] = R() - std::abs (next (i) - t[k]) * .06; }); each ([&] (int i, size_t k) { h[k] = i > 0 && R() < .22; });
        p.R = R.pick ({ 16, 16, 15, 14, 12 }); p.P = R.pick ({ 16, 16, 13, 11 });
    }
    else                 // CLASSIC
    {
        t = line (16); for (size_t i = 8; i < 16; ++i) if (R() < .55) t[i] = t[i - 8]; each ([&] (int i, size_t k) { w[k] = i ? R() * .9 + (i % 4 == 0 ? .1 : i % 4 == 2 ? 0 : .25) : -1; }); each ([&] (int i, size_t k) { a[k] = R() + (i % 4 == 0 ? .3 : 0); });
        each ([&] (int i, size_t k) { z[k] = R() - (std::abs (next (i) - t[k]) > 4 ? .4 : 0); }); each ([&] (int i, size_t k) { h[k] = i > 0 && R() < .16; });
    }
    const auto rw = rank (w), ra = rank (a), rz = rank (z); each ([&] (int, size_t k) { p.s[k] = { rw[k], ra[k], rz[k], h[k] }; }); return p;
}

// Geschriebene Line: -1 Pause, -2 gehalten, sonst Ton 0 bis 14, dazu 100 fuer Accent und 200 fuer Slide
inline Pattern fromLine (const int* v, int& notes, int& accs, int& slides)
{
    Pattern p; p.hand = true; std::array<double, kSteps> w {}, a {}, z {}; notes = accs = slides = 0;
    for (int i = 0; i < kSteps; ++i) { const size_t k = (size_t) i; const bool on = v[i] >= 0, A = on && (v[i] / 100 & 1), Z = on && (v[i] / 100 & 2); const double late = (i % 4 ? .5 : 0) + i * .01; p.t[k] = on ? v[i] % 100 : i ? p.t[k - 1] : 0; w[k] = late + (on ? 0 : 9); a[k] = late + (A ? 0 : 9); z[k] = late + (Z ? 0 : 9); p.s[k].h = v[i] == -2; notes += on; accs += A; slides += Z; }
    const auto rw = rank (w), ra = rank (a), rz = rank (z); for (size_t k = 0; k < kSteps; ++k) { p.s[k].w = rw[k]; p.s[k].wa = ra[k]; p.s[k].ws = rz[k]; } return p;
}

// MUTATE: ein Ton oder zwei Schritte tauschen
inline int mutate (Pattern& p, Rng& r, bool keepTones, bool keepBeat, int O)
{
    const double x = r(); const int i = (int) (r() * p.R), j = (int) (r() * p.R);
    if ((x < .5 || keepBeat) && ! keepTones)
    {
        const int k = (int) (r() * p.P); const double y = r(); int& v = p.t[(size_t) k]; v = std::clamp (y < .38 ? 0 : y < .56 ? O : y < .68 ? v + r.pick ({ -1, 1, 2 }) : r.pick ({ 1, 2, 3, 4, O - 1, O + 1, O + 2 }), 0, kTop); return k;
    }
    if (keepBeat) return -1;
    auto &a = p.s[(size_t) i], &b = p.s[(size_t) j]; if (x < .7) std::swap (a.w, b.w); else if (x < .85) std::swap (a.wa, b.wa); else std::swap (a.ws, b.ws); return i;
}

// Akkorde: Maske der Halbtoene ueber dem Grundton
struct ChordName { int mask; const char* name; };
constexpr int bits (std::initializer_list<int> l) { int m = 0; for (int i : l) m |= 1 << i; return m; }
inline const ChordName kChords[] = { { bits ({ 0, 4, 7 }), "MAJOR" }, { bits ({ 0, 3, 7 }), "MINOR" }, { bits ({ 0, 3, 7, 10 }), "MIN 7" }, { bits ({ 0, 4, 7, 10 }), "7" }, { bits ({ 0, 4, 7, 11 }), "MAJ 7" }, { bits ({ 0, 3, 6 }), "DIM" }, { bits ({ 0, 4, 8 }), "AUG" }, { bits ({ 0, 2, 7 }), "SUS 2" }, { bits ({ 0, 5, 7 }), "SUS 4" },
    { bits ({ 0, 5, 7, 10 }), "7 SUS 4" }, { bits ({ 0, 3, 7, 9 }), "MIN 6" }, { bits ({ 0, 4, 7, 9 }), "6" }, { bits ({ 0, 3, 6, 9 }), "DIM 7" }, { bits ({ 0, 3, 6, 10 }), "MIN 7 B5" }, { bits ({ 0, 3, 7, 11 }), "MIN MAJ 7" }, { bits ({ 0, 2, 4, 7 }), "ADD 9" }, { bits ({ 0, 2, 3, 7 }), "MIN ADD 9" }, { bits ({ 0, 2, 4, 7, 10 }), "9" }, { bits ({ 0, 2, 3, 7, 10 }), "MIN 9" }, { bits ({ 0, 2, 4, 7, 11 }), "MAJ 9" },
    { bits ({ 0, 2, 3, 5, 7, 10 }), "MIN 11" }, { bits ({ 0, 3, 10 }), "MIN 7" }, { bits ({ 0, 4, 10 }), "7" }, { bits ({ 0, 4, 11 }), "MAJ 7" }, { bits ({ 0, 2, 3, 10 }), "MIN 9" }, { bits ({ 0, 2, 4, 11 }), "MAJ 9" } };
inline int above (int mask, int root) { return ((mask >> root) | (mask << (12 - root))) & 0xfff; }
inline const char* chordName (int mask, int root) { for (auto& c : kChords) if (c.mask == above (mask, root)) return c.name; return "CHORD"; }
inline int chordRoot (int mask, int bass) { for (int k = 0; k < 12; ++k) { const int r = (bass + k) % 12; if (mask >> r & 1) for (auto& c : kChords) if (c.mask == above (mask, r)) return r; } return bass; }   // der Bass hat Vorrang, sonst Umkehrung, sonst bleibt es der Bass

// Alles, was die Reihe gerade bestimmt
struct Play { float notes = .8f, accs = .4f, slides = .3f, swing = 0, mutate = 0, drunk = 0, stoned = 0, spaced = 0; int scale = 0, key = 9; bool allAccents = false, chain = false; int cur = 0;
    int dir = 0, start = 0, reset = 0, chord = 0, root = 0;   // dir: vor, zurueck, hin und her. reset: Schritte bis zum Neustart, 0 = nie. chord: Maske der Tonklassen, 0 = keiner
    bool plain() const { return dir == 0 && start == 0 && reset == 0; }
    bool cut = false; float tones = 0, steps = 0; int bar = 16;   // cut: MILK-SHAKE bewegt TONES oder STEPS, dann beginnt die Line in jedem Takt neu. Nur so bleibt sie im Takt und klingt beim Export gleich
    int mood() const { return (drunk > .004f ? 1 : 0) | (stoned > .004f ? 2 : 0) | (spaced > .004f ? 4 : 0); }
    bool on (const Step& s) const { return s.w < notes; }
    bool acc (const Step& s) const { return on (s) && (allAccents || s.wa < accs); }
    bool sld (const Step& s) const { return on (s) && s.ws < slides; }
    bool held (const Pattern& p, int i) const { return i < p.R && p.s[(size_t) i].h && ! on (p.s[(size_t) i]); }
    int octave() const { return kScale[scale].n; }
    int above0 (int n) const   // Halbtoene ueber dem Grundton, mit Akkord auf dessen naechstem Ton
    {
        const auto& s = kScale[scale]; const int iv = s.s[n % s.n] + 12 * (n / s.n); if (! chord) return iv; const int m = above (chord, root);
        for (int d = 0; d < 12; ++d) { if (iv - d >= 0 && m >> ((iv - d) % 12) & 1) return iv - d; if (m >> ((iv + d) % 12) & 1) return iv + d; } return iv;
    }
    float rowOf (int iv) const { const auto& s = kScale[scale]; const int r = iv % 12; int j = s.n - 1; while (j > 0 && s.s[j] > r) --j; const int next = j + 1 < s.n ? s.s[j + 1] : 12; return (float) (iv / 12 * s.n + j) + (float) (r - s.s[j]) / (float) (next - s.s[j]); }   // Hoehe im Bild
    // Mit Akkord wird dessen Grundton zum Grundton der Line, SHIFT ruht dann
    int note (int n, int shift) const { return 24 + key + (key < 4 ? 12 : 0) + above0 (n) + (chord ? wrap (root - key + 5, 12) - 5 : shift); } };

inline Pattern fit (Pattern q, const Play& p) { if (p.cut) { q.R = std::clamp (q.R + (int) std::lround (p.steps * 15), 1, kSteps); q.P = std::clamp (q.P + (int) std::lround (p.tones * 15), 1, kSteps); } return q; }
inline Bank fit (Bank b, const Play& p) { if (p.cut) for (auto& q : b) q = fit (q, p); return b; }
struct Where { int pattern = 0, i = 0, ti = 0, base = 0; };   // Muster, Schritt, Ton, Ton des ersten Schritts
// Richtung, START und RESET: welcher Schritt der Line ist im Schritt n des Songs dran
inline int64_t walk (const Bank& b, const Play& p, int64_t n)
{
    if (p.plain()) return n; if (p.reset > 0) n = wrap (n, p.reset); if (p.dir == 0) return n + p.start; if (p.dir == 1) return p.start - 1 - n;
    int L = 0; if (p.cut) L = p.bar; else if (p.chain) for (auto& q : b) L += q.R; else L = b[(size_t) p.cur].R; const int x = wrap (n, 2 * L); return p.start + (n - x) + (x < L ? x : 2 * L - 1 - x);
}
inline Where locate (const Bank& b, const Play& p, int64_t songStep)
{
    const int64_t n = walk (b, p, songStep);
    if (p.cut) { const int m = wrap (n, p.bar), k = p.chain ? wrap ((n - m) / p.bar, kPatterns) : p.cur; const auto& q = b[(size_t) k]; const int i = m % q.R; return { k, i, m % q.P, wrap (m - i, q.P) }; }
    if (! p.chain) { const auto& q = b[(size_t) p.cur]; const int i = wrap (n, q.R); return { p.cur, i, wrap (n, q.P), wrap (n - i, q.P) }; }
    int all = 0; for (auto& q : b) all += q.R; int m = wrap (n, all), k = 0; while (m >= b[(size_t) k].R) m -= b[(size_t) k++].R; return { k, m, m % b[(size_t) k].P, 0 };
}

struct Hit { bool plays = false, acc = false, slide = false, echo = false, stepOn = false; int tone = 0, note = 0, ghost = -1; double shift = 0, len = 0; Where at; };   // shift und len in Schritten
struct Runner
{
    void reset() { last = -1; slideTo = -1; }
    // Lange Noten bleiben auch rueckwaerts eine Note: owner = Schritt, dem i gehoert, tied = laeuft aus dem Schritt davor weiter
    static int owner (const Pattern& q, const Play& p, int i) { if (p.on (q.s[(size_t) i])) return i; int k = i; while (k > 0 && p.held (q, k)) --k; return k != i && p.on (q.s[(size_t) k]) ? k : -1; }
    static bool tied (const Bank& b, const Play& p, int64_t n)
    {
        const auto a = locate (b, p, n - 1), c = locate (b, p, n); if (a.pattern != c.pattern || std::abs (c.i - a.i) != 1 || c.i - a.i != walk (b, p, n) - walk (b, p, n - 1)) return false; const auto& q = b[(size_t) c.pattern]; const int o = owner (q, p, c.i); return o >= 0 && owner (q, p, a.i) == o;
    }
    Hit step (const Bank& bank, const Play& p, int64_t n)
    {
        Hit r; r.at = locate (bank, p, n); const auto& q = bank[(size_t) r.at.pattern]; const bool plain = p.plain(); const int O = p.octave(), M = p.mood(), mine = plain ? -1 : owner (q, p, r.at.i), i = mine < 0 ? r.at.i : mine; if (mine >= 0) r.at.ti = wrap (r.at.base + mine, q.P); const auto& s = q.s[(size_t) i]; const bool fresh = plain ? p.on (s) : mine >= 0 && ! tied (bank, p, n); const double D1 = p.drunk * 2, D2 = p.stoned * 2, D4 = p.spaced * 2; const uint32_t sd = q.seed;
        r.shift = (n & 1 ? p.swing * .45 : 0) + (M & 1 ? std::sin ((double) wrap (n, 100000) * 1.9) * .15 * D1 : 0) + (M & 2 ? .2 * D2 : 0); r.stepOn = fresh;
        const bool on = r.stepOn && ! (M & 2 && ! p.acc (s) && dice (n, 1, sd) < .17 * D2); const int slip = on && M & 1 && dice (n, 2, sd) < .15 * D1 ? (dice (n, 5, sd) < .5 ? -1 : 1) : 0, own = q.t[(size_t) r.at.ti];
        r.tone = std::clamp (own + slip + (on && M & 4 && dice (n, 3, sd) < .22 * D4 ? O : 0), 0, kTop + O);
        if (on)
        {
            int h = 0; while (h < 15 && (plain ? p.held (q, i + 1 + h) : tied (bank, p, n + 1 + h))) ++h; bool next; if (plain) next = p.on (q.s[(size_t) ((i + 1 + h) % q.R)]); else { const auto w = locate (bank, p, n + 1 + h); next = owner (bank[(size_t) w.pattern], p, w.i) >= 0; } const bool go = p.sld (s) && next;
            r.plays = true; r.acc = p.acc (s); r.slide = slideTo == n; r.len = go ? h + 1.12 : h + .56 + .29 * std::min (1.0, D2 * 2.5); r.note = p.note (r.tone, q.sh); if (r.tone != own) r.ghost = std::min (r.tone, kTop); slideTo = go ? n + h + 1 : -1; last = r.tone;
        }
        else if (! r.stepOn && mine < 0 && ! s.h && M & 4 && last >= 0 && dice (n, 4, sd) < .55 * D4) { r.plays = r.echo = true; r.tone = std::min (last + O, kTop + O); r.len = .3; r.note = p.note (r.tone, q.sh); r.ghost = std::min (r.tone, kTop); }
        return r;
    }
    int last = -1; int64_t slideTo = -1;
};
constexpr double kLookAhead = .32;   // DRUNK kommt bis zu so viele Schritte zu frueh
}
