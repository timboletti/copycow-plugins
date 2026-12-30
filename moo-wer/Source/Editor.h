#pragma once
#include "Processor.h"
#include "arrowkeys.h"
#include "hood.h"
#include "updatelamp.h"

// Grundmass 960 x 816 bei 100 %. Aufbau wie im Artifact "Copycow MOO-WER Mockup"
class MowerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MowerEditor (MowerProcessor&); ~MowerEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0b1326)); }
    void resized() override;
    void say (const juce::String&); void preset (int step); void showList (bool); void changed() { proc.dirty = true; }
    void setLook (int); void stepSize (int); void applySize(); void setCows (bool); void setLive (bool); void setQuality (int); void hostChanged();

    struct Device; struct Stage; struct Knob; struct Press; struct Dial; struct Menu; struct List;
    MowerProcessor& proc; std::unique_ptr<Device> device; Stage* stage = nullptr;
private:
    void timerCallback() override;
    juce::PropertiesFile::Options prefs() const; int pref (const juce::String& key, int def) const; void pref (const juce::String& key, int value, bool);
    struct TipLook : juce::LookAndFeel_V4 { juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override; void drawTooltip (juce::Graphics&, const juce::String&, int, int) override; } tipLook;
    juce::TooltipWindow tooltips { this, 700 }; int fitting = 0; juce::int64 state = -1; copycow::ArrowKeys arrows;
public:
    copycow::Hood hood; copycow::UpdateLamp updates;                      // updates muss das letzte Member bleiben
};
