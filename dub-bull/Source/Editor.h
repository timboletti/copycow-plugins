#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "hood.h"
#include "updatelamp.h"

class DubEditor : public cowui::CowEditor
{
public:
    explicit DubEditor (DubProcessor&);
    ~DubEditor() override;
    struct Stage; struct Meter; struct Key; struct Source; struct Lane; struct Pads;
    void showBull (bool); void setHits (bool); void showBar (int); void changed() { proc.dirty = true; dub.history.poke(); }   // changed: Schritte sind keine Parameter, UNDO soll sie trotzdem kennen
    juce::String timeText() const; juce::String lengthText() const; int bars() const { return (dub.length() + dub::kBar - 1) / dub::kBar; }
    DubProcessor& dub; int page = 0;                                     // welcher Takt in Spur und Kaestchen zu sehen ist
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    float knobStep (int) const override;
    void tickPanel() override;
    std::unique_ptr<Meter> meter; std::unique_ptr<juce::Drawable> digits; std::unique_ptr<Source> source; std::unique_ptr<Lane> lane; std::unique_ptr<Pads> pads; juce::OwnedArray<Key> keys; float hornShown = 0; int glow = 0, ring = 0;
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
