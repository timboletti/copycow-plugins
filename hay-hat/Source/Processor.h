// HAY-HAT, das Instrument: Parameter, Sequencer am Song, Noten, Presets, Speichern, MIDI zum Ziehen.
#pragma once
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Beat.h"
#include "hoodsound.h"

class HayProcessor : public juce::AudioProcessor
{
public:
    enum Knob { OType, OTune, ODecay, OColor, ODirt, OWide, OLevel, CType, CTune, CDecay, CColor, CTak, CWide, CLevel, Swing, Human, Swirl, Graze, RateK, ShapeK, Drunk, Stoned, Spaced, FillK, Every, What, Level, AType, ATune, ADecay, AColor, APan, ALevel, BType, BTune, BDecay, BColor, BPan, BLevel, OCut, CCut, ACut, BCut, SwirlOn, GrazeOn, OPan, CPan, kKnobs };
    static const char* knobId (int k) { static const char* const id[kKnobs] = { "otype", "otune", "odecay", "ocolor", "odirt", "owide", "olevel", "ctype", "ctune", "cdecay", "ccolor", "ctak", "cwide", "clevel", "swing", "human", "swirl", "graze", "rate", "shape", "drunk", "stoned", "spaced", "fill", "every", "what", "level", "atype", "atune", "adecay", "acolor", "apan", "alevel", "btype", "btune", "bdecay", "bcolor", "bpan", "blevel", "ocut", "ccut", "acut", "bcut", "swirlon", "grazeon", "opan", "cpan" }; return id[k]; }
    HayProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    hay::Settings settings() const; hay::Groove groove() const;
    float raw (int k) const { return knob[(size_t) k]->load(); } int pick (int k) const { return juce::roundToInt (raw (k)); }
    int typeId (int h) const { return hay::kType[juce::jlimit (0, hay::kTypes - 1, pick (h ? CType : OType))].id; }
    int layerId (int i) const { return hay::kType[juce::jlimit (0, hay::kTypes - 1, pick (i ? BType : AType))].id; } bool layerOn (int i) const { return raw (i ? BLevel : ALevel) > .01f; }
    double layerSeconds (int i) const { return hay::lengthOf (0, layerId (i), raw (i ? BDecay : ADecay)); }
    double seconds (int h) const { double a = hay::lengthOf (h, typeId (h), raw (h ? CDecay : ODecay)); if (! h) for (int i = 0; i < 2; ++i) if (layerOn (i)) a = juce::jmax (a, layerSeconds (i)); return a; }   // so lang, wie man sie hoert, mit den Layern
    void wakeLayer (int i) { if (! layerOn (i)) setKnob (i ? BLevel : ALevel, .6f); }   // wer einen Layer anfasst, hoert ihn auch
    juce::String tell (int k) const;                       // Reglerstand als Text

    // --- Muster ---
    hay::Pattern pattern() const { const juce::SpinLock::ScopedLockType l (lock); return beat; }
    template <typename F> void edit (F&& f) { { const juce::SpinLock::ScopedLockType l (lock); f (beat); } dirty = true; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    void run (int h, bool fresh);                         // nur diese Hat, die andere bleibt
    std::array<int, 2> style { 0, 0 }, seed { 1234, 4321 }; std::array<float, 2> busy { .5f, .7f };

    copycow::HoodState hood;   // Schalter und NOISE unter der Plakette. Kein Parameter, nicht im UNDO
    // --- UNDO: ganze Schnappschuesse. Das Fenster merkt sich dauernd den Stand (rest) und vergleicht nach jeder Bedienung ---
    struct Snap { std::array<float, kKnobs> v {}; bool choke = false, seq = true, dirty = false; hay::Pattern beat; std::array<int, 2> style {}, seed {}; std::array<float, 2> busy {}; juce::String name; int index = 0;
        bool operator== (const Snap& o) const { return v == o.v && choke == o.choke && seq == o.seq && beat == o.beat && style == o.style && seed == o.seed && busy == o.busy && name == o.name; } };
    Snap snap() const; void rest(); void settle(); bool undo (bool redo = false); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); }

    void one (int h, float vel) { if (! rolling.load()) push ({ h, vel }); }   // ein Schlag aus der Oberflaeche
    void taste();                                         // Kostprobe, wenn der Song steht: ein Takt, ohne Sequencer drei Schlaege
    juce::File writeMidi() const;

    int numBanks() const; int bankSize (int) const; juce::String bankName (int) const; juce::String presetTitle (int) const;
    int bankStart (int b) const { int n = 0; for (int i = 0; i < b; ++i) n += bankSize (i); return n; }
    int numPresets() const { return bankStart (numBanks()); }
    int bankOf (int i) const { int b = 0; while (b + 1 < numBanks() && i >= bankStart (b + 1)) ++b; return b; }
    void loadPreset (int); void randomise(); void audition() { taste(); }

    void setParam (const juce::String& id, float value); void setKnob (int k, float v) { setParam (knobId (k), v); }
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    bool on (const char* id) const { return value (id) > .5f; }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "HATS"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts;
    int presetIndex = 0, look = 0, sizePercent = 90, cow = -1;   // cow: 1 zu sehen, 0 draussen, -1 noch nicht gewaehlt
    juce::String presetName; bool dirty = false;

    // Was gerade passiert, vom Audio-Thread zur Anzeige
    struct Shown { int h = 0; float v = 0; int step = -1; };
    std::array<Shown, 128> shows {}; juce::AbstractFifo fifo { 128 };
    std::atomic<bool> rolling { false }, hosted { false }; std::atomic<double> songStep { 0 }, bpmNow { 120 }; std::array<std::atomic<float>, 2> peak {};
private:
    std::vector<Snap> past, future; Snap resting; std::atomic<bool> forget { true };
    struct Tap { int h = 0; float v = 1; };
    struct Due { double at = 0; juce::int64 src = 0; hay::Hit hit; bool shown = true; };
    void push (Tap t) { int a, b, c, d; tapFifo.prepareToWrite (1, a, b, c, d); if (b > 0) taps[(size_t) a] = t; tapFifo.finishedWrite (b); }
    void fire (const hay::Hit&, int step);
    void schedule (double until);
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }

    std::array<std::atomic<float>*, kKnobs> knob {}; std::atomic<float>*choke, *hold, *seq;
    hay::Engine engine; copycow::HoodSound hoodSound; float hoodGain = 1; static constexpr float kRoom = .631f;   // 4 dB Luft nach oben
   
    // Tiefschnitt hinter der Platine, 1000 Hz mit sanften 12 dB je Oktave, so wie bei den Hats selbst. Steiler klingen NOISE und BARN FIND duenn. Saettigung und NOISE machen sonst Bass, der in einer Hat nichts zu suchen hat
    struct LowCut { double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 1000 / sr); fade = (float) (1 / (.03 * sr)); } void run (float* l, float* r, int n, bool on); } lowCut; mutable juce::SpinLock lock; hay::Pattern beat, mine; hay::Groove now;
    std::array<Tap, 32> taps {}; juce::AbstractFifo tapFifo { 32 };
    std::array<Due, 1024> queue; int queued = 0; double rate = 48000, expected = 0, inner = 0; juce::int64 nextStep = 0; int mode = 0; std::atomic<int> preview { 0 }; int previewSeen = 0; double previewEnd = 0;   // mode: 0 steht, 1 Song, 2 Kostprobe
    juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HayProcessor)
};
