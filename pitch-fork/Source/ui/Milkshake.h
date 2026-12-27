#pragma once
#include "Hardware.h"

/** Display der Schublade: normale Ansicht, Auswahl fuer Form und Ziel, Tabelle (GRID). */
class ShakeScreen final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ShakeScreen (PitchForkProcessor&);
    void tick (const milkshake::Settings&, bool changed);   // 30-mal pro Sekunde
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    static bool active (const milkshake::Slot&);
    /** Zuweisen per Klick: Nummer des wartenden Modulators oder -1 */
    int mapping() const { return waiting; }
    void setMapping (int modulator);
    std::function<void()> onMapping;
    static float amount (const milkshake::Slot& s, int target) { return milkshake::amount (s, target); }

private:
    void paintNormal (juce::Graphics&); void paintPicker (juce::Graphics&); void paintGrid (juce::Graphics&);
    void text (juce::Graphics&, const juce::String&, float x, float y, float size, juce::Colour, juce::Justification = juce::Justification::centredLeft) const;
    void choose (int slot, bool target, int index);
    bool cellAt (juce::Point<float>, int& slot, int& target) const;
    float cellWidth() const { return ((float) getWidth() - gridHead) / (float) pitchfork::kAllTargets; }
    static constexpr float head = 64, gridHead = 84, gridTop = 24, gridRow = 17.5f;
    static constexpr int rows[6] = { 0, 34, 66, 98, 130, 164 };

    PitchForkProcessor& proc;
    int waiting = -1; std::array<bool, milkshake::kMods> on {};
    bool live (int i) const { return on[(size_t) i]; }   // nur ausgeschaltete sind gedimmt
    milkshake::Engine preview; float lastPhase = 0;      // laesst die Kurve auch ohne Wirkung laufen, nur fuer die Anzeige
    milkshake::Settings now;
    enum class View { normal, picker, grid } view = View::normal, before = View::normal;
    int pickSlot = 0; bool pickTarget = false;
    juce::RangedAudioParameter* dragging = nullptr; float dragStart = 0; bool moved = false;
    std::array<std::array<float, 64>, milkshake::kMods> trace {}; int tracePos = 0;
};

/** Die ganze Schublade unter dem Hauptgeraet. */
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
    juce::OwnedArray<hw::Knob> knobs; juce::OwnedArray<hw::Led> leds;
    float flash[2] {};
};

/** Liegt beim Zuweisen ueber dem Hauptgeraet: moegliche Ziele leuchten, ein Klick weist zu, ein Klick daneben oder Esc bricht ab. */
class MapOverlay final : public juce::Component
{
public:
    explicit MapOverlay (PitchForkProcessor&);
    void begin (int modulator);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool hitTest (int, int) override;          // in der Schublade nur RATE und DEPTH des naechsten Modulators
    int targetAt (juce::Point<float>) const;   // -1 = daneben
    std::function<void()> onDone;
private:
    PitchForkProcessor& proc;
    struct Spot { int target; juce::Point<float> centre; float radius; };
    std::vector<Spot> spots; std::array<Spot, 2> nextSpots() const; int modulator = 0, hover = -1;
};
