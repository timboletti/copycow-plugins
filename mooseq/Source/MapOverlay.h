#pragma once
#include "DeviceParts.h"
#include "PluginProcessor.h"

/** MAP: while a modulator looks for its target, this lies on top of the device (or its
    drawer), marks everything that can be moved and takes the click. */
class MapOverlay final : public juce::Component
{
public:
    struct Spot
    {
        int target;
        juce::Rectangle<float> area;        // a knob's circle, or a field of the display
        bool isKnob;
        float reach;                        // how far around it a click counts
    };

    /** message: where to write the hint; empty in the drawer, which stays usable. */
    MapOverlay (MooseqProcessor&, juce::Rectangle<int> display, juce::Rectangle<int> message);

    void show (int modulator, std::vector<Spot>);
    void hide()                                         { setVisible (false); }
    std::function<void()> onDone;
    /** CLEAR: only this modulator. */
    std::function<void()> onClear;
    juce::Rectangle<int> clearKey() const               { return message.withTrimmedLeft (message.getWidth() - 74).reduced (6, 5); }
    const std::vector<Spot>& all() const                { return spots; }

    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override   { overClear = false; hovered = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    int spotAt (juce::Point<float>) const;
    bool onClearKey (juce::Point<float>) const;
    bool taken (int spot) const;
    void hover (int);

    ScreenText::Keep typeface;
    MooseqProcessor& processor;
    const juce::Rectangle<int> display, message;
    std::vector<Spot> spots;
    int modulator = 0, hovered = -1;
    bool overClear = false;
};
