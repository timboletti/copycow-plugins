#pragma once
#include "../PluginProcessor.h"
#include "PanelLayout.h"
#include "Theme.h"

struct UiContext
{
    ZapProcessor& proc;
    std::function<void (int)> onTouch;      // a control was moved or pointed at: the screen shows its value
    std::function<void (int)> onGrab;       // a control was pressed: with one channel on the keys, the keys follow
    std::function<void (int)> onTypeValue;  // double-click: type a value on the screen
    std::function<void (int)> onMap;        // MAP: pick targets for this modulator on the instrument, -1 or the same again: stop
    int mapping = -1;                       // the modulator that is picking
};

// A parameter control. On the plate: knob, mode dial or toggle switch from the rendered panel. On the screen: a value field.
class ParamCell : public juce::Component
{
public:
    ParamCell (UiContext&, int paramIndex, const panel::Item*, juce::String fieldLabel = {}); // no item: screen field
    ~ParamCell() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void setConnected (bool);            // dims a control that has no effect at the moment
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
class AmountKnob : public juce::Slider
{
public:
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

class Led : public juce::Component
{
public:
    explicit Led (const panel::Item& i) : item (i) { setInterceptsMouseClicks (false, false); setBounds (juce::Rectangle<float> (i.x - i.r * 3, i.y - i.r * 3, i.r * 6, i.r * 6).toNearestInt()); }
    void set (float v) { v = juce::jlimit (0.0f, 1.0f, v); if (std::abs (v - level) > 0.01f) { level = v; repaint(); } }
    void paint (juce::Graphics&) override;
    void setLook (int l) { if (look != l) { look = l; repaint(); } }
private:
    const panel::Item& item; float level = 0; int look = 0;
};

// The channel's name on its plate. A click does the same as the small button below it.
class ChannelTag : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ChannelTag (int c) : ch (c) { setBounds (panel::BlockX[c] + 22, 378, 130, 28); setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip ("Add this channel to the selection or take it out."); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;
private:
    const int ch;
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
class ModLever : public juce::Component, public juce::SettableTooltipClient // up: drawer closed, down: open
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
