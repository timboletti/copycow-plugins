#pragma once
#include "CowUi.h"
#include "Processor.h"

class DejaEditor : public cowui::CowEditor
{
public:
    explicit DejaEditor (DejaProcessor&);
    struct Stage; struct Meter;
    ~DejaEditor() override;
    void setZone (int); void keepIt(); void roll (int k); void rollAll(); void hole (int k); void hold (bool tones);
    Stage* stage = nullptr;
    void tickStage(); juce::Rectangle<float> monitorAt (int k, bool glass) const;   // fuer die Tests
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override; float knobStep (int) const override; void changed() { proc.dirty = true; dejaProc.history.poke(); }   // changed: Murmeln sind keine Parameter, UNDO soll sie trotzdem kennen
    void button (juce::Rectangle<int>, const juce::String& name, std::function<void()>);
    DejaProcessor& dejaProc; std::unique_ptr<Meter> meter;
public:
    copycow::Hood hood;            // Platine unter der Plakette
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
