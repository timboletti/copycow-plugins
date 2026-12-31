/*  COPYCOW Platine unter der Plakette, das Bild. Fassung 3 (30.12.2026). Fuer alle Plugins dieselbe Datei, bitte nicht je Plugin aendern.

    Maus auf die Plakette: Sie verschwindet sofort, darunter liegt eine gruene Platine mit Name, Version, Schiebeschalter
    CLEAN / ANALOG / BARN FIND und dem Knopf NOISE. Maus weg: Plakette wieder da.
    Obere Lampe gruen, gelb, rot je nach Stellung, untere blau und so hell wie NOISE.
    Vorlage: Artifact "Copycow Analog-Schalter Mockup". Der Klang steht in hoodsound.h.

    Einbau im Editor, nach updates.attach:
        hood.attach (content, badge, vt323Typeface, "PUMP-HOUSE", JucePlugin_VersionString, processor.hood, [this] (auto name, auto value) { ... });
        updates.useHood (hood);
    Als Member VOR updates:   copycow::Hood hood;
    Der Rueckruf kommt bei jeder Aenderung. Darin dem Host sagen, dass sich etwas getan hat (updateHostDisplay mit
    withNonParameterStateChanged), und wenn es passt Name und Wert im Display zeigen.                                  */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "arrowkeys.h"
#include "hoodsound.h"

namespace copycow
{
class Hood : public juce::Component, public juce::TooltipClient, public ArrowTarget, private juce::Timer
{
public:
    using Changed = std::function<void (const juce::String& name, const juce::String& value)>;
    static constexpr float width = 457, height = 129;                       // Zeichenmasse, so gross wie die Plakette in doppelter Aufloesung

    Hood() { setTitle ("Under the hood"); setOpaque (false); }
    ~Hood() override { if (badge != nullptr) badge->removeMouseListener (&door); }

    void attach (juce::Component& parent, juce::Component& badgeComponent, juce::Typeface::Ptr pixelFont, const juce::String& shownName, const juce::String& currentVersion, HoodState& s, Changed callback)
    {
        badge = &badgeComponent; face = pixelFont; name = shownName; version = currentVersion; state = &s; changed = std::move (callback);
        badge->addMouseListener (&door, true); parent.addChildComponent (*this); setBounds (badgeComponent.getBounds());
    }

    void open()  { if (state == nullptr || isVisible()) return; setBounds (badge != nullptr ? badge->getBounds() : getBounds()); setVisible (true); toFront (false); seen = juce::Time::getMillisecondCounter(); startTimer (30); }
    void close() { stopTimer(); grip = None; setVisible (false); }

    void setMode (int m)     { m = juce::jlimit (0, 2, m); if (m == state->mode.load()) return; state->mode = m; repaint(); if (changed) changed ("CIRCUIT", modeName (m)); }
    void setNoise (float v)  { v = juce::jlimit (0.0f, 1.0f, v); if (v < 0.005f) v = 0; if (juce::approximatelyEqual (v, state->noise.load())) return; state->noise = v; repaint(); if (changed) changed ("NOISE", v > 0 ? juce::String (juce::roundToInt (v * 100)) + "%" : juce::String ("OFF")); }
    // Pfeiltasten: was man zuletzt angefasst hat, NOISE oder der Schalter
    void arrow (int d, bool fine) override { if (knobLast) setNoise (state->noise.load() + (float) d * (fine ? 0.005f : 0.02f)); else setMode (state->mode.load() + d); }
    static const char* modeName (int m) { static const char* const n[] = { "CLEAN", "ANALOG", "BARN FIND" }; return n[juce::jlimit (0, 2, m)]; }

    juce::String getTooltip() override
    {
        if (grip != None) return {};
        const auto p = toBoard (getMouseXYRelative().toFloat());
        if (p.x > 344) return "Soft tape hiss that follows the music and goes quiet in the gaps. 0 is off. Double-click sets it back.";
        if (p.y < 34 || p.x > 332) return {};
        static const char* const t[] = { "The plugin as it is, nothing added.", "Warmer and a little uneven, like good old hardware.", "Wobbly, out of tune and dull, like a machine that slept in a barn for years." };
        return t[stopAt (p.x)];
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        g.addTransform (AffineTransform::scale ((float) getWidth() / width, (float) getHeight() / height));
        const int m = state != nullptr ? state->mode.load() : 0; const float d = state != nullptr ? state->noise.load() : 0.0f;
        const Colour chalk (0xfff3efe2), trace (0x992f8f68), black (0xff0a0a0b);
        g.setColour (black); g.fillRoundedRectangle (1, 1, 455, 127, 15);
        g.setGradientFill (ColourGradient (Colour (0xff14573f), 7, 7, Colour (0xff0b3a2a), 450, 122, false)); g.fillRoundedRectangle (7, 7, 443, 115, 8);

        const Font title (FontOptions (face).withPointHeight (25)); auto widthOf = [] (const Font& f, const String& t) { return GlyphArrangement::getStringWidth (f, t); };
        const auto nameEnd = 31 + widthOf (title, name), textEnd = nameEnd + 11 + widthOf (title, "V" + version); const bool part = textEnd < 230;
        g.setColour (trace); if (part) { g.fillRect (textEnd + 5, 19.0f, 236 - textEnd - 5, 2.2f); g.fillRect (268.0f, 19.0f, 44.0f, 2.2f); } else if (textEnd < 300) g.fillRect (textEnd + 5, 19.0f, 312 - textEnd - 5, 2.2f);
        g.fillRect (338, 19, 32, 2); g.fillRect (30, 114, 300, 2); g.fillRect (418, 55, 28, 2); g.fillRect (325, 38, 2, 8); g.fillRect (12, 39, 12, 2); g.fillRect (23, 39, 2, 67);
        for (auto p : { Point<float> (17, 17), { 440, 17 }, { 17, 112 }, { 440, 112 } }) { disc (g, p, 5.5f, Colour (0xffd9a43a)); disc (g, p, 2.6f, black); }
        g.setFont (title); g.setColour (chalk); g.drawSingleLineText (name, 31, 28); g.setColour (Colour (0xffffe45c)); g.drawSingleLineText ("V" + version, roundToInt (nameEnd + 11), 28);
        if (part) { g.setColour (Colour (0xffc8a878)); g.fillRoundedRectangle (240, 14, 28, 12, 5); g.setColour (Colour (0xff8a2b1a)); for (float x : { 246.0f, 253.0f, 260.0f }) g.fillRect (x - 1.3f, 14.0f, 2.6f, 12.0f); }

        const Colour lit[] = { Colour (0xff3dff6e), Colour (0xffffd02e), Colour (0xffff2e1e) };
        disc (g, { 326, 23 }, 14, lit[m].withAlpha (0.32f)); disc (g, { 326, 23 }, 7.5f, lit[m]); disc (g, { 324, 21 }, 2.2f, Colours::white.withAlpha (0.7f));
        disc (g, { 326, 55 }, 7.5f, Colour (0xff12283d)); if (d > 0) { const float a = 0.25f + 0.75f * d; disc (g, { 326, 55 }, 15, Colour (0xff3aa8ff).withAlpha (0.36f * a)); disc (g, { 326, 55 }, 7.5f, Colour (0xff5cc0ff).withAlpha (a)); } disc (g, { 324, 53 }, 2.2f, Colours::white.withAlpha (0.45f));

        ColourGradient metal (Colour (0xffe4e2dc), 0, 39, Colour (0xff77746d), 0, 71, false); metal.addColour (0.5, Colour (0xffa9a69e));
        g.setGradientFill (metal); g.fillRoundedRectangle (32, 39, 274, 32, 4); g.setColour (Colour (0xff4d4a44)); g.drawRoundedRectangle (32, 39, 274, 32, 4, 1); g.setColour (Colour (0xff0b0b0c)); g.fillRoundedRectangle (44, 47, 250, 16, 3);
        const float x = stop (m); g.setColour (Colours::black); g.fillRoundedRectangle (x - 14.5f, 41.5f, 29, 27, 3.5f); g.setColour (Colour (0xff1b1b1f)); g.fillRoundedRectangle (x - 13.5f, 42.5f, 27, 25, 2.5f); g.setColour (Colour (0xff6a6a72)); g.fillRect (x - 12, 43.0f, 24.0f, 2.0f);
        g.setColour (Colours::black); g.fillRect (x - 8, 49.0f, 2.0f, 13.0f); g.fillRect (x + 6, 49.0f, 2.0f, 13.0f); { Path l; l.addRoundedRectangle (x - 1.8f, 45.2f, 3.6f, 19.6f, 1.8f); if (arrowOn && ! knobLast) ArrowKeys::glow (g, l, 3.6f); else { g.setColour (Colour (0xfff6ecd0)); g.fillPath (l); } }

        const Font label (FontOptions (face).withPointHeight (30));
        auto centred = [&] (const String& t, float cx, float base) { GlyphArrangement a; a.addLineOfText (label, t, 0, 0); a.draw (g, AffineTransform::translation (cx - widthOf (label, t) * 0.5f, base)); };
        for (int i = 0; i < 3; ++i)
        {
            g.setColour (chalk.withAlpha (i == m ? 1.0f : 0.72f)); if (i < 2) { centred (modeName (i), stop (i), 98); continue; }
            const float a = widthOf (label, "BARN"), b = widthOf (label, "FIND"), all = a + 5 + b; centred ("BARN", stop (2) - all * 0.5f + a * 0.5f, 98); centred ("FIND", stop (2) + all * 0.5f - b * 0.5f, 98);   // die Luecke etwas schmaler als ein Zeichen
        }

        const Point<float> c (388, 50); auto turned = [&] (float angle, float from, float to, float w, Colour q) { const float s = std::sin (angle), k = std::cos (angle); Path p; p.startNewSubPath (c.x + s * from, c.y - k * from); p.lineTo (c.x + s * to, c.y - k * to); g.setColour (q); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, w > 3 ? PathStrokeType::rounded : PathStrokeType::butt)); };
        const float left = -2.3561945f, sweep = 4.712389f; for (int i = 0; i < 11; ++i) turned (left + sweep * (float) i / 10, 30, 35, 2.4f, chalk);
        disc (g, c.translated (2, 3), 27, Colours::black.withAlpha (0.5f)); disc (g, c, 27.5f, Colours::black); disc (g, c, 26.5f, Colour (0xff1b1b1f)); disc (g, c, 20, Colour (0xff2c2c32));
        Path shine; shine.addCentredArc (c.x, c.y, 20, 20, 0, -1.05f, 0, true); g.setColour (Colour (0xff77777f)); g.strokePath (shine, PathStrokeType (2)); if (arrowOn && knobLast) { ArrowKeys::glowRing (g, c, 27.5f); Path l; l.addRoundedRectangle (-2.3f, -26.0f, 4.6f, 20.0f, 2.3f); l.applyTransform (AffineTransform::rotation (left + sweep * d).translated (c)); ArrowKeys::glow (g, l, 4.6f); } else turned (left + sweep * d, 8, 24, 4.6f, Colour (0xfff6ecd0));
        g.setColour (chalk); centred ("NOISE", c.x, 105);
    }

    void mouseMove (const juce::MouseEvent& e) override { const auto p = toBoard (e.position); setMouseCursor (p.x > 344 || (p.y > 34 && p.x < 332) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return; const auto p = toBoard (e.position);
        if (p.x > 344) { grip = Knob; knobLast = true; repaint(); from = e.position; start = state->noise.load(); } else if (p.y > 34 && p.x < 332) { grip = Switch; knobLast = false; repaint(); setMode (stopAt (p.x)); }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (grip == Switch) setMode (stopAt (toBoard (e.position).x));
        else if (grip == Knob) { const auto d = e.position - from; setNoise (start + (d.x - d.y) / (e.mods.isShiftDown() ? 850.0f : 170.0f)); }
    }
    void mouseUp (const juce::MouseEvent&) override { grip = None; }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (toBoard (e.position).x > 344) setNoise (0); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (toBoard (e.position).x > 344) setNoise (state->noise.load() + w.deltaY * (w.isReversed ? -0.4f : 0.4f)); }

private:
    enum Grip { None, Switch, Knob };
    // Wartet einen Hauch, damit die Haube beim Vorbeifahren zu bleibt
    struct Door : juce::MouseListener, juce::Timer
    {
        explicit Door (Hood& h) : hood (h) {}
        void mouseEnter (const juce::MouseEvent&) override { startTimer (35); }
        void mouseExit (const juce::MouseEvent&) override  { stopTimer(); }
        void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { stopTimer(); hood.open(); } }
        void timerCallback() override { stopTimer(); hood.open(); }
        Hood& hood;
    };
    void timerCallback() override
    {
        const auto now = juce::Time::getMillisecondCounter(); if (grip != None || isMouseOver()) seen = now;
        else if (now - seen > 140) close();
    }
    static float stop (int i) { return 64.0f + 105.0f * (float) i; }
    static int stopAt (float x) { return juce::jlimit (0, 2, juce::roundToInt ((x - 64) / 105)); }
    static void disc (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour q) { g.setColour (q); g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r); }
    juce::Point<float> toBoard (juce::Point<float> p) const { return { p.x * width / (float) juce::jmax (1, getWidth()), p.y * height / (float) juce::jmax (1, getHeight()) }; }

    juce::Component::SafePointer<juce::Component> badge; juce::Typeface::Ptr face; juce::String name, version; HoodState* state = nullptr; Changed changed;
    Grip grip = None; juce::Point<float> from; float start = 0; juce::uint32 seen = 0; bool knobLast = false; Door door { *this };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Hood)
};
}
