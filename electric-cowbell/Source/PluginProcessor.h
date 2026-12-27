#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ParamDefs.h"
#include "Randomizer.h"
#include "PresetManager.h"
#include "dsp/Modulation.h"

// A host parameter backed by the shared parameter table.
class ZapParam final : public juce::RangedAudioParameter
{
public:
    explicit ZapParam (int index);
    float value() const { return zap::fromNorm (def, norm.load (std::memory_order_relaxed)); }
    const zap::Def& def; const int index;

    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }
    float getValue() const override { return norm.load (std::memory_order_relaxed); }
    void setValue (float v) override { norm.store (juce::jlimit (0.0f, 1.0f, v), std::memory_order_relaxed); }
    float getDefaultValue() const override { return zap::toNorm (def, def.def); }
    juce::String getText (float n, int) const override { return juce::String (zap::formatValue (def, zap::fromNorm (def, n))); }
    float getValueForText (const juce::String& t) const override { return zap::toNorm (def, zap::parseValue (def, t.toStdString())); }
    int getNumSteps() const override { return def.kind == zap::Kind::Float ? AudioProcessor::getDefaultNumParameterSteps() : (int) (def.hi - def.lo) + 1; }
    bool isDiscrete() const override { return def.kind != zap::Kind::Float; }
    bool isBoolean() const override { return def.kind == zap::Kind::Bool; }
    juce::StringArray getAllValueStrings() const override;
private:
    using AudioProcessor = juce::AudioProcessor;
    juce::NormalisableRange<float> range;
    std::atomic<float> norm;
};

using NormState = std::array<float, zap::kNumParams>;

class ZapProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    ZapProcessor();
    ~ZapProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void reset() override { panic = true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return presetName.isEmpty() ? "Init" : presetName; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    ZapParam& param (int index) { return *params[(size_t) index]; }
    zap::State currentState() const;

    // ---- actions, message thread only
    void randomize();
    void nameRandomSound();            // with the current request and locks
    void anotherVariation();     // rolls again from the sound the last randomisation started from
    void undo();
    static constexpr float panelWidth = 1440.0f;
    void assignTarget (int mod, int target, bool add); // MAP: a click on a control
    void randomizeMods();        // MILK-SHAKE: 2 to 5 active modulators
    void clearMods();            // all amounts to 0, shapes and targets stay
    void setTarget (int mod, int target); // an extra field on the new main target is emptied, so nothing counts twice
    bool canUndo() const { return ! history.empty(); }
    void loadPreset (const PresetInfo&);
    bool savePreset (const juce::String& name, const juce::String& category);
    void triggerFromGui (int channel, float velocity) { guiHit[channel].store (velocity); }

    zap::RandomRequest request;
    zap::Locks locks;
    PresetManager presets;
    juce::String presetName, presetCategory;
    bool presetFactory = true;
    static constexpr float fullSize = 1120.0f / panelWidth, standardSize = 0.9f * fullSize; /* 100 % is 1120 points wide, new windows open at 90 % */ float uiScale = standardSize;  bool drawerOpen = false; int look = 0; // 0 metal, 1 wood, 2 fur and leather: kept in the project, not a parameter
    void setLook (int);
    zap::Modulation modulation;
    juce::ChangeBroadcaster stateChanged; // presets, locks, undo: anything that is not a parameter

    std::atomic<float> hitMeter[2] { 0.0f, 0.0f }, envMeter[2] { 0.0f, 0.0f }, outMeter[2] { 0.0f, 0.0f };

    static int ccForParam (int index);   // -1: none
    static int paramForCc (int cc);

private:
    void timerCallback() override;
    void handleMidi (const juce::MidiMessage&);
    void render (juce::AudioBuffer<float>&, int start, int num);
    void apply (const zap::State&, bool soundOnly);
    void applyNorm (const NormState&);
    void pushHistory();
    NormState normState() const;

    std::array<ZapParam*, zap::kNumParams> params {};
    zap::Engine engine;
    juce::AudioBuffer<float> scratch;
    std::array<std::atomic<int>, 128> ccIn;
    std::atomic<float> guiHit[2] { 0.0f, 0.0f };
    std::atomic<bool> panic { false };

    struct Snapshot { NormState values; juce::String name, category; bool factory; };
    std::vector<Snapshot> history;
    std::optional<Snapshot> variationBase; NormState variationResult {};
    zap::Randomizer randomizer;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZapProcessor)
};
