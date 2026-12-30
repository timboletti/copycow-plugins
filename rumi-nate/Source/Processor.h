#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"
#include "hood.h"

class RumiProcessor : public CowProcessor
{
public:
    RumiProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (rumi::kKnobNames, rumi::kKnobs); return a; }
    static const char* knobId (int k) { static const char* const id[rumi::kKnobs] = { "gulp", "belly", "digest", "gas", "mood", "chew", "burp", "moo", "flick", "hiccup", "herd", "night", "lowcut", "highcut", "level" }; return id[k]; }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (0); }
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o), clockNow.playing, { clockNow.beat, clockNow.bpm }); }
    rumi::Settings settings (const float* offsets = nullptr) const;
    rumi::Settings liveSettings() const { float o[rumi::kKnobs]; for (int i = 0; i < rumi::kKnobs; ++i) o[i] = liveOffset (i); return settings (o); }
    double getTailLengthSeconds() const override { const auto s = settings(); return s.hold ? std::numeric_limits<double>::infinity() : rumi::decaySeconds (s.v[rumi::Digest], s.room) * 1.3 + 4; }

    int numBanks() const override { return 7; }
    int bankStart (int) const override;
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    bool calmTarget (int t) const override { return t == rumi::Gulp || t == rumi::Belly || t == rumi::Digest || t == rumi::LowCut || t == rumi::HighCut || t == rumi::Level; }
    void convert (juce::ValueTree&) override;
    void saveExtra (juce::ValueTree& t) const override { hood.save (t); }
    void loadExtra (const juce::ValueTree& t) override { hood.load (t); }
    void setStateInformation (const void* d, int n) override { CowProcessor::setStateInformation (d, n); history.reset(); }
    juce::AudioProcessorEditor* createEditor() override;
    rumi::Engine engine;
    copycow::HoodState hood; copycow::History history;   // Platine unter der Plakette, UNDO und REDO
private:
    struct { std::array<std::atomic<float>*, rumi::kKnobs> knob; std::atomic<float>*room, *hold, *tip, *on; } p;
};
