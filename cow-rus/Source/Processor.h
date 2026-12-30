#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"
#include "hoodsound.h"

class RusProcessor : public CowProcessor
{
public:
    RusProcessor();
    enum { Width, Sway, Detune, Mix, Rate, Delay, DrunkBy, Sub, Dust, Punch, StonedBy, SpacedBy, count };
    static constexpr const char* ids[count] = {
        "width", "sway", "detune", "mix", "rate", "delay", "drunk", "sub", "dust", "punch", "stonedby", "spacedby" };
    static const juce::StringArray& own() { static const juce::StringArray a { "WIDTH", "DEPTH", "DETUNE", "MIX", "RATE", "DELAY", "DRUNK", "MONO SUB", "DUST", "PUNCH", "STONED", "SPACED OUT" }; return a; }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (engine.latency()); }
    void render (float* l, float* r, int n, const float* o) override
    {
        const auto s = settings (o); constexpr auto R = std::memory_order_relaxed; engine.hood.begin (s.on ? hood.mode.load (R) : 0, s.on ? hood.noise.load (R) : 0.0f, n);
        engine.process (l, r, n, s); engine.hood.finish (l, r, n); engine.lowRest.run (l, r, n, engine.hood.active());
    }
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
    void saveExtra (juce::ValueTree& s) const override { hood.save (s); }
    void loadExtra (const juce::ValueTree& s) override { hood.load (s); history.reset(); }
    bool calmTarget (int t) const override { return t == Width || t == Mix || t == Delay; }
    bool skipTarget (int t) const override { return t == Sub || t == Dust; }   // Bass und Rauschen bleiben ruhig
    juce::AudioProcessorEditor* createEditor() override;

    rus::Engine engine;
    copycow::HoodState hood;   // Schalter und NOISE unter der Plakette
    copycow::History history;
private:
    std::atomic<float>* knobs[count] {}; std::atomic<float>*one, *two, *twins, *mono, *safe, *on, *hq, *boing;
};
