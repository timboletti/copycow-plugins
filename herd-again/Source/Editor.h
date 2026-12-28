#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "updatelamp.h"

class HerdEditor : public cowui::CowEditor
{
public:
    explicit HerdEditor (HerdProcessor&);
    struct Stage;
    juce::String hoverHint() const; void loopAll(); void loop (int side); void half (int side); void tapeStop(); float shine (int side) const; void pullForTest (int side, float x, float y);
    Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    void button (juce::Rectangle<int>, const juce::String& name, std::function<void()>);
    HerdProcessor& herdProc; std::vector<std::pair<juce::Rectangle<int>, juce::String>> areas; float led[8] {}, meter = 0; int stopOff = 0;
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
