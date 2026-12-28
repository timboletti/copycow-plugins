#pragma once
#include "CowCore.h"
#include "Engine.h"

class RusProcessor : public CowProcessor
{
public:
    RusProcessor();
    enum { Width, Sway, Detune, Mix, Rate, Delay, DrunkBy, Sub, Dust, Punch, StonedBy, SpacedBy, count };
    static constexpr const char* ids[count] = {   // "tipsy", "stoned", "spaced" sind die Schalter dazu
        "width", "sway", "detune", "mix", "rate", "delay", "drunk", "sub", "dust", "punch", "stonedby", "spacedby" };
    static const juce::StringArray& own() { static const juce::StringArray a { "WIDTH", "DEPTH", "DETUNE", "MIX", "RATE", "DELAY", "DRUNK", "MONO SUB", "DUST", "PUNCH", "STONED", "SPACED OUT" }; return a; }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (engine.latency()); }
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o)); }
    rus::Settings settings (const float* offsets = nullptr) const;
    rus::Settings liveSettings() const { float o[count]; for (int i = 0; i < count; ++i) o[i] = liveOffset (i); return settings (o); }

    int numBanks() const override { return 8; }
    int numPresets() const override;
    int bankOf (int) const override;
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    void convert (juce::ValueTree&) override;
    bool calmTarget (int t) const override { return t == Width || t == Mix || t == Delay; }
    bool skipTarget (int t) const override { return t == Sub || t == Dust; }   // Bass und Rauschen bleiben ruhig
    juce::AudioProcessorEditor* createEditor() override;

    rus::Engine engine;
private:
    std::atomic<float>* knobs[count] {}; std::atomic<float>*one, *two, *twins, *mono, *safe, *on, *hq, *boing, *tipsy, *stoned, *spaced;
};
