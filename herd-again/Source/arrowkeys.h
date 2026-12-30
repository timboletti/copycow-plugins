/*  COPYCOW Pfeiltasten, Fassung 1 (30.12.2026). Fuer alle Plugins dieselbe Datei, bitte nicht je Plugin aendern.

    Regler anklicken, dann mit Pfeil hoch und runter einstellen, mit Shift feiner. Wie in Ableton.
    Feine Ecken zeigen, welcher Regler gerade gemeint ist. Ein Klick daneben hebt die Auswahl auf.
    Alle anderen Tasten gehen unveraendert an die DAW, auch Leertaste, links, rechts und Cmd+Z.

    Einbau:
      1. Jeder Regler erbt zusaetzlich von copycow::ArrowTarget und tut in arrow (richtung, fein) dasselbe wie beim Ziehen,
         also Wert setzen, neu zeichnen, Wert im Display zeigen. Meist reicht: set (ArrowKeys::next (param, richtung, fein));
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
    virtual juce::Rectangle<int> arrowArea() { return {}; }                 // im eigenen Component, leer heisst alles
};

class ArrowKeys : private juce::KeyListener, private juce::MouseListener, private juce::Timer
{
public:
    ArrowKeys() { corners.setInterceptsMouseClicks (false, false); corners.setAccessible (false); }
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
        release(); chosen = c; corners.setVisible (false); if (c == nullptr) return;
        auto* parent = c->getParentComponent(); auto* t = dynamic_cast<ArrowTarget*> (c); if (parent == nullptr || t == nullptr) { chosen = nullptr; return; }
        auto r = t->arrowArea(); if (r.isEmpty()) r = c->getLocalBounds(); parent->addAndMakeVisible (corners); corners.setBounds (r.translated (c->getX(), c->getY()).expanded (3)); corners.toFront (false);
        if (editor != nullptr && editor->isShowing() && ! editor->hasKeyboardFocus (false)) editor->grabKeyboardFocus();
    }
    juce::Component* selected() const { return chosen; }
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

    struct Corners : juce::Component
    {
        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.5f); const auto s = juce::jlimit (4.0f, 9.0f, juce::jmin (b.getWidth(), b.getHeight()) * 0.16f); juce::Path p;
            for (int i = 0; i < 4; ++i) { const float x = i & 1 ? b.getRight() : b.getX(), y = i & 2 ? b.getBottom() : b.getY(), dx = i & 1 ? -s : s, dy = i & 2 ? -s : s; p.startNewSubPath (x + dx, y); p.lineTo (x, y); p.lineTo (x, y + dy); }
            g.setColour (juce::Colours::black.withAlpha (0.55f)); g.strokePath (p, juce::PathStrokeType (3)); g.setColour (juce::Colour (0xff7dffe6)); g.strokePath (p, juce::PathStrokeType (1.4f));
        }
    } corners;
    juce::Component::SafePointer<juce::Component> editor, chosen; juce::RangedAudioParameter* open = nullptr;
};
}
