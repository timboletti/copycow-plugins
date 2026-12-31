#pragma once
#include "CowUi.h"
#include "Processor.h"

class AcidEditor : public cowui::CowEditor
{
public:
    explicit AcidEditor (AcidProcessor&);
    ~AcidEditor() override;
    struct Stage; struct Cow; struct Fader; struct Nose; struct Label;
    void say (const juce::String&, const juce::String&) override;
    bool moves (int target) const;   // zieht MILK-SHAKE gerade daran?
    AcidProcessor& acid; Stage* stage = nullptr; std::unique_ptr<Cow> cow; std::unique_ptr<Label> label;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    void knob (const char* label, int target, float x, float y, float r, float labelY, float font, const char* tip, float labelX = 0);
    void choice (const char* id, const char* label, float x, float labelY, float font, const char* tip);
    void nose (const char* id, juce::Point<float> at, float r, float size, const char* const* names, int count, int first, const char* caption, float capY, const char* what, const char* const* tips);
    juce::OwnedArray<Fader> faders; juce::OwnedArray<Nose> noses; float level[2] {}; int shown[2] {}; int pressed[4] {};   // pressed: RANDOM, UNDO blinken kurz
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
