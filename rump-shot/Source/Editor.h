#pragma once
#include "CowUi.h"

class RumpEditor : public cowui::CowEditor
{
public:
    explicit RumpEditor (RumpProcessor&);
    ~RumpEditor() override;
    struct Stage;
    void setType (int h, int i); void setEngine (int human); void setClap (int i); void mute (int h); void showCow (bool); void undo (bool redo);
    void toggle (const juce::String& id, const juce::String& name, const juce::String& on = "ON", const juce::String& off = "OFF");
    juce::String tell (const juce::String& id) const;     // der Wert eines Reglers in Worten
    void mouseDown (const juce::MouseEvent&) override { busy = true; } void mouseUp (const juce::MouseEvent&) override { busy = false; wheelAt = 0; proc.settle(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { wheelAt = juce::Time::getMillisecondCounter(); }   // hoert auf alles im Fenster mit, fuer UNDO
    bool keyPressed (const juce::KeyPress&) override; void takeKeys();     // Pfeiltasten in der offenen Preset-Liste
    Stage* stage = nullptr; std::unique_ptr<copycow::UserPresetsUi> userUi;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    void released (int) override;
    void keyed (int) override;
    float knobStep (int) const override;
    bool busy = false; juce::uint32 wheelAt = 0; int lastKeyed = -1; float glow = 0, glowSeen = 0; int struckSeen = 0; bool held = false, listKeys = false;
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
