#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine/ArpEngine.h"
#include "PatternBank.h"
#include "ShakeBank.h"

/** What the audio thread reports to the UI. Written there, only read here. */
struct LiveView
{
    std::atomic<uint32_t> blocks { 0 };
    std::atomic<int> playhead { -1 };
    std::atomic<uint64_t> heldLow { 0 }, heldHigh { 0 };        // one bit per MIDI note
    std::array<std::atomic<uint32_t>, copycow::numSteps> steps {};   // what this round really plays
    std::array<std::atomic<uint32_t>, copycow::numSteps> base {};    // the pattern with the melody of the ARP knob
    std::atomic<int> marbles { 0 };                                  // steps the marbles have changed
    std::atomic<bool> shaking { false };                             // MILK-SHAKE does something
    std::array<std::atomic<float>, 4> now {};                        // GATE, SWING, WILD, MEMORY as modulated
    std::array<std::atomic<float>, milkshake::kMods> out {}, phase {};
    std::atomic<bool> bypassed { false };
};

class MooseqProcessor final : public juce::AudioProcessor
{
public:
    MooseqProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypass; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                      { return true; }
    const juce::String getName() const override          { return JucePlugin_Name; }
    bool acceptsMidi() const override                    { return true; }
    bool producesMidi() const override                   { return true; }
    bool isMidiEffect() const override                   { return false; }
    // Tells the host never to put this (always silent) plugin to sleep.
    double getTailLengthSeconds() const override         { return std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override                        { return 1; }
    int getCurrentProgram() override                     { return 0; }
    void setCurrentProgram (int) override                {}
    const juce::String getProgramName (int) override     { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Actions of the two red buttons and of the screen (message thread)
    void randomise();
    /** Makes the round that is playing the pattern: FIX, ARP on DRAWN, MILK-SHAKE empty. */
    bool keep();
    void editPattern (const copycow::Steps&);
    void selectPattern (int);

    // MILK-SHAKE (message thread)
    enum ModPart { modShape, modRate, modDepth, modTarget, modSync, modTo, /* targets */ modOn = modTo + copycow::numTargets + 2, numModParts };
    juce::RangedAudioParameter& modParameter (int modulator, int part) const { return *mods[(size_t) modulator][(size_t) part]; }
    /** Changes a parameter like a hand would, only if it differs. */
    static void change (juce::RangedAudioParameter&, float value);
    ModSet readMods() const;
    void applyMods (const ModSet&);
    /** MAP: makes a target the main one, or adds it. */
    void assign (int modulator, int target, bool add);
    void selectShake (int);
    void randomShake();
    void clearShake();
    /** Files changes made with the knobs. Called when no mouse button is down. */
    void syncShake()                    { if (shakes.sync (readMods())) tellHostAboutChange(); }

    juce::AudioProcessorValueTreeState state;
    PatternBank bank;
    ShakeBank shakes;
    LiveView view;

    // Saved with the project, but no parameters. 0 = not chosen yet
    std::atomic<int> look { 0 }, sizePercent { 0 };
    std::atomic<bool> modOpen { false };
    /** Goes up when a project or preset was loaded. */
    std::atomic<uint32_t> loads { 0 };

private:
    void run (juce::AudioBuffer<float>&, juce::MidiBuffer&, bool bypassed);
    copycow::HostBlock readHost (int numSamples);
    void tellHostAboutChange();

    juce::AudioParameterChoice *rate, *marble, *hold, *arp, *skip;
    juce::AudioParameterFloat *gate, *swing, *wild, *memory;
    juce::AudioParameterBool* bypass;

    std::array<std::array<juce::RangedAudioParameter*, numModParts>, milkshake::kMods> mods {};
    std::array<std::array<std::atomic<float>*, numModParts>, milkshake::kMods> modValues {};

    copycow::ArpEngine engine;
    copycow::ArpSettings settings;
    std::array<copycow::MidiIn, 1024> input;
    juce::MidiBuffer output;
    double lastBpm = 120.0;
    int sinceView = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MooseqProcessor)
};
