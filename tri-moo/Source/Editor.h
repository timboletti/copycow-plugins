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
    int soundOf (int c) const { return juce::jlimit (0, 23, juce::roundToInt (tri.value (TriProcessor::soundId (c)))); }
    int hot = 0;                                 // Lampe an MASTER, zaehlt herunter
    float led[3] {};
public:
    copycow::UpdateLamp updates;                 // muss das letzte Member bleiben
};
