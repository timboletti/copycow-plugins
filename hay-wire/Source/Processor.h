#pragma once
#include <array>
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"
#include "history.h"
#include "hoodsound.h"
#include "Voice.h"

class HayProcessor : public juce::AudioProcessor
{
public:
    HayProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "HAY-WIRE"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- fuer die Oberflaeche ---
    void loadPreset (int); void applyPreset (const hay::Preset&);
    void randomise();
    hay::Settings settings() const;
    void setHop (int stack, int hop, int state);
    int getHop (int stack, int hop) const { return hopStates[(size_t) (stack * 8 + hop)].load(); }
    void setParam (const juce::String& id, float realValue);
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    static juce::String sid (int stack, const char* what) { return "s" + juce::String (stack + 1) + what; }
    static double masterGain (float v) { return v < 0.01f ? 0.0 : std::pow (10.0, (v < 0.75f ? (v / 0.75 - 1) * 48 : (v - 0.75) * 24) / 20); }      // 0,75 = 0 dB, ganz rechts +6 dB, wie bei LACTIC-ACID
    juce::File writeMidiClip() const;
    static juce::String noteName (int n) { return juce::MidiMessage::getMidiNoteName (n, true, true, 3); }

    juce::AudioProcessorValueTreeState apvts;
    int presetIndex = 0, look = 0, sizePercent = 90, cows = -1; juce::String presetName; bool dirty = false;

    copycow::History history;      // UNDO und REDO, nimmt auch die Hufabdruecke mit
    copycow::HoodState hood;       // Schalter und NOISE unter der Plakette. Kein Parameter, Presets und RANDOM lassen sie stehen

    // Was die Kuh gerade tut, vom Audio-Thread zur Anzeige
    struct Step { hay::Hop hop; float seconds = 0.13f; };
    std::array<Step, 64> steps {}; juce::AbstractFifo fifo { 64 };
    std::atomic<bool> playing { false }; std::atomic<int> transpose { 0 }; std::atomic<float> level { 0 };      // hoechster Pegel seit dem letzten Blick

private:
    struct Event { int at = 0, note = -1; float velocity = 0; int pair = 0; bool primary = false; Step step; };   // note -1 = nur Anzeige, velocity 0 = Note aus
    void push (const Event& e) { if (queued < (int) queue.size()) queue[(size_t) queued++] = e; }
    void allOff (juce::MidiBuffer&, int at);
    template <typename F> static void notesOf (const hay::Settings&, const hay::Hop&, F&&);   // F (versatzViertel, laengeViertel, note, velocity, istEcho)

    struct StackParams { std::atomic<float>*note, *hops, *hold, *skip; }; std::array<StackParams, 8> stacks {};
    std::atomic<float>*route, *speed, *home, *wire, *length, *swing, *drunk, *stoned, *spaced, *run, *sound, *tone, *master, *key, *scale, *octave;
    std::array<std::atomic<int8_t>, 64> hopStates {}; std::atomic<juce::uint32> seed { 1 };

    std::array<Event, 512> queue {}, due {}; std::array<bool, 512> keepFlag {}; int queued = 0, pairs = 0; std::array<int, 128> held {};
    double sampleRate = 44100, expected = -1.0e9, bar = 4; bool wasPlaying = false, loaded = false; juce::int64 done = 0; int lastSpeed = -1, lastHome = -1, heldKey = -1;
    copycow::HoodSound hoodSound;
    struct LowCut { double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 22 / sr); fade = (float) (1 / (.03 * sr)); } void run (float* l, float* r, int n, bool on); } lowCut;      // 22 Hz, unter dem tiefsten Bass
    hay::State state; hay::Voices voices; float gain = -1; juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HayProcessor)
};
