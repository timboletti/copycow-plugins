#pragma once
#include "CowUi.h"

class HayEditor : public cowui::CowEditor
{
public:
    explicit HayEditor (HayProcessor&);
    ~HayEditor() override;
    struct Stage; struct Keys;
    void setType (int h, int i); void showCow (bool);
    int& menu(); juce::Point<float> menuItem (int) const, menuDone() const;   // welches Menue offen ist und wo seine Tasten liegen
    Stage* stage = nullptr; std::array<std::unique_ptr<Keys>, 2> keys;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override { return ((proc.pick (HayProcessor::OType) * 16 + proc.pick (HayProcessor::CType)) * 2 + (proc.on ("choke") ? 1 : 0)) * 2 + (proc.on ("go") ? 1 : 0); }
    juce::String knobText (int) const override;
    void tickPanel() override;
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
