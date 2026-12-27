#pragma once
#include <juce_core/juce_core.h>
#include "Engine/Shaker.h"

/** The knobs of all modulators, and which of them are switched on. */
struct ModSet : milkshake::Settings
{
    ModSet() { on.fill (true); }
    std::array<bool, milkshake::kMods> on;

    /** As the engine should play it: switched off means no effect. */
    milkshake::Settings playing() const
    {
        milkshake::Settings s = *this;
        for (size_t i = 0; i < on.size(); ++i)
            if (! on[i])
            {
                s.slot[i].depth = 0;
                std::fill (std::begin (s.slot[i].extra), std::end (s.slot[i].extra), 0.0f);
            }
        return s;
    }
    /** Has an amount anywhere, no matter if it is switched on. */
    bool hasAmount (int modulator) const
    {
        for (int t = 0; t < copycow::numTargets + 2; ++t)
            if (std::abs (milkshake::amount (slot[modulator], t)) >= 0.004f)
                return true;
        return false;
    }
};

/** MILK-SHAKE presets: ready-made ones and the user's. The knobs are the truth; sync()
    files what they show. Ready-made presets are never overwritten. Message thread only. */
class ShakeBank
{
public:
    struct Named { juce::String name; ModSet settings; };

    static const std::vector<Named>& factory();
    static int numFactory()                        { return (int) factory().size(); }
    /** Everything off, but each modulator already has its own shape and target. */
    static ModSet blank();
    static bool same (const ModSet&, const ModSet&);

    int size() const                               { return numFactory() + (int) user.size(); }
    int index() const                              { return current; }
    const Named& at (int i) const                  { return i < numFactory() ? factory()[(size_t) juce::jmax (0, i)] : user[(size_t) (i - numFactory())]; }
    const juce::String& currentName() const        { return at (current).name; }

    const ModSet& select (int i)      { current = juce::jlimit (0, size() - 1, i); return at (current).settings; }
    /** 2 to 5 modulators on different targets, with a new name. */
    const ModSet& addRandom (uint32_t seed, bool withMarbles);
    /** Returns true if something had to be filed. */
    bool sync (const ModSet&);

    void save (juce::XmlElement&) const;
    void load (const juce::XmlElement&);
    void reset()                                   { user.clear(); current = 0; }

private:
    void add (juce::String, const ModSet&);
    static constexpr int maxUser = 100;
    std::vector<Named> user;
    int current = 0;
};
