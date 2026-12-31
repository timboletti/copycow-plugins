#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "Seq.h"
#include "history.h"

namespace acid
{
enum Target { Cutoff, Reso, Env, Decay, Sub, Punch, Drive, Pitch, Notes, Accents, Slides, SlideTime, Swing, Mutate, Drunk, Stoned, Spaced, Phaser, LowCut, Echo, Reverb, RevTime, Tones, Steps, Snap, kTargets };
inline const char* const kTargetNames[kTargets] = { "CUTOFF", "RESO", "ENV", "DECAY", "SUB", "ACCENT", "DRIVE", "PITCH", "NOTES", "ACCENTS", "SLIDES", "SLIDE TIME", "SWING", "MUTATE", "DRUNK", "STONED", "SPACED OUT", "PHASER", "LOW CUT", "ECHO", "REVERB", "REV TIME", "TONES", "STEPS", "SNAP" };
inline const char* const kIds[kTargets] = { "cut", "res", "env", "dec", "sub", "acc", "drv", "", "notes", "accs", "slides", "st", "swing", "ferm", "drunk", "stoned", "spaced", "pa", "pl", "ea", "ra", "rt", "", "", "snap" };
inline const char* const kCharNames[6] = { "FRESH", "CREAM", "KEFIR", "BLUE", "POWDER", "WHEY" }; inline const char* const kTypeNames[3] = { "WARM", "BITE", "FOLD" };
// Raster: Schritte je Viertel. Gerade, Achteltriolen, Sechzehnteltriolen
constexpr int kDivs = 3, kDiv[kDivs] = { 4, 3, 6 }; inline const char* const kDivNames[kDivs] = { "1/16", "1/8T", "1/16T" };
// Taktwerte der Reihe nach, in Sechzehnteln: alles aus Ableton und ein paar krumme. T = Triole
constexpr int kSweeps = 20, kEchos = 18;
inline const char* const kSweepNames[kSweeps] = { "8 BARS", "6 BARS", "4 BARS", "3 BARS", "2 BARS", "1.5 BARS", "5/4", "1 BAR", "7/8", "3/4", "1/1T", "5/8", "1/2", "3/8", "1/2T", "5/16", "1/4", "3/16", "1/4T", "1/8" }; constexpr double kSweepSteps[kSweeps] = { 128, 96, 64, 48, 32, 24, 20, 16, 14, 12, 32.0 / 3, 10, 8, 6, 16.0 / 3, 5, 4, 3, 8.0 / 3, 2 };
inline const char* const kEchoNames[kEchos] = { "1/32", "1/16T", "1/16", "1/8T", "3/32", "1/8", "1/4T", "3/16", "1/4", "5/16", "1/2T", "3/8", "7/16", "1/2", "5/8", "3/4", "7/8", "1 BAR" }; constexpr double kEchoSteps[kEchos] = { 0.5, 2.0 / 3, 1, 4.0 / 3, 1.5, 2, 8.0 / 3, 3, 4, 5, 16.0 / 3, 6, 7, 8, 10, 12, 14, 16 };
// Listen aus 1.0.0 (zaehlen auch in den Presets) und aus 1.1 und 1.2, fuer alte Projekte
constexpr double kSweepV1[6] = { 128, 64, 32, 16, 8, 4 }, kEchoV1[6] = { 1, 2, 3, 4, 5, 6 }, kSweepV2[13] = { 128, 64, 48, 32, 16, 12, 32.0 / 3, 8, 6, 16.0 / 3, 4, 8.0 / 3, 2 }, kEchoV2[11] = { 2.0 / 3, 1, 4.0 / 3, 1.5, 2, 8.0 / 3, 3, 4, 5, 16.0 / 3, 6 };
template <int N> constexpr int place (const double (&list)[N], double steps) { int best = 0; for (int i = 1; i < N; ++i) { const double a = list[i] - steps, b = list[best] - steps; if (a * a < b * b) best = i; } return best; }
}

class AcidProcessor : public CowProcessor
{
public:
    AcidProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (acid::kTargetNames, acid::kTargets); return a; }
    void prepareToPlay (double, int) override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    int numBanks() const override; int bankSize (int) const override;
    juce::String bankName (int) const override; juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    bool calmTarget (int t) const override { return t == acid::Pitch || t == acid::Reverb || t == acid::Echo; }
    bool skipTarget (int t) const override { return t == acid::Pitch || t == acid::Swing || t == acid::Mutate; }
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    void convert (juce::ValueTree&) override; void convertOld (juce::ValueTree&, int was);
    juce::AudioProcessorEditor* createEditor() override;

    // --- Muster, gemeinsam fuer Oberflaeche und Audio ---
    acid::Pattern pattern (int k) const { const juce::SpinLock::ScopedLockType l (lock); return bank[(size_t) k]; }
    acid::Bank patterns() const { const juce::SpinLock::ScopedLockType l (lock); return bank; }
    template <typename F> void edit (int k, F&& f) { { const juce::SpinLock::ScopedLockType l (lock); f (bank[(size_t) k]); f (original[(size_t) k]); bank[(size_t) k].hand = original[(size_t) k].hand = true; } touched(); }
    void roll (int k, juce::uint32 seed); void undo (int k); bool strayed (int k) const;   // strayed: MUTATE hat die Line veraendert
     void setStyle (int);
    acid::Play play (const float* offsets = nullptr) const; acid::Tone tone (const float* offsets = nullptr, double bpm = 120) const;
    acid::Play livePlay() const { float o[acid::kTargets]; for (int i = 0; i < acid::kTargets; ++i) o[i] = liveOffset (i); return play (o); }
    float live (int target) const { return juce::jlimit (0.0f, 1.0f, knobs[(size_t) target]->load() + liveOffset (target)); }
    int octave() const { return acid::kScale[(int) value ("scale")].n; }
    juce::File writeMidiClip() const;

    // Was gerade passiert, vom Audio-Thread zur Anzeige
    struct Show { enum Kind { StepNow, Changed } kind = StepNow; int pattern = 0, i = 0, ti = 0, base = 0, ghost = -1; bool on = false, acc = false, slide = false; };
    std::array<Show, 64> shows {}; juce::AbstractFifo fifo { 64 };
    std::atomic<bool> running { false }; std::atomic<int> played { -1 }, chord { 0 };   // chord: letzter Akkord, Maske der Tonklassen, Grundton ab Bit 12
    std::atomic<double> bpmNow { 120 }, turnNow { 0 };
    acid::Engine engine; copycow::HoodState hood;   // hood: Schalter und NOISE unter der Plakette
    copycow::History history;

private:
    struct Event { enum Kind { On, Off, Shown } kind = On; juce::int64 at = 0; int note = 0, id = 0, tone = -1, sh = 0; bool acc = false, slide = false, ahead = false; Show show; };
    void add (const Event& e) { if (queued < (int) queue.size()) queue[(size_t) queued++] = e; }
    void schedule (double ppq, double perSample, int n, const acid::Play&);
    void fire (const Event&, juce::MidiBuffer&, int at);
    void silence (juce::MidiBuffer&, int at);
    void readChord();
    void touched() { dirty = true; history.poke(); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }

    std::array<std::atomic<float>*, acid::kTargets> knobs {};
    struct { std::atomic<float>*square, *subSquare, *synth, *input, *character, *type, *style, *sweep, *echo, *key, *scale, *pat, *chain, *keepTones, *keepBeat, *hold, *moo, *unit, *vol, *div, *dir, *start, *reset; } p {};
    mutable juce::SpinLock lock; acid::Bank bank, original;
    acid::Bank mine; acid::Runner runner; acid::Rng chance { 20261228 };   // mine: Stand des Audio-Threads
    std::array<Event, 128> queue {}; std::atomic<bool> cutting { false };   // cutting: MILK-SHAKE bewegt TONES oder STEPS
    int queued = 0, ids = 0, heldKey = -1; std::array<int, 128> sounding {}; juce::int64 clock = 0, nextStep = 0; double expected = -1e9; bool wasPlaying = false; int lastTotal = -1; double sweepAt = 0; float mutePeak = -1, squeeze = 0; int div = 4; juce::Array<int> keys; juce::int64 lastOn = 0, settle = -1; juce::MidiBuffer in;
};
