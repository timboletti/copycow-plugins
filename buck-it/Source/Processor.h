// BUCK-IT, das Instrument: Parameter, Noten, Presets, Speichern, WAV zum Ziehen.
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

enum Dice { Any, Clean, Tight, Deep, Drum, Dirty, Odd, Similar, kDice };
inline const char* const kDiceNames[kDice] = { "ANY", "CLEAN", "TIGHT", "DEEP", "DRUM", "DIRTY", "ODD", "SIMILAR" };

class BuckProcessor : public juce::AudioProcessor
{
public:
    BuckProcessor();
    static const char* knobId (int k) { static const char* const id[buck::kKnobs] = { "tune", "sweep", "decay", "snap", "hold", "click", "attack", "shape", "drive", "boom", "comp", "rumble", "vary", "out" }; return id[k]; }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    buck::Settings settings() const;
    double tuneNote() const { return buck::kLowest + buck::kTuneRange * (double) knob[buck::Tune]->load(); }   // C1 = 24
    double shownNote() const { const int n = playing.load(); return keysOn() && n >= 0 ? (double) n : tuneNote(); }
    bool keysOn() const { return keys->load() > 0.5f; }
    void hit() { ++wanted; }                                  // Trommeln aus der Oberflaeche
    void audition() { if (juce::Time::getMillisecondCounter() - lastMidi.load() > 1500) hit(); }   // Kostprobe, wenn gerade nichts spielt
    juce::File writeWav() const;                              // eine Kick mit 16-facher Abtastrate, 24 Bit
    std::vector<float> renderKick (double sampleRate, int factor, double seconds, bool clean) const;

    int numBanks() const; int bankSize (int) const; juce::String bankName (int) const; juce::String presetTitle (int) const;
    int bankStart (int b) const { int n = 0; for (int i = 0; i < b; ++i) n += bankSize (i); return n; }
    int numPresets() const { return bankStart (numBanks()); }
    int bankOf (int i) const { int b = 0; while (b + 1 < numBanks() && i >= bankStart (b + 1)) ++b; return b; }
    void loadPreset (int); void randomise();                  // was herauskommt, bestimmt das Rad bei RANDOM

    void setParam (const juce::String& id, float value);
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "KICK"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts;
    int presetIndex = 0, look = 0, sizePercent = 90, cow = -1;   // cow: 1 zu sehen, 0 draussen, -1 noch nicht gewaehlt
    juce::String presetName; bool dirty = false;
    std::atomic<float> peak { 0 }; std::atomic<int> hits { 0 };         // fuers Display
    std::array<std::atomic<float>, 4096> scope {}; std::atomic<int> scopeAt { 0 };
    std::atomic<double> rate { 48000 };
private:
    void note (const juce::MidiMessage&);
    void play (double n, float velocity);
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }
    std::array<std::atomic<float>*, buck::kKnobs> knob; std::atomic<float>*circuit, *low, *mid, *midHz, *high, *eq, *hq, *keys, *level, *on;
    buck::Engine engine; std::array<int, 16> held {}; int numHeld = 0, done = 0; std::atomic<int> wanted { 0 }, playing { -1 }; std::atomic<juce::uint32> lastMidi { 0 };
    juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BuckProcessor)
};
