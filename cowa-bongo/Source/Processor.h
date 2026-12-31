#pragma once
#include "CowCore.h"
#include "Seq.h"

namespace cowa
{
enum Target { TTune, THard, TBend, TDecay, TFroth, TDrips, TDrunk, TStoned, TSpaced, TPunch, TRoom, TLevel, TSour, TMilk, TSwing, TPan, kTargets };
inline const char* const kTargetNames[kTargets] = { "TUNE", "HARD", "BEND", "DECAY", "FROTH", "DRIPS", "DRUNK", "STONED", "SPACED OUT", "PUNCH", "ROOM", "LEVEL", "SOUR", "MILK", "SWING", "PAN" };
inline const char* const kGlobalIds[kTargets] = { "", "", "", "", "", "drips", "drunk", "stoned", "spaced", "punch", "room", "vol", "sour", "", "swing", "" };   // die ersten fuenf, MILK und PAN gibt es je Kanne
struct Note { int can = 0; float vel = 1; float up = 0, stretch = 1, pan = 0; bool ghost = false, drip = false, fromBeat = false; };   // ein Schlag, bevor die Regler dazukommen
}

class CowaProcessor : public CowProcessor
{
public:
    CowaProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (cowa::kTargetNames, cowa::kTargets); return a; }
    static juce::String soundId (bool sour, int can, int k) { return k == cowa::Pan ? "pan" + juce::String (can + 1) : k == cowa::Loud ? "lvl" + juce::String (can + 1) : (sour ? "s" : "d") + juce::String (can + 1) + cowa::kSoundIds[k]; }
    void prepareToPlay (double, int) override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    int numBanks() const override; int bankSize (int) const override;
    juce::String bankName (int) const override; juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    enum Part { Seq = 1, Sounds = 2, Melody = 4, All = 7 }; void randomise() override { randomise (All, -1); } void randomise (int parts, int only); int vibe = 0; float wild = .3f;   // only: nur diese Kanne. VIBE und WILD stehen im Projekt, sind aber keine Parameter
    bool calmTarget (int t) const override { return t == cowa::TSpaced || t == cowa::TRoom || t == cowa::TDrunk || t == cowa::TStoned || t == cowa::TPan; }
    bool skipTarget (int t) const override { return t == cowa::TLevel || t == cowa::TSwing; }
    void convert (juce::ValueTree&) override;
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::AudioProcessorEditor* createEditor() override;

    // --- Klang je Kanne. FRESH und SOUR sind zwei Enden, gedreht wird immer am naeheren ---
    float side (int can, int k, float w) const { const auto& a = sound[(size_t) can]; return cowa::mix (a.d[(size_t) k]->load(), a.s[(size_t) k]->load(), w); }
    float sour() const { return knobs[cowa::TSour]->load(); }
    float live (int target) const { return juce::jlimit (0.0f, 1.0f, knobs[(size_t) target]->load() + liveOffset (target)); }
    float liveSound (int can, int k) const { return juce::jlimit (0.0f, 1.0f, side (can, k, live (cowa::TSour)) + (k == cowa::Loud ? 0.0f : liveOffset (k == cowa::Milk ? (int) cowa::TMilk : k == cowa::Pan ? (int) cowa::TPan : k))); }
    void grab (int can, std::initializer_list<int> which); void turnBy (int k, float move); void release();   // eine Bewegung mit der Maus. can -1: alle fuenf um denselben Weg, die Unterschiede bleiben
    void resetSound (int can, int k);                     // zurueck auf den Wert der geladenen Drum, can -1: alle
    int selected() const { return sel.load(); } void select (int can) { sel.store (can); }   // zuletzt angefasst: fuer SAVE und die Tasten
    int fill (int can) const { return juce::roundToInt (sound[(size_t) can].fill->load()); } void setFill (int can, int f); int homeFill (int can) const { const int n = drumIndex (kit[(size_t) can]); return n < 0 ? 0 : n < cowa::kDrums ? cowa::kDrum[n].fill : shelf[(size_t) (n - cowa::kDrums)].fill; }
    int note (int can) const;                             // klingende Note, MIDI-Nummer
    int scale() const { return juce::roundToInt (p.scale->load()); }

    // --- Drums: die eingebauten, dahinter die eigenen. Die liegen in einer Datei fuer alle Projekte, ein Projekt braucht sie nicht zum Klingen ---
    struct Own { juce::String name; int fill = 0; float v[5] {}, loud = .75f; }; static juce::File shelfFile(); static juce::File shelfOverride;
    const juce::String& drumName (int can) const { return kit[(size_t) can]; } int drumIndex (const juce::String&) const; int numDrums() const { return cowa::kPercs + (int) shelf.size(); } int drumAt (int pos) const { return pos < cowa::kPercs ? cowa::drumOf (cowa::kPerc[pos]) : cowa::kDrums + pos - cowa::kPercs; } int placeOf (int index) const { return index >= cowa::kDrums ? index - cowa::kDrums + cowa::kPercs : cowa::percOf (index); } juce::String listed (int pos) const { return pos < cowa::kPercs ? juce::String (cowa::kPerc[pos]) : shelf[(size_t) (pos - cowa::kPercs)].name; }   // Auswahlliste: 19 Percussion-Klaenge, dann die eigenen
    bool ownDrum (int can) const { return drumIndex (kit[(size_t) can]) >= cowa::kDrums; }
    void loadDrum (int can, int n, int offset); void nextDrum (int can, int dir); void pickDrum (int can, int pos); juce::String saveDrum (int can); bool renameDrum (int can, juce::String); bool deleteDrum (int can);

    // --- UNDO: ganze Schnappschuesse aus Reglern, Beats und Drums ---
    void mark (bool byMouse) override; void settle() override; void nudge (const void* who) override; void hoodMoved(); void watch() override { before = photo(); } void watched() override;   // eigene Presets laden und loeschen: watch merkt sich den Stand davor, watched macht daraus einen Schritt fuer UNDO
    bool undo (bool redo = false); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); } void forget() { past.clear(); future.clear(); }
    bool muted (int can) const { return sound[(size_t) can].mute->load() > .5f; }

    // --- Beat ---
    cowa::Beat beat (int k) const { const juce::SpinLock::ScopedLockType l (lock); return bank[(size_t) k]; }
    template <typename F> void edit (int k, F&& f) { { const juce::SpinLock::ScopedLockType l (lock); f (bank[(size_t) k]); } touched(); }
    void setChain (int first, int length) { setParam ("beat", (float) first); setParam ("chain", (float) (length - 1)); dirty = true; if (! running.load()) shownBeat.store (first); }
    int chainStart() const { return juce::roundToInt (p.beat->load()); } int chainLength() const { return juce::jmin (cowa::kPatterns - chainStart(), 1 + juce::roundToInt (p.chain->load())); }
    void breed(); void wean (bool keep); int calf = 0;

    void knock (int can, float vel, bool plain = false) { Tap t; t.can = can; t.vel = vel; t.plain = plain; push (t); }   // von Hand gespielt
    void audition (int can, float vel = .8f) { if (! running.load()) knock (can, vel, true); }
    void taste();                                         // nach RANDOM: der Beat einmal zum Anhoeren, nur wenn der Song steht
    juce::File writeMidi(); juce::MidiFile makeMidi() const;   // der Beat als Noten C1 bis E1
    juce::File writeWav();                                // der Beat als nahtloser Loop, alles Lustige inklusive
    juce::AudioBuffer<float> renderLoop (double sampleRate, double bpm);

    // Was gerade passiert, vom Audio-Thread zur Anzeige
    std::array<cowa::Note, 128> shows {}; juce::AbstractFifo fifo { 128 };
    std::atomic<bool> running { false }; std::atomic<int> shownStep { -1 }, shownBeat { 0 }; std::atomic<float> spilled { 0 }, stepAt { 0 }; std::atomic<double> bpmNow { 120 }, rateNow { 48000 };
    cowa::Engine engine; copycow::HoodState hood;      // Schalter und NOISE unter der Plakette, kein Parameter. Presets und RANDOM fassen sie nicht an

private:
    static BusesProperties outputs();
    struct Tap { int can = 0; float vel = 1; bool plain = false; int wait = 0; bool beat = false; };
    struct Event { juce::int64 at = 0; int order = 0; cowa::Note n; bool operator< (const Event& o) const { return at != o.at ? at > o.at : order > o.order; } };
    void push (Tap); void add (juce::int64 at, const cowa::Note& n) { if (queued < (int) queue.size()) { queue[(size_t) queued++] = { at, ++order, n }; std::push_heap (queue.begin(), queue.begin() + queued); } }
    void strike (juce::int64 at, int can, float vel, bool byHand, bool dry, bool fromBeat, float up = 0);   // ein Schlag mit DRIPS, SPACED OUT und Schwanken
    void fire (const cowa::Note&); void schedule (double ppq, double perSample, int n); void spill (int n);
    float now (int target) const { return juce::jlimit (0.0f, 1.0f, knobs[(size_t) target]->load() + current[(size_t) target]); }
    void touched() { dirty = true; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
    void rollSound (int can); void rollMelody (int can); void dropBeat(); void applyKit (const std::array<int, cowa::kCans>& names); juce::File loopFile (const juce::String& ending) const; void readShelf(); bool writeShelf();

    struct Can { std::array<std::atomic<float>*, cowa::kAll> d {}, s {}; std::atomic<float>*fill = nullptr, *mute = nullptr; }; std::array<Can, cowa::kCans> sound {};
    std::array<std::atomic<float>*, cowa::kTargets> knobs {}; struct { std::atomic<float>*scale, *key, *beat, *chain, *spill; } p {};
    std::array<juce::String, cowa::kCans> kit; std::vector<Own> shelf; std::atomic<int> sel { 0 };
    struct Snap { std::vector<float> knobs; cowa::Bank bank; std::array<juce::String, cowa::kCans> kit; juce::String name; int preset = 0, circuit = 0, vibe = 0; float noise = 0, wild = 0; bool dirty = false; juce::var mine; bool operator== (const Snap& o) const { return knobs == o.knobs && bank == o.bank && kit == o.kit && circuit == o.circuit && vibe == o.vibe && mine == o.mine && juce::approximatelyEqual (wild, o.wild) && juce::approximatelyEqual (noise, o.noise); } }; std::vector<Snap> past, future; Snap before; bool marking = false, held_ = false; Snap photo() const; const void* lastNudge = nullptr; juce::uint32 nudgeAt = 0; int hoodWas = 0; float noiseWas = 0;   // Platine vor der letzten Aenderung
    struct Held { juce::RangedAudioParameter* param; int can, k; float a, b; }; std::vector<Held> held; bool heldSour = false;
    mutable juce::SpinLock lock; cowa::Bank bank, mine; cowa::Beat mum; int mumAt = 0;
    std::array<Tap, 512> taps {}; juce::AbstractFifo tapFifo { 512 }; std::atomic<bool> hush { false };
    std::array<Event, 3072> queue; int queued = 0, order = 0; juce::int64 clock = 0, nextStep = 0; double expected = -1e9, bpm = 120; bool wasPlaying = false, latch = true; int first = 0, length = 1;
    std::array<copycow::HoodSound, cowa::kCans + 1> circuit; std::array<cowa::LowCut, cowa::kCans + 1> lowCut;   // 0: Hauptausgang, dann die Einzelausgaenge
    float tip = 0; double glugAt = 0; int glugs = 0; bool wasSpilling = false; cowa::Rng chance { 20261229 }; juce::uint32 seeds = 1;
};
