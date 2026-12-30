/*  COPYCOW Pfeiltasten, Fassung 3 (30.12.2026). Fuer alle Plugins dieselbe Datei, bitte nicht je Plugin aendern.

    Regler anklicken, dann mit Pfeil hoch und runter einstellen, mit Shift feiner. Wie in Ableton.
    Beim gewaehlten Regler leuchtet der Zeiger rot, dazu ein feiner Ring im Regler. Ein Klick daneben hebt die Auswahl auf.
    Alle anderen Tasten gehen unveraendert an die DAW, auch Leertaste, links, rechts und Cmd+Z.

    Einbau:
      1. Jeder Regler erbt zusaetzlich von copycow::ArrowTarget und tut in arrow (richtung, fein) dasselbe wie beim Ziehen,
         also Wert setzen, neu zeichnen, Wert im Display zeigen. Meist reicht: set (ArrowKeys::next (param, richtung, fein));
         In paint: ist arrowOn gesetzt, ArrowKeys::glowRing (g, mitte, radius) VOR und ArrowKeys::glow (g, zeiger) STATT des hellen Zeigers.
         radius ist der Radius des ganzen Reglers, der Ring sitzt innen auf der Kante der Kappe. Schieber haben keinen Ring, nur der Strich leuchtet.
      2. Im Editor als Member, nach den Reglern:  copycow::ArrowKeys arrows;   am Ende des Konstruktors:  arrows.attach (*this);
    arrowParameter() liefert den Parameter, dann werden schnelle Tastendruecke zu einer einzigen Geste zusammengefasst.  */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace copycow
{
struct ArrowTarget
{
    virtual ~ArrowTarget() = default;
    virtual void arrow (int direction, bool fine) = 0;
    virtual juce::RangedAudioParameter* arrowParameter() { return nullptr; }
    bool arrowOn = false;                                                    // setzt ArrowKeys, paint richtet sich danach
};

class ArrowKeys : private juce::KeyListener, private juce::MouseListener, private juce::Timer
{
public:
    ArrowKeys() = default;
    ~ArrowKeys() override { release(); if (editor != nullptr) { editor->removeKeyListener (this); editor->removeMouseListener (this); } }

    void attach (juce::Component& e) { editor = &e; e.setWantsKeyboardFocus (true); e.setMouseClickGrabsKeyboardFocus (false); e.addKeyListener (this); e.addMouseListener (this, true); }

    /** Naechster Wert, 0 bis 1. Stufen rasten eine weiter, sonst 1 %, mit Shift 0.1 %. */
    static float next (const juce::RangedAudioParameter& p, int direction, bool fine, float coarse = 0.01f)
    {
        const auto v = p.getValue(); const auto n = p.getNumSteps();
        if (p.isDiscrete() || p.isBoolean() || (n > 1 && n < 60)) return juce::jlimit (0.0f, 1.0f, v + (float) direction / (float) juce::jmax (1, n - 1));
        const auto s = fine ? coarse * 0.1f : coarse; return juce::jlimit (0.0f, 1.0f, (std::round (v / s) + (float) direction) * s);
    }

    void select (juce::Component* c)
    {
        release(); if (auto* old = dynamic_cast<ArrowTarget*> (chosen.getComponent())) { old->arrowOn = false; chosen->repaint(); }
        auto* t = dynamic_cast<ArrowTarget*> (c); chosen = t != nullptr ? c : nullptr; if (t == nullptr) return; t->arrowOn = true; c->repaint();
        if (editor != nullptr && editor->isShowing() && ! editor->hasKeyboardFocus (false)) editor->grabKeyboardFocus();
    }
    juce::Component* selected() const { return chosen; }

    //==============================================================================
    static constexpr juce::uint32 shine = 0xffff2a1a, core = 0xffff6a55;     // Schein und heller Kern

    /** Leuchtender Zeiger oder Strich: die Form hell mit weichem Schein. */
    static void glow (juce::Graphics& g, const juce::Path& shape, float thickness)
    {
        for (int i = 14; i > 0; --i) { const float z = (float) i / 14; g.setColour (juce::Colour (shine).withAlpha (0.012f + 0.085f * (1 - z) * (1 - z))); g.strokePath (shape, juce::PathStrokeType (thickness * 3.4f * z, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        g.setColour (juce::Colour (core)); g.fillPath (shape);
    }
    /** Feiner Leuchtring auf der Kante der Kappe. */
    static void glowRing (juce::Graphics& g, juce::Point<float> c, float radius)
    {
        const auto r = radius * 0.735f, w = juce::jlimit (0.9f, 1.7f, radius * 0.034f); const auto b = juce::Rectangle<float> (2 * r, 2 * r).withCentre (c);
        for (int i = 12; i > 0; --i) { const float z = (float) i / 12; g.setColour (juce::Colour (shine).withAlpha (0.012f + 0.075f * (1 - z) * (1 - z))); g.drawEllipse (b, w + radius * 0.24f * z); }
        g.setColour (juce::Colour (core)); g.drawEllipse (b, w);
    }
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override
    {
        const int d = k.isKeyCode (juce::KeyPress::upKey) ? 1 : k.isKeyCode (juce::KeyPress::downKey) ? -1 : 0; auto* t = dynamic_cast<ArrowTarget*> (chosen.getComponent());
        const auto m = k.getModifiers(); if (d == 0 || t == nullptr || m.isCommandDown() || m.isCtrlDown() || m.isAltDown()) return false;
        if (! chosen->isVisible()) { select (nullptr); return false; }
        if (auto* p = t->arrowParameter(); p != nullptr && p != open) { release(); open = p; p->beginChangeGesture(); }
        t->arrow (d, m.isShiftDown()); if (open != nullptr) startTimer (300); return true;
    }

private:
    void mouseDown (const juce::MouseEvent& e) override
    {
        release(); if (e.mods.isPopupMenu()) return; juce::Component* hit = nullptr;
        for (auto* c = e.eventComponent; c != nullptr && c != editor; c = c->getParentComponent()) { if (dynamic_cast<juce::TextEditor*> (c) != nullptr) { select (nullptr); return; } if (dynamic_cast<ArrowTarget*> (c) != nullptr) { hit = c; break; } }
        if (hit != chosen.getComponent() || hit != nullptr) select (hit);
    }
    void timerCallback() override { release(); }
    void release() { stopTimer(); if (open != nullptr) { auto* p = open; open = nullptr; p->endChangeGesture(); } }

    juce::Component::SafePointer<juce::Component> editor, chosen; juce::RangedAudioParameter* open = nullptr;
};
}
