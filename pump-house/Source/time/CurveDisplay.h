#pragma once
#include "TimeProcessor.h"
#include "shared/LookAndFeel.h"
#include "PumpScene.h"
#include "shared/ParameterTools.h"
#include <juce_dsp/juce_dsp.h>

namespace timeduck
{
/** Die acht Grundformen als Reiter im Display. */
class ShapeTabs : public juce::Component, public juce::SettableTooltipClient
{
public:
    ShapeTabs (juce::RangedAudioParameter&, ducks::DuckLookAndFeel&);
    void update();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent& e) override { hover = tabAt (e.getPosition()); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    juce::String getTooltip() override;                      // jede Form erklärt sich selbst

private:
    int tabAt (juce::Point<int>) const;
    juce::RangedAudioParameter& parameter;
    ducks::DuckLookAndFeel& look;
    std::array<juce::Rectangle<int>, 8> areas;
    int selected = -1, hover = -1;
};

/** Kurve eines Zyklus mit laufender Wellenform. Punkte ziehen, Strecken biegen, Doppelklick setzt oder löscht. */
class CurveDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    CurveDisplay (TimeDuckProcessor&, ducks::DuckLookAndFeel&);
    void update();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    // Die Anzeige zeigt die Kurve so, wie sie klingt: mit Skew und Phase
    juce::Rectangle<float> frame() const;
    juce::Rectangle<float> plot() const;
    float toScreenX (float curveX) const;       // 0..1 im Zyklus
    float toCurveX (float screenX) const;
    juce::Point<float> position (int point) const;
    int pointAt (juce::Point<float>) const;
    int segmentAt (juce::Point<float>) const;
    float skew() const;
    float phase() const;
    float heardAt (float cyclePosition) const;

    TimeDuckProcessor& processor;
    ducks::DuckLookAndFeel& look;
    Curve curve;
    int version = -1;
    int hoverPoint = -1, hoverSegment = -1, dragPoint = -1, dragSegment = -1;
    float dragStartBend = 0, dragStartY = 0;
    juce::Path line;                             // die Linie und ihr Schein, neu nur bei Änderungen
    juce::String lineKey;
    ducks::Drawing lineDrawing;
    bool dragBeforeStart = false;               // gezogener Punkt liegt im Bild links vom Taktanfang
};

/** Spektrum mit dem Frequenzbereich, der geduckt wird. Die türkise Linie zeigt live, wie viel dort fehlt.
    Low Cut und High Cut sind ziehbar. */
/** Schwengelpumpe, deren Milchkanne die durchgelassene Lautstaerke zeigt. Umschaltbar auf das Spektrum mit den Cut-Griffen, die Wahl steht im Projekt. */
class RangeDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    RangeDisplay (TimeDuckProcessor&, ducks::DuckLookAndFeel&);
    void update (float seconds);
    bool showsSpectrum() const { return processor.state.state.getProperty ("view").toString() == "cuts"; }
    void toggleView();
    bool moves() const { return (bool) processor.state.state.getProperty (ducks::appearance::motion, true); }   // Schalter ANIM
    void setMoves (bool);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** Anteil des Duckings bei einer Frequenz, 0..1, passend zu den Weichen der Engine. */
    static float weightAt (float hz, float lowCut, float highCut) noexcept;

private:
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().withTrimmedRight (14.0f); }
    float xForHz (float) const;
    float hzForX (float) const;
    float value (int handle) const { return params[(size_t) handle]->convertFrom0to1 (params[(size_t) handle]->getValue()); }
    int handleAt (float x) const;

    static constexpr int fftOrder = 12, numBars = 48;
    TimeDuckProcessor& processor;
    ducks::DuckLookAndFeel& look;
    std::array<juce::RangedAudioParameter*, 2> params;      // Low Cut, High Cut
    juce::dsp::FFT fft { fftOrder };
    std::vector<float> buffer, window;
    std::array<float, numBars> bars {};
    void paintSpectrum (juce::Graphics&);
    PumpDrawing barn;                        // Scheune und Pumpe, die sich nicht bewegen
    int hover = -1, drag = -1;
    float lastGain = 1.0f, flow = 0.0f, time = 0.0f;
};

/** ANIM: hält Schwengel und Wellen an, der Füllstand läuft weiter. */
class MotionSwitch : public juce::Button
{
public:
    MotionSwitch (RangeDisplay& r, ducks::DuckLookAndFeel& l) : Button ("Anim"), range (r), look (l) { onClick = [this] { range.setMoves (! range.moves()); repaint(); }; }
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    RangeDisplay& range;
    ducks::DuckLookAndFeel& look;
};

/** Kleiner Umschalter PUMP | CUTS im Display. */
class ViewSwitch : public juce::Button
{
public:
    ViewSwitch (RangeDisplay& r, ducks::DuckLookAndFeel& l) : Button ("View"), range (r), look (l) { onClick = [this] { range.toggleView(); repaint(); }; }
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    RangeDisplay& range;
    ducks::DuckLookAndFeel& look;
};
}
