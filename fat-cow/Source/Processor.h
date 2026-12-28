#pragma once
#include "CowCore.h"
#include "Engine.h"

class FatProcessor : public CowProcessor
{
public:
    FatProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a { "FAT", "TILT", "BIAS", "TONE", "SUB KEEP", "MIX", "OUT" }; return a; }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (engine.latency()); }
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o)); }
    fat::Settings settings (const float* offsets = nullptr) const;
    fat::Settings liveSettings() const { float o[7]; for (int i = 0; i < 7; ++i) o[i] = liveOffset (i); return settings (o); }

    int numBanks() const override { return bankCount; }
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    const std::vector<int>& keep() const override;
    void applyPreset (int) override;
    void randomise() override;
    int oldTargets() const override { return 7; }
    bool calmTarget (int t) const override { return t == 5 || t == 2; }
    bool skipTarget (int t) const override { return t == 6 || t == 4; }   // OUT und SUB KEEP bleiben ruhig
    void saveExtra (juce::ValueTree& s) const override { s.setProperty ("band", band, nullptr); }
    void loadExtra (const juce::ValueTree& s) override { band = juce::jlimit (0, 2, (int) s.getProperty ("band", 1)); }
    juce::AudioProcessorEditor* createEditor() override;

    // Band 1 (MID) ist zugleich das einzige Band, wenn 3 BANDS aus ist
    static juce::String bandId (const char* what, int b) { return juce::String (what) + (b == 0 ? "Low" : b == 2 ? "High" : ""); }
    int shownBand() const { return value ("multi") > 0.5f ? band : 1; }
    int band = 1;
    fat::Engine engine;
private:
    struct { std::atomic<float>*fat[3], *type[3], *cow[3], *tilt, *bias, *tone, *sub, *mix, *out, *splitLow, *splitHigh, *automatic, *multi, *on, *hq; } p;
};
