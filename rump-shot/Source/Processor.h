// RUMP-SHOT, das Instrument: Parameter, Noten, Presets, UNDO, Speichern, WAV zum Ziehen.
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "hoodsound.h"
#include "userpresets.h"

enum Dice { Any, Clean, Tight, Big, Dirty, Odd, Similar, kDice };
inline const char* const kDiceNames[kDice] = { "ANY", "CLEAN", "TIGHT", "BIG", "DIRTY", "ODD", "SIMILAR" };
// Reihen wie im Klangteil: 0 Clap, 1 Rim, 2 Snare
inline const char* const kSoundId[3] = { "clap", "rim", "snare" };
inline const char* const kSoundName[3] = { "CLAP", "RIM", "SNARE" };
inline const int kSoundKey[3] = { 36, 40, 38 };   // C1, E1, D1 spielen einen Sound allein
inline const char* const kTypeNames[4][9] = {     // Clap SYNTH, Rim, Snare, Clap HUMAN
    { "808", "909", "707", "LINN", "DUST", "CRACK", "ZAP", "HISS", "CHIP" }, { "808", "909", "707", "CROSS", "SHOT", "CLAVE", "WOOD", "STICKS", "PAIL" },
    { "808", "909", "707", "LINN", "TIGHT", "DUST", "TRAP", "BRUSH", "MARCH" }, { "PALMS", "CUPPED", "FLAT", "FINGERS", "SNAP", "THIGH", "GLOVES", "CROWD", "HOOF" } };

constexpr float kOutGain = 0.63095734f;   // -4 dB
class RumpProcessor : public juce::AudioProcessor
{
public:
    RumpProcessor();
    static juce::String id (int h, const char* what) { return juce::String (kSoundId[h]) + what; }
    static const char* bodyId (int h) { static const char* const n[3] = { "Hands", "Body", "Wires" }; return n[h]; }
    static const char* edgeId (int h) { static const char* const n[3] = { "Sync", "Click", "Crack" }; return n[h]; }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    rump::Settings settings() const;
    void hit (int only = -1) { wanted.fetch_or (only < 0 ? 8 : 1 << only); }                     // Schlag aus der Oberflaeche
    void audition (int only = -1) { if (! rolling.load() && juce::Time::getMillisecondCounter() - lastMidi.load() > 1500) hit (only); }   // Kostprobe. Laeuft der Song oder spielt gerade jemand, bleibt es still
    juce::AudioBuffer<float> render (rump::Settings, double sampleRate, double seconds, int only = -1, const copycow::HoodState* board = nullptr) const;   // beginnt genau mit dem Schlag
    juce::File writeWav() const;                          // ein Schlag, stereo, 24 Bit

    int numBanks() const; int bankSize (int) const; juce::String bankName (int) const; juce::String presetTitle (int) const;
    int bankStart (int b) const { int n = 0; for (int i = 0; i < b; ++i) n += bankSize (i); return n; }
    int numPresets() const { return bankStart (numBanks()); }
    int bankOf (int i) const { int b = 0; while (b + 1 < numBanks() && i >= bankStart (b + 1)) ++b; return b; }
    void stepPreset (int d) { user.step (d, presetIndex, numPresets(), [this] (int i) { loadPreset (i); }); freshUser = false; audition(); }   // < und >, laeuft auch durch die eigenen
    void loadPreset (int); void randomise();              // was herauskommt, bestimmt WHAT
    void even();                                          // stellt trim so, dass alles aehnlich laut ist

    void setParam (const juce::String& id, float value);
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    bool on (const juce::String& id) const { return value (id) > .5f; }
    int pick (const juce::String& id) const { return juce::roundToInt (value (id)); }
    juce::String typeName (int h, int type) const { return kTypeNames[h == 0 && on ("clapEngine") ? 3 : h][type]; }

    // UNDO: ganze Schnappschuesse. Das Fenster merkt sich dauernd den Stand (rest) und vergleicht nach jeder Bedienung (settle)
    struct Snap { std::vector<float> v; juce::String name; int index = 0; bool dirty = false; juce::var own; bool operator== (const Snap& o) const { return v == o.v && name == o.name && own == o.own; } };
    Snap snap() const; void rest(); void settle(); bool undo (bool redo = false); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "HIT"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts;
    int presetIndex = 0, look = 0, sizePercent = 90, cow = -1;   // cow: 1 zu sehen, 0 draussen, -1 noch nicht gewaehlt
    juce::String presetName; bool dirty = false;
    copycow::UserPresets user;   // eigene Presets, Gruppe USER
    bool freshUser = false;      // gerade ein eigenes geladen: einmal vorspielen
    copycow::HoodState hood;   // Schalter und NOISE unter der Plakette. Kein Parameter, nicht im UNDO
    std::atomic<float> peak[2] {}, voicePeak[6] {}, force[3] {}; std::atomic<int> hits[3] {}, struck { 0 };   // fuers Display
private:
    struct LowCut { double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 80 / sr); fade = (float) (1 / (.03 * sr)); } void run (float* l, float* r, int n, bool on); } lowCut;
    static void stretch (rump::Engine&, copycow::HoodSound&, LowCut&, const copycow::HoodState&, float*, float*, int);
    void play (float velocity, int only, bool wake);
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }
    struct Row { std::atomic<float>*type, *tune, *decay, *body, *edge, *level, *late, *vary, *on; } row[3] {};
    std::atomic<float>*human, *spread, *cut, *snapKnob, *drive, *comp, *room, *size, *gate, *wide, *out, *trim, *hq;
    rump::Engine engine; copycow::HoodSound hoodSound; std::atomic<bool> rolling { false }; std::atomic<int> wanted { 0 }; std::atomic<juce::uint32> lastMidi { 0 }; double rate = 48000;
    std::vector<Snap> past, future; Snap resting; std::atomic<bool> forget { true };
    juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RumpProcessor)
};
