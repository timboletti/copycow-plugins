#pragma once
#include "CowUi.h"
#include "Processor.h"

class CowaEditor : public cowui::CowEditor
{
public:
    explicit CowaEditor (CowaProcessor&);
    ~CowaEditor() override;
    struct Stage; struct Nose;
    void say (const juce::String&, const juce::String&) override;
    juce::String who() const;            // ALL oder der Name der gewaehlten Drum
    CowaProcessor& cowa; Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    int screenTarget (juce::Point<float>) const override;
    void soundKnob (int k, float x, const char* tip);
    void knob (const char* label, int target, float x, float y, float r, float labelY, float font, const char* tip, float shift = 0);
    std::unique_ptr<Nose> nose; juce::String drawnFor; int pressed[2] {};   // BREED und RANDOM leuchten kurz
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
