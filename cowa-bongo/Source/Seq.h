// COWA-BONGO: Beat, Tonleiter, Drums. Alles, was Oberflaeche und Audio gemeinsam brauchen, ohne JUCE.
#pragma once
#include "Engine.h"
#include <cstring>

namespace cowa
{
constexpr int kSteps = 16, kPatterns = 4, kMaxRoll = 4;
struct Cell { uint8_t v = 0, n = 1; bool operator== (const Cell& o) const { return v == o.v && n == o.n; } };   // v: 0 aus, 1 Schlag, 2 laut. n: Roll
struct Beat
{
    Cell c[kCans][kSteps];
    bool operator== (const Beat& o) const { for (int i = 0; i < kCans; ++i) for (int s = 0; s < kSteps; ++s) if (! (c[i][s] == o.c[i][s])) return false; return true; }
    int count() const { int n = 0; for (auto& r : c) for (auto& x : r) n += x.v > 0; return n; }
};
using Bank = std::array<Beat, kPatterns>;

// Klangregler je Kanne. Level ist die Milchhoehe
enum Sound { Tune, Hard, Bend, Decay, Froth, Milk, kSounds, Loud = kSounds, kAll };   // Loud (LEVEL) gibt es nur einmal, ohne saure Seite
inline const char* const kSoundIds[kSounds] = { "tune", "hard", "bend", "dec", "froth", "milk" };
inline const char* const kFillNames[kFills] = { "MILK", "CREAM", "BUTTER", "CHEESE", "ICE" };

struct Drum { const char* name; int fill; float v[5]; };
constexpr int kDrums = 24;
inline const Drum kDrum[kDrums] = {
    { "BONGO", 0, { .5f, .35f, .3f, .38f, 0 } }, { "CONGA", 0, { .4f, .48f, .4f, .47f, .06f } }, { "TOM", 1, { .35f, .45f, .2f, .5f, .12f } }, { "KICK", 1, { .06f, .4f, .04f, .36f, 0 } },
    { "THUD", 2, { .3f, .5f, .12f, .35f, .05f } }, { "LOG", 3, { .5f, .55f, .42f, .25f, 0 } }, { "RIM", 3, { .78f, .7f, .5f, .08f, .15f } }, { "TICK", 3, { .8f, .8f, .5f, .03f, .35f } },
    { "DROP", 0, { .6f, .15f, .9f, .25f, 0 } }, { "BLOOP", 1, { .4f, .3f, .75f, .55f, 0 } }, { "BUBBLE", 0, { .85f, .1f, 1, .12f, 0 } }, { "ZAP", 0, { .75f, .85f, 0, .32f, .1f } },
    { "BOTTLE", 4, { .6f, .3f, .5f, .6f, 0 } }, { "GLASS", 4, { .85f, .5f, .55f, .35f, .05f } }, { "COWBELL", 3, { .74f, .62f, .5f, .52f, 0 } }, { "GONG", 4, { .18f, .72f, .47f, .8f, .08f } },
    { "SNARE", 2, { .55f, .6f, .28f, .42f, .6f } }, { "BRUSH", 0, { .55f, .3f, .5f, .3f, .82f } }, { "CLAP", 2, { .5f, .65f, .5f, .4f, 1 } }, { "HAT", 4, { .75f, .6f, .5f, 0, 1 } },
    { "SHAKER", 4, { .7f, .45f, .5f, .16f, 1 } }, { "HISS", 1, { .6f, .5f, .5f, .62f, .95f } }, { "SPLASH", 4, { .5f, .5f, .4f, .62f, .85f } }, { "MOO", 1, { .3f, .6f, .62f, .84f, .06f } } };
inline int drumOf (const char* name) { for (int i = 0; i < kDrums; ++i) if (std::strcmp (kDrum[i].name, name) == 0) return i; return 0; }

// Tonleitern. Die Milchhoehe reicht ueber 2,8 Oktaven, TUNE schiebt eine rauf oder runter, danach rastet beides zusammen auf der Leiter ein
struct Scale { const char* name; int n; int s[7]; };
constexpr int kScales = 6, kFree = 5, kRoot = 43; constexpr float kReach = 33.6f;
inline const Scale kScale[kScales] = { { "PENTA", 5, { 0, 3, 5, 7, 10 } }, { "MINOR", 7, { 0, 2, 3, 5, 7, 8, 10 } }, { "DORIAN", 7, { 0, 2, 3, 5, 7, 9, 10 } }, { "HIJAZ", 7, { 0, 1, 4, 5, 7, 8, 10 } }, { "MAJOR", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "FREE", 0, {} } };
inline const char* const kKeyNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline int rootOf (int key) { return kRoot + (key - 7 + 17) % 12 - 5; }   // G liegt in der Mitte
inline float semitones (float milk, float tune, int scale)
{
    const float x = milk * kReach + (tune - .5f) * 24; const auto& s = kScale[scale]; if (s.n == 0) return x;
    const int d = (int) std::lround (x / 12 * (float) s.n), o = d >= 0 ? d / s.n : -((s.n - 1 - d) / s.n); return (float) (s.s[d - o * s.n] + 12 * o);
}

//==============================================================================
// Ein Kalb: kleine Aenderungen am Beat (dazu, weg, verschieben, laut, Roll)
template <typename R> Beat mutate (const Beat& b, int n, R&& rnd)
{
    Beat q = b;
    for (int k = 0; k < n; ++k)
    {
        int list[kCans * kSteps], m = 0; for (int i = 0; i < kCans; ++i) for (int s = 0; s < kSteps; ++s) if (q.c[i][s].v) list[m++] = i * kSteps + s;
        const float z = rnd(); const int h = m ? list[std::min (m - 1, (int) (rnd() * (float) m))] : -1, i = h / kSteps, s = h % kSteps;
        if (h < 0 || z < .3f) { const int a = std::min (4, (int) (rnd() * 5)), t = std::min (15, (int) (rnd() * 16)); if (! q.c[a][t].v) q.c[a][t] = { 1, 1 }; }
        else if (z < .5f && s) q.c[i][s] = {}; else if (z < .75f && s) { const int t = (s + (rnd() < .5f ? 1 : 15)) % 16; if (! q.c[i][t].v) std::swap (q.c[i][t], q.c[i][s]); }
        else if (z < .88f) q.c[i][s].v = (uint8_t) (3 - q.c[i][s].v); else q.c[i][s].n = (uint8_t) (q.c[i][s].n > 1 ? 1 : 2 + (int) (rnd() * 1.99f));
    }
    return q;
}
// NEW BEAT: eine Linie ueber die Kannen, dazu manchmal eine zweite Stimme mit festem Muster
template <typename R> Beat invent (R&& rnd)
{
    static const float w[kSteps] = { 1, .2f, .35f, .55f, .3f, .15f, .6f, .25f, .45f, .2f, .5f, .35f, .3f, .45f, .55f, .3f }; static const char* const second[6] = { "....x.......x...", "..x...x...x...x.", "x.x.x.x.x.x.x.x.", "...x..x....x..x.", "..x..x..x..x..x.", "x..x..x...x.x..." };
    Beat b; const float d = .5f + rnd() * .7f; int can = 0; const int line = rnd() < .55f ? 4 : 5; for (int s = 0; s < kSteps; ++s) if (! s || rnd() < w[s] * d) { can = s ? (rnd() < .35f ? can : std::min (line - 1, (int) (rnd() * (float) line))) : 0; b.c[can][s] = { (uint8_t) (! s || rnd() < .25f ? 2 : 1), (uint8_t) (s % 4 == 3 && rnd() < .25f ? 2 + (int) (rnd() * 1.99f) : 1) }; }
    if (line == 4) { const char* p = second[std::min (5, (int) (rnd() * 6))]; for (int s = 0; s < kSteps; ++s) if (p[s] == 'x') b.c[4][s] = { (uint8_t) (rnd() < .2f ? 2 : 1), 1 }; } return b;
}
// Text fuers Projekt und die Presets: . aus, x Schlag, X laut, 2 3 4 Roll, b c d lauter Roll
inline char charOf (Cell c) { return ! c.v ? '.' : c.n < 2 ? (c.v > 1 ? 'X' : 'x') : (char) ((c.v > 1 ? 'a' : '0') + c.n - (c.v > 1 ? 1 : 0)); }
inline Cell cellOf (char c) { if (c == 'x') return { 1, 1 }; if (c == 'X') return { 2, 1 }; if (c >= '2' && c <= '4') return { 1, (uint8_t) (c - '0') }; if (c >= 'b' && c <= 'd') return { 2, (uint8_t) (c - 'a' + 1) }; return {}; }
} // namespace cowa
