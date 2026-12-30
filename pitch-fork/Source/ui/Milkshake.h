#pragma once
#include "Hardware.h"

/** Display der Schublade, je Modulator eine Zeile auf der Hoehe seiner Platte. Dazu Auswahl fuer Form, Ziel und Zeit und die Tabelle (GRID).
    Aufbau und Masse wie LACTIC-ACID 1.3.0, nur etwas hoeher. */
class ShakeScreen final : public juce::Component, public juce::TooltipClient
{
public:
    explicit ShakeScreen (PitchForkProcessor&);
    void tick (const milkshake::Settings&, bool changed);   // 30-mal pro Sekunde
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { if (overX >= 0) { overX = -1; repaint(); } }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTooltip() override { return tipAt (getMouseXYRelative().toFloat()); }
    juce::String tipAt (juce::Point<float>) const;
    static bool active (const milkshake::Slot&);
    static float amount (const milkshake::Slot& s, int target) { return milkshake::amount (s, target); }
    /** Zuweisen per Klick: Nummer des wartenden Modulators oder -1 */
    int mapping() const { return waiting; }
    void setMapping (int modulator);
    std::function<void()> onMapping, onCleared;
    static juce::Rectangle<float> clearAt (int slot) { return { 78, rowTop (slot) + 75, 17, 18 }; }   // X neben MAP: nur diesen Modulator leeren

    // Masse, auch fuer die Tests. Klickhoehen zaehlen ab der Oberkante der Zeile
    static constexpr float head = 28, row = layout::shakeRow, low = 72, gridNames = 76, pickRow = 36, pickTop = 36;
    static float rowTop (int slot) { return head + row * (float) slot; }
    juce::Point<float> cell (int slot, int target) const { return { gridNames + ((float) slot + .5f) * columnWidth(), head + ((float) target + .5f) * gridRow() }; }
    juce::Point<float> pickCell (int index) const { return { (float) getWidth() * (index % 2 ? .75f : .25f), pickTop + ((float) (index / 2) + .4f) * pickRow }; }

private:
    enum class List { shape, target, time };
    enum class View { normal, picker, grid };
    void paintNormal (juce::Graphics&); void paintPicker (juce::Graphics&); void paintGrid (juce::Graphics&);
    static void text (juce::Graphics&, const juce::String&, float x, float y, float size, juce::Colour, juce::Justification = juce::Justification::centredLeft);
    int pickAt (juce::Point<float>) const; int listSize() const;
    bool cellAt (juce::Point<float>, int& slot, int& target) const;
    float columnWidth() const { return ((float) getWidth() - gridNames - 3) / milkshake::kMods; }
    float gridRow() const { return ((float) getHeight() - head - 4) / (float) pitchfork::kAllTargets; }

    PitchForkProcessor& proc;
    int waiting = -1, overX = -1; std::array<bool, milkshake::kMods> on {};
    milkshake::Engine preview; float lastPhase = 0;      // laesst die Formen auch ohne Wirkung laufen, nur fuer die Anzeige
    milkshake::Settings now;
    View view = View::normal, before = View::normal; List list = List::shape; int pickSlot = 0;
    juce::RangedAudioParameter* dragging = nullptr; float dragStart = 0; bool moved = false;
    static constexpr int points = 96;                    // gut drei Sekunden
    std::array<std::array<float, points>, milkshake::kMods> wave {}, trace {}; int tracePos = 0;   // ganze Form und was davon ankommt
};

/** Schieber 100 bis 400 %, senkrecht neben DEPTH, weil er DEPTH vervielfacht. Oben ist am staerksten. */
class ShakeRange final : public juce::Component, public juce::SettableTooltipClient, public copycow::ArrowTarget
{
public:
    ShakeRange (PitchForkProcessor&, int slot);
    int value() const { return juce::roundToInt (param.getValue() * 3); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { att.endGesture(); }
    void arrow (int direction, bool) override { const int v = juce::jlimit (0, 3, value() + direction); if (v != value()) param.setValueNotifyingHost ((float) v / 3); }
    juce::RangedAudioParameter* arrowParameter() override { return &param; }
    static constexpr float notch = 11;
private:
    void choose (int v) { v = juce::jlimit (0, 3, v); if (v != value()) att.setValueAsPartOfGesture ((float) v); }
    juce::RangedAudioParameter& param; juce::ParameterAttachment att; float bottom;   // Mitte der Stellung 100 %
};

/** Die ganze Schublade rechts neben dem Hauptgeraet. */
class ShakeDrawer final : public juce::Component
{
public:
    explicit ShakeDrawer (PitchForkProcessor&);
    void tick (const milkshake::Settings&, bool changed, bool bypassed);
    hw::Case panel; ShakeScreen screen;
private:
    PitchForkProcessor& proc;
    hw::Scanlines scan { true };
    hw::LampButton random, clear;
    juce::OwnedArray<hw::Knob> knobs; juce::OwnedArray<hw::Arc> arcs; juce::OwnedArray<hw::Led> leds; juce::OwnedArray<ShakeRange> ranges;
    float flash[2] {};
};

/** Liegt beim Zuweisen ueber dem ganzen Fenster: moegliche Ziele leuchten, ein Klick weist zu, ein Klick daneben oder Esc bricht ab. */
class MapOverlay final : public juce::Component
{
public:
    explicit MapOverlay (PitchForkProcessor&);
    void begin (int modulator);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool hitTest (int, int) override;          // in der Schublade nur RATE und DEPTH
    int targetAt (juce::Point<float>) const;   // -1 = daneben
    std::function<void()> onDone;
    juce::Rectangle<float> clearArea() const { return hw::rect (layout::screen).removeFromTop (32).removeFromRight (74).reduced (6, 5); }
    /** Ziele im Display, je nachdem ob die MORE-Seite offen ist. Die Stelle von MORE bleibt klickbar. */
    struct Field { int target; juce::Rectangle<float> area; };
    void setFields (std::vector<Field> f, bool pageOpen, juce::Rectangle<float> more) { fields = std::move (f); page = pageOpen; moreArea = more; hover = -1; repaint(); }
private:
    PitchForkProcessor& proc;
    struct Spot { int target; juce::Point<float> centre; float radius, gap, reach; };
    std::vector<Field> fields; bool page = false; juce::Rectangle<float> moreArea;
    std::vector<Spot> spots; int modulator = 0, hover = -1; bool overClear = false;
    bool onClear (juce::Point<float>) const;
};
