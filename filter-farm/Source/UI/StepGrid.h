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

    // The cutoff line as ground for the cow
    float stepWidth() const { return (float) (getWidth() - gutter) / 16.0f; }
    float stepX (int step) const { return cell (Cutoff, step).toFloat().getCentreX(); }
    float lineY (float x) const { return cutoffY (heard[(size_t) juce::jlimit (0, juce::jmax (0, length - 1), stepAt (juce::jlimit (gutter, getWidth() - 1, juce::roundToInt (x))))].cutoff); }
    const fs::Step& heardStep (int step) const { return heard[(size_t) step]; }

private:
    enum Lane { Head, Cutoff, Reso, Drive, Prob, Gate, Type, kLanes };
    juce::Rectangle<int> laneArea (int lane) const;
    juce::Rectangle<int> cell (int lane, int step) const;
    int laneAt (int y) const;
    int stepAt (int x) const;
    /** The top of the cutoff lane stays free, so the cow has room above a wide open step. */
    static constexpr float headroom = 34.0f;
    float cutoffY (float value) const { const auto c = laneArea (Cutoff).toFloat(); return c.getBottom() - (c.getHeight() - headroom) * value; }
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
};
