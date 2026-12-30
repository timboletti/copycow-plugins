#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Core/Engine.h"
#include "Core/Generators.h"
#include "PresetManager.h"
#include "OldModulation.h"
#include "UI/hoodsound.h"
#include "UI/history.h"

class FilterFarmProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    FilterFarmProcessor();
    ~FilterFarmProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==== state shared with presets ===========================================
    std::unique_ptr<juce::XmlElement> toXml (bool asPreset) const;
    bool fromXml (const juce::XmlElement&, bool asPreset);

    //==== pattern editing (message thread) ====================================
    void patternChanged();                 // call after a change outside the parameters: unsaved changes for the host, a step for UNDO
    juce::String undo() { return turn (false); }      // say what has changed, empty: nothing left
    juce::String redo() { return turn (true); }
    //==== MILKSHAKE ============================================================
    /** Parameter names of one modulator, for example modId (0, "Depth") = "mod1Depth". */
    static juce::String modId (int mod, const juce::String& what) { return "mod" + juce::String (mod + 1) + what; }
    static juce::String cellId (int mod, int target) { return modId (mod, juce::String ("To") + fs::kTargetIds[target]); }
    milkshake::Settings modulation() const noexcept;
    void setModulation (const milkshake::Settings&);     // message thread, tells the host about every change

    std::array<bool, milkshake::kMods> modsOn() const noexcept;      // ON buttons; modulation() ignores them
    void setModOn (int mod, bool on);
    void clickModOn (int mod);             // ON button: a modulator without effect starts at +40 % instead of switching off
    /** MAP: makes a target the modulator's main target, or adds it at +40 %. Switches the modulator on. */
    void assignTarget (int mod, int target, bool add);
    /** MAP on a target that is taken: lets go of it. */
    void releaseTarget (int mod, int target);
    /** X next to MAP: no effect any more. Shape, speed and target stay. */
    void clearMod (int mod);

    void randomizePattern();               // new pattern or variation, depending on randomAmount

    juce::AudioProcessorValueTreeState apvts;
    fs::PatternStore patterns;
    fs::Engine engine;
    PresetManager presets;

    // Editor settings that are saved with the project but are not host parameters.
    std::atomic<int> editPattern { 0 }, selectedStep { 0 };
    std::atomic<int> randomStyle { 0 }, seed { 1 };
    std::atomic<bool> seedLocked { false };
    std::atomic<float> randomAmount { 1.0f };
    std::atomic<bool> modOpen { false };
    std::atomic<bool> milk { true };                             // milk bottles on the display, or a plain curve
    void setMilk (bool);
    std::atomic<float> meterIn { 0 }, meterOut { 0 };            // peaks for the level display, which resets them
    std::atomic<int> look { 0 };            // 0 metal, 1 wood, 2 cowhide. Saved with the project, never in presets
    void setLook (int);                     // chosen by hand: also the start value for new instances
    std::atomic<float> uiScale { 0.0f };    // 0 = choose a size that fits the screen
    copycow::HoodState hood;                // the board under the plaque. Saved with the project, left alone by presets, RANDOMIZE and MILK-SHAKE
    copycow::History history;               // UNDO and REDO: knobs, patterns, presets, MILK-SHAKE, the board

    /** 12 dB per octave below the music, behind the board: takes away the rumble its wobble and noise would add. */
    struct LowCut { double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr); void run (float* l, float* r, int n, bool on); };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    fs::EngineParams snapshot() const noexcept;
    void run (juce::AudioBuffer<float>&, bool forceBypass);
    void nextSeed();

    enum Id { pRun, pReset, pSync, pFreeRate, pDivision, pFeel, pSwing, pLength, pDirection, pRestart, pTransition, pGlide,
              pRest, pRelease, pSkip, pMorph, pCharacter, pCutOff, pResOff, pDrvOff,
              pFollowSens,
              pInput, pOutput, pMix, pSafety, pBypass, pHq, pStep, kCount };
    // HQ changes the latency; the host is told on the message thread.
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { setLatencySamples (engine.latencySamples (raw[pHq]->load() > 0.5f)); if (loadedElsewhere.exchange (false)) history.reset(); }
    static const char* const ids[kCount];
    std::array<std::atomic<float>*, kCount> raw {};
    struct RawMod { std::atomic<float> *shape, *rate, *depth, *target, *sync, *on; std::array<std::atomic<float>*, fs::kNumTargets> cell; };
    std::array<RawMod, milkshake::kMods> rawMod {};
    bool lastResetParam = false;

    // Step length: STEP counts, until automation from a project made before 1.14 moves DIVISION or FEEL
    double stepBeats() noexcept;
    std::atomic<bool> stepCounts { true };
    int lastStep = -1, lastDivision = -1, lastFeel = -1; bool oldAutomation = false;

    void useBoard (juce::AudioBuffer<float>&, int channels, bool on);
    copycow::HoodSound hoodSound;
    LowCut lowCut;

    juce::String turn (bool forward);
    juce::var outsideParameters() const;             // what UNDO has to bring back besides the parameters
    void bringBack (const juce::var&);
    std::atomic<bool> loadedElsewhere { false };     // a project came in from another thread

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FilterFarmProcessor)
};
