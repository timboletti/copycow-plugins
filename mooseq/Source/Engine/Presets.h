#pragma once
#include "Types.h"
#include <iterator>
#include <random>
#include <string>

/** Hand-made belts, each with its own way through the herd. A recipe is a belt and a way; the presets are the
    recipes that really differ from each other. Not for the audio thread. */
namespace copycow::presets
{
inline constexpr int numBanks = 7, perBank = 60, numRecipes = numBanks * perBank;
inline constexpr std::array<const char*, numBanks> bankNames { "CLASSIC", "GROOVE", "BASS", "BOUNCE", "ODD LOOPS", "SPARSE", "GONE" };

/** Everything a preset or RANDOM sets. */
struct Preset
{
    std::string name;
    Belt belt {};
    int order = onward, climb = 1, rate = defaultDivision;
    int gate = 50, swing = 0, wild = 0, marbles = 0, memory = 70, drunk = 0, stoned = 0, spaced = 0;   // percent
    int length = 0;                                                                // position in lengths
    std::array<uint8_t, maxParts> figs {};                                         // RANDOM: one for every part
    bool skip = false, restart = true;
    uint32_t seed = 1;
};

/** One letter per place: h hay, a apple, p pumpkin, t turnip, c chili, s salt, m marble, r trough, . empty.
    Capitals are two at once: A apple and salt, P pumpkin and salt, C chili and salt, K chili and apple,
    B chili and pumpkin, T trough and turnip, R trough and salt, L apple and turnip, M marble and chili */
inline Belt beltOf (const char* text)
{
    static const std::string single = ".haptcsmr", pairs = "APCKBTRLM";
    static constexpr Foods two[] = { bit (apple) | bit (salt), bit (pumpkin) | bit (salt), bit (chili) | bit (salt), bit (chili) | bit (apple), bit (chili) | bit (pumpkin),
                                     bit (trough) | bit (turnip), bit (trough) | bit (salt), bit (apple) | bit (turnip), bit (marble) | bit (chili) };
    Belt b {};
    for (size_t i = 0; i < b.size(); ++i)
    {
        const auto n = single.find (text[i]);
        b[i] = n != std::string::npos ? bit ((Food) n) : two[pairs.find (text[i])];
    }
    return b;
}

inline const char* const belts[numBanks][10] = {
    { "hhhhhhhhhhhhhhhh", "shhhshhhshhhshhh", "hhahhhahhhahhhah", "shhahhshhahhshha", "hhhahhhahhhahhca", "shahshahshahshah", "hhhhahhhhhhhahha", "shhhahhhshhhahhK", "hAhahAhahAhahAha", "shhshhshhshhshhh" },
    { "R..h.h..s..h.ha.", "h.hs..h.h.hs.a..", "s.ahs.ahR.ahs.hc", "h..h..s.h..h.Ah.", "s.hhr.h.s.hhr.ca", "hh.shh.shh.Ahh.s", "s..s..h.R..s.h.a", "h.s.hhs.h.s.ahsC", "sh.hsh.hsh.Ash.K", "..s.h.R...s.hhsA" },
    { "P..p..h.P..p.h.a", "P.p.h.p.P.p.hpa.", "p.hp.hp.P.hp.hph", "pppPppphpppPppha", "t..p..h.t..p.p.h", "p.p.P.p.p.p.P.pB", "s..pp..hs..pp.hA", "ph.ph.p.ph.ph.pB", "p...P...p..pP..h", "pp.h.pp.h.pp.hah" },
    { "h.c.h.c.h.c.h.cA", "s.ahK.ahs.ahK.ah", "chhhchhhChhhchhh", "h.hch.hah.hch.AK", "s.c.a.c.s.c.a.hC", "hachhachhachhacR", "c..a..c.C..a..cs", "R.hca.hcR.hca.cK", "ah.cah.cah.cah.s", "h.As.c.ah.As.cc." },
    { "shaha...........", "hhsahhc.........", "shhahhshhK......", "RhahhhchA.......", "shhahchhashm....", "Rhhahhahhshch...", "thhAhs..........", "shchahhhsam.....", "hahshhahshhacsh.", "sph.hphahp......" },
    { "T...h...t...a...", "h.......L..h....", "t.....h.T.....a.", "s..t....h..L....", "T...t..ht...t..m", "h..a......r..m..", "t.......T...h.a.", "....t..h....L..a", "r...m...h...m..a", "t..h..T..h..t..." },
    { "mhmhmcmhmhmamhmc", "smhcmahmRmhcmahm", "m.mM.m.am.mM.m.s", "hmcahmKahmcahmKa", "c.m.a.m.C.m.B.mc", "mmhmmhmmsmmMmmhA", "s.m.cam.R.m.cpmC", "apapmcmhapapmKms", "Tm.ctm.atm.ctm.R", "cmpacmpaKmpacmBs" } };

inline const char* const firstNames[20] = { "DIZZY", "TIPSY", "HUNGRY", "LOOSE", "SUNBURNT", "RUSTY", "WOBBLY", "GIDDY", "CROOKED", "SNEEZY", "GRUMPY", "SPOTTED", "LAZY", "MUDDY", "NOSY", "SHAGGY", "CHEEKY", "BAREFOOT", "SLEEPY", "SALTY" };
inline const char* const secondNames[numBanks][3] = { { "BREAKFAST", "PICNIC", "LADLE" }, { "HOOFBEAT", "BARN DANCE", "CANTEEN" }, { "BELLY", "PUMPKIN", "TROUGH" }, { "CHILI", "HICCUP", "POPCORN" }, { "LEFTOVERS", "CUTLERY", "SEVENTH COW" }, { "SIESTA", "NIGHT SNACK", "LAST BITE" }, { "FEAST", "MUNCHIES", "MUSHROOM" } };

/** The number of a recipe never changes: seed, name and sound depend on it. */
inline Preset recipe (int index)
{
    index = (index % numRecipes + numRecipes) % numRecipes;
    const int bank = index / perBank, i = index % perBank, b = i % 10, v = i / 10;
    static constexpr int e8 = 10, t8 = 11, s16 = 13, t16 = 14, t32 = 16;
    struct Way { int order, climb, rate, gate, swing; };
    static constexpr Way ways[numBanks][6] = {
        { { onward, 2, s16, 50, 0 },   { thereAndBack, 2, s16, 45, 10 }, { backward, 3, s16, 40, 0 },  { outIn, 2, s16, 55, 0 },     { leader, 2, t16, 50, 0 },    { diceOrder, 2, s16, 45, 15 } },
        { { onward, 1, s16, 45, 25 },  { leader, 2, s16, 40, 30 },   { thereAndBack, 1, s16, 60, 35 }, { asPlayed, 2, s16, 50, 20 }, { choir, 1, s16, 35, 25 },    { diceOrder, 1, s16, 50, 40 } },
        { { onward, 1, s16, 55, 0 },   { leader, 1, s16, 45, 15 },   { backward, 1, s16, 60, 0 },      { inOut, 1, s16, 40, 20 },    { asPlayed, 1, t16, 50, 0 },  { diceOrder, 1, s16, 50, 10 } },
        { { onward, 2, s16, 50, 10 },  { outIn, 2, s16, 40, 0 },     { thereAndBack, 2, e8, 45, 0 },   { choir, 1, s16, 30, 15 },    { leader, 2, s16, 50, 20 },   { diceOrder, 3, s16, 40, 0 } },
        { { onward, 1, s16, 50, 0 },   { thereAndBack, 1, s16, 55, 0 }, { onward, 2, s16, 40, 10 },    { leader, 2, s16, 45, 0 },    { backward, 1, t16, 50, 0 },  { outIn, 1, e8, 60, 0 } },
        { { onward, 1, s16, 90, 0 },   { choir, 1, s16, 95, 0 },     { thereAndBack, 2, s16, 85, 0 },  { choir, 2, s16, 80, 10 },    { diceOrder, 2, s16, 100, 0 }, { asPlayed, 2, t16, 90, 0 } },
        { { onward, 2, s16, 45, 10 },  { diceOrder, 3, s16, 40, 0 }, { thereAndBack, 2, t16, 50, 0 },  { leader, 3, s16, 35, 20 },   { inOut, 2, t8, 50, 0 },      { diceOrder, 2, t32, 60, 0 } } };

    const auto& w = ways[bank][v];
    Preset p;
    p.name = std::string (firstNames[i % 20]) + " " + secondNames[bank][i / 20];
    p.belt = beltOf (belts[bank][b]);
    p.order = w.order;
    p.climb = std::min (4, w.climb + (bank != 2 && b == 8 ? 1 : 0));
    p.rate = w.rate;
    p.gate = std::min (100, w.gate + 3 * (b % 4));
    p.swing = w.swing + (bank == 1 ? 3 * (b % 3) : 0);
    p.skip = bank == 4;
    p.restart = bank != 5;                               // few notes: let the way go on over the bars
    p.seed = 1000u + (uint32_t) index;
    if (bank == 6)
    {
        const int moods = 1 + (b + v) % 7;
        p.wild = 20 + 6 * ((b + 2 * v) % 6);
        const int strength = 50 + p.wild / 2;
        p.drunk = moods & 1 ? strength : 0; p.stoned = moods & 2 ? strength : 0; p.spaced = moods & 4 ? strength : 0;
    }
    else if (v == 5)
        p.wild = 12;
    if (bank != 6 && b == 5 && v % 2 == 1)               // a handful of marbles here and there
        p.marbles = 30;
    if (bank == 6 && v >= 3)
    {
        p.marbles = 25 + 5 * b;
        p.memory = 90 - 10 * (b % 5);
    }
    if (bank == 5 && v % 2 == 0)
        p.spaced = 50;
    return p;
}

/** The recipes in the list, sorted by bank. */
inline constexpr int chosen[] = {
    0, 3, 10, 20, 48, 57,
    60, 62, 63, 64, 71, 77, 78, 79, 85, 103, 109,
    120, 123, 126, 128, 129, 134, 137, 141, 142, 155, 161, 164, 167, 168,
    181, 186, 187, 188, 189, 192, 193, 194, 195, 200, 201, 203, 205, 206, 208, 209, 220,
    241, 243, 249, 265, 272, 278, 287, 288, 292, 295, 296,
    300, 301, 302, 305, 311, 318, 319, 329, 333, 335, 337, 353, 354, 356, 357, 358,
    362, 366, 368, 369, 374, 376, 377, 380, 395, 402, 405, 413, 419 };
inline constexpr int total = (int) std::size (chosen);

inline Preset make (int index)
{
    auto p = recipe (chosen[(index % total + total) % total]);
    p.order = p.order == inOut ? (int) outIn : p.order == asPlayed ? (int) stairs : p.order;   // the two that left with 1.3.0
    return p;
}
inline constexpr int bankOf (int index)     { return chosen[index] / perBank; }
/** Position of the bank's first preset; numBanks gives the end of the list. */
inline constexpr int firstOf (int bank)
{
    int i = 0;
    while (i < total && bankOf (i) < bank)
        ++i;
    return i;
}
/** Position of a preset, -1 if there is none of that name. */
inline int find (const std::string& name)
{
    for (int i = 0; i < total; ++i)
        if (make (i).name == name)
            return i;
    return -1;
}

/** The first one a new instance plays: something straight. */
inline constexpr int start = 1;

/** Something new to eat and another way through the herd, built on one of the hand-made belts so that it
    stays music. Everything that is about time and mood is left to the player. */
inline Preset random (uint32_t seed)
{
    std::mt19937 r (seed);
    const auto below = [&r] (int n) { return (int) (r() % (uint32_t) n); };
    auto p = recipe (below (numRecipes));
    for (auto& foods : p.belt)
    {
        static constexpr Food pot[] = { apple, apple, chili, salt, salt, pumpkin, turnip, marble, trough };
        const int x = below (100);
        if (x < 7)                      foods = foods == 0 ? bit (hay) : Foods (0);
        else if (x < 18 && foods != 0)  foods = bit (pot[below (9)]);
        else if (x < 28 && foods != 0)  foods = with (foods, pot[below (9)]);
    }
    int full = 0;
    for (auto f : p.belt)
        full += f != 0 ? 1 : 0;
    if (full < 3)
        for (size_t i : { 0u, 4u, 8u })
            p.belt[i] = bit (hay);
    static constexpr int orders[] = { onward, onward, backward, thereAndBack, thereAndBack, outIn, leader, leader, stairs, split, stroll, shuffle, diceOrder, choir };
    for (auto& f : p.figs)
        f = (uint8_t) orders[below ((int) std::size (orders))];
    p.order = p.figs[0];
    p.climb = 1 + below (3);
    p.seed = r();
    const int first = below (20), bank = below (numBanks), second = below (3);
    p.name = std::string (firstNames[first]) + " " + secondNames[bank][second];
    return p;
}
}
