#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include "arrowkeys.h"

/** A lit part of the device that fades over the unlit picture behind it. */
class LitPart
{
public:
    LitPart (const void* data, int size) : image (juce::ImageCache::getFromMemory (data, size)) {}
    void paint (juce::Graphics&, juce::Rectangle<int>) const;
    /** Returns true if it has to be redrawn. */
    bool fadeTo (float target, float amount = 0.35f);
    void set (float v)                      { level = v; }

private:
    juce::Image image;
    float level = 0.0f;
};

/** Only the pointer is drawn and turned; the light on the knob stays put. */
class DeviceKnob final : public juce::Slider, public copycow::ArrowTarget
{
public:
    DeviceKnob (const juce::String& title, float radius);
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    /** Glowing arc from the setting to where the modulators have it. Negative: none. */
    void showModulated (float position);

    // Arrow keys: a knob with a parameter moves it, any other one goes on by a step
    juce::RangedAudioParameter* parameter = nullptr;
    std::function<float (int direction, bool fine)> nextValue;      // 0..1, if it isn't just 1 %
    bool byArrow = false;                                           // while a key moves it
    void arrow (int direction, bool fine) override;
    juce::RangedAudioParameter* arrowParameter() override           { return parameter; }

private:
    float radius, modulated = -1.0f;
};

/** Red push button (lit while pressed, then fades) or switch (jumps). */
class DeviceButton final : public juce::Button
{
public:
    DeviceButton (const juce::String& title, const void* data, int size, juce::Rectangle<float> hitArea);
    void paintButton (juce::Graphics&, bool, bool) override;
    bool hitTest (int, int) override;
    void update (bool jump = false);

private:
    LitPart lit;
    juce::Rectangle<float> area;            // clickable part, relative to the centre
};

class DeviceLed final : public juce::Component
{
public:
    DeviceLed (const void* data, int size) : lit (data, size) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override { lit.paint (g, getLocalBounds()); }
    void update (float level, bool jump)    { if (lit.fadeTo (level, jump ? 1.0f : 0.35f)) repaint(); }

private:
    LitPart lit;
};

/** The display's lettering: VT323, glowing a little. */
struct ScreenText
{
    /** Keeps the typeface loaded. Components that draw text own one. */
    struct Face { Face(); juce::Typeface::Ptr typeface; };
    using Keep = juce::SharedResourcePointer<Face>;
    enum Align { left, centre, right };
    static juce::Font font (float height);
    static float width (const juce::String&, float height);
    /** y is the middle of the line. Returns the right edge. */
    static float draw (juce::Graphics&, const juce::String&, float x, float y, float height, juce::Colour, Align = left);
};

/** Small footer buttons are part of the picture; this only makes them clickable. */
class HotSpot final : public juce::Button
{
public:
    explicit HotSpot (const juce::String& title) : juce::Button (title)
    {
        setTitle (title);
        setTooltip (title);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void paintButton (juce::Graphics& g, bool, bool down) override
    {
        if (down && getWidth() == getHeight())
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillEllipse (getLocalBounds().toFloat().withSizeKeepingCentre (24.0f, 24.0f));
        }
    }
};
