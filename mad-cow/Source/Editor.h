#pragma once
#include "CowUi.h"
#include "Processor.h"

class MadEditor : public cowui::CowEditor
{
public:
    explicit MadEditor (MadProcessor&);
private:
    struct Chain;
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    MadProcessor& madProc; float led[10] {}, glow = 0, time = 0;
};
