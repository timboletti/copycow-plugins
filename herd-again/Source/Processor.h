#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"

class HerdProcessor : public CowProcessor
{
public:
    HerdProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (herd::kKnobNames, herd::kKnobs); return a; }
    static const char* knobId (int k) { static const char* const id[herd::kKnobs] = { "timeA", "timeB", "repeats", "pitch", "speed", "dirt", "smear", "highcut", "wide", "duck", "mix", "lowcut", "autoA", "autoB", "drunk", "stoned", "spaced" }; return id[k]; }
    enum Flag { LoopA, LoopB, RevA, RevB, HalfA, HalfB, Sync, Link, Dub, Last, Digi, Stop, On, kFlags };
    static const char* flagId (int f) { static const char* const id[kFlags] = { "loopA", "loopB", "revA", "revB", "halfA", "halfB", "sync", "link", "overdub", "lastNote", "digi", "tapeStop", "on" }; return id[f]; }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (0); }
    void render (float* l, float* r, int n, const float* o) override
    {
        const auto s = settings (o); engine.hood.begin (s.on ? hood.mode.load (std::memory_order_relaxed) : 0, s.on ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n);
        engine.process (l, r, n, s, { clockNow.beat, clockNow.bpm }, clockNow.playing); engine.hood.finish (l, r, n); engine.lowRest.run (l, r, n, engine.hood.active()); bpmNow.store (clockNow.bpm, std::memory_order_relaxed);
    }
    herd::Settings settings (const float* offsets = nullptr) const;
    herd::Settings liveSettings() const { float o[herd::kKnobs]; for (int i = 0; i < herd::kKnobs; ++i) o[i] = liveOffset (i); auto s = settings (o); s.nudge = { engine.autoNow[0].load(), engine.autoNow[1].load() }; return s; }
    double getTailLengthSeconds() const override;

    int numBanks() const override; int bankSize (int) const override;
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    void convert (juce::ValueTree&) override;
    bool calmTarget (int t) const override { return t == herd::Repeats; }
    bool skipTarget (int t) const override { return t == herd::TimeA || t == herd::TimeB || t == herd::Mix; }
    void saveExtra (juce::ValueTree& s) const override { if (cows >= 0) s.setProperty ("cows", cows == 1, nullptr); hood.save (s); }
    void loadExtra (const juce::ValueTree& s) override { cows = s.hasProperty ("cows") ? ((bool) s["cows"] ? 1 : 0) : -1; hood.load (s); history.reset(); }
    int cows = -1;   // Kuehe im Display: 1 an, 0 aus, -1 wie zuletzt. Kein Parameter, nicht in Presets
    copycow::HoodState hood;   // Schalter und NOISE unter der Plakette
    juce::AudioProcessorEditor* createEditor() override;
    copycow::History history;
    herd::Engine engine; std::atomic<double> bpmNow { 120 };
private:
    struct { std::array<std::atomic<float>*, herd::kKnobs> knob; std::array<std::atomic<float>*, kFlags> flag; std::atomic<float>*mode, *scale; } p;
};
