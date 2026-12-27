#include "Generators.h"

namespace fs
{
namespace
{
constexpr int LP = 0, HP = 1, BP = 2, NT = 3, LD = 4;

Step make (float hz, float reso, float drive, int type, float gate = 1.0f, float prob = 1.0f)
{
    Step s;
    s.cutoff = hzToNorm (hz); s.resonance = reso; s.drive = drive; s.type = type; s.gate = gate; s.probability = prob;
    s.sanitise();
    return s;
}

/** Shifts a cutoff in octaves, folding back at the edges of the useful range. */
float shifted (float norm, float octaves, float loHz = 60.0f, float hiHz = 16000.0f)
{
    const float lo = hzToNorm (loHz), hi = hzToNorm (hiHz);
    float v = norm + octaves / 9.965784f;
    if (v > hi) v = 2.0f * hi - v;
    if (v < lo) v = 2.0f * lo - v;
    return std::clamp (v, lo, hi);
}

Step rest (Step s) { s.enabled = false; return s; }

/** Phrase form: a one-bar motif becomes four quarters A - A' - A - B.
    `vary` makes a light variation, `turn` the closing turnaround. */
template <typename Motif, typename Vary, typename Turn>
Pattern phrase (Motif&& motif, Vary&& vary, Turn&& turn)
{
    std::array<Step, 4> m;
    for (int i = 0; i < 4; ++i) m[(size_t) i] = motif (i);
    Pattern p;
    for (int i = 0; i < 4; ++i)
    {
        const auto s = m[(size_t) i];
        p[(size_t) i]        = s;
        p[(size_t) (4 + i)]  = vary (s, i);
        p[(size_t) (8 + i)]  = s;
        p[(size_t) (12 + i)] = turn (s, i);
    }
    return p;
}

/** Evenly distributed hits (Euclidean rhythm). */
bool euclid (int i, int hits, int steps, int rotation) { return ((i + rotation) * hits) % steps < hits; }
} // namespace

//==============================================================================
Pattern randomize (RandomStyle style, uint64_t seed)
{
    Rng r (seed * 31 + (uint64_t) style * 7919 + 17);
    Pattern p;

    switch (style)
    {
        case RandomStyle::Subtle:
        {
            // A slow contour around one centre, small steps, gentle resonance.
            const float centre = hzToNorm (r.range (1200.0f, 5000.0f)), depth = r.range (0.04f, 0.10f), phase = r.next();
            const float cycles = r.chance (0.5f) ? 1.0f : 2.0f;
            for (int i = 0; i < 16; ++i)
            {
                auto& s = p[(size_t) i];
                s.cutoff = centre + depth * std::sin (6.2831853f * (phase + cycles * (float) i / 16.0f)) + r.range (-0.015f, 0.015f);
                s.resonance = r.range (0.08f, 0.28f);
                s.drive = r.range (0.0f, 0.08f);
                s.type = LP;
            }
            break;
        }
        case RandomStyle::Rhythmic:
        {
            // Bright accents on a Euclidean rhythm, darker steps in between, some gaps.
            const int hitChoices[] = { 3, 5, 6, 7 }, rotation = r.integer (8);
            const int hits = hitChoices[r.integer (4)] , len = r.chance (0.5f) ? 8 : 16;
            const float bright = r.range (2500.0f, 7500.0f), dark = r.range (180.0f, 650.0f), reso = r.range (0.25f, 0.6f);
            const int accentType = r.chance (0.3f) ? BP : LP;
            for (int i = 0; i < 16; ++i)
            {
                const bool hit = euclid (i % len, len == 8 ? std::min (hits, 5) : hits + 2, len, rotation) || i == 0;
                auto s = hit ? make (bright, reso + 0.12f, 0.2f, accentType, r.range (0.6f, 1.0f))
                             : make (dark, reso, 0.08f, LP, 1.0f, r.chance (0.3f) ? 0.7f : 1.0f);
                s.cutoff = shifted (s.cutoff, r.range (-0.3f, 0.3f));
                if (! hit && r.chance (0.15f)) s.enabled = false;
                p[(size_t) i] = s;
            }
            break;
        }
        case RandomStyle::Chaotic:
        {
            // Wide leaps, but every fourth step returns to an anchor so the bar still reads.
            const float anchor = r.range (300.0f, 900.0f);
            for (int i = 0; i < 16; ++i)
            {
                auto s = make (i % 4 == 0 ? anchor : 100.0f * std::exp2 (r.range (0.0f, 6.8f)), r.range (0.1f, 0.85f),
                               r.range (0.0f, 0.7f), r.integer (kNumTypes), r.range (0.3f, 1.0f), r.range (0.55f, 1.0f));
                if (i % 4 == 0) { s.probability = 1.0f; s.type = LD; }
                else if (r.chance (0.14f)) s.enabled = false;
                p[(size_t) i] = s;
            }
            break;
        }
        case RandomStyle::Acid:
        {
            const float root = r.range (220.0f, 480.0f), reso = r.range (0.65f, 0.85f);
            const float octaves[] = { 0.0f, 0.0f, 1.0f, 1.58f, 2.0f, 3.0f };
            for (int i = 0; i < 16; ++i)
            {
                const bool accent = i % 4 != 0 && r.chance (0.3f);
                auto s = make (root, reso + r.range (-0.08f, 0.08f), 0.3f, LD, r.chance (0.35f) ? 0.5f : 1.0f);
                s.cutoff = shifted (s.cutoff, accent ? r.range (2.5f, 3.6f) : octaves[r.integer (6)]);
                if (accent) { s.resonance = std::min (0.95f, reso + 0.12f); s.drive = r.range (0.45f, 0.7f); }
                p[(size_t) i] = s;
            }
            break;
        }
        case RandomStyle::Experimental:
        {
            // Two independent cycles of odd length, one for cutoff, one for type, drift against each other.
            const int lenC = 3 + r.integer (5), lenT = 2 + r.integer (4);
            float cuts[8]; int types[8];
            for (auto& c : cuts) c = hzToNorm (90.0f * std::exp2 (r.range (0.0f, 7.0f)));
            for (auto& t : types) t = r.integer (kNumTypes);
            for (int i = 0; i < 16; ++i)
            {
                auto& s = p[(size_t) i];
                s.cutoff = shifted (cuts[i % lenC], (float) (i / lenC) * r.range (-0.4f, 0.4f));
                s.type = types[i % lenT];
                s.resonance = 0.25f + 0.65f * (float) (i % lenT) / (float) lenT;
                s.drive = i % lenC == 0 ? r.range (0.3f, 0.8f) : r.range (0.0f, 0.25f);
                s.gate = i % lenT == 0 ? r.range (0.15f, 0.5f) : 1.0f;
                s.probability = r.chance (0.35f) ? r.range (0.3f, 0.8f) : 1.0f;
            }
            break;
        }
    }
    for (auto& s : p) s.sanitise();
    return p;
}

//==============================================================================
Pattern generateCharacter (CharacterStyle style, uint64_t seed)
{
    Rng r (seed * 131 + (uint64_t) style * 104729 + 5);
    Pattern p;

    switch (style)
    {
        case CharacterStyle::Groove:
        {
            // Open on the offbeat, closed on the beat, a small fill at the end.
            const float low = r.range (350.0f, 800.0f), high = r.range (3000.0f, 6500.0f), res = r.range (0.2f, 0.4f);
            const int offbeat = r.chance (0.7f) ? 2 : 3;
            p = phrase ([&] (int i) { return i == offbeat ? make (high, res + 0.15f, 0.22f, LP, r.range (0.7f, 1.0f))
                                                          : make (low * std::exp2 (r.range (-0.3f, 0.6f)), res, 0.12f, LP); },
                        [&] (Step s, int i) { if (i == 3) s.cutoff = shifted (s.cutoff, r.range (0.7f, 1.4f)); return s; },
                        [&] (Step s, int i) { if (i >= 2) { s.type = BP; s.cutoff = shifted (hzToNorm (low), 1.0f + (float) i * 0.7f); s.gate = 0.6f; } return s; });
            break;
        }
        case CharacterStyle::Acid:
        {
            const float root = r.range (240.0f, 420.0f), res = r.range (0.70f, 0.84f);
            const int accent = 1 + r.integer (3);
            p = phrase ([&] (int i) { const bool a = i == accent;
                                      return make (root * std::exp2 (a ? r.range (2.6f, 3.4f) : (float) r.integer (3) * 0.6f),
                                                   res + (a ? 0.12f : 0.0f), a ? 0.6f : 0.3f, LD, a ? 1.0f : r.range (0.5f, 0.9f)); },
                        [&] (Step s, int i) { if (i != accent && r.chance (0.6f)) s.cutoff = shifted (s.cutoff, 1.0f); return s; },
                        [&] (Step s, int i) { s.cutoff = shifted (hzToNorm (root), 0.8f + 0.85f * (float) i); s.resonance = std::min (0.95f, s.resonance + 0.05f); return s; });
            break;
        }
        case CharacterStyle::Liquid:
        {
            // One continuous wave with a slower one on top. Best with Glide.
            const float centre = hzToNorm (r.range (900.0f, 1800.0f)), d1 = r.range (0.12f, 0.19f), d2 = r.range (0.04f, 0.09f), ph = r.next();
            const float c2 = r.chance (0.5f) ? 3.0f : 2.0f;
            for (int i = 0; i < 16; ++i)
            {
                const float x = (float) i / 16.0f, w1 = std::sin (6.2831853f * (x + ph));
                auto& s = p[(size_t) i];
                s.cutoff = centre + d1 * w1 + d2 * std::sin (6.2831853f * (c2 * x + ph * 1.7f));
                s.resonance = 0.38f + 0.2f * w1;
                s.drive = 0.08f;
                s.type = i >= 8 && r.chance (0.25f) ? BP : LP;
            }
            break;
        }
        case CharacterStyle::Minimal:
        {
            // One colour, two or three events. The space between them is the pattern.
            const float bed = r.range (700.0f, 1500.0f);
            p.fill (make (bed, 0.15f, 0.05f, LP));
            const int spots[] = { 3, 6, 7, 10, 11, 14 };
            const int first = spots[r.integer (6)], second = spots[r.integer (6)];
            p[(size_t) first] = make (bed * r.range (3.0f, 6.0f), 0.45f, 0.15f, LP, 0.6f);
            p[(size_t) second] = make (bed * r.range (0.3f, 0.5f), 0.35f, 0.1f, LP, 1.0f, 0.75f);
            p[15] = make (bed * 2.5f, 0.55f, 0.1f, BP, 0.4f, 0.4f);
            break;
        }
        case CharacterStyle::Broken:
        {
            // 3+3+2 accents against the grid with holes and stutters.
            const float low = r.range (220.0f, 500.0f), high = r.range (2200.0f, 6000.0f);
            const bool accents[8] = { true, false, false, true, false, false, true, false };
            for (int i = 0; i < 16; ++i)
            {
                const bool a = accents[i % 8];
                auto s = a ? make (high, r.range (0.35f, 0.6f), 0.35f, r.chance (0.4f) ? BP : LP, r.range (0.45f, 0.9f))
                           : make (low, 0.3f, 0.15f, r.chance (0.2f) ? HP : LP, r.range (0.3f, 0.8f), r.range (0.5f, 0.95f));
                s.cutoff = shifted (s.cutoff, r.range (-0.5f, 0.5f));
                if (! a && r.chance (0.28f)) s = rest (s);
                p[(size_t) i] = s;
            }
            const int st = 8 + 2 * r.integer (3);                          // stutter: repeat one step three times
            for (int k = 1; k < 3; ++k) { p[(size_t) (st + k)] = p[(size_t) st]; p[(size_t) (st + k)].gate = 0.35f; }
            break;
        }
        case CharacterStyle::Industrial:
        {
            const float body = r.range (180.0f, 420.0f), clang = r.range (1400.0f, 3200.0f);
            p = phrase ([&] (int i) { return i % 2 == 0 ? make (body, 0.45f, 0.75f, LD, 0.55f)
                                                        : make (clang, r.range (0.6f, 0.85f), 0.85f, BP, r.range (0.25f, 0.5f)); },
                        [&] (Step s, int i) { if (i == 3) { s.type = NT; s.drive = 1.0f; } return s; },
                        [&] (Step s, int i) { if (i == 1) return rest (s); if (i >= 2) { s.type = HP; s.cutoff = hzToNorm (clang * (i == 2 ? 0.5f : 1.0f)); s.gate = 0.3f; } return s; });
            break;
        }
        case CharacterStyle::Hypnotic:
        {
            // A short cell of 3 or 5 steps rolls over the bar while the whole thing slowly opens.
            const int cell = r.chance (0.5f) ? 3 : 5;
            float offs[5]; for (auto& o : offs) o = r.range (0.0f, 2.2f);
            const float baseHz = r.range (350.0f, 700.0f), res = r.range (0.45f, 0.62f);
            for (int i = 0; i < 16; ++i)
            {
                const float arc = std::sin (3.1415927f * (float) i / 15.0f);
                p[(size_t) i] = make (baseHz * std::exp2 (offs[i % cell] + 0.8f * arc), res, 0.15f, i % cell == 0 ? LD : LP, i % cell == 1 ? 0.7f : 1.0f);
            }
            break;
        }
        case CharacterStyle::Chaos:
        {
            // Wild cells, but the second half answers the first in contrary motion.
            for (int i = 0; i < 8; ++i)
            {
                auto s = make (90.0f * std::exp2 (r.range (0.0f, 7.0f)), r.range (0.2f, 0.92f), r.range (0.0f, 0.9f),
                               r.integer (kNumTypes), r.range (0.15f, 1.0f), r.range (0.4f, 1.0f));
                if (i > 0 && r.chance (0.12f)) s.enabled = false;
                p[(size_t) i] = s;
                s.cutoff = clamp01 (2.0f * hzToNorm (1000.0f) - s.cutoff);
                if (r.chance (0.5f)) s.type = r.integer (kNumTypes);
                p[(size_t) (8 + i)] = s;
            }
            p[0].enabled = true; p[0].probability = 1.0f;
            break;
        }
    }
    for (auto& s : p) s.sanitise();
    return p;
}

//==============================================================================
Pattern stitch (const Pattern& source, float amount, int first, int last, uint64_t seed)
{
    amount = clamp01 (amount);
    first = std::clamp (first, 0, 15);
    last = std::clamp (last, first, 15);
    if (amount <= 0.001f) return source;

    Rng r (seed * 257 + 99);
    Pattern p = source;
    const int len = last - first + 1;
    const auto at = [&] (int i) -> Step& { return p[(size_t) (first + ((i % len) + len) % len)]; };

    // The step that stands out most from its neighbours is the pattern's hook.
    const auto interest = [&] (int i)
    {
        const auto& s = at (i);
        return std::abs (s.cutoff - at (i - 1).cutoff) + std::abs (s.cutoff - at (i + 1).cutoff) + 0.5f * s.resonance + 0.3f * s.drive;
    };
    int hook = 0;
    for (int i = 1; i < len; ++i) if (interest (i) > interest (hook)) hook = i;

    // Every operation touches only a few steps; `amount` sets how many operations happen and how far they go.
    const int operations = 1 + (int) std::lround (amount * 5.0f * (float) len / 16.0f + amount);
    for (int n = 0; n < operations; ++n)
    {
        const float pick = r.next() * (0.45f + 0.55f * amount);     // structural changes only at higher amounts
        const int i = r.integer (len);
        if (pick < 0.30f)                       // nudge cutoffs, contour stays recognisable
        {
            const float oct = r.range (0.3f, 0.4f + 1.4f * amount) * (r.chance (0.5f) ? 1.0f : -1.0f);
            for (int k = 0; k < std::min (len, 3); ++k) at (i + k).cutoff = shifted (at (i + k).cutoff, oct);
        }
        else if (pick < 0.45f)                  // repeat the hook elsewhere
        {
            const Step h = at (hook);
            at (hook + (r.chance (0.5f) ? 2 : 3)) = h;
        }
        else if (pick < 0.58f)                  // rhythmic gap or shortened step, never on the first step
        {
            auto& s = at (1 + r.integer (std::max (1, len - 1)));
            if (r.chance (0.5f) && len > 2) s.enabled = false; else s.gate = r.range (0.25f, 0.6f);
        }
        else if (pick < 0.72f)                  // swap neighbours
            std::swap (at (i), at (i + 1));
        else if (pick < 0.86f)                  // recolour a step
        {
            auto& s = at (i);
            s.type = (s.type + 1 + r.integer (kNumTypes - 1)) % kNumTypes;
            s.resonance = std::min (0.9f, s.resonance + 0.1f);
        }
        else if (len >= 4)                      // mirror: the second half of a group answers its first half
        {
            const int group = len >= 8 ? 8 : 4, start = r.integer (len / group) * group;
            for (int k = 0; k < group / 2; ++k) at (start + group - 1 - k) = at (start + k);
        }
    }

    // Never return an unchanged or an empty section.
    bool anyOn = false;
    for (int i = 0; i < len; ++i) anyOn |= at (i).enabled;
    if (! anyOn) at (0).enabled = true;
    if (p == source) at (r.integer (len)).cutoff = shifted (at (0).cutoff, 0.5f + amount);
    for (auto& s : p) s.sanitise();
    return p;
}

//==============================================================================
static Pattern fresh (int style, uint64_t seed)
{
    if (style <= 0 || style >= kNumStyles) style = 1 + (int) (hash64 (seed * 7 + 3) % (uint64_t) (kNumStyles - 1));
    const bool other = (hash64 (seed + 11) & 1) != 0;     // two styles have two recipes each
    switch (style)
    {
        case 1:  return randomize (RandomStyle::Subtle, seed);
        case 2:  return generateCharacter (CharacterStyle::Groove, seed);
        case 3:  return randomize (RandomStyle::Rhythmic, seed);
        case 4:  return generateCharacter (CharacterStyle::Minimal, seed);
        case 5:  return generateCharacter (CharacterStyle::Hypnotic, seed);
        case 6:  return generateCharacter (CharacterStyle::Liquid, seed);
        case 7:  return other ? randomize (RandomStyle::Acid, seed) : generateCharacter (CharacterStyle::Acid, seed);
        case 8:  return generateCharacter (CharacterStyle::Broken, seed);
        case 9:  return generateCharacter (CharacterStyle::Industrial, seed);
        case 10: return randomize (RandomStyle::Experimental, seed);
        default: return other ? randomize (RandomStyle::Chaotic, seed) : generateCharacter (CharacterStyle::Chaos, seed);
    }
}

Pattern grow (const Pattern& source, int style, float amount, uint64_t seed)
{
    amount = clamp01 (amount);
    if (amount <= 0.001f) return source;
    const Pattern born = fresh (style, seed);
    if (amount >= 0.995f) return born;

    Pattern p = stitch (source, std::min (1.0f, amount * 2.0f), 0, kNumSteps - 1, seed);
    const float share = (amount - 0.5f) * 2.0f;
    for (int i = 0; i < kNumSteps; ++i)
        if (hash01 (seed, (uint64_t) i, 4711) < share) p[(size_t) i] = born[(size_t) i];
    return p;
}

std::string funkyName (int style, uint64_t seed)
{
    static const char* const first[] = {
        "Funky", "Moody", "Udder", "Muddy", "Holy", "Disco", "Greasy", "Wobbly", "Sneaky", "Cosmic", "Rusty", "Sleepy", "Spicy", "Turbo",
        "Velvet", "Crispy", "Lazy", "Naughty", "Electric", "Grumpy", "Slippery", "Foggy", "Psychedelic", "Wonky", "Salty", "Midnight",
        "Raving", "Sticky", "Dusty", "Hungry", "Barefoot", "Neon", "Bouncy", "Feral", "Lunar", "Groovy", "Tipsy", "Haunted", "Juicy", "Organic" };
    static const char* const second[] = {
        "Cow", "Tractor", "Udder", "Pasture", "Barn", "Turnip", "Goat", "Haystack", "Milkshake", "Rooster", "Cowbell", "Pitchfork", "Manure", "Fence",
        "Scarecrow", "Chicken", "Potato", "Hoof", "Silo", "Buttermilk", "Bull", "Meadow", "Wellies", "Farmer", "Calf", "Cheese", "Pumpkin", "Donkey",
        "Compost", "Yodel", "Beetroot", "Duck", "Mudbath", "Harvest", "Combine", "Gherkin", "Piglet", "Windmill", "Cabbage", "Truffle" };
    static const char* const third[] = {
        "Boogie", "Shuffle", "Stomp", "Parade", "Rave", "Wiggle", "Deluxe", "Trip", "Jam", "Express", "Affair", "Riot", "Bounce", "Session", "Dub", "Machine" };
    Rng r (seed * 977 + (uint64_t) style * 31 + 5);
    std::string a = first[r.integer (40)], b = second[r.integer (40)];
    if (a == b) b = "Cow";
    std::string name = a + " " + b;
    if (r.chance (0.45f)) name += std::string (" ") + third[r.integer (16)];
    return name;
}
} // namespace fs
