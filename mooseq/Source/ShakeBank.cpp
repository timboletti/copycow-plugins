#include "ShakeBank.h"
#include "Engine/Presets.h"

using namespace copycow;
using namespace milkshake;

namespace
{
    float note (int index) { return (float) index / (float) (kNumNotes - 1); }
    enum { bars8 = 0, bars4 = 2, bars2 = 4, bar = 7, half = 12, quarter = 17 };
    Slot make (int shape, int time, int target, float depth) { Slot s; s.shape = shape; s.rate = note (time); s.target = target; s.depth = depth; return s; }
    ModSet shaken (std::initializer_list<Slot> slots)
    {
        auto s = ShakeBank::blank();
        int i = 0;
        for (auto& slot : slots)
            s.slot[i++] = slot;
        return s;
    }
    /** "CREAM" -> "CREAM 2" -> "CREAM 3" */
    juce::String nextName (const juce::String& name)
    {
        const auto last = name.fromLastOccurrenceOf (" ", false, false);
        return last.isNotEmpty() && last.containsOnly ("0123456789") ? name.upToLastOccurrenceOf (" ", true, false) + juce::String (last.getIntValue() + 1) : name + " 2";
    }
    Slot with (Slot s, int target, float amount) { s.extra[target] = amount; return s; }
}

ModSet ShakeBank::blank()
{
    ModSet s;
    const Slot start[] = { make (Sine, bar, targetGate, 0),    make (Wander, bars2, targetVelocity, 0), make (Hit, bar, targetNote, 0),    make (Random, quarter, targetChance, 0),
                           make (Wander, bars2, targetSwing, 0), make (Sine, bars2, targetWild, 0),     make (Hit, quarter, targetOctave, 0), make (Dice, quarter, firstRate, 0) };
    std::copy (std::begin (start), std::end (start), std::begin (s.slot));
    return s;
}

const std::vector<ShakeBank::Named>& ShakeBank::factory()
{
    static const std::vector<Named> list {
        { "EMPTY GLASS",    blank() },
        { "SLOW CHURN",     shaken ({ make (Sine, bars4, targetGate, .6f), make (Wander, bars2, targetVelocity, .5f) }) },
        { "VANILLA SWELL",  shaken ({ with (make (Triangle, bars2, targetVelocity, .8f), targetGate, .4f) }) },
        { "HOOF DRUMMER",   shaken ({ make (SawDown, quarter, targetVelocity, .7f), make (Square, bar, targetGate, -.4f) }) },
        { "TWO FARMS",      shaken ({ make (Square, bars2, targetNote, .4f), make (Sine, bar, targetGate, .3f) }) },
        { "COW ESCALATOR",  shaken ({ make (SawUp, bars2, targetNote, .6f), make (SawUp, bars2, targetVelocity, .4f) }) },
        { "TIPSY MILKMAID", shaken ({ make (Wander, bar, targetSwing, .9f), make (Wander, half, targetVelocity, .5f), make (Dice, quarter, targetGate, .3f) }) },
        { "CREAMY GATES",   shaken ({ make (SawUp, bar, targetGate, .9f), make (Triangle, bars4, targetVelocity, .3f) }) },
        { "LOST CALVES",    shaken ({ make (Triangle, bars4, targetChance, -.9f), make (Dice, quarter, targetVelocity, .4f) }) },
        { "WILD BERRY",     shaken ({ make (SawUp, bars8, targetWild, .9f), make (Sine, bars4, targetMarbles, .7f) }) },
        { "HARD PRESSED",   shaken ({ with (make (Follow, bars4, targetGate, .6f), targetVelocity, .3f), make (Hit, bar, targetNote, .4f) }) },
        { "FULL SHAKER",    shaken ({ make (Sine, bars8, firstRate + 1, .4f), make (Wander, bar, targetNote, .4f), make (Random, quarter, targetGate, .5f), make (Dice, quarter, targetVelocity, .4f), make (Wander, bars2, targetSwing, .6f) }) } };
    return list;
}

bool ShakeBank::same (const ModSet& a, const ModSet& b)
{
    for (int i = 0; i < kMods; ++i)
    {
        const auto &x = a.slot[i], &y = b.slot[i];
        if (a.on[(size_t) i] != b.on[(size_t) i] || x.range != y.range || x.shape != y.shape || x.sync != y.sync || x.target != y.target || std::abs (x.rate - y.rate) > 0.0006f || std::abs (x.depth - y.depth) > 0.0006f)
            return false;
        for (int t = 0; t < allTargets; ++t)
            if (std::abs (x.extra[t] - y.extra[t]) > 0.0006f)
                return false;
    }
    return true;
}

void ShakeBank::add (juce::String name, const ModSet& s)
{
    if ((int) user.size() >= maxUser)
        user.erase (user.begin());
    user.push_back ({ std::move (name), s });
    current = size() - 1;
}

bool ShakeBank::sync (const ModSet& s)
{
    if (same (s, at (current).settings))
        return false;
    if (current < numFactory())
        add (juce::String (nextName (currentName())), s);
    else
        user[(size_t) (current - numFactory())].settings = s;
    return true;
}

const ModSet& ShakeBank::addRandom (uint32_t seed)
{
    static const char* const drinks[] = { "SHAKE", "LATTE", "FRAPPE", "MALT", "SMOOTHIE", "FLOAT", "LASSI", "KEFIR", "CREAM", "SLUSH", "WHEY", "CUSTARD", "FOAM", "GULP", "SLURP" };
    juce::Random r ((juce::int64) seed);

    juce::Array<int> pool, slots { 0, 1, 2, 3, 4, 5, 6, 7 };
    for (int t = 0; t < (int) numTargets; ++t)
        pool.add (t);

    auto s = blank();
    for (int count = juce::jmin (pool.size(), 2 + r.nextInt (4)); --count >= 0;)
    {
        auto& slot = s.slot[slots.removeAndReturn (r.nextInt (slots.size()))];
        slot.target = pool.removeAndReturn (r.nextInt (pool.size()));
        slot.shape = r.nextInt (kNumShapes);
        slot.sync = r.nextFloat() < 0.85f;
        slot.rate = slot.sync ? note (2 + r.nextInt (18)) : 0.15f + 0.4f * r.nextFloat();
        slot.depth = 0.3f + 0.05f * (float) r.nextInt (9);
        if (slot.target == targetOctave)        slot.depth *= 0.5f;       // the melody shouldn't get lost
        if (slot.target == targetChance)        slot.depth = -slot.depth; // most steps are at 100 % already
        else if (r.nextFloat() < 0.35f)         slot.depth = -slot.depth;
    }
    const auto adjective = juce::String (presets::firstNames[r.nextInt (20)]);
    add (adjective + " " + drinks[r.nextInt ((int) std::size (drinks))], s);
    return at (current).settings;
}

void ShakeBank::save (juce::XmlElement& xml) const
{
    if (current < numFactory()) xml.setAttribute ("shake", currentName());
    else                        xml.setAttribute ("ownShake", current - numFactory());

    for (auto& p : user)
    {
        auto* e = xml.createNewChildElement ("SHAKE");
        e->setAttribute ("name", p.name);
        e->setAttribute ("version", 3);
        for (int i = 0; i < kMods; ++i)
        {
            const auto& s = p.settings.slot[i];
            auto* m = e->createNewChildElement ("MOD");
            m->setAttribute ("on", p.settings.on[(size_t) i] ? 1 : 0);
            m->setAttribute ("range", s.range);
            m->setAttribute ("shape", kShapeNames[s.shape]);
            m->setAttribute ("sync", s.sync ? 1 : 0);
            m->setAttribute ("rate", s.rate);
            m->setAttribute ("depth", s.depth);
            m->setAttribute ("target", targetNames[(size_t) s.target]);
            for (size_t t = 0; t < targetNames.size(); ++t)
                if (std::abs (s.extra[t]) > 0.0006f)
                    m->setAttribute (juce::String ("to") + juce::String (targetNames[t]).removeCharacters (" "), s.extra[t]);
        }
    }
}

void ShakeBank::load (const juce::XmlElement& xml)
{
    reset();
    for (auto* e : xml.getChildWithTagNameIterator ("SHAKE"))
    {
        Named p { e->getStringAttribute ("name", "SHAKE").substring (0, 40), blank() };
        int i = 0;
        for (auto* m : e->getChildWithTagNameIterator ("MOD"))
        {
            if (i == kMods)
                break;
            p.settings.on[(size_t) i] = m->getIntAttribute ("on", 1) != 0;
            const int next = (i + 1) % kMods;
            auto& s = p.settings.slot[i++];
            s.range = juce::jlimit (1, 4, m->getIntAttribute ("range", 1));
            for (int k = 0; k < kNumShapes; ++k)
                if (m->getStringAttribute ("shape") == kShapeNames[k])
                    s.shape = k;
            s.sync  = m->getIntAttribute ("sync", 1) != 0;
            s.rate  = juce::jlimit (0.0f, 1.0f, (float) m->getDoubleAttribute ("rate", 0.2));
            const bool before3 = e->getIntAttribute ("version") < 3;    // 16 note values, NEXT RATE and NEXT DEPTH
            if (before3 && s.sync)
                s.rate = rateFromV1 (s.rate);
            s.depth = juce::jlimit (-1.0f, 1.0f, (float) m->getDoubleAttribute ("depth"));
            for (size_t t = 0; t < targetNames.size(); ++t)
            {
                if (m->getStringAttribute ("target") == targetNames[t])
                    s.target = (int) t;
                s.extra[t] = juce::jlimit (-1.0f, 1.0f, (float) m->getDoubleAttribute (juce::String ("to") + juce::String (targetNames[t]).removeCharacters (" ")));
            }
            if (before3)
                for (auto [name, id, target] : { std::tuple { "NEXT RATE", "toNEXTRATE", (int) firstRate }, { "NEXT DEPTH", "toNEXTDEPTH", (int) firstDepth } })
                {
                    if (m->getStringAttribute ("target") == name)
                        s.target = target + next;
                    if (m->hasAttribute (id))
                        s.extra[target + next] = juce::jlimit (-1.0f, 1.0f, (float) m->getDoubleAttribute (id));
                }
        }
        if ((int) user.size() < maxUser)
            user.push_back (std::move (p));
    }
    if (xml.hasAttribute ("ownShake"))
        current = juce::jlimit (0, size() - 1, numFactory() + xml.getIntAttribute ("ownShake"));
    else
        for (int i = 0; i < numFactory(); ++i)
            if (xml.getStringAttribute ("shake") == at (i).name)
                current = i;
}
