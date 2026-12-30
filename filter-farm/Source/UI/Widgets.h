#pragma once
#include "../PluginProcessor.h"
#include "Theme.h"
#include "FooterGlyphs.h"
#include "arrowkeys.h"

/*  Parts of the device. The housing picture already contains knobs, buttons, switches and LEDs with
    their shadows; these components add what moves or lights up, and handle the mouse. */

/** Black knob: only the pointer is drawn and turns, so the light on the knob stays right. */
class Knob : public juce::Slider, public copycow::ArrowTarget
{
public:
    Knob (const juce::String& longName, const juce::String& printedLabel, const juce::String& tip = {}) : name (longName), printed (printedLabel)
    {
        setSliderStyle (RotaryHorizontalVerticalDrag);
        setTextBoxStyle (NoTextBox, false, 0, 0);
        setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        setTitle (longName);
        setTooltip (tip);
    }
    void attach (FilterFarmProcessor& p, const juce::String& id)
    {
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, id, *this);
        if (auto* param = p.apvts.getParameter (id))
        {
            parameter = param;
            setTextValueSuffix (param->getLabel().isEmpty() ? juce::String() : " " + param->getLabel());
            setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        }
    }
    /** Centre and radius must match the rendered housing. */
    void place (float x, float y, float r)
    {
        radius = r;
        const int size = 2 * juce::roundToInt (r + 7.0f);
        setBounds (juce::roundToInt (x) - size / 2, juce::roundToInt (y) - size / 2, size, size);
        centre = { x - (float) getX(), y - (float) getY() };
        setMouseDragSensitivity (r > 40 ? 260 : 200);
    }
    juce::Point<float> middle() const { return centre + getPosition().toFloat(); }       // in the parent
    /** Glowing arc from the knob's setting to where MILKSHAKE has moved it. */
    void setModulation (bool active, float position)
    {
        if (active == modActive && (! active || std::abs (position - modPosition) < 0.002f)) return;
        modActive = active; modPosition = position;
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const float q = (float) valueToProportionOfLength (getValue());
        const auto angle = [] (float p) { return juce::degreesToRadians (-135.0f + 270.0f * p); };
        const auto t = juce::AffineTransform::rotation (angle (q)).translated (centre);
        const float w = juce::jmax (radius < 24 ? 2.8f : 3.6f, 0.12f * radius);
        juce::Path p;
        p.addRoundedRectangle (-w * 0.5f, -radius * 0.64f, w, radius * 0.35f, w * 0.5f);
        if (arrowOn)                                                              // chosen for the arrow keys
        {
            copycow::ArrowKeys::glowRing (g, centre, radius);
            p.applyTransform (t); copycow::ArrowKeys::glow (g, p, w);
        }
        else
        {
            g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillPath (p, t.translated (0.8f, 1.2f));
            g.setColour (isEnabled() ? theme::pointer : theme::pointer.withAlpha (0.28f)); g.fillPath (p, t);
        }

        if (modActive)
        {
            const float rim = radius * 0.98f, line = juce::jmax (1.8f, radius * 0.07f);
            juce::Path arc;
            arc.addCentredArc (centre.x, centre.y, rim, rim, 0, angle (juce::jmin (q, modPosition)), angle (juce::jmax (q, modPosition)) + 0.001f, true);
            g.setColour (theme::neonGlow.withAlpha (0.25f)); g.strokePath (arc, juce::PathStrokeType (line * 2.6f));
            g.setColour (theme::neonGlow);                   g.strokePath (arc, juce::PathStrokeType (line));
            const auto dot = centre.getPointOnCircumference (rim, angle (modPosition));
            g.setColour (theme::neon.withAlpha (0.3f)); g.fillEllipse (juce::Rectangle<float> (line * 4.2f, line * 4.2f).withCentre (dot));
            g.setColour (juce::Colour (0xffe8fffa));     g.fillEllipse (juce::Rectangle<float> (line * 2.1f, line * 2.1f).withCentre (dot));
        }
        if (hasKeyboardFocus (true)) { g.setColour (theme::neon.withAlpha (0.8f)); g.drawEllipse (juce::Rectangle<float> (2 * radius + 6, 2 * radius + 6).withCentre (centre), 1.2f); }
    }
    bool hitTest (int x, int y) override { return centre.getDistanceFrom ({ (float) x, (float) y }) <= radius + 3.0f; }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onTypeValue) onTypeValue (*this); } else juce::Slider::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseUp (e); }

    /** Arrow keys: 1 %, with Shift 0.1 %. What clicks into place moves on by one. */
    void arrow (int direction, bool fine) override
    {
        if (! isEnabled()) return;
        const int stops = notches ? notches() : 0;
        if (parameter != nullptr)
        {
            const float v = parameter->getValue(), last = (float) (stops - 1);
            setValue (parameter->convertFrom0to1 (stops > 1 ? juce::jlimit (0.0f, 1.0f, (std::round (v * last) + (float) direction) / last) : copycow::ArrowKeys::next (*parameter, direction, fine)), juce::sendNotificationSync);
        }
        else
        {
            if (onDragStart) onDragStart();
            const double s = juce::jmax (fine ? 0.1 : 1.0, getInterval());
            setValue ((std::round (getValue() / s) + direction) * s, juce::sendNotificationSync);
            if (onDragEnd) onDragEnd();
        }
        if (onArrow) onArrow (*this);
    }
    juce::RangedAudioParameter* arrowParameter() override { return parameter; }

    std::function<int()> notches;                    // how many places it clicks into, if the parameter itself has none
    std::function<void (Knob&)> onTypeValue, onArrow;
    juce::String name, printed;
    float radius = 27.0f;
private:
    juce::Point<float> centre;
    bool modActive = false; float modPosition = 0.0f;
    juce::RangedAudioParameter* parameter = nullptr;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Red push button. Either stays lit (toggle) or flashes when pressed. */
class PushButton : public juce::Button
{
public:
    PushButton (const juce::String& caption, const juce::String& printedLabel, const juce::String& tip) : juce::Button (caption), printed (printedLabel)
    { setButtonText (caption); setTitle (caption); setTooltip (tip); }
    /** Centre and radius must match the rendered housing. */
    void place (float x, float y, float r)
    {
        scale = r / 27.0f;
        setBounds (juce::Rectangle<int> (juce::roundToInt (78 * scale), juce::roundToInt (74 * scale)).withCentre (juce::Point<float> (x, y).roundToInt()));
    }
    const juce::Image* sheet = &theme::states();     // picture with the lit state
    bool hitTest (int x, int y) override { return getLocalBounds().getCentre().getDistanceFrom ({ x, y }) <= juce::roundToInt (28 * scale); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        theme::drawGlow (g, c, 36.0f * scale, light);
        theme::drawState (g, getBounds(), {}, light, *sheet);
        if (over && light < 0.5f) { g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillEllipse (juce::Rectangle<float> (42 * scale, 42 * scale).withCentre (c)); }
        if (hasKeyboardFocus (true)) { g.setColour (theme::neon.withAlpha (0.8f)); g.drawEllipse (juce::Rectangle<float> (62 * scale, 62 * scale).withCentre (c), 1.2f); }
    }
    /** Called by the editor's timer: fades towards the wanted brightness. */
    void animate()
    {
        const float target = isDown() ? 1.0f : flash > 0 ? 1.0f : getToggleState() ? 1.0f : 0.0f;
        if (flash > 0) --flash;
        const float next = std::abs (target - light) < 0.02f ? target : light + (target - light) * (target > light ? 0.7f : 0.35f);
        if (std::abs (next - light) > 0.0001f) { light = next; repaint(); }
    }
    void clicked() override { if (! getClickingTogglesState()) flash = 5; }
    void setLight (float v) { light = v; repaint(); }
    juce::String printed;
private:
    float light = 0.0f, scale = 1.0f; int flash = 0;
};

/** Metal lever switch: up = on. */
class LeverSwitch : public juce::Button
{
public:
    /** up and down: what the two positions are called. Only one name: it goes below. */
    LeverSwitch (const juce::String& caption, const juce::String& printedLabel, const juce::String& tip, const juce::String& up = {}) : juce::Button (caption), printed (printedLabel), printedAbove (up)
    { setClickingTogglesState (true); setTitle (caption); setTooltip (tip); }
    void place (float x, float y) { setBounds (juce::Rectangle<int> (74, 74).withCentre (juce::Point<float> (x, y).roundToInt())); }
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        if (! getToggleState()) theme::drawState (g, getBounds(), {}, 1.0f);
        if (hasKeyboardFocus (true)) { g.setColour (theme::neon.withAlpha (0.8f)); g.drawEllipse (getLocalBounds().toFloat().withSizeKeepingCentre (62, 62), 1.2f); }
    }
    juce::String printed, printedAbove;
};

/** Small red LED next to the SAFETY lever: glows while the switch is on and lights up fully when it catches a peak. */
class SafetyLamp : public juce::Component
{
public:
    SafetyLamp() { setInterceptsMouseClicks (false, false); }
    void place (float x, float y) { setBounds (juce::Rectangle<int> (44, 44).withCentre (juce::Point<float> (x, y).roundToInt())); }
    /** caught: 0..1 since the last call. */
    void update (bool on, float caught)
    {
        flash = juce::jmax (on ? caught : 0.0f, flash * 0.86f - 0.005f, 0.0f);
        const float next = on ? 0.5f + 0.5f * flash : 0.0f;
        if (std::abs (next - light) > 0.004f || (next != light && (next == 0.0f || next == 0.5f))) { light = next; repaint(); }
    }
    float brightness() const { return light; }
    void paint (juce::Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        const auto area = juce::Rectangle<float> (24, 24).withCentre (c);
        juce::ColourGradient shade (juce::Colours::black.withAlpha (0.55f), c.translated (2.0f, 2.6f), juce::Colours::transparentBlack, c.translated (13.0f, 2.6f), true);
        shade.addColour (0.62, juce::Colours::black.withAlpha (0.35f));
        g.setGradientFill (shade); g.fillEllipse (juce::Rectangle<float> (24, 24).withCentre (c.translated (2.0f, 2.6f)));
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.setOpacity (1.0f); g.drawImage (theme::lamp (false), area);
        if (light > 0.0f) { g.setOpacity (juce::jmin (1.0f, light * 1.2f)); g.drawImage (theme::lamp (true), area); g.setOpacity (1.0f); theme::drawGlow (g, c, 13.0f + 8.0f * flash, 0.5f * light + 0.9f * flash); }
    }
private:
    float light = 0.0f, flash = 0.0f;
};

/** Narrow display next to the big one: level going in and coming out, 2 dB for each bar. */
class LevelScreen : public juce::Component, public juce::SettableTooltipClient
{
public:
    LevelScreen() { setTitle ("Level"); setTooltip ("Level going in and coming out. Yellow is loud, pink is 0 dB and above."); }
    void update (float in, float out)
    {
        const float now[] = { in, out }; std::array<int, 4> next {};
        for (int k = 0; k < 2; ++k)
        {
            level[k] = std::max (now[k], level[k] * 0.80f); peak[k] = now[k] >= peak[k] ? now[k] : peak[k] * 0.965f;
            next[(size_t) k] = bars (level[k]); next[(size_t) k + 2] = bars (peak[k]);
        }
        if (next != shown) { shown = next; repaint(); }
    }
    int lit (int side) const { return shown[(size_t) side]; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (theme::screen);
        const float top = 9.0f, foot = 26.0f, step = ((float) getHeight() - top - foot) / (float) count;
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 22.0f : 5.0f;
            for (int i = 0; i < count; ++i)
            {
                const bool on = i < shown[(size_t) k] || i == shown[(size_t) k + 2] - 1;
                g.setColour ((i >= zero ? theme::pink : i >= zero - 6 ? theme::yellow : theme::neon).withAlpha (on ? 1.0f : 0.15f));
                g.fillRect (x, (float) getHeight() - foot - (float) (i + 1) * step, 13.0f, step - 2.5f);
            }
            g.setFont (theme::lcd (15.0f)); g.setColour (theme::pinkText);
            g.drawText (k ? "OUT" : "IN", juce::Rectangle<float> (k ? 17.0f : -3.0f, (float) getHeight() - 22.0f, 24, 16), juce::Justification::centred, false);
        }
        g.setColour (juce::Colours::black.withAlpha (0.32f)); for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
    }
private:
    static constexpr int count = 30, zero = 27;                       // bar 27 lights at 0 dB
    static int bars (float v) { return v < 1.0e-4f ? 0 : juce::jlimit (0, count, juce::roundToInt (std::floor (20.0f * std::log10 (v) * 0.5f + 0.001f)) + zero + 1); }
    float level[2] {}, peak[2] {}; std::array<int, 4> shown {};
};

/** Small button in the footer. The housing picture holds the button itself, black or lit red; this adds the character and the mouse. */
class MiniButton : public juce::Button
{
public:
    MiniButton (const juce::String& n, const juce::String& tip, int glyph, float px) : juce::Button (n)
    {
        setTitle (n); setTooltip (tip);
        sign = juce::Drawable::parseSVGPath (footerGlyphs[glyph]);
        sign.applyTransform (juce::AffineTransform::scale (px / 1000.0f));
    }
    void place (float x) { setBounds (juce::Rectangle<int> (32, 34).withCentre (juce::Point<float> (x, theme::footerY).roundToInt())); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        if (over || down) { g.setColour (down ? juce::Colours::black.withAlpha (0.3f) : juce::Colours::white.withAlpha (0.12f)); g.fillEllipse (juce::Rectangle<float> (18, 18).withCentre (c)); }
        g.setColour (theme::pointer);
        g.fillPath (sign, juce::AffineTransform::translation (c - sign.getBounds().getCentre()));
        if (hasKeyboardFocus (true)) { g.setColour (theme::neon.withAlpha (0.8f)); g.drawEllipse (juce::Rectangle<float> (29, 29).withCentre (c), 1.2f); }
    }
private:
    juce::Path sign;
};

/** Footer lever: down = the MILKSHAKE drawer is open. */
class DrawerLever : public juce::Button
{
public:
    DrawerLever() : juce::Button ("Milkshake") { setTitle ("Milk-Shake"); setTooltip ("Right: opens MILK-SHAKE, eight modulators that move the knobs for you."); }
    bool open = false;
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        const auto at = juce::Rectangle<float> (72, 84).withCentre (getLocalBounds().toFloat().getCentre());
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        // The lever lies on its side: left = closed, right = open, the way the drawer opens
        const auto& img = theme::toggle (! open);
        const float s = at.getWidth() / (float) img.getWidth();
        g.drawImageTransformed (img, juce::AffineTransform::translation (-0.5f * (float) img.getWidth(), -0.5f * (float) img.getHeight()).scaled (s).rotated (juce::MathConstants<float>::halfPi).translated (at.getCentre()));
        if (hasKeyboardFocus (true)) { g.setColour (theme::neon.withAlpha (0.8f)); g.drawEllipse (at.withSizeKeepingCentre (38, 38), 1.2f); }
    }
};

/** UNDO or REDO: a curved arrow in a box of its own, 36 x 24, at the right end of the display. Pale when there is nothing to do. */
class TurnButton : public juce::Button
{
public:
    TurnButton (bool redo, const juce::String& tip) : juce::Button (redo ? "Redo" : "Undo"), forward (redo) { setTitle (getName()); setTooltip (tip); }
    void setLit (bool b) { if (b != lit) { lit = b; repaint(); } }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        g.setColour (lit ? (over ? theme::violet : theme::bar) : theme::barDark.withAlpha (0.7f)); g.fillRect (getLocalBounds());
        const auto t = juce::AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (getLocalBounds().toFloat().getCentre());
        juce::Path arc, tip; arc.startNewSubPath (-8, 7.5f); arc.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (lit ? (over ? theme::screen : theme::neon) : theme::pinkText.withAlpha (0.42f));
        g.strokePath (arc, juce::PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
private:
    const bool forward; bool lit = false;
};

/** QUALITY on the display: a word that a click changes. WHOLE is the normal sound, CREAM what HQ was up to 1.13. */
class QualityField : public juce::Button
{
public:
    QualityField() : juce::Button ("Quality") { setTitle ("Quality"); setTooltip ("Quality. WHOLE is the normal sound. CREAM is the finest and needs more CPU. Presets leave it as it is."); }
    static const char* word (bool cream)    { return cream ? "CREAM" : "WHOLE"; }
    static const char* meaning (bool cream) { return cream ? "FINEST, NEEDS MORE CPU" : "NORMAL SOUND"; }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto r = getLocalBounds().toFloat();
        if (over || hasKeyboardFocus (true)) { g.setColour (theme::barDark); g.fillRect (r); }
        g.setFont (theme::lcd (20.0f));
        g.setColour (theme::pinkText.withAlpha (0.6f)); g.drawText ("QUALITY", r.withTrimmedLeft (4), juce::Justification::centredLeft, false);
        g.setColour (theme::neon); g.drawText (word (getToggleState()), r.withTrimmedLeft (68), juce::Justification::centredLeft, false);
    }
};

/** Connects a two-state button to a host parameter, optionally inverted. */
class ButtonLink
{
public:
    ButtonLink (FilterFarmProcessor& p, const juce::String& id, juce::Button& b, bool inverted)
        : attachment (*p.apvts.getParameter (id), [&b, inverted] (float v) { b.setToggleState ((v > 0.5f) != inverted, juce::dontSendNotification); })
    {
        b.setClickingTogglesState (true);
        b.onClick = [this, &b, inverted] { attachment.setValueAsCompleteGesture (b.getToggleState() != inverted ? 1.0f : 0.0f); };
        attachment.sendInitialUpdate();
    }
private:
    juce::ParameterAttachment attachment;
};

/** Drop-down shown as text on the display. */
class Field : public juce::ComboBox
{
public:
    Field (const juce::String& caption, const juce::String& tip = {})
    {
        getProperties().set ("caption", caption.toUpperCase());
        setTitle (caption);
        setTooltip (tip);
    }
    void attach (FilterFarmProcessor& p, const juce::String& id)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id))) addItemList (c->choices, 1);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id, *this);
    }
    int idealWidth() const
    {
        int longest = 0;
        for (int i = 0; i < getNumItems(); ++i) longest = juce::jmax (longest, getItemText (i).length());
        const int cap = getProperties()["caption"].toString().length();
        return (longest + (cap > 0 ? cap + 1 : 0)) * 8 + 10;
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

/** Preset name on the display: opens the preset list instead of a menu. */
class PresetField : public Field
{
public:
    using Field::Field;
    std::function<void()> onOpen;
    void showPopup() override { hidePopup(); if (onOpen) onOpen(); }            // keyboard and accessibility
    // A normal drop-down reacts to pressing and again to releasing the button. Here that would open the list and close it again.
    void mouseDown (const juce::MouseEvent& e) override { if (isEnabled() && ! e.mods.isPopupMenu() && onOpen) onOpen(); }
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseUp (const juce::MouseEvent&) override {}
};
