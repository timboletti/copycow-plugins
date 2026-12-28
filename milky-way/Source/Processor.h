#pragma once
#include "CowCore.h"
#include "MilkCore.h"

class MilkProcessor : public CowProcessor, private milky::MilkCore::Source
{
public:
    MilkProcessor();
    static const juce::StringArray& own();                 // BOW, BLOW ... TUNE, gleiche Reihenfolge wie milky::Param
    static const juce::StringArray& labels();              // was auf dem Geraet steht, dieselbe Reihenfolge
    juce::String shownName (int t) const override { return t < milky::kParams ? labels()[t] : targets[t]; }
    static juce::String pid (int p) { return own()[p].toLowerCase(); }

    void prepareToPlay (double, int) override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    double getTailLengthSeconds() const override { return 20.0; }

    int numBanks() const override { return 7; }
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    int numPresets() const override;
    int bankOf (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    bool calmTarget (int t) const override { return t == milky::Tune || t == milky::Damp || t == milky::Space; }
    bool skipTarget (int t) const override { return t == milky::Level || t == milky::Attack || t == milky::Release; }
    juce::AudioProcessorEditor* createEditor() override;

    float shownValue (int p) const { return juce::jlimit (0.0f, 1.0f, normal (p) + liveOffset (p)); }   // samt Modulation, fuer das Display
    int shownTune() const { return juce::roundToInt (raw[(size_t) milky::Tune]->load()); }
    float normal (int p) const { const float v = raw[(size_t) p]->load(); return p == milky::Tune ? v / 48.0f + 0.5f : v; }

    milky::MilkCore core; juce::MidiKeyboardState keyboard;
private:
    milky::Controls next() override;
    std::array<std::atomic<float>*, milky::kParams> raw {}; std::atomic<float>*mode = nullptr, *hold = nullptr, *say = nullptr, *on = nullptr, *autoGain = nullptr, *master = nullptr;
    milky::Controls base; milkshake::Settings shake; double songPpq = 0, songBpm = 120, songStep = 0; bool playing = false; int blocks = 0, heard = 0;
};
