#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "CurveDucker.h"
#include "shared/LookChoice.h"
#include "shared/BoardLowCut.h"
#include "shared/Meter.h"
#include "shared/Presets.h"
#include "shared/history.h"
#include "shared/hoodsound.h"

namespace timeduck
{
namespace ids
{
    inline constexpr auto amount = "amount", sync = "sync", division = "division", rate = "rate", shape = "shape",
        skew = "skew", phase = "phase", smooth = "smooth", lowCut = "lowCut", highCut = "highCut",
        output = "output", bypass = "bypass";
}
struct Division { const char* name; float beats; };
const std::vector<Division>& divisions();
}

class TimeDuckProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener
{
public:
    TimeDuckProcessor();
    ~TimeDuckProcessor() override;

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, false); }
    void processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, true); }
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PUMP-HOUSE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter (timeduck::ids::bypass); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    ducks::PresetManager presets;
    copycow::HoodState hood;                  // Platine unter der Plakette
    copycow::History history;
    ducks::LevelTap levels;                   // für die Pegelanzeige

    /** Aktuell wirksame Kurve, Grundform oder gezeichnet. */
    timeduck::Curve getCurve() const;
    /** Übernimmt eine gezeichnete Kurve und schaltet die Form auf Custom. */
    void setCustomCurve (const timeduck::Curve&);
    /** Klammert eine Bewegung mit der Maus ein, damit sie ein einziger Schritt zum Zurücknehmen ist. */
    void beginCurveEdit();
    void endCurveEdit();
    /** Würfelt einen spielbaren Rhythmus samt Namen. Sync/Free, Output und Bypass bleiben, wie sie sind. */
    void randomise (juce::Random&);
    int getCurveVersion() const noexcept { return curveVersion.load(); }
    timeduck::CurveDucker::Display& getDisplay() noexcept { return engine.display; }

private:
    void parameterChanged (const juce::String&, float) override { updateCurve(); }
    void updateCurve();
    void run (juce::AudioBuffer<float>&, bool forceBypass) noexcept;

    timeduck::CurveDucker engine;
    copycow::HoodSound hoodSound;
    ducks::BoardLowCut boardLowCut;
    bool editingCurve = false;
    juce::CriticalSection curveLock;          // nie im Audio-Thread
    timeduck::Curve custom;
    std::atomic<int> curveVersion { 0 };
    std::atomic<float> *amount, *sync, *division, *rate, *shape, *skew, *phase, *smooth, *lowCut, *highCut, *output, *bypass;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimeDuckProcessor)
};
