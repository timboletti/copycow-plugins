#pragma once
#include "CowUi.h"
#include "hood.h"
#include "Processor.h"

class LapseEditor : public cowui::CowEditor
{
public:
    explicit LapseEditor (LapseProcessor&);
    struct Stage; struct NameBox; struct Out;
    juce::String hoverHint() const; void hit (int which); void turn (bool forward); void setBrush (int); void setCow (bool); void setLoop (bool);
    Stage* stage = nullptr; int brush = 1;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    float knobStep (int) const override;
    void tickPanel() override;
    void button (juce::Rectangle<int>, const juce::String& name, std::function<void()>);
    LapseProcessor& lapseProc; std::vector<std::pair<juce::Rectangle<int>, juce::String>> areas; std::unique_ptr<NameBox> nameBox; std::unique_ptr<Out> out; std::vector<int> knobOf; int flashed = 0;
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
