#pragma once
#include "Hardware.h"

/** Einstellungen im grossen Display: Leiste unten, MORE-Seite, Pegelanzeige und die Anzeige des Reglers, den man gerade anfasst. */
namespace lcd
{
using APVTS = juce::AudioProcessorValueTreeState;
void text (juce::Graphics&, const juce::String&, juce::Rectangle<float>, float size, juce::Colour, juce::Justification);
juce::String shown (const juce::RangedAudioParameter&);   // Wert in Grossbuchstaben, Zahlen mit Einheit

/** Eingabefeld fuer einen Wert. Return uebernimmt, Esc bricht ab. */
struct Entry final : juce::TextEditor
{
    Entry();
    void open (juce::RangedAudioParameter&, juce::Component& parent, juce::Rectangle<int>);
    void close (bool apply);
private:
    juce::RangedAudioParameter* param = nullptr;
};

/** Knopf der unteren Leiste. Zwei Zustaende schalten um, alles andere oeffnet eine Liste. */
struct Chip final : juce::Component, juce::SettableTooltipClient
{
    Chip (APVTS&, const char* paramID, const juce::String& name, int longest, const juce::String& tip);
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent&) override;
    void glow (bool on, float now) { const auto t = on ? juce::roundToInt (now * (float) (param.getNumSteps() - 1)) : -1; if (t != live) { live = t; repaint(); } }   // moduliert: zeigt den momentanen Wert
private:
    juce::RangedAudioParameter& param; juce::ParameterAttachment att; juce::String name; int live = -1;
};

/** Schieber der MORE-Seite. Doppelklick stellt zurueck, Klick auf den Wert oeffnet die Eingabe. */
struct Bar final : juce::Component, juce::SettableTooltipClient, copycow::ArrowTarget
{
    Bar (APVTS&, const char* paramID, const juce::String& name, const juce::String& tip, bool fromCentre = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void enablementChanged() override { repaint(); }
    void arrow (int direction, bool fine) override { if (isEnabled()) param.setValueNotifyingHost (hw::arrowValue (param, direction, fine)); }
    juce::RangedAudioParameter* arrowParameter() override { return isEnabled() ? &param : nullptr; }
    void glow (bool on, float now) { if (on != lit || std::abs (now - live) > .002f) { lit = on; live = now; repaint(); } }
private:
    void put (float x) { att.setValueAsPartOfGesture (param.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, start + (x - from) / (float) getWidth()))); }
    juce::RangedAudioParameter& param; juce::ParameterAttachment att; juce::String name; bool centre, dragging = false, lit = false; float live = 0, start = 0, from = 0;
    Entry entry;
};

/** Auswahl der MORE-Seite, alle Moeglichkeiten nebeneinander. */
struct Choices final : juce::Component, juce::SettableTooltipClient
{
    Choices (APVTS&, const char* paramID, const juce::String& name, juce::StringArray labels, const juce::String& tip);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    int current() const { return juce::roundToInt (param.getValue() * (float) (labels.size() - 1)); }
    juce::RangedAudioParameter& param; juce::ParameterAttachment att; juce::String name; juce::StringArray labels;
};

/** Seltener gebrauchte Einstellungen, liegt beim Oeffnen ueber der Kurve. */
class MorePage final : public juce::Component
{
public:
    explicit MorePage (APVTS&);
    void paint (juce::Graphics&) override;
    void update();                              // Taktschalter und THRESH
    bool busy() const;                          // steht hier etwas auf Wirkung?
    Bar* bar (const char* pid) const { for (auto* b : bars) if (b->getComponentID() == pid) return b; return nullptr; }
    static constexpr int column = 202, wide = 180, rowTop = 45, row = 51;
private:
    APVTS& state; juce::OwnedArray<Bar> bars; juce::OwnedArray<Choices> choices;
};

/** Knopf MORE / BACK, der Punkt zeigt, dass auf der Seite etwas wirkt. */
struct MoreButton final : juce::Button
{
    MoreButton() : Button ("More") { setTooltip ("Finer settings: depth, glide, vibrato, humanize and more. The yellow dot means something in there is active."); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void set (bool isOpen, bool isBusy) { if (isOpen != open || isBusy != dot) { open = isOpen; dot = isBusy; repaint(); } }
    bool open = false, dot = false;
};

/** Name und Wert des Reglers unter der Maus. Rechtsklick auf den Regler: Wert eintippen. */
struct Readout final : juce::Component
{
    Readout() { setInterceptsMouseClicks (false, true); }
    void paint (juce::Graphics&) override;
    void show (const juce::String& n, const juce::String& v, bool isHot) { if (n != name || v != value || isHot != hot) { name = n; value = v; hot = isHot; repaint(); } }
    void type (juce::RangedAudioParameter& p) { entry.open (p, *this, getLocalBounds().removeFromRight (74).reduced (0, 5)); }
private:
    juce::String name, value; bool hot = false; Entry entry;
};

/** Pegel neben dem Display: was hineingeht und was herauskommt. */
struct Meter final : juce::Component, juce::SettableTooltipClient
{
    Meter();
    void tick (float in, float out);
    void paint (juce::Graphics&) override;
private:
    static constexpr int cells = 34; static int cellsFor (float gain) { return gain < 1.0e-5f ? 0 : juce::jlimit (0, cells, juce::roundToInt ((juce::Decibels::gainToDecibels (gain) + 48) * cells / 54.0f)); }
    float level[2] {}; int lit[2] {};
};
}
