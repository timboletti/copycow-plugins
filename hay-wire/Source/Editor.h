#pragma once
#include "Processor.h"
#include "updatelamp.h"

// Alle Masse bei 100 %: Geraet 1120 x 846
class HayEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit HayEditor (HayProcessor&);
    ~HayEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1d1e20)); }
private:
    struct Knob; struct Press; struct Screen; struct Device;
    void timerCallback() override;
    void setLook (int); void setCows (bool); void stepSize (int); void applySize();
    HayProcessor& proc; std::unique_ptr<Device> device; juce::TooltipWindow tooltips { this, 400 };
    copycow::UpdateLamp updates;      // immer als letztes
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HayEditor)
};
