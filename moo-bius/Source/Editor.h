#pragma once
#include "CowUi.h"
#include "Processor.h"

class MooEditor : public cowui::CowEditor
{
public:
    explicit MooEditor (MooProcessor&);
    struct Stage; struct Meter;
    ~MooEditor() override;
    juce::String hoverHint() const; void setZone (int);
    Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    void button (juce::Rectangle<int>, const juce::String& name, std::function<void()>);
    float zoneLight (int) const; void setWay (int);
    MooProcessor& mooProc; std::vector<std::pair<juce::Rectangle<int>, juce::String>> areas; std::unique_ptr<Meter> meter; float way[3] {}, lap = 0;   // way: die Lampen DOWN, STILL, UP
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
