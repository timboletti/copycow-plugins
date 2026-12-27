#pragma once
#include <juce_core/juce_core.h>
#include "Engine/Patterns.h"

/** The current pattern, the ready-made ones and everything the user has made.
    Ready-made patterns are never overwritten: the first edit makes a copy.
    Used by the message thread; the audio thread only reads the published steps. */
class PatternBank
{
public:
    PatternBank();

    int size() const;
    int index() const;
    juce::String name (int) const;
    juce::String currentName() const                  { return name (index()); }
    copycow::Steps steps() const;
    static int numFactory()                           { return (int) copycow::patterns::factory().size(); }

    void select (int);
    void edit (const copycow::Steps&);
    void addRandom (uint32_t newSeed);
    void keep (const copycow::Steps&);

    /** Goes up with every change, for the UI. */
    uint32_t version() const noexcept                 { return changes.load(); }

    // Audio thread
    void read (copycow::Steps&) const noexcept;
    uint32_t seed() const noexcept                    { return publishedSeed.load (std::memory_order_relaxed); }

    void save (juce::XmlElement&) const;
    void load (const juce::XmlElement&);
    void reset();

private:
    void add (std::string, const copycow::Steps&);
    void publish();
    const copycow::patterns::Named& at (int) const;

    static constexpr int maxUser = 100;
    juce::CriticalSection lock;                       // never taken by the audio thread
    std::vector<copycow::patterns::Named> user;
    int current = 0;
    std::array<std::atomic<uint32_t>, copycow::numSteps> published {};
    std::atomic<uint32_t> publishedSeed { 1 }, changes { 0 };
};
