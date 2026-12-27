#pragma once
#include <array>
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Drums.h"
#include "Engine.h"
#include "Mod.h"

class GrazeProcessor : public juce::AudioProcessor
{
public:
    GrazeProcessor();

    void prepareToPlay (double sampleRate, int) override;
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
    const juce::String getProgramName (int) override { return "GRAZE"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- fuer die Oberflaeche (Nachrichten-Thread) ---
    void loadPreset (int index);
    void randomise();
    void cycleLock (int lane, int step);
    int getLock (int lane, int step) const { return locks[(size_t) (lane * 16 + step)].load(); }
    graze::Settings currentSettings() const;       // Reglerstellungen
    graze::Settings liveSettings() const;          // mit Modulation, fuer die Anzeige
    milkshake::Settings modSettings (bool forAudio = false) const;   // forAudio: ausgeschaltete zaehlen als 0
    bool modOn (int slot) const { return modParams[(size_t) slot].on->load() > 0.5f; }
    void clearMods();
    void randomiseMods();
    static juce::String cellId (int slot, int target);
    float liveOffset (int target) const { return modOffsets[(size_t) target].load(); }
    graze::Modulator modulator;
    bool modOpen = false;
    juce::File writeMidiClip() const;              // 4 Takte
    void setParam (const juce::String& id, float realValue);
    juce::String noteName (int lane) const;

    juce::AudioProcessorValueTreeState apvts;
    int presetIndex = 0;
    juce::String presetName;
    bool dirty = false;
    int look = 0, sizePercent = 90;

    // --- Anzeige, vom Audio-Thread geschrieben ---
    std::atomic<float> cowX { 0 }, cowY { 1 };
    std::atomic<double> cowPhase { 0 }, cowPpq { 0 };
    std::atomic<juce::int64> playStep { 0 };
    std::atomic<bool> playing { false };
    std::array<std::atomic<float>, 5> flash {};

    static const juce::StringArray knobIds;
    static constexpr int clipBars = 4;

private:
    struct Event { int samples; int note; float velocity; int lane; };   // velocity 0 = Note aus
    void push (Event);
    void allNotesOff (juce::MidiBuffer&, int sample);

    std::array<std::atomic<int8_t>, 80> locks {};
    std::array<std::atomic<float>*, 10> knobs {};
    std::atomic<float>*x = nullptr, *y = nullptr, *drunk = nullptr, *euclid = nullptr, *fill = nullptr, *on = nullptr, *sound = nullptr, *range = nullptr, *speed = nullptr, *loop = nullptr;
    std::array<std::atomic<float>*, 5> notes {}, laneOn {}, shifts {};

    struct ModParams { std::atomic<float>*shape, *rate, *depth, *target, *sync, *on, *extra[graze::kTargets]; };
    std::array<ModParams, 8> modParams {};
    std::array<std::atomic<float>, graze::kOwnTargets> modOffsets {};
    double idleSeconds = 0;

    std::array<Event, 256> queue {};
    int queued = 0;
    std::array<int, 128> held {};
    double sampleRate = 44100, expectedPpq = -1.0e9, phase = 0;
    bool wasPlaying = false;
    graze::Drums drums;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrazeProcessor)
};
