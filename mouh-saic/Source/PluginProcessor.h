#pragma once
#include "Mods.h"

struct PresetInfo { juce::String name; int factory = -1; juce::File file; juce::String category; };

class MooProcessor final : public juce::AudioProcessor
{
public:
    MooProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { render (b, false); }
    void processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { render (b, true); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return presetName; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float value (int pid) const { return raw[(size_t) pid]->load (std::memory_order_relaxed); }
    juce::RangedAudioParameter& param (int pid) { return *params[(size_t) pid]; }

    // ---- MILK-SHAKE
    float modValue (int mod, int part) const { return modRaw[(size_t) mod][(size_t) part]->load (std::memory_order_relaxed); }
    juce::RangedAudioParameter& modParam (int mod, int part) { return *modParams[(size_t) mod][(size_t) part]; }
    float amount (int mod, int target) const { return juce::jlimit (-1.0f, 1.0f, ((int) modValue (mod, mTarget) == target ? modValue (mod, mDepth) : 0.0f) + modValue (mod, kModParts + target)); }
    bool modOn (int mod) const { return modValue (mod, mOn) > 0.5f; }
    bool modActive (int mod) const { return modOn (mod) && hasEffect (mod); }
    bool hasEffect (int mod) const { for (int t = 0; t < kTargets; ++t) if (std::abs (amount (mod, t)) > 0.004f) return true; return false; }
    bool targetActive (int target) const { for (int m = 0; m < kMods; ++m) if (modOn (m) && std::abs (amount (m, target)) > 0.004f) return true; return false; }
    void assign (int mod, int target, bool additional);                                     // MAP: a click on a knob
    void shake(); void clearShake();
    milkshake::Engine mod; std::array<std::atomic<float>, kOwnTargets> modded {};          // live control positions, 0 to 1

    // ---- message thread
    static void put (juce::RangedAudioParameter& p, float plain) { const float n = p.convertTo0to1 (plain); if (std::abs (n - p.getValue()) < 1e-6f) return; p.beginChangeGesture(); p.setValueNotifyingHost (n); p.endChangeGesture(); }
    enum { Metal = 1, Wood, Fur, kLooks = Fur }; void setLook (int); static int lookFrom (const juce::XmlElement&); int look = Metal; bool drawerOpen = false;                               // look only: saved with the project, not in presets
    enum Style { Subtle, Full, Freaky };
    void randomize();
    void undo();
    bool canUndo() const { return ! history.empty(); }
    std::vector<PresetInfo> presets() const;
    void loadPreset (const PresetInfo&);
    bool savePreset (const juce::String& name);
    static juce::File presetFolder();
    bool isLocked (int pid) const { const int g = defOf (pid).group; return locked[(size_t) pid] || (g >= 0 && groupLocked[(size_t) g]); }

    int style = Full;
    std::array<bool, kNumParams> locked {}; std::array<bool, kNumGroups> groupLocked {};
    juce::String presetName { "Fresh Pasture" };
    static constexpr float kStandardSize = 0.9f; float uiScale = kStandardSize, closedScale = 0;        // 0.9: window 1008 x 672
    unsigned fixedSeed = 0;                  // tests only
    juce::ChangeBroadcaster changed;
    moo::Engine engine;
    std::atomic<float> meter { 0 };

private:
    struct Values { std::array<float, kNumParams> v; std::array<std::array<float, kPerMod>, kMods> mod; float& operator[] (size_t i) { return v[i]; } float operator[] (size_t i) const { return v[i]; } };
    static void resetMods (Values&);
    void writeMods (juce::XmlElement&) const; static void readMods (const juce::StringPairArray&, Values&);
    static juce::File settingsFile();
    struct Snapshot { Values v; juce::String name; };
    void render (juce::AudioBuffer<float>&, bool bypassed);
    void apply (const Values&);
    Values current() const;
    void push();

    juce::AudioProcessorValueTreeState state;
    std::array<std::atomic<float>*, kNumParams> raw {}; std::array<juce::RangedAudioParameter*, kNumParams> params {};
    std::vector<Snapshot> history; juce::Random rnd; juce::StringArray usedNames;
    juce::AudioBuffer<float> dry, wet, in; std::vector<char> ticks; int dryPos = 0;
    juce::SmoothedValue<float> mix, gain, bypass;
    std::array<std::array<std::atomic<float>*, kPerMod>, kMods> modRaw {}; std::array<std::array<juce::RangedAudioParameter*, kPerMod>, kMods> modParams {};
    milkshake::Settings modSettings; std::vector<float> mixMod; int modPos = 0; float follow = 0, mixOffset = 0;
    double rate = 48000, freePpq = 0; juce::int64 lastTick = -1; bool wasPlaying = false;
    float fast = 0, slow = 0, hp = 0, hpIn = 0; int refractory = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MooProcessor)
};
