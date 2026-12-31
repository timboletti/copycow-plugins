// MOOCHLA, das Instrument: Parameter, Kabel, LOOP, Ring-Sequencer, Auto Gain, Presets, Speichern, MIDI zum Ziehen.
#pragma once
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "hoodsound.h"
#include "milkshake.h"

// Noten wie in Ableton: MIDI 60 ist C3, Ton 0 ist MIDI 36, also C1
inline juce::String noteName (int s) { static const char* const n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; const int m = s + 36; return juce::String (n[((m % 12) + 12) % 12]) + juce::String ((int) std::floor (m / 12.0) - 2); }
struct Rate { const char* loop; const char* seq; double beats; };
inline const Rate kRate[10] = { { "1/1", "1/2", 4 }, { "1/2", "1/4", 2 }, { "3/8", "3/16", 1.5 }, { "1/4", "1/8", 1 }, { "3/16", "3/32", .75 }, { "1/8", "1/16", .5 }, { "1/8T", "1/16T", 1.0 / 3 }, { "1/16", "1/32", .25 }, { "1/16T", "1/32T", 1.0 / 6 }, { "1/32", "1/64", .125 } };

// Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave. 25 Hz, denn MOOCHLA spielt auch Bass. Laeuft nur mit, wenn die Platine etwas tut
struct LowCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 25 / sr); fade = (float) (1 / (0.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c) { if (x[c] == nullptr) continue; double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
        }
    }
};

class MooProcessor : public juce::AudioProcessor
{
public:
    // Die zehn Schieber zuerst, in der Reihenfolge von moo::Fader
    static constexpr float kOutput = 0.56234133f;   // -5 dB am Ausgang
    enum Knob { KDrunk = moo::kFaders, KStoned, KSpaced, KRoom, KLevel, AmtLoop, AmtChaos, AmtKeys, AmtPress, KStart, KPitch, KStray, KWheel, KTLoop, KTChaos, KTKeys, KTPress, kKnobs };   // ab KStart: Ring
    enum Goal { GStart = AmtPress + 1, GPitch, GStray, GSteps, GWay, GWheel, GTLoop, GTChaos, GTKeys, GTPress, kOwn, Tune0 = moo::Tune };   // Ziele von MILK-SHAKE: alle Regler, dazu STEPS, WAY und das Rad. Tempo der Kabel. Ab KWheel gilt Ziel = Regler + 2: neue Ziele nur vor MOD1 RATE anhaengen und in setStateInformation umrechnen
    static_assert (GStart == KStart && kOwn <= milkshake::kMaxOwn);
    static constexpr int goalOf (int knob) { return knob < KWheel ? knob : knob - KWheel + GWheel; }
    static const char* knobId (int k) { static const char* const id[kKnobs] = { "tune", "ratio", "twist", "fold", "skew", "attack", "decay", "tone", "wood", "speed", "drunk", "stoned", "spaced", "room", "level", "aloop", "achaos", "akeys", "apress", "start", "pitch", "stray", "wheel", "tloop", "tchaos", "tkeys", "tpress" }; return id[k]; }
    static const char* knobName (int k) { static const char* const n[kKnobs] = { "TUNE", "RATIO", "TWIST", "FOLD", "SKEW", "ATTACK", "DECAY", "TONE", "WOOD", "SPEED", "DRUNK", "STONED", "SPACED OUT", "ROOM", "LEVEL", "LOOP", "CHAOS", "KEYS", "PRESSURE", "START", "PITCH", "STRAY", "WHEEL", "LOOP TIME", "CHAOS TIME", "KEYS TIME", "PRESS TIME" }; return n[k]; }
    MooProcessor();
    ~MooProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    float raw (int k) const { return knob[(size_t) k]->load(); }
    juce::String tell (int k) const;                       // Reglerstand als Text
    void setParam (const juce::String& id, float value); void setKnob (int k, float v) { setParam (knobId (k), v); }
    bool on (const char* id) const { return apvts.getRawParameterValue (id)->load() > .5f; }

    // --- MILK-SHAKE, wie in den anderen Plugins (CowCore.h) ---
    static juce::StringArray goals(); static juce::String cellIdFor (int slot, const juce::String& target) { return "mod" + juce::String (slot + 1) + "To" + target.removeCharacters (" "); }
    juce::String cellId (int slot, int target) const { return cellIdFor (slot, targets[target]); } bool modOn (int s) const { return mods[(size_t) s].on->load() > .5f; } float liveOffset (int t) const { return offsets[(size_t) t].load (std::memory_order_relaxed); }
    milkshake::Settings modSettings (bool forAudio = false) const; void clearMods(); void clearMod (int slot); void randomiseMods();
    copycow::HoodState hood;   // Schalter und NOISE unter der Plakette, kein Parameter
    const juce::StringArray targets = goals(); const int numOwn = kOwn; milkshake::Engine engineMod; bool modOpen = false;
    // --- Regler am Ring ---
    int startStep() const { return juce::roundToInt (raw (KStart) * 15); } int degree (double v, int scale) const { return juce::roundToInt ((v - .5) * 2 * moo::kScale[scale].n); } int way() const { return juce::roundToInt (pWay->load()); }
    int variation (double v) const { return juce::roundToInt (moo::clamp (v, 0, 1) * moo::kVariations); } int stepsNow() const { return shownSteps.load(); }
    // --- Kabel: je Schieber hoechstens eines, -1 = frei ---
    int cable (int target) const { return wire[(size_t) target].load(); }
    void plug (int source, int target); void unplug (int target);
    // --- Ring ---
    moo::Ring ring() const { const juce::SpinLock::ScopedLockType l (lock); return seqRing; }
    template <typename F> void edit (F&& f) { { const juce::SpinLock::ScopedLockType l (lock); f (seqRing); } changed(); }
    void changed() { dirty = true; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }

    // --- UNDO: ganze Schnappschuesse. Das Fenster merkt sich dauernd den Stand (rest) und vergleicht nach jeder Bedienung ---
    struct Snap { std::vector<float> v; moo::Ring ring; std::array<int, moo::kFaders> w {}; juce::String name; int index = 0; bool dirty = false; int circuit = 0; float noise = 0; bool operator== (const Snap& o) const { return circuit == o.circuit && juce::approximatelyEqual (noise, o.noise) && v == o.v && ring == o.ring && w == o.w && name == o.name; } };
    Snap snap() const; void rest(); void settle(); bool undo (bool redo = false); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); }

    // --- Finger: aus der Oberflaeche ---
    void strike (int s, float vel) { push ({ s, vel, true }); }          // Tastenplatte: LOOP haelt den Ton fest
    void hear (int s, float vel) { push ({ s, vel, false }); }           // nur mal hoeren
    int lastNote() const { return last.load(); }
    void taste();                                          // Kostprobe, wenn der Song steht: drei Toene oder eine Runde im Ring
    void startLoop() { latch = true; awake = true; }
    std::atomic<float> press { -1 };                       // Druck auf der Platte, unter 0 losgelassen
    int transposed() const { return shiftNote.load(); } void resetShift() { shiftNote = 0; }
    // Laeuft gerade Ton? Steht der Host, zeigen die Lampen einfach die Regler
    bool alive() const { return ready.load() && juce::Time::getMillisecondCounter() - lastBlock.load() < 400; } std::atomic<juce::uint32> lastBlock { 0 };
    void fling (float push) { kick.store (kick.load() + push); }
    void stand() { up = true; }
    juce::File writeMidi() const;
    bool isIdle() const { return ! engine.sounding(); }

    int numBanks() const; int bankSize (int) const; juce::String bankName (int) const; juce::String presetTitle (int) const;
    int bankStart (int b) const { int n = 0; for (int i = 0; i < b; ++i) n += bankSize (i); return n; }
    int numPresets() const { return bankStart (numBanks()); }
    int bankOf (int i) const { int b = 0; while (b + 1 < numBanks() && i >= bankStart (b + 1)) ++b; return b; }
    void loadPreset (int); void randomise(); void seed (juce::int64 s) { random.setSeed (s); } void audition() { taste(); }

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
    const juce::String getProgramName (int) override { return "MOO"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts;
    int presetIndex = 0, look = 0, sizePercent = 90, cow = -1;   // cow: 1 zu sehen, 0 draussen, -1 noch nicht gewaehlt
    juce::String presetName; bool dirty = false;

    // Was gerade passiert, vom Audio-Thread zur Anzeige
    struct Shown { int s = 0; float v = 0; int step = -1; bool echo = false; };   // step >= 0: ein Schritt im Ring, s sein Ton vor dem Transponieren, echo: weggelaufen
    std::array<Shown, 128> shows {}; juce::AbstractFifo fifo { 128 };
    std::array<std::atomic<float>, moo::kFaders> live {}; std::array<std::atomic<float>, moo::kSources> source {}; std::array<std::atomic<float>, 2> peak {};
    std::atomic<float> theta { 0 }, loopPhase { 0 }, gain { 1 }; std::atomic<bool> fallen { false }, hosted { false }, ringing { false }, looping { false }; std::atomic<int> chewed { 0 }, step { -1 }; std::atomic<double> bpmNow { 120 }, beatNow { 0 };
    void measureNow();                                     // Auto Gain sofort nachrechnen
private:
    struct Tap { int s = 0; float v = 1; bool latch = false; };
    void push (Tap t) { int a, b, c, d; tapFifo.prepareToWrite (1, a, b, c, d); if (b > 0) taps[(size_t) a] = t; tapFifo.finishedWrite (b); }
    void show (Shown x) { int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b > 0) shows[(size_t) a] = x; fifo.finishedWrite (b); }
    moo::Sound sound() const;
    double speedBeats (double v, bool forRing) const;      // Laenge einer Runde in Schlaegen
    void modulate (double dt);
    double slow (int s) const { return moo::clamp (raw (KTLoop + s) + off[(size_t) (GTLoop + s)], 0, 1); }   // Tempo eines Kabels: .75 wie vor 1.3.0, darunter langsamer
    static double chaosTau (double v) { return std::pow (10.0, (.75 - v) * 3.3) / 14; } static double keysTau (double v) { return v >= .75 ? 0 : .02 * (std::pow (10.0, (.75 - v) * 4) - 1); } static double pressTau (double v) { return .35 * std::pow (10.0, (.75 - v) * 2.4); } static double loopTimes (double v) { return std::exp2 (6 - (int) std::lround (v * 8)); }
    void hit (int s, double vel, bool loose, double delay = 0, bool longer = false); void shake (double dt, bool playing, double ppq); double amount (int s) const { return moo::clamp (raw (AmtLoop + s) + off[(size_t) (AmtLoop + s)], 0, 1); }
    void finger (int s, double vel);
    void wakeUp (int s, double vel, bool fromScreen);

    // Auto Gain
    struct Job { moo::Sound p; moo::Ring r; std::array<int, moo::kFaders> w {}; bool seq = false, loop = false; double step = 0; int note = 0; bool operator== (const Job& o) const { return p == o.p && r == o.r && w == o.w && seq == o.seq && loop == o.loop && std::abs (step - o.step) < 1.0e-4 && (! loop || note == o.note); } };
    Job job() const; void measure (const Job&);
    struct Pool : juce::TimeSliceThread { Pool() : TimeSliceThread ("MOOCHLA gain") { startThread(); } ~Pool() override { stopThread (2000); } };
    struct Watch : juce::TimeSliceClient { explicit Watch (MooProcessor& p) : owner (p) {} int useTimeSlice() override; MooProcessor& owner; } watch { *this };
    juce::SharedResourcePointer<Pool> pool; juce::CriticalSection scoutLock; moo::Scout scout; Job done; bool measured = false; std::atomic<bool> ready { false }; std::atomic<float> comp { 1 };

    std::array<std::atomic<float>*, kKnobs> knob {}; std::atomic<float>*pLoop, *pChew, *pSeq, *pSync, *pWay;
    struct ModParams { std::atomic<float>*shape, *rate, *depth, *target, *sync, *on, *range; std::array<std::atomic<float>*, milkshake::kMaxTargets> extra; }; std::array<ModParams, 8> mods {}; std::array<std::atomic<float>, milkshake::kMaxTargets> offsets {}; std::array<double, kOwn> off {}; milkshake::Settings shakes; float envelope = 0; std::atomic<int> shownSteps { 16 }; moo::Walk walk;
    std::array<std::atomic<int>, moo::kFaders> wire {}; mutable juce::SpinLock lock; moo::Ring seqRing, mine;
    moo::Engine engine; moo::Sound now; std::array<Tap, 32> taps {}; juce::AbstractFifo tapFifo { 32 }; std::atomic<int> preview { 0 }, last { 0 }, shiftNote { 0 }; std::atomic<bool> latch { false }, awake { false }, up { false }; std::atomic<float> kick { 0 };
    std::array<int, 32> held {}; int heldN = 0; double wheel = 0, touch = 0, bend = 0, heldVel = 0;
    double rate = 48000, tempo = 120, beat = 0, expected = 0, loopSince = 0, ringSince = 0, loopNext = 0, ringNext = 0, loopLen = 0, ringLen = 0, dice = .3, chaos = .3, keysNow = 0, sinceDice = 0, pressure = 0, th = 0, om = 0, wobble = 0, compNow = 1, trim = 1, sinceMeasure = 0; std::array<double, moo::kFaders> mod {}; bool wasPlaying = false, wasSeq = false, wasLoop = false, wasSync = true, down = false, tapped = false; int previewSeen = 0, previewLeft = 0, chew = 0;
    double guardLp = 0, guardSum = 0; int guardN = 0;
    copycow::HoodSound hoodSound; LowCut lowCut; juce::Random random; std::vector<Snap> past, future; Snap resting; std::atomic<bool> forget { true };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MooProcessor)
};
