#pragma once
#include "CowUi.h"

class MooEditor : public cowui::CowEditor
{
public:
    explicit MooEditor (MooProcessor&);
    ~MooEditor() override;
    struct Stage; struct Slider; struct Plates; struct Cables;
    void plug (int source, int target); void pull (int target); void choose (int source); void showCow (bool);
    int targetAt (juce::Point<float>) const;
    Stage* stage = nullptr; std::vector<std::unique_ptr<Slider>> sliders; std::unique_ptr<Plates> plates; std::unique_ptr<Cables> cables;
    int chosen = -1;   // Kabelfarbe, die gerade auf einen Schieber wartet
private:
    void paintLabels (juce::Graphics&) override;
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    float glow = 0;
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
