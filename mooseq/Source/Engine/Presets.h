#pragma once
#include "Types.h"
#include <random>
#include <string>

/** 420 presets, 7 banks of 60: hand-made belts, each with its own way through the herd. Not for the audio thread. */
namespace copycow::presets
{
inline constexpr int numBanks = 7, perBank = 60, total = numBanks * perBank;
inline constexpr std::array<const char*, numBanks> bankNames { "CLASSIC", "GROOVE", "BASS", "BOUNCE", "ODD LOOPS", "SPARSE", "GONE" };

/** Everything a preset or RANDOM sets. */
struct Preset
{
    std::string name;
    Belt belt {};
    int order = onward, climb = 1, rate = defaultDivision;
    int gate = 50, swing = 0, wild = 0;                  // percent
    bool drunk = false, stoned = false, spaced = false, skip = false;
    uint32_t seed = 1;
};

/** One letter per place: h hay, a apple, p pumpkin, t turnip, c chili, s salt, m marble, . empty */
inline Belt beltOf (const char* text)
{
    static const std::string letters = ".haptcsm";
    Belt b {};
    for (size_t i = 0; i < b.size(); ++i)
        b[i] = (uint8_t) letters.find (text[i]);
    return b;
}

inline const char* const belts[numBanks][10] = {
    { "hhhhhhhhhhhhhhhh", "shhhshhhshhhshhh", "hhahhhahhhahhhah", "shhahhshhahhshha", "hhhahhhahhhahhca", "shahshahshahshah", "hhhhahhhhhhhahha", "shhhahhhshhhahhc", "hahahahahahahaha", "shhshhshhshhshhh" },
    { "s..h.h..s..h.ha.", "h.hs..h.h.hs.a..", "s.ahs.ahs.ahs.hc", "h..h..s.h..h.as.", "s.hhs.h.s.hhs.ca", "hh.shh.shh.ahh.s", "s..s..h.s..s.h.a", "h.s.hhs.h.s.ahsc", "sh.hsh.hsh.ash.c", "..s.h.s...s.hhsa" },
    { "p..p..h.p..p.h.a", "s.p.h.p.s.p.hpa.", "p.hp.hp.p.hp.hph", "pppsppphpppsppha", "t..p..h.t..p.p.h", "p.p.s.p.p.p.s.pc", "s..pp..hs..pp.ha", "ph.ph.p.ph.ph.pa", "p...s...p..ps..h", "pp.h.pp.h.pp.hah" },
    { "h.c.h.c.h.c.h.ca", "s.ahc.ahs.ahc.ah", "chhhchhhchhhchhh", "h.hch.hah.hch.ac", "s.c.a.c.s.c.a.hc", "hachhachhachhach", "c..a..c.c..a..cs", "s.hca.hcs.hca.cc", "ah.cah.cah.cah.s", "h.as.c.ah.as.cc." },
    { "shaha...........", "hhsahhc.........", "shhahhshhc......", "hshahhchs.......", "shhahchhashm....", "shhahhahhshch...", "thhahs..........", "shchahhhsam.....", "hahshhahshhacsh.", "sph.hphahp......" },
    { "t...h...t...a...", "h.......a..h....", "t.....h.t.....a.", "s..t....h..t....", "t...t..ht...t..m", "h..a......h..m..", "t.......t...h.a.", "....t..h....t..a", "h...m...h...m..a", "t..h..t..h..t..." },
    { "mhmhmcmhmhmamhmc", "smhcmahmsmhcmahm", "m.mc.m.am.mc.m.s", "hmcahmcahmcahmca", "c.m.a.m.c.m.p.mc", "mmhmmhmmsmmcmmha", "s.m.cam.s.m.cpmc", "apapmcmhapapmcms", "tm.ctm.atm.ctm.s", "cmpacmpacmpacmps" } };

inline const char* const firstNames[20] = { "DIZZY", "TIPSY", "HUNGRY", "LOOSE", "SUNBURNT", "RUSTY", "WOBBLY", "GIDDY", "CROOKED", "SNEEZY", "GRUMPY", "SPOTTED", "LAZY", "MUDDY", "NOSY", "SHAGGY", "CHEEKY", "BAREFOOT", "SLEEPY", "SALTY" };
inline const char* const secondNames[numBanks][3] = { { "BREAKFAST", "PICNIC", "LADLE" }, { "HOOFBEAT", "BARN DANCE", "CANTEEN" }, { "BELLY", "PUMPKIN", "TROUGH" }, { "CHILI", "HICCUP", "POPCORN" }, { "LEFTOVERS", "CUTLERY", "SEVENTH COW" }, { "SIESTA", "NIGHT SNACK", "LAST BITE" }, { "FEAST", "MUNCHIES", "MUSHROOM" } };

inline Preset make (int index)
{
    index = (index % total + total) % total;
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
    p.seed = 1000u + (uint32_t) index;
    if (bank == 6)
    {
        const int moods = 1 + (b + v) % 7;
        p.drunk = moods & 1; p.stoned = moods & 2; p.spaced = moods & 4;
        p.wild = 20 + 6 * ((b + 2 * v) % 6);
    }
    else if (v == 5)
        p.wild = 12;
    if (bank == 5 && v % 2 == 0)
        p.spaced = true;
    return p;
}

/** Something new to eat, built on one of the hand-made belts so that it stays music. */
inline Preset random (uint32_t seed)
{
    std::mt19937 r (seed);
    const auto below = [&r] (int n) { return (int) (r() % (uint32_t) n); };
    auto p = make (below (total));
    for (auto& f : p.belt)
    {
        const int x = below (100);
        if (x < 7)       f = f == empty ? (uint8_t) hay : (uint8_t) empty;
        else if (x < 22 && f != empty)
        {
            static constexpr Food pot[] = { apple, apple, chili, salt, salt, pumpkin, turnip, marble };
            f = pot[below (8)];
        }
    }
    int foods = 0;
    for (auto f : p.belt)
        foods += f != empty ? 1 : 0;
    if (foods < 3)
        for (size_t i : { 0u, 4u, 8u })
            p.belt[i] = hay;
    static constexpr int orders[] = { onward, onward, backward, thereAndBack, thereAndBack, outIn, inOut, leader, leader, asPlayed, diceOrder, choir };
    p.order = orders[below (12)];
    p.climb = 1 + below (3);
    p.gate = 30 + below (45);
    p.swing = below (3) ? below (12) : 20 + below (25);
    p.wild = below (3) ? 0 : 10 + below (35);
    const int moods = below (2) ? 0 : 1 + below (7);
    p.drunk = moods & 1; p.stoned = moods & 2; p.spaced = moods & 4;
    p.seed = r();
    p.name = std::string (firstNames[below (20)]) + " " + secondNames[below (numBanks)][below (3)];
    return p;
}
}
