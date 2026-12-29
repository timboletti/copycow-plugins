#pragma once
#include "CowUi.h"

class DubEditor : public cowui::CowEditor
{
public:
    explicit DubEditor (DubProcessor&);
    ~DubEditor() override;
    struct Stage; struct Meter; struct Lever; struct Grid;
    void showBull (bool); void press (int move); void release (int move);   // kurz: Schalter bleibt, laenger als 0,3 s: federt zurueck
    void toggle (const juce::String& id, const juce::String& name);
    juce::String timeText() const;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    std::unique_ptr<Meter> meter; std::unique_ptr<juce::Drawable> digits; std::unique_ptr<Grid> grid; juce::OwnedArray<Lever> levers; std::array<juce::uint32, 3> pressedAt {}; int glow = 0, stepShown = -1, movesShown = 0;
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
