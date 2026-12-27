#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ducks
{
/** Farben aus dem COPYCOW-Design. */
namespace colours
{
    const juce::Colour screen { 0xff08061a }, grid { 0xff3b2f78 }, axis { 0xff7a5cff }, curve { 0xff7dffe6 }, glow { 0xff2df5d0 },
        barDark { 0xff33205f }, bar { 0xff5b2f9c }, hot { 0xffff3d8b }, point { 0xffffe45c }, name { 0xffff6ba6 },
        value { 0xff7dffe6 }, label { 0xff8f86c9 }, source { 0xff6f6a96 }, pointer { 0xfff6ecd0 };
}

/** Schrift VT323 fürs Display. Drehregler zeichnen nur den Zeiger, der Körper steckt im Gerätebild. */
class DuckLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DuckLookAndFeel();
    juce::Font font (float size) const;
    /** Kurve mit weichem Schein. */
    static void strokeGlowing (juce::Graphics&, const juce::Path&);

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override { return typeface; }
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    juce::Font getPopupMenuFont() override { return font (20.0f); }
    juce::Font getLabelFont (juce::Label&) override { return font (20.0f); }
    juce::BorderSize<int> getLabelBorderSize (juce::Label&) override { return {}; }
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;

private:
    juce::TextLayout tooltipLayout (const juce::String&) const;
    juce::Typeface::Ptr typeface;
};
}
