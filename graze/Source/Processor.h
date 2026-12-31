#pragma once
#include <array>
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Drums.h"
#include "Engine.h"
#include "Mod.h"
#include "history.h"
#include "hoodsound.h"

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
    void clearMod (int slot);
    void randomiseMods();
    static juce::String cellId (int slot, int target);
    float liveOffset (int target) const { return modOffsets[(size_t) target].load(); }
    graze::Modulator modulator;
    juce::File writeMidiClip() const;              // 4 Takte
    void setParam (const juce::String& id, float realValue);
    juce::String noteName (int lane) const;

    juce::AudioProcessorValueTreeState apvts;
    int presetIndex = 0;
    juce::String presetName;
    bool dirty = false;
    bool modOpen = false;
    int look = 0, sizePercent = 90, cows = -1;     // cows: 1 = Kuh, 0 = ohne, -1 = letzte Wahl nehmen
    copycow::HoodState hood;                       // Schalter und NOISE unter der Plakette, kein Parameter
    copycow::History history;                      // Rueckgaengig und wieder vor

    // --- Anzeige, vom Audio-Thread geschrieben ---
    std::atomic<float> cowX { 0 }, cowY { 1 }, beatX { 0 }, beatY { 1 }; std::atomic<bool> away { false };   // beat = Feld, das gerade spielt
    std::atomic<double> cowPhase { 0 }, cowPpq { 0 };
    std::atomic<juce::int64> playStep { 0 };
    std::atomic<bool> playing { false };
    std::array<std::atomic<float>, graze::kLanes> flash {};
    std::atomic<float> peak { 0 };                 // hoechster Pegel seit dem letzten Blick, bei MIDI die staerkste Note

    static const juce::StringArray knobIds;        // elf Spuren, dann SWING STEPS RANGE SPEED LOOP SWAY LEAP DRUNK STONED SPACED OUT, dann elf LEVEL
    enum Output { Sound, MidiOnly, Tr8s };
    float levelOf (int lane) const { return 2.0f * levels[(size_t) lane]->load(); }   // Mitte = 1, ohne Modulation
    static juce::String levelText (float value);
    int output() const { return juce::jlimit (0, 2, juce::roundToInt (outMode->load())); }
    bool kit909 (int lane) const { return kits[(size_t) lane]->load() > 0.5f; }
    static constexpr int clipBars = 4;

    // Sanfter Tiefschnitt bei 25 Hz hinter der Platine. Laeuft nur mit, wenn sie etwas tut
    struct LowCut { double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 25 / sr); fade = (float) (1 / (0.03 * sr)); } void run (float* l, float* r, int n, bool on); };

private:
    struct Event { int samples; int note; float velocity; int lane; int channel; float gain; };   // velocity 0 = Note aus
    void push (Event);
    void allNotesOff (juce::MidiBuffer&, int sample);

    std::array<std::atomic<int8_t>, graze::kLanes * 16> locks {};
    std::array<std::atomic<float>*, graze::kLanes> dens {};
    std::atomic<float>*x = nullptr, *y = nullptr, *chaos = nullptr, *swing = nullptr, *roam = nullptr, *steps = nullptr, *human = nullptr, *outMode = nullptr, *drunk = nullptr, *euclid = nullptr, *fill = nullptr, *on = nullptr, *range = nullptr, *speed = nullptr, *loop = nullptr, *tipsy = nullptr, *stoned = nullptr, *spaced = nullptr, *sway = nullptr, *leap = nullptr;
    std::array<std::atomic<float>*, graze::kLanes> notes {}, laneOn {}, shifts {}, kits {}, levels {};
    std::array<std::atomic<float>*, 4> corners {};
    graze::Stepper stepper; std::array<juce::int64, graze::kLanes> early {};   // early: dieser Schritt ist schon vorgezogen gespielt

    struct ModParams { std::atomic<float>*shape, *rate, *depth, *target, *sync, *on, *span, *extra[graze::kTargets]; };
    std::array<ModParams, 8> modParams {};
    std::array<std::atomic<float>, graze::kOwnTargets> modOffsets {};
    double idleSeconds = 0;

    std::array<Event, 512> queue {};
    int queued = 0;
    std::array<int, 128> held {}, heldChannel {};
    double sampleRate = 44100, expectedPpq = -1.0e9, phase = 0;
    bool wasPlaying = false;
    graze::Drums drums;
    LowCut lowCut; float gainNow = 1; void barnGain (float* l, float* r, int n, float to);
    copycow::HoodSound hoodSound;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrazeProcessor)
};
