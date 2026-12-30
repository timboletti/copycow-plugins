#pragma once
#include "Processor.h"
#include "arrowkeys.h"
#include "hood.h"
#include "updatelamp.h"

// Alle Masse bei 100 %: Geraet 1120 x 910
class HayEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit HayEditor (HayProcessor&);
    ~HayEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1d1e20)); }
private:
    struct Knob; struct Press; struct Screen; struct Meter; struct Device;
    void timerCallback() override;
    void setLook (int); void setCows (bool); void stepSize (int); void applySize();
    HayProcessor& proc; std::unique_ptr<Device> device;
public:
    copycow::ArrowKeys arrows; copycow::Hood hood;      // Pfeiltasten und die Platine unter der Plakette
private:
    struct TipLook : juce::LookAndFeel_V4      // Hinweise in Displayfarben, bleiben im Fenster
    {
        static juce::TextLayout layout (const juce::String&, float w);
        juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
        void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    } tipLook;
    juce::TooltipWindow tooltips { this, 700 };
    copycow::UpdateLamp updates;      // immer als letztes
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HayEditor)
};
