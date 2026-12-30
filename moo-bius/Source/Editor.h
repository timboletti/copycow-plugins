#pragma once
#include "CowUi.h"
#include "Processor.h"

class MooEditor : public cowui::CowEditor
{
public:
    explicit MooEditor (MooProcessor&);
    struct Stage; struct Meter;
    ~MooEditor() override;
    void setZone (int);
    Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    void button (juce::Rectangle<int>, const juce::String& name, std::function<void()>);
    float zoneLight (int) const; void setWay (int); void tickRing (const moo::Settings&);
    MooProcessor& mooProc; std::unique_ptr<Meter> meter; float lap = 0;
public:
    static constexpr int kRing = 15; std::array<float, kRing> ring {};   // der Lampenkranz um SPEED, 7 ist STILL
    copycow::Hood hood;            // Platine unter der Plakette
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
