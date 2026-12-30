#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"
#include "hoodsound.h"

class LapseProcessor : public CowProcessor
{
public:
    LapseProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (lapse::kKnobNames, lapse::kOwn); return a; }
    static const char* knobId (int k) { static const char* const id[lapse::kKnobs] = { "stripes", "shift", "fade", "shuffle", "twins", "mutate", "mix", "dryWet", "size", "tune", "grit", "chunks", "stretch", "curve", "holes", "amtRepeat", "amtReverse", "amtHalf", "amtPitch", "amtStop", "amtCrush", "amtMute" }; return id[k]; }

    void prepareEngine (double sr) override;
    void render (float* l, float* r, int n, const float* o) override {
        const auto s = settings (o); engine.process (l, r, n, s, clockNow.beat, clockNow.bpm, clockNow.playing); hoodSound.begin (s.on ? hood.mode.load (std::memory_order_relaxed) : 0, s.on ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n);
        hoodSound.wobble (l, r, n); hoodSound.finish (l, r, n); lowRest.run (l, r, n, hoodSound.active()); output (l, r, n); bpmNow.store (clockNow.bpm, std::memory_order_relaxed);
    }
    lapse::Settings settings (const float* offsets = nullptr) const;
    lapse::Settings liveSettings() const { float o[lapse::kOwn]; for (int i = 0; i < lapse::kOwn; ++i) o[i] = liveOffset (i); auto s = settings (o); if (! s.caught) { s.a = 0; s.b = 1; } return s; }
    double getTailLengthSeconds() const override { return p.caught->load() > 0.5f ? 3600 : 0.5; }
    int hitCount() const override { return engine.starts.load (std::memory_order_relaxed); }
    float heard() const override { return engine.level.load (std::memory_order_relaxed); }

    static float masterGain (float v) { return v < 0.01f ? 0.0f : (float) std::pow (10.0, (v < 0.75f ? (v / 0.75 - 1) * 48 : (v - 0.75) * 24) / 20); }   // 0,75 = 0 dB, ganz rechts +6 dB, wie bei LACTIC-ACID und HAY-WIRE
    std::array<std::atomic<float>, 2> outPeak {};   // hoechster Wert seit dem letzten Blick, das Display setzt ihn zurueck

    int numBanks() const override;
    int bankSize (int) const override;
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    void convert (juce::ValueTree&) override;
    bool calmTarget (int t) const override { return t == lapse::Mix || t == lapse::DryWet || t == lapse::Stripes; }
    bool skipTarget (int t) const override { return t == lapse::Mutate || t == lapse::Fade; }
    juce::AudioProcessorEditor* createEditor() override;

    // Bedienung, nur vom Fenster aus. history merkt sich Regler, Muster, Presetname und Platine. LOOP und ON zaehlen nicht: der Loop waere sonst weg
    void keep() { history.poke(); }                       // das Muster hat sich geaendert oder tut es gleich
    juce::String turn (bool forward) { const auto what = forward ? history.redo() : history.undo(); return what == "SETTING" ? juce::String ("CHOPS") : what; }
    void edit (std::function<void (lapse::Pattern&)>);   // Muster aendern, mit Schritt fuer UNDO
    void bake();                                          // SHUFFLE und TWINS werden zur Reihenfolge von Hand
    void moveChop (int from, int to);
    juce::File renderLoop() const;                        // der festgehaltene Loop, fertig zerhackt, als WAV
    void sort(); void wipe(); void diceEffects();
    lapse::Frame frame() const { return lapse::makeFrame (liveSettings(), engine.pattern.load(), [this] (int i) { return engine.env (i); }); }

    lapse::Engine engine; std::atomic<double> bpmNow { 120 }; lapse::Dice dice; copycow::HoodState hood; copycow::History history; int cow = -1;   // Kuh im Display: 1 an, 0 Wellenform, -1 wie zuletzt. Kein Parameter, nicht in Presets
    int snap = 2;   // Raster fuer den Ausschnitt: aus, 1/16, 1/8, 1/4, Takt
private:
    void output (float* l, float* r, int n);   // MASTER und Pegel, ganz am Ende
    copycow::HoodSound hoodSound; lapse::RumbleCut lowRest;   // Platine unter der Plakette, dahinter ein sanfter Tiefschnitt
    float gain = -1; std::atomic<float>* master = nullptr;
    struct { std::array<std::atomic<float>*, lapse::kKnobs> knob; std::atomic<float>*mode, *bars, *one, *fx, *caught, *on, *a, *b; } p;
    struct Tape { juce::String text; int id = -1; }; mutable Tape tape; std::unique_ptr<lapse::Clip> clip; int clipId = -1;   // der festgehaltene Loop fuers Projekt
};
