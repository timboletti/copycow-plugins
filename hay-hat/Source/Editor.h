#pragma once
#include "CowUi.h"

class HayEditor : public cowui::CowEditor
{
public:
    explicit HayEditor (HayProcessor&);
    ~HayEditor() override;
    struct Stage; struct Keys;
    void setType (int h, int i); void setLayer (int layer, int type);   // type -1: aus
    void showCow (bool);
    int& menu(); juce::Point<float> menuItem (int) const, menuDone() const;   // welches Menue offen ist und wo seine Tasten liegen
    Stage* stage = nullptr; std::array<std::unique_ptr<Keys>, 2> keys;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override { using P = HayProcessor; return ((((proc.pick (P::OType) * 9 + proc.pick (P::CType)) * 9 + proc.pick (P::AType)) * 9 + proc.pick (P::BType)) * 4 + (proc.layerOn (0) ? 1 : 0) + (proc.layerOn (1) ? 2 : 0)) * 4 + (proc.on ("choke") ? 1 : 0) + (proc.on ("go") ? 2 : 0); }
    juce::String knobText (int) const override;
    void tickPanel() override; void touched (const juce::String& id) override;
public:
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
