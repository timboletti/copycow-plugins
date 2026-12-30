#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "hood.h"
#include "updatelamp.h"

class TriEditor : public cowui::CowEditor
{
public:
    explicit TriEditor (TriProcessor&);
    struct Stage;
    TriProcessor& tri; Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    int soundOf (int c) const { return juce::jlimit (0, 23, juce::roundToInt (tri.value (TriProcessor::soundId (c)))); }
    void paintMeter (juce::Graphics&); int hot = 0; float meter[2] {}, top[2] {}, loudest = 0; std::array<int, 5> bars {};   // Pegelanzeige: hot = rotes Feld, zaehlt herunter
    float led[3] {}; int heard[3] { -1, -1, -1 };
public:
    copycow::Hood hood;                          // Platine unter der Plakette, vor updates
    copycow::UpdateLamp updates;                 // muss das letzte Member bleiben
};
