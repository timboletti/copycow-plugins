// DUB-BULL, das Plugin: Parameter, Schritte, Presets, Speichern.
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class DubProcessor : public juce::AudioProcessor
{
public:
    DubProcessor();
    static const char* knobId (int k) { static const char* const id[dub::kKnobs] = { "horns", "time", "dirt", "moo", "chew", "tail", "drunk", "stoned", "spaced" }; return id[k]; }
    static const char* moveId (int m) { static const char* const id[dub::kMoves] = { "throw", "ole", "stampede" }; return id[m]; }

    void prepareToPlay (double sr, int) override { rate = sr; chunk = 0; engine.prepare (sr); setLatencySamples (engine.latency()); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o; }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    dub::Settings settings() const;
    int pattern (int m) const { return steps[(size_t) m].load(); } void setPattern (int m, int bits) { steps[(size_t) m].store (bits & 0xffff); }
    double tempo() const { return bpmNow.load(); }
    std::atomic<bool> grab { false };                                    // die Hand liegt auf TIME, im Knopf oder im Display
    void letGo();                                                        // danach rastet TIME auf dem naechsten Notenwert ein, ausser bei FREE

    int numBanks() const; int bankSize (int) const; juce::String bankName (int) const; juce::String presetTitle (int) const;
    int bankStart (int b) const { int n = 0; for (int i = 0; i < b; ++i) n += bankSize (i); return n; }
    int numPresets() const { return bankStart (numBanks()); }
    int bankOf (int i) const { int b = 0; while (b + 1 < numBanks() && i >= bankStart (b + 1)) ++b; return b; }
    bool isPreset (int i) const { return i == presetIndex && presetName == presetTitle (i); }
    void loadPreset (int); void randomise();

    void setParam (const juce::String& id, float value);
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 20; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "BULL"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts; dub::Engine engine;
    int presetIndex = 0, look = 0, sizePercent = 90, bull = -1;          // bull: 1 zu sehen, 0 weg, -1 wie zuletzt gewaehlt
    juce::String presetName; bool dirty = false;
private:
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }
    std::array<std::atomic<float>*, dub::kKnobs> knob; std::array<std::atomic<float>*, dub::kMoves> move; std::atomic<float>*seq, *bars, *free, *on;
    std::array<std::atomic<int>, dub::kMoves> steps {}; std::atomic<double> bpmNow { 120 }; double rate = 48000; int chunk = 0;
    juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubProcessor)
};
