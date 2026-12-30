#pragma once
#include "Presets.h"
#include "hoodsound.h"
#include "RumbleCut.h"

class PitchForkProcessor final : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Timer
{
public:
    PitchForkProcessor();
    ~PitchForkProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    std::atomic<double> hostBpm { 120.0 };   // nur fuer die Anzeige
    std::atomic<float> meterIn { 0 }, meterOut { 0 };   // Spitze seit dem letzten Ablesen, die Anzeige setzt auf 0 zurueck
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Kurve (nicht aus dem Audio-Thread aufrufen)
    pitchfork::Curve getCurve() const;
    void setCurve (pitchfork::Curve, bool withUndo);
    void pushUndo();
    void undo(); void redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    void randomiseCurve();

    // MILKSHAKE
    void randomiseShake();
    void clearShake();
    void clearMod (int modulator);                          // nur einer: alle Staerken 0, Schieber auf 100 %
    pitchfork::CoreParams currentParams() const;
    bool modOn (int modulator) const { return reader.modOn (modulator); }
    /** Weist Modulator 0 bis 7 ein Ziel zu. add: zusaetzlich zum bisherigen. Bewegt er es schon, laesst er es wieder los (dann false). */
    bool mapTarget (int modulator, int target, bool add);
    void readShake (milkshake::Settings& s) const { reader.readShake (s); }
    /** Look: 1 Metall, 2 Holz, 3 Kuhfell. Steht im Projekt, ist aber weder Parameter noch Teil der Presets. */
    static constexpr int numLooks = 3;
    int look = 1;
    /** Landschaft im Display: 0 aus, 1 ruhig, 2 lebhaft. Gespeichert wie der Look */
    int fields = 1; void chooseFields (int);
    void chooseLook (int);    // merkt sich die Wahl auch fuer neue Instanzen
    bool shakeOpen = false;   // Schublade ausgeklappt

    /** Setzt einen Parameter in Klartexteinheiten als abgeschlossene Geste. */
    void setParam (const juce::String& pid, float plain);

    // Presets
    void loadFactoryPreset (int index);
    bool loadUserPreset (const juce::File&);
    bool saveUserPreset (const juce::String& name);
    static juce::Array<juce::File> userPresets();
    juce::String getPresetName() const;

    juce::AudioProcessorValueTreeState state;
    pitchfork::PitchForkCore core;
    copycow::HoodState hood;    // Platine unter der Plakette: je Instanz, kein Parameter
    juce::Point<int> editorSize { 864, 693 };

private:
    void timerCallback() override;

    void storeCurve (pitchfork::Curve);

    pitchfork::ParameterReader reader;
    copycow::HoodSound hoodSound; pitchfork::RumbleCut rumble;
    std::atomic<double> beatsPerBar { 4.0 };
    mutable juce::CriticalSection curveLock;   // nur zwischen Nicht-Audio-Threads
    pitchfork::Curve curve;
    juce::String presetName { "Init" };
    std::vector<pitchfork::Curve> undoStack, redoStack;
    std::atomic<bool> prepared { false };
    double lastBpm = 120, freePpq = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchForkProcessor)
};
