// BUCK-IT, das Instrument: Parameter, Noten, Presets, Speichern, WAV zum Ziehen.
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "history.h"
#include "hoodsound.h"
#include "userpresets.h"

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
    bool veloOn() const { return velo->load() > 0.5f; }   // aus: jeder Schlag mit voller Kraft
    bool keysOn() const { return keys->load() > 0.5f; }
    void hit() { ++wanted; }                                  // Trommeln aus der Oberflaeche
    void audition() { if (juce::Time::getMillisecondCounter() - lastMidi.load() > 1500) hit(); }   // Kostprobe, wenn gerade nichts spielt
    juce::File writeWav() const;                              // eine Kick mit 16-facher Abtastrate, 24 Bit
    std::vector<float> renderKick (double sampleRate, int factor, double seconds, bool clean, bool board = false) const;   // board: mit dem, was unter der Plakette eingestellt ist

    int numBanks() const; int bankSize (int) const; juce::String bankName (int) const; juce::String presetTitle (int) const;
    int bankStart (int b) const { int n = 0; for (int i = 0; i < b; ++i) n += bankSize (i); return n; }
    int numPresets() const { return bankStart (numBanks()); }
    int bankOf (int i) const { int b = 0; while (b + 1 < numBanks() && i >= bankStart (b + 1)) ++b; return b; }
    void stepPreset (int d) { user.step (d, presetIndex, numPresets(), [this] (int i) { loadPreset (i); }); audition(); }   // < und >, laeuft auch durch die eigenen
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
    copycow::HoodState hood;      // Schalter und NOISE unter der Plakette, kein Parameter
    copycow::UserPresets user;    // eigene Presets, Gruppe USER
    bool freshUser = false;       // gerade ein eigenes geladen: einmal vorspielen
    copycow::History history;     // UNDO und REDO
private:
    // Tiefschnitt hinter der Platine: 16 Hz mit sanften 12 dB je Oktave, die tiefste Kick (33 Hz) verliert 0.2 dB. Laeuft nur, wenn die Platine etwas tut
    struct LowCut { double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 16 / sr); fade = (float) (1 / (.03 * sr)); } void run (float* l, float* r, int n, bool on); };
    // ANALOG und BARN FIND druecken die Spitzen und machen eine Kick damit leiser. Das kommt hier zurueck, CLEAN ist genau 1
    struct MakeUp { float now = 1; void run (float* l, float* r, int n, int mode, double sr) { const float to = mode == 2 ? 1.47f : mode == 1 ? 1.18f : 1.0f; if (juce::approximatelyEqual (now, to) && mode == 0) return; float next = now + (to - now) * juce::jmin (1.0f, (float) (n / (.05 * sr))); if (std::abs (to - next) < .0005f) next = to; for (int j = 0; j < n; ++j) { const float g = now + (next - now) * (float) (j + 1) / (float) n; l[j] *= g; if (r != nullptr) r[j] *= g; } now = next; } };
    // Ganz am Ausgang, fuer alles gleich: 3 dB Luft (Tim, 31.12.2026). Regler und Presets wissen davon nichts
    static constexpr float kTrim = 0.70794578f;
    void note (const juce::MidiMessage&);
    void play (double n, float velocity);
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }
    std::array<std::atomic<float>*, buck::kKnobs> knob; std::atomic<float>*circuit, *low, *mid, *midHz, *high, *eq, *hq, *keys, *level, *mix, *curve, *velo, *on;
    buck::Engine engine; copycow::HoodSound hoodSound; LowCut lowCut; MakeUp makeUp; std::array<int, 16> held {}; int numHeld = 0, done = 0; std::atomic<int> wanted { 0 }, playing { -1 }; std::atomic<juce::uint32> lastMidi { 0 };
    juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BuckProcessor)
};
