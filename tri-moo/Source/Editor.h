#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "updatelamp.h"

class TriEditor : public cowui::CowEditor
{
public:
    explicit TriEditor (TriProcessor&);
    struct Stage;
    TriProcessor& tri; Stage* stage = nullptr;
    int stepCow = -1, step = -1;                 // der gehaltene Schritt, fuer den HARMO, TIMBRE und MORPH einzeln gelten
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    float led[3] {};
public:
    copycow::UpdateLamp updates;                 // muss das letzte Member bleiben
};
