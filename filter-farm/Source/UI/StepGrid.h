#pragma once
#include "Widgets.h"

/** The 16-step sequencer view: one column per step, one lane per value.
    Drag inside a lane to change values, sweep sideways to draw across steps. */
class StepGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit StepGrid (FilterFarmProcessor&);
    void refresh();                                   // called by the editor's timer
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTooltip() override { return hintAt (getMouseXYRelative()); }
    juce::String hintAt (juce::Point<int>) const;
    static juce::Rectangle<int> milkSwitch() { return { 0, 0, gutter - 4, 20 }; }

    /** How strongly a bottle is shaking right now, 0 to 1. */
    float shake (int step) const { return shaking[(size_t) step]; }

private:
    enum Lane { Head, Cutoff, Reso, Drive, Prob, Gate, Type, kLanes };
    juce::Rectangle<int> laneArea (int lane) const;
    juce::Rectangle<int> cell (int lane, int step) const;
    int laneAt (int y) const;
    int stepAt (int x) const;
    /** Room for the bottle's mouth above a full one. */
    static constexpr float headroom = 7.0f;
    float cutoffY (float value) const { const auto c = laneArea (Cutoff).toFloat(); return c.getBottom() - (c.getHeight() - headroom) * value; }
    void animate();
    void drawBottle (juce::Graphics&, int step, bool hot, float alpha) const;
    void drawCurve (juce::Graphics&) const;
    void drawNumber (juce::Graphics&, int step, float alpha) const;
    void write (int step, int lane, int y);
    void showMenu (int step, int lane);
    static float valueOf (const fs::Step&, int lane);
    static void setValue (fs::Step&, int lane, float);
    static juce::String valueText (const fs::Step&, int lane);

    static constexpr int gutter = theme::gutter;
    FilterFarmProcessor& proc;
    fs::Pattern shown, heard;
    int dragLane = -1, lastStep = -1, lastY = 0, hoverLane = -1, hoverStep = -1;
    int activeStep = 0, selected = 0, length = 16, pattern = 0;
    bool running = false, plays = true;
    float liveCutoff = 0, morph = 0;
    fs::Step clipboard;
    std::array<float, 16> shaking {}, bubbles {};      // a played step shakes its bottle, then it calms down
    float driveOffset = 0, resonanceOffset = 0;
    double lastClock = juce::Time::getMillisecondCounterHiRes();
    int lastPlayed = -1;
};
