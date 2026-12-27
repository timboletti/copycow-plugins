#pragma once
#include "../plugin/PluginProcessor.h"
#include "Fields.h"

/** Kurveneditor. Point: Punkte setzen/ziehen, Segmente biegen. Draw: frei zeichnen. Steps: Stufen malen. */
class CurveEditor final : public juce::Component, public juce::SettableTooltipClient, private juce::ChangeListener, private juce::Timer
{
public:
    enum class Tool { point, draw, steps };
    explicit CurveEditor (PitchForkProcessor&);
    ~CurveEditor() override;
    void setTool (Tool t) { tool = t; }
    void setGrid (int g) { grid = g; redraw(); }
    void refresh();                       // Kurve neu aus dem Prozessor holen
    void updatePlayhead();                // von timerCallback; auch fuer Tests aufrufbar

    void setFields (int mode);            // Landschaft: aus, ruhig, lebhaft
    const Fields& landscape() const { return fields; }
    void shakeFields() { fields.shake(); }   // RANDOMIZE

    void resized() override { fields.setBounds (plot().toNearestInt().withTop (1)); fieldsKey.setBounds (getWidth() - 14 - 112, getHeight() - 21, 112, 20); still.setBounds (getLocalBounds()); moving.setBounds (getLocalBounds()); }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override { updatePlayhead(); }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().withTrimmedLeft (62).withTrimmedRight (14).withTrimmedTop (14).withTrimmedBottom (23); }
    float px (float x) const { return plot().getX() + x * plot().getWidth(); }
    float py (float y) const { return plot().getCentreY() - y * plot().getHeight() * .5f; }
    float ux (float p) const { return juce::jlimit (0.0f, 1.0f, (p - plot().getX()) / plot().getWidth()); }
    float uy (float p) const { return juce::jlimit (-1.0f, 1.0f, (plot().getCentreY() - p) / (plot().getHeight() * .5f)); }
    float snapX (float x, const juce::ModifierKeys& m) const { return m.isAltDown() ? x : std::round (x * (float) grid) / (float) grid; }
    float snapY (float y, const juce::ModifierKeys&) const;
    int pointAt (juce::Point<float>) const;
    int segmentAt (float x) const;
    void commit() { proc.setCurve (curve, false); }
    void paintSteps (const juce::MouseEvent&);
    void drawFree (const juce::MouseEvent&);
    void showMenu (int point, int segment);
    float value (const char* pid) const { return proc.state.getRawParameterValue (pid)->load(); }
    juce::Path curvePath (float mutate) const;

    /** Zwei Ebenen: Raster und Kurve liegen als fertiges Bild vor, nur Abspielposition und Werte werden laufend gezeichnet. */
    struct Layer : juce::Component
    {
        Layer (CurveEditor& e, bool cached) : ed (e), isStill (cached) { setInterceptsMouseClicks (false, false); setBufferedToImage (cached); }
        void paint (juce::Graphics& g) override { isStill ? ed.paintStill (g) : ed.paintMoving (g); }
        CurveEditor& ed; bool isStill;
    };
    void paintStill (juce::Graphics&); void paintMoving (juce::Graphics&);
    void paintCurve (juce::Graphics&, const juce::Path&) const;
    void paintPoints (juce::Graphics&) const;
    float valueAt (float x) const;
    void redraw() { still.repaint(); moving.repaint(); }

    void bounceFields (float phase, float wet);
    int lastStep = -1; float lastPhase = 0;
    PitchForkProcessor& proc; Fields fields; juce::TextButton fieldsKey;
    Layer still { *this, true }, moving { *this, false };
    pitchfork::Curve curve;
    Tool tool = Tool::point;
    int grid = 16, dragPoint = -1, dragSeg = -1, hoverPoint = -1, hoverSeg = -1;
    float dragStartTension = 0;
    std::array<float, 48> scratch {}; int lastScratch = -1;
    float shownPhase = -1, shownL = 0, shownR = 0, shownRange = -1, shownMutate = -1, shownDepth = -1; int shownSeed = -1; bool shownActive = true;
};
