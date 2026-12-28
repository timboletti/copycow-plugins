#pragma once
#include "CowUi.h"
#include "Processor.h"

class RumiEditor : public cowui::CowEditor
{
public:
    explicit RumiEditor (RumiProcessor&);
    struct Xray;
    void hold();
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override; bool tipping() const;
    juce::String knobText (int) const override;
    void tickPanel() override;
    RumiProcessor& rumiProc; Xray* xray = nullptr; float led[15] {}, glow = 0;
};
