#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "shared/BoardLowCut.h"
#include "shared/Meter.h"
#include "shared/Presets.h"
#include "shared/history.h"
#include "shared/hoodsound.h"

class SpaceDuckProcessor : public juce::AudioProcessor
{
public:
    SpaceDuckProcessor();

    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MOUHVE-OVER"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    // Presets liegen in der Oberfläche, nicht als Host-Programme
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    ducks::PresetManager presets;
    copycow::HoodState hood;                  // Platine unter der Plakette
    copycow::History history;
    ducks::LevelTap levels;                   // für die Pegelanzeige
    spaceduck::DisplayData& getDisplay() noexcept { return engine.display; }
    bool isSidechainConnected() const;

private:
    void run (juce::AudioBuffer<float>&, bool forceBypass) noexcept;

    spaceduck::ParameterReader reader { state };
    spaceduck::SpectralDucker engine;
    copycow::HoodSound hoodSound;
    ducks::BoardLowCut boardLowCut;
    juce::AudioProcessorParameter* bypassParameter = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceDuckProcessor)
};
