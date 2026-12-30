#pragma once
#include "CowUi.h"
#include "Processor.h"

class CowaEditor : public cowui::CowEditor
{
public:
    explicit CowaEditor (CowaProcessor&);
    ~CowaEditor() override;
    struct Stage;
    void say (const juce::String&, const juce::String&) override;
    CowaProcessor& cowa; Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    int screenTarget (juce::Point<float>) const override; std::vector<juce::Rectangle<float>> screenAreas (int) const override;
    void knob (const char* label, int target, float x, const char* tip);
    juce::String drawnFor; int pressed[2] {};   // BREED und RANDOM leuchten kurz
public:
    copycow::Hood hood;            // Platine unter der Plakette, vor updates
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
