// DUB-BULL, das Plugin: Parameter, Schritte, Presets, Speichern. Das Grundgeruest mit MILK-SHAKE steht in CowCore.h
#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"

class DubProcessor : public CowProcessor
{
public:
    DubProcessor();
    static const char* knobId (int k) { static const char* const id[dub::kKnobs] = { "horns", "time", "rep", "dirt", "moo", "drunk", "spaced", "glide", "decay", "mix", "level", "length", "chew", "tail", "stoned" }; return id[k]; }
    static const char* moveId (int m) { static const char* const id[dub::kMoves] = { "throw", "ole", "stampede" }; return id[m]; }
    static const juce::StringArray& own() { static const juce::StringArray a { "HORNS", "TIME", "REPEAT", "DIRT", "MOO", "DRUNK", "SPACED OUT", "GLIDE", "DECAY", "MIX", "LEVEL", "LENGTH" }; return a; }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (engine.latency()); }
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o), clockNow.bpm, clockNow.beat, clockNow.playing); bpmNow.store (clockNow.bpm, std::memory_order_relaxed); }
    dub::Settings settings (const float* offsets = nullptr) const;
    double getTailLengthSeconds() const override { return 20; }

    uint64_t pattern (int m) const { return steps[(size_t) m].load(); } void setPattern (int m, uint64_t bits) { steps[(size_t) m].store (bits); }
    float lane (int i) const { return horn[(size_t) i].load(); } void setLane (int i, float v) { horn[(size_t) i].store (juce::jlimit (-1.0f, 1.0f, v)); }   // 0: kein Hit
    void setLane (const char*); bool laneEmpty() const { for (int i = 0; i < dub::kSteps; ++i) if (lane (i) != 0) return false; return true; }
    void clearSteps() { setLane (""); for (int m = 0; m < dub::kMoves; ++m) setPattern (m, 0); }
    int length() const { return dub::lengthOf (value ("length")); } void addBar (int bar);   // bar 0 bis 3: verlaengert bis dahin, neue Takte sind Kopien des letzten
    void ensureHits();                                                   // HORNS zu und kein Hit waere stumm
    double tempo() const { return bpmNow.load(); }
    std::atomic<bool> grab { false }, hand { false };                    // die Hand liegt auf TIME oder auf HORNS, im Knopf oder im Display
    void letGo();                                                        // danach rastet TIME auf dem naechsten Notenwert ein

    int numBanks() const override; int bankSize (int) const override; juce::String bankName (int) const override; juce::String presetTitle (int) const override;
    bool isPreset (int i) const { return i == presetIndex && presetName == presetTitle (i); }
    void applyPreset (int) override; void randomise() override;
    bool calmTarget (int t) const override { return t == dub::Rep || t == dub::Dirt; }
    bool deadTarget (int t) const override { return t == dub::Glide; }
    bool skipTarget (int t) const override { return t == dub::Swing || t == dub::Glide || t == dub::Mix || t == dub::Level || t == dub::Length; }

    void convert (juce::ValueTree&) override; void saveExtra (juce::ValueTree&) const override; void loadExtra (const juce::ValueTree&) override;
    void setStateInformation (const void* d, int n) override { CowProcessor::setStateInformation (d, n); history.reset(); }
    juce::AudioProcessorEditor* createEditor() override;

    dub::Engine engine; int bull = -1;                                   // 1 zu sehen, 0 weg, -1 wie zuletzt gewaehlt
    copycow::HoodState hood; copycow::History history;
private:
    void plainOld(); juce::String laneText() const; void laneFrom (const juce::String&); static juce::String hex (uint64_t v) { return juce::String::toHexString ((juce::int64) v); }
    std::array<std::atomic<float>*, dub::kKnobs> knob; std::array<std::atomic<float>*, dub::kMoves> move; std::atomic<float>*seq, *free, *on, *hits, *dark, *thin;
    std::array<std::atomic<uint64_t>, dub::kMoves> steps {}; std::array<std::atomic<float>, dub::kSteps> horn {}; std::atomic<double> bpmNow { 120 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubProcessor)
};
