#pragma once
#include "CowUi.h"

class HayEditor : public cowui::CowEditor
{
public:
    explicit HayEditor (HayProcessor&);
    ~HayEditor() override;
    struct Stage; struct Keys; struct Slide;
    void setType (int h, int i); void setLayer (int layer, int type);   // type -1: aus
    void showCow (bool); void undo (bool redo);
    void mouseDown (const juce::MouseEvent&) override { busy = true; } void mouseUp (const juce::MouseEvent&) override { busy = false; wheelAt = 0; proc.settle(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { wheelAt = juce::Time::getMillisecondCounter(); }   // hoert auf alles im Fenster mit, fuer UNDO
    void nudged() override { wheelAt = juce::Time::getMillisecondCounter(); }
    int& menu(); juce::Point<float> menuItem (int) const, menuDone() const;   // welches Menue offen ist und wo seine Tasten liegen
    juce::Component* slides0() const; juce::Component* keysAt (int h) const;
    Stage* stage = nullptr; std::array<std::unique_ptr<Keys>, 2> keys; std::array<std::unique_ptr<Slide>, 2> slides;
private:
    bool busy = false; juce::uint32 wheelAt = 0;
    void paintPanel (juce::Graphics&) override;
    int lights() const override { using P = HayProcessor; return ((((proc.pick (P::OType) * 9 + proc.pick (P::CType)) * 9 + proc.pick (P::AType)) * 9 + proc.pick (P::BType)) * 4 + (proc.layerOn (0) ? 1 : 0) + (proc.layerOn (1) ? 2 : 0)) * 4 + (proc.on ("choke") ? 1 : 0) + (proc.on ("go") ? 2 : 0); }
    juce::String knobText (int) const override;
    void tickPanel() override; void touched (const juce::String& id) override;
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
