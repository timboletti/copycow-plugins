#include "PatternBank.h"

using namespace copycow;

PatternBank::PatternBank() { publish(); }

const patterns::Named& PatternBank::at (int i) const
{
    return i < numFactory() ? patterns::factory()[(size_t) juce::jmax (0, i)] : user[(size_t) (i - numFactory())];
}

int PatternBank::size() const   { const juce::ScopedLock sl (lock); return numFactory() + (int) user.size(); }
int PatternBank::index() const  { const juce::ScopedLock sl (lock); return current; }
Steps PatternBank::steps() const { const juce::ScopedLock sl (lock); return at (current).steps; }

juce::String PatternBank::name (int i) const
{
    const juce::ScopedLock sl (lock);
    return i >= 0 && i < numFactory() + (int) user.size() ? juce::String (at (i).name) : juce::String();
}

void PatternBank::publish()
{
    for (size_t i = 0; i < published.size(); ++i)
        published[i].store (at (current).steps[i].pack(), std::memory_order_relaxed);
    ++changes;
}

void PatternBank::read (Steps& s) const noexcept
{
    for (size_t i = 0; i < published.size(); ++i)
        s[i] = Step::unpack (published[i].load (std::memory_order_relaxed));
}

void PatternBank::select (int i)
{
    const juce::ScopedLock sl (lock);
    current = juce::jlimit (0, numFactory() + (int) user.size() - 1, i);
    publish();
}

void PatternBank::add (std::string name, const Steps& s)
{
    if ((int) user.size() >= maxUser)
        user.erase (user.begin());
    user.push_back ({ std::move (name), s });
    current = numFactory() + (int) user.size() - 1;
    publish();
}

void PatternBank::edit (const Steps& s)
{
    const juce::ScopedLock sl (lock);
    if (at (current).steps == s)
        return;
    if (current < numFactory())
    {
        add (patterns::nextName (at (current).name), s);
        return;
    }
    user[(size_t) (current - numFactory())].steps = s;
    publish();
}

void PatternBank::addRandom (uint32_t newSeed)
{
    const juce::ScopedLock sl (lock);
    publishedSeed = newSeed;
    add (patterns::randomName (newSeed), patterns::random (newSeed, at (current).steps));
}

void PatternBank::keep (const Steps& s)
{
    const juce::ScopedLock sl (lock);
    add (patterns::nextName (at (current).name), s);
}

void PatternBank::reset()
{
    const juce::ScopedLock sl (lock);
    user.clear();
    current = 0;
    publishedSeed = 1;
    publish();
}

void PatternBank::save (juce::XmlElement& xml) const
{
    const juce::ScopedLock sl (lock);
    xml.setAttribute ("seed", juce::String ((juce::int64) publishedSeed.load()));
    if (current < numFactory())
        xml.setAttribute ("factory", juce::String (at (current).name));
    else
        xml.setAttribute ("user", current - numFactory());

    for (auto& p : user)
    {
        auto* e = xml.createNewChildElement ("PATTERN");
        e->setAttribute ("name", juce::String (p.name));
        e->setAttribute ("steps", juce::String (patterns::toText (p.steps)));
    }
}

void PatternBank::load (const juce::XmlElement& xml)
{
    const juce::ScopedLock sl (lock);
    user.clear();
    for (auto* e : xml.getChildWithTagNameIterator ("PATTERN"))
    {
        patterns::Named p;
        p.name = e->getStringAttribute ("name", "PATTERN").substring (0, 40).toStdString();
        if ((int) user.size() < maxUser && patterns::fromText (e->getStringAttribute ("steps").toStdString(), p.steps))
            user.push_back (std::move (p));
    }

    current = 0;
    if (xml.hasAttribute ("user"))
        current = juce::jlimit (0, numFactory() + (int) user.size() - 1, numFactory() + xml.getIntAttribute ("user"));
    else
        for (int i = 0; i < numFactory(); ++i)
            if (xml.getStringAttribute ("factory") == juce::String (at (i).name))
                current = i;

    publishedSeed = (uint32_t) xml.getStringAttribute ("seed", "1").getLargeIntValue();
    publish();
}
