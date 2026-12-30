#pragma once
#include "CowCore.h"
#include "Engine.h"

class MadProcessor : public CowProcessor
{
public:
    MadProcessor();
    static const juce::StringArray& own();                     // AMT 1..6, CHR 1..6, MAD, DIRT, MIX, OUT
    static constexpr int kMad = 12, kDirt = 13, kMix = 14, kOut = 15, kSub = 16, kOwn = 17;
    static juce::String slotId (const char* what, int slot) { return juce::String (what) + juce::String (slot + 1); }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (engine.latency()); }
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o)); }
    mad::Settings settings (const float* offsets = nullptr) const;
    mad::Settings liveSettings() const { float o[kOwn]; for (int i = 0; i < kOwn; ++i) o[i] = liveOffset (i); return settings (o); }
    int typeOf (int slot) const { return juce::jlimit (0, 4, juce::roundToInt (p.type[slot]->load())); }

    int numBanks() const override { return bankCount; }
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    const std::vector<int>& keep() const override;
    void applyPreset (int) override;
    void randomise() override;
    void move (int from, int to);                              // Pedal umstecken, die Modulation wandert mit
    int oldTargets() const override { return 16; }
    bool calmTarget (int t) const override { return t == kMad || t == kMix; }
    bool skipTarget (int t) const override { return t == kOut || t == kSub || (t < 12 && p.on[t % 6]->load() < 0.5f); }
    int extraState() const override { int v = 0; for (int i = 0; i < 6; ++i) v |= locked[i] ? 1 << i : 0; return v; }   // die Schloesser
    void setExtraState (int v) override { for (int i = 0; i < 6; ++i) locked[i] = (v >> i & 1) != 0; }
    void saveExtra (juce::ValueTree& s) const override { s.setProperty ("locks", extraState(), nullptr); }
    void loadExtra (const juce::ValueTree& s) override { setExtraState (s.getProperty ("locks", 0)); }
    juce::AudioProcessorEditor* createEditor() override;
    bool locked[6] {};
    mad::Engine engine;
private:
    struct { std::atomic<float>*type[6], *amount[6], *character[6], *on[6], *mad, *dirt, *sub, *total, *out, *power, *hq; } p;
};
