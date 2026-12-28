#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "updatelamp.h"

class MilkEditor : public cowui::CowEditor
{
public:
    explicit MilkEditor (MilkProcessor&);
    struct Stage; MilkProcessor& milk; Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    struct SayButton; std::unique_ptr<SayButton> sayButton; float led[8] {}; int hot = 0;   // hot: Lampe an MASTER, zaehlt herunter

public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
