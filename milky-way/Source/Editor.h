#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "hood.h"
#include "updatelamp.h"

class MilkEditor : public cowui::CowEditor
{
public:
    explicit MilkEditor (MilkProcessor&);
    ~MilkEditor() override;
    struct Stage; MilkProcessor& milk; Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    struct Meter; std::unique_ptr<Meter> meter;

public:
    copycow::Hood hood;            // Platine unter der Plakette, vor updates
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
