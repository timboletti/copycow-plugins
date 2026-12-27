#pragma once
#include "CowUi.h"
#include "Processor.h"

class FatEditor : public cowui::CowEditor
{
public:
    explicit FatEditor (FatProcessor&);
private:
    struct Scope;
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    FatProcessor& fatProc; float led[5] {}, glow = 0;
};
