#pragma once
#include "CowUi.h"

class MooEditor : public cowui::CowEditor
{
public:
    explicit MooEditor (MooProcessor&);
    ~MooEditor() override;
    struct Stage; struct Slider; struct Plates; struct Cables;
    void plug (int source, int target); void pull (int target); void choose (int source); void showCow (bool); void undo (bool redo); void keyed() override { wheelAt = juce::Time::getMillisecondCounter(); }
    void mouseDown (const juce::MouseEvent&) override { busy = true; } void mouseUp (const juce::MouseEvent&) override { busy = false; wheelAt = 0; proc.settle(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { wheelAt = juce::Time::getMillisecondCounter(); }   // hoert auf alles im Fenster mit, fuer UNDO
    int targetAt (juce::Point<float>) const;
    Stage* stage = nullptr; std::vector<std::unique_ptr<Slider>> sliders; std::unique_ptr<Plates> plates; std::unique_ptr<Cables> cables;
    int chosen = -1;   // Kabelfarbe, die gerade auf einen Schieber wartet
private:
    void paintLabels (juce::Graphics&) override;
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    float glow = 0; bool busy = false; juce::uint32 wheelAt = 0;
public:
    copycow::Hood hood; copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
