#pragma once
#include "CowUi.h"
#include "Processor.h"

class RumiEditor : public cowui::CowEditor
{
public:
    explicit RumiEditor (RumiProcessor&);
    ~RumiEditor() override;
    struct Xray; struct Meter; struct Selector;
    void hold();
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override; bool tipping() const;
    juce::String knobText (int) const override;
    void tickPanel() override;
    RumiProcessor& rumiProc; Xray* xray = nullptr; float led[11] {}; std::unique_ptr<Meter> meter; std::unique_ptr<Selector> selector;
};
