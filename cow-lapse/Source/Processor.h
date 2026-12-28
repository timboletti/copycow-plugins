#pragma once
#include "CowCore.h"
#include "Engine.h"

class LapseProcessor : public CowProcessor
{
public:
    LapseProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (lapse::kKnobNames, lapse::kOwn); return a; }
    static const char* knobId (int k) { static const char* const id[lapse::kKnobs] = { "stripes", "shift", "fade", "shuffle", "twins", "mutate", "mix", "dryWet", "size", "tune", "grit", "chunks", "stretch", "curve", "holes", "amtRepeat", "amtReverse", "amtHalf", "amtPitch", "amtStop", "amtCrush", "amtMute" }; return id[k]; }

    void prepareEngine (double sr) override;
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o), clockNow.beat, clockNow.bpm, clockNow.playing); bpmNow.store (clockNow.bpm, std::memory_order_relaxed); }
    lapse::Settings settings (const float* offsets = nullptr) const;
    lapse::Settings liveSettings() const { float o[lapse::kOwn]; for (int i = 0; i < lapse::kOwn; ++i) o[i] = liveOffset (i); auto s = settings (o); if (! s.caught) { s.a = 0; s.b = 1; } return s; }
    double getTailLengthSeconds() const override { return p.caught->load() > 0.5f ? 3600 : 0.5; }
    int hitCount() const override { return engine.starts.load (std::memory_order_relaxed); }
    float heard() const override { return engine.level.load (std::memory_order_relaxed); }

    int numBanks() const override;
    int bankSize (int) const override;
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    bool calmTarget (int t) const override { return t == lapse::Mix || t == lapse::DryWet || t == lapse::Stripes; }
    bool skipTarget (int t) const override { return t == lapse::Mutate || t == lapse::Fade; }
    juce::AudioProcessorEditor* createEditor() override;

    // Bedienung, nur vom Fenster aus. BACK geht einen Schritt zurueck
    struct Step { lapse::Pattern pattern; std::array<float, lapse::kKnobs> knobs; };
    Step now() const { Step s { engine.pattern.load(), {} }; for (int k = 0; k < lapse::kKnobs; ++k) s.knobs[(size_t) k] = value (knobId (k)); return s; }
    void keep() { keep (now()); }
    void keep (Step s) { history.push_back (std::move (s)); if (history.size() > 80) history.erase (history.begin()); }
    bool back();
    void edit (std::function<void (lapse::Pattern&)>);   // Muster aendern, mit Schritt fuer BACK
    void bake();                                          // SHUFFLE und TWINS werden zur Reihenfolge von Hand
    void moveChop (int from, int to);
    juce::File renderLoop() const;                        // der festgehaltene Loop, fertig zerhackt, als WAV
    void sort(); void wipe(); void diceEffects();
    lapse::Frame frame() const { return lapse::makeFrame (liveSettings(), engine.pattern.load(), [this] (int i) { return engine.env (i); }); }

    lapse::Engine engine; std::atomic<double> bpmNow { 120 }; std::vector<Step> history; lapse::Dice dice; int snap = 2;   // Raster fuer den Ausschnitt: aus, 1/16, 1/8, 1/4, Takt
private:
    struct { std::array<std::atomic<float>*, lapse::kKnobs> knob; std::atomic<float>*mode, *bars, *one, *fx, *caught, *on, *a, *b; } p;
    struct Tape { juce::String text; int id = -1; }; mutable Tape tape; std::unique_ptr<lapse::Clip> clip; int clipId = -1;   // der festgehaltene Loop fuers Projekt
};
