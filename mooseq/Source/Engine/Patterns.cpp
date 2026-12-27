#include "Patterns.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <sstream>

namespace copycow::patterns
{
namespace
{
    // notes: 0-5 chord degree, . rest.  accents / lengths / chances: one digit per step,
    // 9 is most. An empty string means the default for all steps.
    struct Recipe { const char *name, *notes, *accents, *lengths, *chances; };

    const Recipe recipes[] = {
        // Straight
        { "PLAIN GRAZING",     "0123012301230123", "8565756585657565", "", "" },
        { "UPHILL MOO",        "0123450123450123", "8566667566667566", "", "" },
        { "DOWNHILL MOO",      "5432105432105432", "8566667566667566", "", "" },
        { "THERE AND BACK",    "0123432101234321", "8565756585657565", "", "" },
        { "MILKING TIME",      "0213021302130213", "8575757585757575", "", "" },
        { "FENCE POSTS",       "0202131302021313", "9466846694668466", "", "" },
        // Groove
        { "MUDDY HOOFBEAT",    "02130420.0231420", "9564846395647465", "", "" },
        { "BARN DANCE",        "0..2.3.40..2.4.3", "9006070680060707", "9558585595585858", "" },
        { "CLOVER HOP",        "0.20.3.20.20.4.3", "9060807090608070", "4444444444444444", "" },
        { "TAIL SWISH",        "00.200.300.200.4", "9506950795069508", "6346346463463464", "" },
        { "HAYLOFT SHUFFLE",   "0.21.2300.21.234", "9076074580760745", "", "" },
        { "GATE CRASHER",      "0.0.2.0.3.0.2.4.", "9070806090708060", "8484848484848484", "" },
        // Bass and pulse
        { "HEAVY UDDER",       "0...0..00...0.2.", "9000800690008070", "9000900490009090", "" },
        { "NIGHT PASTURE",     "0000000030000020", "9535635395356363", "3333333333333333", "" },
        { "BULL CHARGE",       "0030002000300420", "9449449494494948", "4394394943943949", "" },
        { "MOLASSES",          "0.......3...2...", "8000000070007000", "9000000090009000", "" },
        { "TRACTOR PULL",      "0.000.000.000.23", "9046904690469078", "5055505550555055", "" },
        { "COWBELL COUSIN",    "3..3..3.3..3..3.", "9006007090060070", "3333333333333333", "" },
        // Crooked
        { "DRUNK HEIFER",      "03.14.0.25.1.30.", "8605705065040750", "", "9869769968796876" },
        { "BROKEN FENCE",      "0..45..0.3..1.5.", "9006700508004060", "3993993993993999", "" },
        { "SPILLED MILK",      "5.3.1..04.2..0.1", "8070600970600805", "", "9696966969696969" },
        { "LOOSE CATTLE",      "0525041503251405", "9474657484657475", "4444444444444444", "" },
        { "THISTLE FIELD",     "0.5.0.4.0.3.052.", "9050905090509057", "2929292929292929", "" },
        { "FULL MOON",         "0...2...4...5.31", "7000600050006054", "9000900090009099", "9999999999999799" },
    };

    int digit (const char* s, size_t i, int fallback)
    {
        return s[0] == 0 ? fallback : s[i] - '0';
    }

    Named build (const Recipe& r)
    {
        Named p;
        p.name = r.name;
        for (size_t i = 0; i < (size_t) numSteps; ++i)
        {
            auto& s = p.steps[i];
            s.degree   = r.notes[i] == '.' ? -1 : r.notes[i] - '0';
            s.velocity = s.degree < 0 ? 100 : std::clamp (digit (r.accents, i, 7) * 14, 1, 127);
            // 9 = a touch longer than the step, 5 = as set by GATE
            s.length   = s.degree < 0 ? 100 : digit (r.lengths, i, 5) * 20;
            s.chance   = s.degree < 0 || digit (r.chances, i, 9) == 9 ? 100 : digit (r.chances, i, 9) * 11;
        }
        return p;
    }

    const char* const adjectives[] = {
        "MUDDY", "SLEEPY", "GRUMPY", "HOLY", "COSMIC", "RUSTY", "TIPSY", "VELVET", "ROWDY", "FROSTY",
        "SNEAKY", "LUCKY", "GHOSTLY", "SPICY", "LAZY", "ELECTRIC", "WOBBLY", "MIGHTY", "CURIOUS", "SALTY",
        "FERAL", "GOLDEN", "BASHFUL", "TURBO", "MELLOW", "PSYCHIC", "DUSTY", "STUBBORN", "FLYING", "MIDNIGHT" };
    const char* const nouns[] = {
        "HOOFBEAT", "UDDER", "PASTURE", "CUD", "HEIFER", "BULL", "MOO", "TROUGH", "CALF", "HAYSTACK",
        "COWBELL", "BUTTERMILK", "STAMPEDE", "CLOVER", "TAIL", "BARN", "TRACTOR", "NOSTRIL", "MEADOW", "CHEESE",
        "SILO", "HORNS", "DAIRY", "RUMINATOR", "MANURE", "LASSO", "OXTAIL", "YOGURT", "STEER", "DUNGAREE" };
}

const std::vector<Named>& factory()
{
    static const std::vector<Named> all = []
    {
        std::vector<Named> v;
        for (auto& r : recipes)
            v.push_back (build (r));
        return v;
    }();
    return all;
}

const std::vector<Group>& groups()
{
    static const std::vector<Group> g { { "Straight", 0, 6 }, { "Groove", 6, 6 }, { "Bass and pulse", 12, 6 }, { "Crooked", 18, 6 } };
    return g;
}

Steps random (uint32_t seed, const Steps& previous)
{
    std::mt19937 rng (seed);
    const auto pick = [&rng] (int n) { return (int) (rng() % (uint32_t) n); };
    const auto maybe = [&pick] (int percent) { return pick (100) < percent; };

    // 1. A rhythm: evenly spread hits, turned a little, always starting on the one.
    const int cell = maybe (55) ? 8 : 16;
    const int hits = cell == 8 ? 4 + pick (5) : 8 + pick (9);
    std::array<bool, numSteps> hit {};
    for (int i = 0; i < cell; ++i)
        hit[(size_t) i] = (i * hits) % cell < hits;

    // 2. A melody: one clear shape per pattern.
    const int shape = pick (6), top = 2 + pick (4), low = pick (2) * pick (2);
    int walk = low, note = 0;
    const auto degreeFor = [&] (int i)
    {
        switch (shape)
        {
            case 0:  return low + note % (top + 1);                                        // climb
            case 1:  return top - note % (top + 1);                                        // fall
            case 2:  { const int p = 2 * top; const int k = note % p; return k <= top ? k : p - k; }   // there and back
            case 3:  return i % 4 == 0 ? 0 : 1 + pick (top);                               // drone with answers
            case 4:  return note % 2 == 0 ? low : 1 + (note / 2) % top;                    // pedal note
            default: walk = std::clamp (walk + pick (3) - 1 + (walk == low ? 1 : 0), 0, top); return walk;   // stroll
        }
    };

    const bool shortNotes = maybe (35);
    Steps s;
    for (int i = 0; i < cell; ++i)
    {
        auto& step = s[(size_t) i];
        if (! hit[(size_t) i])
        {
            step.degree = -1;
            continue;
        }
        step.degree = std::clamp (degreeFor (i), 0, numDegrees - 1);
        ++note;
        step.velocity = (i % 4 == 0 ? 112 : i % 2 == 0 ? 90 : 72) + pick (13) - 6;
        step.length = shortNotes ? 40 + pick (3) * 20 : (maybe (18) ? 180 : 100);
        step.chance = i % 4 != 0 && maybe (14) ? 50 + pick (4) * 10 : 100;
    }

    // 3. An 8-step idea comes back in the second half with a small twist.
    if (cell == 8)
    {
        for (size_t i = 0; i < 8; ++i)
            s[i + 8] = s[i];
        for (int n = 1 + pick (3); n > 0; --n)
        {
            auto& step = s[(size_t) (12 + pick (4))];
            if (step.degree < 0)
                step = { pick (top + 1), 84, 100, 100, false };
            else
                step.degree = std::clamp (step.degree + (maybe (50) ? 1 : -1) * (1 + pick (2)), 0, numDegrees - 1);
        }
    }

    for (size_t i = 0; i < s.size(); ++i)
        if (previous[i].locked)
            s[i] = previous[i];
    return s;
}

std::string randomName (uint32_t seed)
{
    std::mt19937 rng (seed ^ 0x5eedu);
    const auto a = rng() % std::size (adjectives), n = rng() % std::size (nouns);
    return std::string (adjectives[a]) + " " + nouns[n];
}

std::string nextName (const std::string& name)
{
    const auto space = name.find_last_of (' ');
    if (space != std::string::npos && space + 1 < name.size()
        && name.find_first_not_of ("0123456789", space + 1) == std::string::npos)
        return name.substr (0, space + 1) + std::to_string (std::atoi (name.c_str() + space + 1) + 1);
    return name + " 2";
}

std::string toText (const Steps& steps)
{
    std::string t;
    char buffer[48];
    for (auto& s : steps)
    {
        std::snprintf (buffer, sizeof buffer, "%d,%d,%d,%d,%d;", s.degree, s.velocity, s.length, s.chance, s.locked ? 1 : 0);
        t += buffer;
    }
    return t;
}

bool fromText (const std::string& text, Steps& result)
{
    std::istringstream in (text);
    Steps s;
    for (auto& step : s)
    {
        int d, v, l, c, k;
        char x1, x2, x3, x4, x5;
        if (! (in >> d >> x1 >> v >> x2 >> l >> x3 >> c >> x4 >> k >> x5) || x5 != ';')
            return false;
        step = { std::clamp (d, -1, numDegrees - 1), std::clamp (v, 1, 127), std::clamp (l, 5, 200), std::clamp (c, 0, 100), k != 0 };
    }
    result = s;
    return true;
}
}
