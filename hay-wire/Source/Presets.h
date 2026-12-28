// Jede der 7 Baenke mischt von Hand gewaehlte Tonfolgen, Huepfer und Betonungen. Gewuerfelt werden 60 je Bank,
// in der Liste stehen nur die aus kKept, die sich deutlich unterscheiden.
#pragma once
#include <string>
#include "Engine.h"

namespace hay
{
constexpr int kBanks = 7, kPerBank = 60;
inline const char* kBankNames[] = { "BASS", "ROLLING", "ARPS", "MELODY", "ODD LOOPS", "SPARSE", "GONE" };
struct Preset { std::string name; Settings s; int tone = 0; };      // tone: 0 PLUCK, 1 BASS, 2 KEYS, 3 BELL

// Feste Wuerfelnummern der behaltenen Presets, aufsteigend, eine Zeile je Bank. Name und Klang haengen an der Nummer
constexpr int kKept[] = {
    0, 15, 21, 31, 40, 42, 43, 46, 53,
    63, 67, 82, 87, 91, 101, 119,
    122, 127, 134, 136, 141, 144, 148, 167, 169, 173,
    187, 189, 195, 212, 215, 226, 228, 230, 232, 234, 235, 239,
    245, 253, 262, 263, 267, 272, 279, 282, 284, 286, 294,
    300, 306, 309, 316, 335, 338, 344, 347, 349, 355, 358,
    362, 365, 371, 394, 396, 399, 404, 405, 408, 409, 411, 412 };
constexpr int kNumPresets = (int) (sizeof (kKept) / sizeof (kKept[0]));
constexpr int bankOf (int preset) { return kKept[preset] / kPerBank; }
constexpr int bankStart (int bank) { int i = 0; while (i < kNumPresets && kKept[i] < bank * kPerBank) ++i; return i; }      // bankStart (kBanks) = Ende

inline Preset rollPreset (int index)
{
    static const char* first[] = { "DIZZY", "TIPSY", "ITCHY", "LOOSE", "SUNBURNT", "RUSTY", "WOBBLY", "GIDDY", "CROOKED", "SNEEZY", "GRUMPY", "SPOTTED", "LAZY", "MUDDY", "NOSY", "SHAGGY", "CHEEKY", "BAREFOOT", "SLEEPY", "SALTY" };
    static const char* second[kBanks][3] = { { "BULL", "TRACTOR", "BARN DOOR" }, { "HAYRIDE", "STAMPEDE", "BALER" }, { "LADDER", "HOPSCOTCH", "SWALLOW" }, { "HOEDOWN", "MILKMAID", "SUNSET" }, { "TUMBLE", "SCARECROW", "FENCE" }, { "MEADOW", "WINDMILL", "SIESTA" }, { "HANGOVER", "MOONWALK", "FEVER" } };
    // Tonstufen 0 bis 9
    static const int tone[kBanks][6][8] = {
        { { 0, 0, 3, 0, 5, 0, 2, 4 }, { 0, 5, 0, 3, 0, 2, 0, 1 }, { 0, 0, 1, 0, 0, 5, 3, 0 }, { 2, 0, 0, 3, 0, 5, 0, 4 }, { 0, 3, 5, 0, 0, 2, 5, 3 }, { 0, 0, 0, 5, 0, 0, 4, 3 } },
        { { 0, 2, 0, 3, 0, 4, 0, 5 }, { 0, 5, 3, 5, 0, 5, 2, 5 }, { 0, 1, 2, 3, 2, 1, 5, 3 }, { 5, 0, 4, 0, 3, 0, 2, 0 }, { 0, 0, 5, 5, 3, 3, 4, 2 }, { 0, 3, 0, 5, 7, 5, 3, 0 } },
        { { 0, 2, 4, 5, 7, 5, 4, 2 }, { 0, 3, 5, 7, 9, 7, 5, 3 }, { 9, 7, 5, 4, 5, 3, 2, 0 }, { 0, 5, 2, 7, 3, 8, 5, 9 }, { 0, 1, 3, 5, 6, 8, 7, 5 }, { 5, 0, 7, 2, 8, 3, 9, 4 } },
        { { 5, 4, 2, 3, 0, 2, 4, 5 }, { 0, 3, 4, 2, 5, 7, 5, 4 }, { 7, 5, 6, 4, 5, 2, 3, 0 }, { 2, 3, 5, 7, 5, 3, 2, 0 }, { 0, 5, 4, 5, 2, 4, 3, 1 }, { 4, 5, 7, 9, 7, 4, 5, 2 } },
        { { 0, 3, 0, 5, 2, 7, 4, 6 }, { 0, 0, 5, 3, 7, 2, 0, 4 }, { 3, 0, 5, 0, 7, 0, 4, 2 }, { 0, 4, 1, 5, 2, 6, 3, 7 }, { 5, 5, 0, 3, 3, 0, 7, 0 }, { 0, 7, 5, 0, 3, 0, 9, 2 } },
        { { 0, 5, 3, 7, 2, 5, 0, 4 }, { 0, 7, 0, 5, 0, 9, 0, 3 }, { 5, 2, 0, 3, 7, 4, 0, 5 }, { 0, 0, 5, 0, 0, 7, 0, 4 }, { 3, 5, 0, 7, 2, 0, 5, 0 }, { 9, 5, 7, 3, 5, 0, 2, 0 } },
        { { 0, 5, 9, 3, 7, 1, 8, 4 }, { 5, 0, 8, 2, 9, 3, 0, 7 }, { 0, 2, 7, 5, 9, 4, 3, 8 }, { 7, 3, 0, 9, 5, 2, 8, 0 }, { 0, 9, 1, 8, 2, 7, 3, 6 }, { 3, 0, 6, 9, 0, 5, 2, 7 } } };
    static const int hops[kBanks][5][8] = {
        { { 3, 1, 2, 2, 3, 1, 2, 2 }, { 2, 2, 1, 3, 2, 2, 1, 3 }, { 4, 1, 2, 1, 3, 1, 2, 2 }, { 3, 3, 2, 3, 3, 2, 0, 0 }, { 2, 1, 1, 4, 2, 1, 1, 4 } },
        { { 4, 2, 4, 2, 4, 2, 4, 2 }, { 3, 3, 2, 3, 3, 2, 3, 3 }, { 4, 4, 2, 2, 4, 4, 2, 2 }, { 2, 3, 2, 3, 2, 3, 2, 3 }, { 6, 2, 4, 4, 6, 2, 4, 4 } },
        { { 1, 1, 1, 1, 1, 1, 1, 1 }, { 2, 1, 1, 2, 1, 1, 2, 2 }, { 1, 1, 2, 1, 1, 2, 1, 1 }, { 1, 2, 1, 2, 1, 2, 1, 2 }, { 1, 1, 1, 3, 1, 1, 1, 3 } },
        { { 2, 2, 3, 1, 2, 2, 2, 2 }, { 3, 1, 2, 2, 4, 1, 1, 2 }, { 2, 1, 1, 2, 2, 1, 1, 6 }, { 3, 2, 3, 2, 2, 1, 1, 2 }, { 4, 2, 2, 1, 1, 2, 2, 2 } },
        { { 3, 1, 2, 4, 1, 3, 2, 3 }, { 5, 2, 3, 1, 4, 2, 0, 0 }, { 3, 2, 3, 2, 3, 0, 0, 0 }, { 1, 2, 3, 4, 5, 0, 0, 0 }, { 5, 3, 5, 2, 0, 0, 0, 0 } },
        { { 4, 4, 4, 4, 4, 4, 4, 4 }, { 6, 2, 8, 6, 2, 8, 0, 0 }, { 5, 3, 8, 5, 3, 8, 0, 0 }, { 8, 4, 4, 8, 8, 0, 0, 0 }, { 3, 5, 4, 4, 7, 1, 8, 0 } },
        { { 3, 2, 1, 4, 2, 3, 1, 2 }, { 2, 3, 5, 1, 2, 4, 3, 1 }, { 1, 1, 4, 2, 1, 3, 2, 2 }, { 4, 3, 2, 1, 2, 3, 4, 1 }, { 2, 2, 3, 3, 1, 1, 5, 2 } } };
    // Betonung je Huepfer: . klingt, ! laut, - still
    static const char* beat[] = { "!.-.!.-.", "!-.-!-.-", ".-!..-!.", "!...!...", "!--!--!-", ".!-.!-.!", "!-------", ".-.-!-.-" };
    static const int beats[kBanks][3] = { { 0, 5, 3 }, { 3, 0, 5 }, { 3, 3, 0 }, { 6, 4, 3 }, { 0, 4, 2 }, { 6, 4, 7 }, { 2, 7, 0 } };
    static const int scales[] = { 0, 0, 1, 2, 3 }, keys[] = { 9, 4, 5, 7, 2, 0 };

    index = wrap (index, kBanks * kPerBank); const int bank = index / kPerBank, i = index % kPerBank, v = i / 6; Preset p; auto& s = p.s;
    const int* t = tone[bank][i % 6]; const int* h = hops[bank][(i + v) % 5]; const int b = beats[bank][(i / 3 + v) % 3];
    for (int k = 0; k < kStacks; ++k)
    {
        auto& a = s.stack[k]; a.note = t[(k + (v % 2) * 4) % 8]; a.hops = std::max (1, h[k]); a.skip = h[k] == 0;
        const int turn = (v * 3 + k) % 8; for (int j = 0; j < kMaxHops; ++j) { const char c = beat[b][j]; a.hop[j] = c == '!' ? Loud : c == '-' ? Silent : Normal; }
        if (turn == 5 && a.hops > 1) a.hop[0] = bank == 2 ? Normal : Silent;           // eine Luecke auf der Eins des Stapels
        if (bank == 3 && turn == 2) { a.hold = true; for (auto& x : a.hop) x = Normal; }
        if (bank == 5 && k % 3 == v % 3) { a.hold = true; for (auto& x : a.hop) x = Normal; }
    }
    if (v == 7 || v == 9) s.stack[(i + 3) % 8].skip = true;
    s.stack[0].skip = false; if (s.stack[0].hop[0] == Silent) s.stack[0].hop[0] = Loud;
    s.key = keys[(i + bank) % 6]; s.scale = scales[(i / 2 + bank) % 5]; if (bank == 3 && v % 3 == 1) s.scale = 4;
    s.route = bank == 0 ? (v % 5 == 4 ? 3 : 0) : bank == 2 ? (v % 4 == 3 ? 2 : v % 4) : (v + i % 2) % 5;
    s.speed = bank == 5 ? (v % 3 == 2 ? 4 : 2) : bank == 2 ? (v % 5 == 2 ? 1 : v % 5 == 4 ? 4 : 2) : bank == 6 && v % 4 == 3 ? 3 : 2;
    s.home = bank == 4 ? (v % 4 == 0 ? 0 : 3) : bank == 0 ? 2 + v % 2 : 3; s.octave = bank == 0 || bank == 1 ? 0 : bank == 2 ? 2 : bank == 5 ? 1 + v % 2 : 1;
    s.length = bank == 0 ? 0.55f - 0.04f * (float) (v % 5) : bank == 2 ? 0.25f + 0.05f * (float) (v % 6) : bank == 3 || bank == 5 ? 0.7f + 0.02f * (float) v : 0.35f + 0.03f * (float) v;
    s.swing = 0.08f * (float) ((i + v) % 5); s.wire = bank == 6 ? 0.2f + 0.05f * (float) (v % 7) : v % 3 == 2 ? 0.15f : 0.0f;
    if (bank == 6) { const int m = 1 + (i + v) % 7; const float a = 0.5f + s.wire * 0.5f; s.drunk = m & 1 ? a : 0; s.stoned = m & 2 ? a : 0; s.spaced = m & 4 ? a : 0; }
    if (bank == 5 && v % 2) s.spaced = 0.5f + s.wire * 0.5f;
    if (bank == 5 && s.speed == 4)                                                      // genug Toene, sonst doppelt so schnell
    {
        int heard = 0; State q = stateBefore (s, 0); for (int k = 0; k < 32; ++k) heard += advance (s, q, k).sounds ? 1 : 0; if (heard < 12) s.speed = 2;
    }
    static const int tones[kBanks][3] = { { 1, 1, 0 }, { 1, 0, 1 }, { 3, 0, 3 }, { 2, 2, 0 }, { 0, 2, 1 }, { 3, 2, 3 }, { 2, 3, 0 } }; p.tone = tones[bank][i % 3];
    s.seed = 1000u + (uint32_t) index; p.name = std::string (first[i % 20]) + " " + second[bank][i / 20]; return p;
}
inline Preset makePreset (int i) { return rollPreset (kKept[wrap (i, kNumPresets)]); }
} // namespace hay
