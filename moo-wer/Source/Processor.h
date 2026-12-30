#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "history.h"

class MowerProcessor : public juce::AudioProcessor
{
public:
    using String = juce::String;
    MowerProcessor();

    // Regler
    enum Knob { Amount, Focus, Speed, Mix, kKnobs };
    static const char* knobId (int k) { static const char* const id[] = { "amount", "focus", "speed", "mix" }; return id[k]; }
    static String pointId (int i, const char* what) { return "p" + String (i + 1) + what; }          // On, Freq, Eat, Q
    static float widthOf (float q) { return 0.02f * std::pow (15.0f, 1 - q); }                        // Q-Regler 0 bis 1 -> Breite auf der Achse
    static float qOf (float w) { const float n = std::pow (2.0f, w * 8.644f); return std::sqrt (n) / (n - 1); }
    float value (const String& id) const { return apvts.getRawParameterValue (id)->load(); }
    bool flag (const String& id) const { return value (id) > 0.5f; }
    void setParam (const String& id, float v);
    mower::Settings settings() const;
    void setHard (bool);                                                  // stellt die Linie dabei passend zum Klang
    bool fitLine();
    void setLive (bool); void setQuality (int q) { quality = juce::jlimit (0, mower::kQualities - 1, q); }

    // Presets
    struct Preset { const char* name; float amount, focus, speed, mix, low, high; int mode; struct P { float hz = 0, eat = 0, q = 0.406f; } p[mower::kPoints]; };   // low, high und hz in Hertz, mode: 0 SOFT, 1 HARD, 2 RUFFLE
    static constexpr int kBanks = 6, kPerBank = 9; static const char* bankName (int); static const Preset& preset (int); static int numPresets() { return kBanks * kPerBank; }
    static int findPreset (const String&);
    void loadPreset (int);

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, false); }
    void processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, true); }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    const String getName() const override { return JucePlugin_Name; } bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return "COW"; } void changeProgramName (int, const String&) override {}

    juce::AudioProcessorValueTreeState apvts; mower::Engine engine; copycow::HoodState hood; copycow::History history;
    std::atomic<int> quality { mower::Whole }, solo { -1 }; std::atomic<bool> live { false };
    int presetIndex = 0, look = 0, sizePercent = 90, cows = -1, rate = 0; String presetName; bool dirty = false;   // cows: 1 an, 0 aus, -1 wie zuletzt. Kein Parameter
private:
    void run (juce::AudioBuffer<float>&, bool hostBypass);
    std::array<std::atomic<float>*, 11> p {}; std::array<std::array<std::atomic<float>*, 4>, mower::kPoints> pt {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MowerProcessor)
};
