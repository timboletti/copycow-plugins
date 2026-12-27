#pragma once
#include "PluginProcessor.h"

/** The display: 16 steps in four views, pattern name, chord, values.

    NOTE      click or drag to place notes, click a note to remove it.
              With an ARP style the melody comes from the knob, clicks switch steps on and off
    others    drag the bars
    numbers   click to lock a step against marbles and RANDOM */
class StepScreen final : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Lane { note, velocity, length, chance, numLanes };

    explicit StepScreen (MooseqProcessor&);
    /** Called by the editor's timer; repaints only what changed. */
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** Share of steps the marbles have changed in this round, 0..1. */
    float marbleAmount() const { return marbleShare; }
    void setLane (Lane);
    Lane getLane() const { return lane; }

    /** Where a view's name stands in the display. */
    juce::Rectangle<int> laneArea (Lane l) const { return laneAreas[(size_t) l]; }

    static constexpr float gridLeft = 58.0f, columnWidth = 50.5f, gridTop = 44.0f, gridBottom = 178.0f;
    static constexpr float rowHeight = (gridBottom - gridTop) / (float) copycow::numDegrees;

private:
    struct Content
    {
        copycow::Steps pattern {}, heard {};     // pattern: with the melody of the ARP knob
        juce::String name, chord;
        std::array<juce::String, 6> values;
        std::array<int, copycow::numDegrees> pitches {};
        int playhead = -1;
        bool marbles = false, hold = false, marbleMode = false, dimmed = false, arp = false, skip = false;
    };
    enum class Drag { none, paintNotes, bars, mute };

    juce::Font font (float height) const;
    float textWidth (const juce::String&, float height) const;
    void glowText (juce::Graphics&, const juce::String&, float x, float centreY, float height, juce::Colour, bool fromRight = false) const;
    void plainText (juce::Graphics&, const juce::String&, juce::Rectangle<float>, float height, juce::Colour, juce::Justification) const;
    void paintGrid (juce::Graphics&) const;
    void paintNotes (juce::Graphics&, int column) const;
    void paintBar (juce::Graphics&, int column) const;
    juce::Rectangle<float> columnArea (int) const;
    void repaintColumn (int);
    int columnAt (float x) const;
    void applyDrag (juce::Point<float>);
    void layoutTexts();

    bool isClickable (juce::Point<int>) const;
    void openPatternMenu();
    void openListMenu (int index);
    void muteStep (int column, bool off);
    void openValueEditor (int index);
    void closeValueEditor (bool accept);

    MooseqProcessor& processor;
    juce::Typeface::Ptr typeface;
    Content content;
    Lane lane = note;
    float marbleShare = 0.0f;
    uint32_t lastBlocks = 0;
    int idleTicks = 100;

    std::array<juce::Rectangle<int>, numLanes> laneAreas;
    std::array<juce::Rectangle<int>, 6> valueAreas;
    juce::Rectangle<int> previousArea, nameArea, nextArea, holdArea, lockArea;

    Drag drag = Drag::none;
    int lastColumn = -1, clickedNote = -1;
    bool muting = false;
    std::array<int, copycow::numSteps> parked {};    // the note a step had before it was switched off
    float lastY = 0.0f;
    juce::TextEditor valueEditor;
    int editedValue = -1;
};
