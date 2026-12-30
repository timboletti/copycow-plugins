#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"
#include "hood.h"

class MooProcessor : public CowProcessor
{
public:
    MooProcessor();
    static const juce::StringArray& own() { static const juce::StringArray a (moo::kKnobNames, moo::kKnobs); return a; }
    static const char* knobId (int k) { static const char* const id[moo::kKnobs] = { "twist", "speed", "feedback", "mix", "wide", "tune", "follow", "drunk", "stoned", "spaced" }; return id[k]; }

    void prepareEngine (double sr) override { engine.prepare (sr); setLatencySamples (engine.latency()); }
    void render (float* l, float* r, int n, const float* o) override { engine.process (l, r, n, settings (o), clockNow.bpm, clockNow.beat, clockNow.playing); bpmNow.store (clockNow.bpm, std::memory_order_relaxed); }
    moo::Settings settings (const float* offsets = nullptr) const;
    moo::Settings liveSettings() const { float o[moo::kKnobs]; for (int i = 0; i < moo::kKnobs; ++i) o[i] = liveOffset (i); return settings (o); }
    double getTailLengthSeconds() const override { return 8; }

    // Eine MIDI-Note stimmt TUNE und bleibt stehen, bis die naechste kommt oder jemand am Regler dreht
    bool acceptsMidi() const override { return true; }
    void midiEvent (const juce::MidiMessage&) override;
    int playedNote() const { return playedAt.load() < -0.5f || std::abs (p.knob[moo::Tune]->load() - playedAt.load()) > 0.0005f ? -1 : key.load(); }
    void releaseNote() { playedAt.store (-1); bend.store (0); }

    int numBanks() const override { return 6; }
    int bankSize (int) const override;
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    bool calmTarget (int t) const override { return t == moo::Mix || t == moo::Feedback || t >= moo::Drunk; }
    void convert (juce::ValueTree&) override;
    void saveExtra (juce::ValueTree& t) const override { hood.save (t); }
    void loadExtra (const juce::ValueTree& t) override { hood.load (t); }
    void setStateInformation (const void* d, int n) override { CowProcessor::setStateInformation (d, n); history.reset(); }
    juce::AudioProcessorEditor* createEditor() override;

    moo::Engine engine; std::atomic<double> bpmNow { 120 };
    copycow::HoodState hood; copycow::History history;   // Platine unter der Plakette, UNDO und REDO
private:
    struct { std::array<std::atomic<float>*, moo::kKnobs> knob; std::atomic<float>*sync, *on; } p;
    std::atomic<int> key { -1 }; std::atomic<float> playedAt { -1 }, bend { 0 };   // playedAt: Stellung von TUNE, als die Note kam
};
