#pragma once
#include <map>
#include "Processor.h"
#include "updatelamp.h"

// Alle Masse bei 100 %: Geraet 1120 x 925
class GrazeEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit GrazeEditor (GrazeProcessor&);
    ~GrazeEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1d1e20)); }

private:
    struct Knob;
    struct Press;
    struct Screen;
    struct Device;
    struct Meter;

    void timerCallback() override;
    void setLook (int);
    void setCows (bool);                        // Kuh oder Heu im Display
    void stepSize (int direction);
    void applySize();
    void say (const juce::String&, const juce::String&);

    GrazeProcessor& proc;
    std::unique_ptr<Device> device;
    juce::TooltipWindow tooltips { this, 700 };
    float glow[graze::kLanes] {}, pulse = 0.85f;
    copycow::UpdateLamp updates;                // muss das letzte Member bleiben

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrazeEditor)
};
