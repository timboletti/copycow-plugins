#pragma once
#include "../PluginProcessor.h"
#include "Theme.h"
constexpr int kW = 1420, kH = 946, kGap = 8, kDrawerH = 376, kDrawerY = kH + kGap;      // the device in points at full size
// Copies a piece of the lit pictures to the same place on top of the unlit ones. All parts sit directly on the device.
void drawLit (juce::Graphics&, const juce::Component&, juce::Rectangle<float>, float alpha);
void drawPointer (juce::Graphics&, juce::Point<float> centre, float radius, float position, float alpha, bool hot);

class Lamp final : public juce::Button             // red push button, lit from the second picture
{
public:
    Lamp (MooProcessor&, const juce::String& name, float radius, float textSize, float textOffset); void paintButton (juce::Graphics&, bool, bool) override; bool hitTest (int, int) override; void tick();
    void flash() { light = 1; hold = 4; repaint(); }
private:
    MooProcessor& proc; const float radius, textSize, textOffset; float light = 0; int hold = 0;
};
class ModKnob final : public juce::Slider          // RATE and DEPTH in the drawer
{
public:
    ModKnob (MooProcessor&, int mod, int part, float radius); void paint (juce::Graphics&) override; bool hitTest (int, int) override;
private:
    MooProcessor& proc; const int mod, part; const float radius; juce::SliderParameterAttachment att;
};
class ModLed final : public juce::Component { public: ModLed (MooProcessor& p, int m) : proc (p), mod (m) { setInterceptsMouseClicks (false, false); } void tick(); void paint (juce::Graphics&) override; private: MooProcessor& proc; const int mod; float light = 0; };

class Shaker final : public juce::Component, public juce::TooltipClient    // the drawer's display
{
public:
    explicit Shaker (MooProcessor&); void paint (juce::Graphics&) override; void tick(); juce::String getTooltip() override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    void close() { pick = -1; }
    std::function<void (int)> onMap; int mapping = -1;      // the modulator that waits for a click on a knob
    bool grid = false; int pick = -1;               // pick: modulator * 2, plus 1 when choosing a target
private:
    void paintGrid (juce::Graphics&); void paintPick (juce::Graphics&); void paintColumns (juce::Graphics&);
    int choice (int mod, int part) const { return (int) proc.modValue (mod, part); }
    MooProcessor& proc; juce::Image glass; float trace[kMods][64] {}; int pos = 0; juce::RangedAudioParameter* drag = nullptr; float from = 0; bool moved = false;
};
