#pragma once
#include "CowUi.h"
#include "Processor.h"

class DejaEditor : public cowui::CowEditor
{
public:
    explicit DejaEditor (DejaProcessor&);
    struct Stage;
    juce::String hoverHint() const; void keepIt(); void roll (int k); void rollAll();
    Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    void button (juce::Rectangle<int>, const juce::String& name, std::function<void()>);
    DejaProcessor& dejaProc; std::vector<std::pair<juce::Rectangle<int>, juce::String>> areas; float led[8] {}, meter = 0;
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
