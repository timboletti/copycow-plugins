#pragma once
#include "CowUi.h"

class PanEditor : public cowui::CowEditor
{
public:
    explicit PanEditor (PanProcessor&);
    ~PanEditor() override;
    struct Stage; struct Meter;
    void showCow (bool); void wake (int fly); void toggle (const juce::String& id, const juce::String& name, const juce::String& on, const juce::String& off);
    static const char* bandName (int flies, int fly);
    Stage* stage = nullptr;
private:
    bool on (const char* id) const { return proc.value (id) > 0.5f; }
    int leader (int fly) const { return proc.settings().link != pan::Free ? 0 : fly; }   // LINK: an wessen Reglern gedreht wird
    void paintPanel (juce::Graphics&) override;
    float knobStep (int i) const override { return specs[(size_t) i].snap > 0 ? 1.0f / (float) specs[(size_t) i].snap : 0.01f; }
    int lights() const override { const auto s = proc.settings(); return ((s.flies * 8 + s.link) * 2 + (s.split ? 1 : 0)) * 4 + (s.swat ? 2 : 0) + (s.on ? 1 : 0); }
    juce::String knobText (int) const override;
    bool asleep (int knob) const override { return knob < 12 && knob / 3 >= proc.settings().flies; }
    void tickPanel() override;
    std::unique_ptr<Meter> meter;
public:
    copycow::Hood hood;            // Platine unter der Plakette
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
