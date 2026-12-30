// PAN-COW: Parameter, Takt, Presets, Speichern
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "history.h"
#include "hoodsound.h"

class PanProcessor : public juce::AudioProcessor
{
public:
    PanProcessor();
    static juce::String flyId (const char* what, int i) { return what + juce::String (i + 1); }   // path1, time1, width1 ...

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    pan::Settings settings() const;
    void wake (int fly);                                      // weckt bis zu dieser Fliege oder schickt sie und alle darueber schlafen
    bool setDrawing (int fly, const std::vector<juce::Point<float>>& route);   // aus der Oberflaeche

    int numBanks() const; int bankSize (int) const; juce::String bankName (int) const; juce::String presetTitle (int) const;
    int bankStart (int b) const { int n = 0; for (int i = 0; i < b; ++i) n += bankSize (i); return n; }
    int numPresets() const { return bankStart (numBanks()); }
    int bankOf (int i) const { int b = 0; while (b + 1 < numBanks() && i >= bankStart (b + 1)) ++b; return b; }
    void loadPreset (int); void randomise();

    void setParam (const juce::String& id, float value);
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "FLY"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts;
    pan::Drawings drawing;            // je Fliege eine gemalte Route, gehoert zum Projekt
    int presetIndex = 0, look = 0, sizePercent = 90, cow = -1;   // cow: 1 zu sehen, 0 draussen, -1 noch nicht gewaehlt
    juce::String presetName; bool dirty = false;
    std::atomic<float> peakL { 0 }, peakR { 0 }, swatted { 0 }; std::atomic<double> beat { 0 }, tempo { 120 }; std::atomic<juce::uint32> beatAt { 0 };   // fuers Display
    copycow::HoodState hood;      // Schalter und NOISE unter der Plakette, kein Parameter
    copycow::History history;     // UNDO und REDO, auch fuer gemalte Routen
private:
    // Tiefschnitt hinter der Platine: 20 Hz mit sanften 12 dB je Oktave. Laeuft nur, wenn die Platine etwas tut
    struct LowCut { double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 20 / sr); fade = (float) (1 / (.03 * sr)); } void run (float* l, float* r, int n, bool on); };
    juce::String route (int) const; void setRoute (int, const juce::String&);
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }
    struct FlyParams { std::atomic<float>*path, *time, *width; }; std::array<FlyParams, pan::kFlies> fly; std::atomic<float>*flies, *link, *split, *drunk, *stoned, *spaced, *swat, *sub, *mix, *on;
    pan::Engine engine; copycow::HoodSound hoodSound; LowCut lowCut; double rate = 48000, freeBeat = 0; juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanProcessor)
};
