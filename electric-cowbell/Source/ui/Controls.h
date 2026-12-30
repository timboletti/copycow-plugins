#pragma once
#include "../PluginProcessor.h"
#include "PanelLayout.h"
#include "Theme.h"
#include "../arrowkeys.h"

struct UiContext
{
    ZapProcessor& proc;
    std::function<void (int)> onTouch;      // a control was moved or pointed at: the screen shows its value
    std::function<void (int)> onTypeValue;  // double-click: type a value on the screen
    std::function<void (int)> onMap;        // MAP: pick targets for this modulator on the instrument, -1 or the same again: stop
    int mapping = -1;                       // the modulator that is picking
};

// A parameter control. On the plate: knob, mode switch with a nose or toggle switch from the rendered panel. On the screen: a value field.
class ParamCell : public juce::Component
{
public:
    ParamCell (UiContext&, int paramIndex, const panel::Item*, juce::String fieldLabel = {}); // no item: screen field
    ~ParamCell() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void setConnected (bool);            // dims a control that has no effect at the moment
    void glide();                        // the nose turns into place, 30 times a second
    void placeOnPanel();                 // bounds from the layout table
    static float fieldWidth (int index, const juce::String& label);
    const int index;

private:
    struct Dial;
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) showMenu(); }
    void showMenu();
    UiContext& ctx; const panel::Item* const item; const juce::String label; bool connected = true;
    std::unique_ptr<Dial> dial; std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

// AMOUNT in the RANDOM strip: looks like the other knobs, but belongs to the randomizer, not to the sound.
class AmountKnob : public juce::Slider, public copycow::ArrowTarget
{
public:
    void arrow (int d, bool fine) override { setValue (getValue() + d * (fine ? 0.001 : 0.01), juce::sendNotificationSync); repaint(); }
    explicit AmountKnob (const panel::Item&);
    void paint (juce::Graphics&) override;
private:
    const panel::Item& item;
};
// The small display in the RANDOM strip: which kind of sound is rolled.
class SoundPicker : public juce::Component
{
public:
    SoundPicker();
    void set (int sound); std::function<void (int)> onChange;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
private:
    struct Button : juce::TextButton { Button() { setWantsKeyboardFocus (false); } } prev, name, next; int now = 0;
};

// Red push button. Lights up when pressed; the HIT buttons also follow their channel.
class RedButton : public juce::Button
{
public:
    explicit RedButton (const panel::Item& i) : Button (i.label), item (i) { setBounds (juce::Rectangle<float> (i.x - i.patch, i.y - i.patch, i.patch * 2, i.patch * 2).toNearestInt()); }
    void paintButton (juce::Graphics&, bool, bool) override;
    bool hitTest (int x, int y) override { return juce::Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) < item.r * 1.15f; }
    void tick (float drive = 0.0f);
    std::function<void (float)> onStrike; // 0 at the top edge, 1 at the bottom
private:
    void mouseDown (const juce::MouseEvent& e) override { if (onStrike) onStrike (juce::jlimit (0.0f, 1.0f, ((float) e.y / (float) getHeight() - 0.15f) / 0.7f)); juce::Button::mouseDown (e); }
    const panel::Item& item; float light = 0;
};

// A small lamp beside a letter of OSC MODE.
class Led : public juce::Component
{
public:
    explicit Led (const panel::Item& i) : item (i) { setInterceptsMouseClicks (false, false); const float h = i.r * 2.8f; setBounds (juce::Rectangle<float> (i.x - h, i.y - h, 2 * h, 2 * h).toNearestInt()); }
    void paint (juce::Graphics&) override;
    void tick (bool on) { const float t = on ? 1.0f : 0.0f; if (std::abs (t - light) > 0.01f) { light += (t - light) * 0.5f; if (std::abs (t - light) < 0.03f) light = t; repaint(); } }
private:
    const panel::Item& item; float light = 0;
};

// The meter at the right end of each screen: how loud its channel is, left and right.
class LevelBars : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int W = 36, H = 138;
    explicit LevelBars (int c) { setTitle ("Level " + juce::String (c + 1)); setTooltip ("How loud channel " + juce::String (c + 1) + " is, left and right. Red: too loud, turn its VOLUME down."); }
    void paint (juce::Graphics&) override;
    void push (float left, float right); // 30 times a second
private:
    static constexpr int Steps = 20; static int stepsOf (float gain) { return juce::jlimit (0, Steps, juce::roundToInt ((juce::Decibels::gainToDecibels (gain, -90.0f) + 45.0f) / 48.0f * Steps)); } // -45 to +3 dB
    float level[2] {}, held[2] {}; int shown[2] {}, top[2] {};
};

// ---- the foot line on the casing: SIZE, LOOKS and MOD. The buttons and the lever are part of the pictures.
class FootButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    FootButton (const char* glyph, float capHeight, float x, float width, const juce::String& name, const juce::String& tip);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); if (onClick) onClick(); }
    void mouseUp (const juce::MouseEvent&) override { down = false; repaint(); }
    std::function<void()> onClick;
private:
    juce::Path sign; bool down = false;
};
class FootWord : public juce::Component, public juce::SettableTooltipClient // a click on SIZE
{
public:
    FootWord() { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTitle ("Window size"); }
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;
};
class ModLever : public juce::Component, public juce::SettableTooltipClient // lies across, left: drawer closed, right: open
{
public:
    explicit ModLever (const panel::Item& i) : item (i) { setBounds (juce::Rectangle<float> (i.x - 28, i.y - 30, 56, 60).toNearestInt()); setMouseCursor (juce::MouseCursor::PointingHandCursor); setTitle ("MILK-SHAKE"); setTooltip ("MILK-SHAKE: eight modulators that move the controls."); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void set (bool o, int l) { if (open != o || look != l) { open = o; look = l; repaint(); } }
    std::function<void()> onClick;
private:
    const panel::Item& item; bool open = false; int look = 0;
};
