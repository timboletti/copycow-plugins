// COWA-BONGO: Beat, Tonleiter, Drums. Alles, was Oberflaeche und Audio gemeinsam brauchen, ohne JUCE.
#pragma once
#include "Engine.h"
#include <algorithm>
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
enum Sound { Tune, Hard, Bend, Decay, Froth, Milk, kSounds, Loud = kSounds, Pan, kAll };   // Loud (LEVEL) und Pan gibt es nur einmal, ohne saure Seite
constexpr float panOf (int can) { return .5f + (float) (can - 2) * .11f; }   // ab Werk stehen die Kannen wie im Bild, von links nach rechts
inline const char* const kSoundIds[kSounds] = { "tune", "hard", "bend", "dec", "froth", "milk" };
inline const char* const kFillNames[kFills] = { "MILK", "CREAM", "BUTTER", "CHEESE", "ICE" };

struct Drum { const char* name; int fill; float v[5]; };
constexpr int kDrums = 29;
inline const Drum kDrum[kDrums] = {
    { "BONGO", 0, { .5f, .35f, .3f, .38f, 0 } }, { "CONGA", 0, { .4f, .48f, .4f, .47f, .06f } }, { "TOM", 1, { .35f, .45f, .2f, .5f, .12f } }, { "KICK", 1, { .06f, .4f, .04f, .36f, 0 } },
    { "THUD", 2, { .3f, .5f, .12f, .35f, .05f } }, { "LOG", 3, { .5f, .55f, .42f, .25f, 0 } }, { "RIM", 3, { .78f, .7f, .5f, .08f, .15f } }, { "TICK", 3, { .8f, .8f, .5f, .03f, .35f } },
    { "DROP", 0, { .6f, .15f, .9f, .25f, 0 } }, { "BLOOP", 1, { .4f, .3f, .75f, .55f, 0 } }, { "BUBBLE", 0, { .85f, .1f, 1, .12f, 0 } }, { "ZAP", 0, { .75f, .85f, 0, .32f, .1f } },
    { "BOTTLE", 4, { .6f, .3f, .5f, .6f, 0 } }, { "GLASS", 4, { .85f, .5f, .55f, .35f, .05f } }, { "COWBELL", 3, { .74f, .62f, .5f, .52f, 0 } }, { "GONG", 4, { .18f, .72f, .47f, .8f, .08f } },
    { "SNARE", 2, { .55f, .6f, .28f, .42f, .6f } }, { "BRUSH", 0, { .55f, .3f, .5f, .3f, .82f } }, { "CLAP", 2, { .5f, .65f, .5f, .4f, 1 } }, { "HAT", 4, { .75f, .6f, .5f, 0, 1 } },
    { "SHAKER", 4, { .7f, .45f, .5f, .16f, 1 } }, { "HISS", 1, { .6f, .5f, .5f, .62f, .95f } }, { "SPLASH", 4, { .5f, .5f, .4f, .62f, .85f } }, { "MOO", 1, { .3f, .6f, .62f, .84f, .06f } },
    { "DARBUKA", 0, { .45f, .6f, .42f, .3f, .12f } }, { "UDU", 1, { .2f, .2f, .82f, .42f, 0 } }, { "BLOCK", 3, { .8f, .7f, .5f, .12f, 0 } }, { "CLAVE", 3, { .97f, .8f, .5f, .1f, 0 } }, { "SHEKERE", 4, { .5f, .5f, .5f, .2f, .95f } } };
inline int drumOf (const char* name) { for (int i = 0; i < kDrums; ++i) if (std::strcmp (kDrum[i].name, name) == 0) return i; return 0; }
// Zur Auswahl steht nur Percussion, in dieser Reihenfolge. KICK, SNARE, CLAP, HAT und ein paar andere bleiben oben stehen, weil alte Projekte sie beim Namen kennen
constexpr int kPercs = 19;
inline const char* const kPerc[kPercs] = { "BONGO", "CONGA", "DARBUKA", "TOM", "UDU", "LOG", "BLOCK", "CLAVE", "RIM", "COWBELL", "BOTTLE", "GLASS", "DROP", "BLOOP", "ZAP", "SHAKER", "SHEKERE", "BRUSH", "MOO" };
inline int percOf (int drum) { for (int i = 0; i < kPercs; ++i) if (drumOf (kPerc[i]) == drum) return i; return -1; }
inline int sourOf (int drum, int offset) { return drumOf (kPerc[(std::max (0, percOf (drum)) + 5 + offset * 4) % kPercs]); }   // die saure Seite ist immer eine andere Drum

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
// Text fuers Projekt und die Presets: . aus, x Schlag, X laut, 2 3 4 Roll, b c d lauter Roll
inline char charOf (Cell c) { return ! c.v ? '.' : c.n < 2 ? (c.v > 1 ? 'X' : 'x') : (char) ((c.v > 1 ? 'a' : '0') + c.n - (c.v > 1 ? 1 : 0)); }
inline Cell cellOf (char c) { if (c == 'x') return { 1, 1 }; if (c == 'X') return { 2, 1 }; if (c >= '2' && c <= '4') return { 1, (uint8_t) (c - '0') }; if (c >= 'b' && c <= 'd') return { 2, (uint8_t) (c - 'a' + 1) }; return {}; }
// Die Stimmungen fuer RANDOM. Je Kanne die Drums, die passen, und zwei Muster, dazu Leiter, SWING, DRIPS, SPACED OUT und ROOM
struct Vibe { const char* name; const char* drum[kCans][2]; const char* row[kCans][2]; int scale; float swing, drips, spaced, room; };
constexpr int kVibes = 8;
inline const Vibe kVibe[kVibes] = {
    { "BONGOS", { { "CONGA", "CONGA" }, { "BONGO", "CONGA" }, { "BONGO", "BONGO" }, { "RIM", "BLOCK" }, { "SHAKER", "SHAKER" } }, { { "..x...x...x..x..", "x.....x...x...x." }, { "..xx..x...xx..x.", ".x.x..x..x.x..x." }, { "x..x..X.x..x..X2", "X.xx.x.xX.xx.x2." }, { "....x..x....x...", "...x......x....." }, { "x.xxx.xxx.xxx.xx", "x.x.x.x.x.x.x.xx" } }, 0, .35f, 0, 0, .25f },
    { "AFRO", { { "TOM", "CONGA" }, { "CONGA", "CONGA" }, { "BONGO", "LOG" }, { "COWBELL", "COWBELL" }, { "SHEKERE", "SHEKERE" } }, { { "..x.....X.x.....", "X.....x...x....." }, { "x..x..x.x..x..x.", "..x..xx...x..xx." }, { ".x..x..x.x..x.2.", "x..x.x..x..x.x.." }, { "x.x.xx.x.x.xx.x.", "x..x..x...x.x..." }, { "X.xxX.xxX.xxX.xx", "..x...x...x...x." } }, 2, .3f, 0, 0, .3f },
    { "LATIN", { { "CONGA", "CONGA" }, { "CONGA", "CONGA" }, { "BONGO", "BONGO" }, { "CLAVE", "CLAVE" }, { "SHAKER", "COWBELL" } }, { { "......xx......xx", "...x..x....x..x." }, { "x.X.x...x.X.x..x", "..X...x...X.x..." }, { "x.xxX.xxx.xxX.x2", "x..xx.x.x..xx.x." }, { "x..x..x...x.x...", "..x.x...x..x..x." }, { "x.x.x.x.x.x.x.x.", "X.x.x.xxX.x.x.xx" } }, 1, .15f, 0, 0, .2f },
    { "DESERT", { { "DARBUKA", "TOM" }, { "DARBUKA", "DARBUKA" }, { "DARBUKA", "RIM" }, { "UDU", "LOG" }, { "BRUSH", "SHAKER" } }, { { "X.....x.X.......", "X..x....X......." }, { "..x.x.....x.x...", "..xx..x...xx..x." }, { "...x..X2...x.X2.", ".x....X..x....X2" }, { "x......x..x.....", ".......x......x." }, { "..x...x...x...x.", "x.xxx.xxx.xxx.xx" } }, 3, .25f, 0, .15f, .5f },
    { "WOOD", { { "LOG", "LOG" }, { "LOG", "BLOCK" }, { "BLOCK", "BLOCK" }, { "LOG", "RIM" }, { "BRUSH", "CLAVE" } }, { { "x..x..x..x..x..x", "X..x....x..x...." }, { "..x..x...x..x..x", "x.x..x.xx.x..x.." }, { ".x..x.x..x.x..x.", "x...x..x...x..x2" }, { "....x.....x.....", "..2...x...2..x.." }, { "..x...x...x...x.", "....x..x....x.x." } }, 0, .45f, 0, 0, .2f },
    { "GLASS", { { "BOTTLE", "BOTTLE" }, { "BOTTLE", "GLASS" }, { "GLASS", "GLASS" }, { "DROP", "DROP" }, { "GLASS", "SHAKER" } }, { { "x.....x...x.....", "x..x......x..x.." }, { "...x..x....x..x.", "..x...x..x....x." }, { ".....x.....x..x.", "x....x..x......." }, { ".......x......2.", "..x.........x..." }, { "..x.......x.....", "x.x.x.x.x.x.x.x." } }, 4, .2f, .25f, .35f, .5f },
    { "DUBBY", { { "UDU", "CONGA" }, { "RIM", "RIM" }, { "LOG", "BONGO" }, { "DROP", "BOTTLE" }, { "BRUSH", "BRUSH" } }, { { "......x.........", "x.........x....." }, { "....x.......x...", ".......x....x..." }, { "..x......x......", "...x..x........." }, { "..........x.....", ".....2.........." }, { "..x...x...x...x.", "......x.......x." } }, 0, .4f, .4f, .55f, .6f },
    { "WEIRD", { { "BLOOP", "UDU" }, { "ZAP", "DROP" }, { "MOO", "BLOOP" }, { "DROP", "GLASS" }, { "BRUSH", "ZAP" } }, { { "x..x.....x......", "..x....x....x..." }, { ".x...x..2...x...", "...2..x....x..2." }, { "........x.......", "......x.......x." }, { "x.x..x..x.x..x2.", "..x..2..x..x...." }, { "..x..x..x..x..x.", ".xx..xx..xx..xx." } }, 5, .3f, .35f, .4f, .4f } };
// SEQ: aus der Stimmung, und je mehr WILD, desto mehr Schlaege sind anders. only: nur diese Kanne, sonst -1
template <typename R> Beat groove (const Beat& old, int vibe, float wild, int only, R&& rnd)
{
    auto pick = [&] (int n) { return std::min (n - 1, (int) (rnd() * (float) n)); }; Beat b;
    for (int tries = 0; tries < 40; ++tries)
    {
        b = Beat(); for (int c = 0; c < kCans; ++c) { const char* p = kVibe[vibe].row[c][pick (2)]; for (int s = 0; s < kSteps; ++s) b.c[c][s] = cellOf (p[s]); }
        for (int k = (int) std::lround (wild * 16); k > 0; --k) { const int c = only < 0 ? pick (kCans) : only; auto& q = b.c[c][pick (kSteps)]; if (! q.v) { if (rnd() < .7f) q = { 1, 1 }; } else if (rnd() < .4f) q = {}; else if (rnd() < .5f) q.v = (uint8_t) (3 - q.v); else q.n = (uint8_t) (2 + pick (2)); }
        if (rnd() < wild * .5f) { const int c = only < 0 ? pick (3) : only, by = 1 + pick (5); const Beat q = b; for (int s = 0; s < kSteps; ++s) b.c[c][s] = q.c[c][(s + by) % kSteps]; }
        if (only >= 0) for (int c = 0; c < kCans; ++c) if (c != only) for (int s = 0; s < kSteps; ++s) b.c[c][s] = old.c[c][s];
        if (! (b == old) && b.count() > 3) break;
    }
    return b;
}
} // namespace cowa
