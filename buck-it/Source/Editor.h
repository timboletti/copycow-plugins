#pragma once
#include "CowUi.h"

class BuckEditor : public cowui::CowEditor
{
public:
    explicit BuckEditor (BuckProcessor&);
    ~BuckEditor() override;
    struct Stage; struct Meter;
    void setCircuit (int); int circuit() const { return juce::roundToInt (proc.value ("circuit")); }
    int dice() const { return juce::roundToInt (proc.value ("dice")); } void setDice (int); void showCow (bool);
    void toggle (const juce::String& id, const juce::String& name, const juce::String& on, const juce::String& off);
    static juce::String tell (const buck::Settings&, int knob, double note);
    Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override { return (circuit() * kDice + dice()) * 2 + (proc.value ("on") > 0.5f ? 1 : 0); }
    juce::String knobText (int) const override;
    void tickPanel() override;
    float knobStep (int) const override;
    std::unique_ptr<Meter> meter;
public:
    copycow::Hood hood;            // Platine unter der Plakette
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
