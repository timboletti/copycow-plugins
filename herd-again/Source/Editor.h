#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "hood.h"
#include "updatelamp.h"

class HerdEditor : public cowui::CowEditor
{
public:
    explicit HerdEditor (HerdProcessor&); ~HerdEditor() override;
    struct Stage; struct Meter; struct LinkSlider;
    void loopAll(); void setCows (bool); float ringOf (int echo, bool right) const; void loop (int side); void half (int side); void tapeStop(); float shine (int side) const; void pullForTest (int side, float x, float y);
    Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    float knobStep (int) const override;
    void tickPanel() override;
    void button (juce::Rectangle<int>, const juce::String& name, std::function<void()>);
    HerdProcessor& herdProc; std::unique_ptr<Meter> meter; std::unique_ptr<LinkSlider> link; juce::String timeText (const herd::Settings&, int d) const; void setLink (int); int stopOff = 0;
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
