#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"
#include "hood.h"

class DejaProcessor : public CowProcessor
{
public:
    DejaProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (deja::kKnobNames, deja::kKnobs); return a; }
    static const char* knobId (int k) { static const char* const id[deja::kKnobs] = { "time", "spread", "notes", "dejaMoo", "length", "jitter", "bias", "repeats", "tone", "wide", "mix", "glide", "rattle", "holes" }; return id[k]; }

    void prepareEngine (double sr) override { if (deja::zoneOf (settings()) == deja::Same) engine.keep(); engine.prepare (sr); setLatencySamples (0); }
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o), clockNow.bpm, clockNow.playing); bpmNow.store (clockNow.bpm, std::memory_order_relaxed); }
    deja::Settings settings (const float* offsets = nullptr) const;
    deja::Settings liveSettings() const { float o[deja::kKnobs]; for (int i = 0; i < deja::kKnobs; ++i) o[i] = liveOffset (i); return settings (o); }
    double getTailLengthSeconds() const override { const auto s = settings(); return 3 + juce::jmin (deja::kFarthest, deja::seconds (s, bpmNow.load()) * (deja::repeatsOf (s) + 1)); }

    int numBanks() const override { return 9; }
    int bankSize (int) const override;
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    void convert (juce::ValueTree&) override;
    void setStateInformation (const void* d, int n) override { CowProcessor::setStateInformation (d, n); history.reset(); }
    bool calmTarget (int t) const override { return t == deja::Mix || t == deja::Repeats || t == deja::Tone; }
    bool skipTarget (int t) const override { return t == deja::Timing; }
    juce::AudioProcessorEditor* createEditor() override;

    deja::Marble roll() { deja::Marble m; m.a = random.nextFloat(); m.b = random.nextFloat(); m.c = random.nextFloat(); m.d = random.nextFloat(); deja::Dice::extras (m); return m; }
    static deja::Ring throwRing (const deja::Settings&, uint32_t seed);     // wuerfelt mehrmals und nimmt das Muster, das am meisten Melodie hat
    deja::Engine engine; std::atomic<double> bpmNow { 120 }; float letGo = 0.1f;   // dahin geht DEJA MOO, wenn KEEP IT wieder loslaesst
    copycow::HoodState hood; copycow::History history;   // Platine unter der Plakette, UNDO und REDO. Murmeln sind keine Parameter: nach jedem Eingriff history.poke()
private:
    static juce::String ringText (const deja::Ring&); static bool ringFrom (const juce::String&, deja::Ring&);
    struct { std::array<std::atomic<float>*, deja::kKnobs> knob; std::atomic<float>*scale, *sync, *on, *keepTones, *keepBeat; } p;
};
