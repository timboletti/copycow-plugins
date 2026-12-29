#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace colours
{
inline const juce::Colour bg { 0xff131211 }, display { 0xff08061a }, grid { 0xff3b2f78 }, zero { 0xff7a5cff }, violet { 0xff9d86ff },
    curve { 0xff7dffe6 }, curveGlow { 0xff2df5d0 }, bar { 0xff4a2682 }, active { 0xffff3d8b }, dot { 0xffffe45c },
    name { 0xffff6ba6 }, value { 0xff7dffe6 }, tip { 0xff7ffbe0 }, pointer { 0xfff6ecd0 };
}

class CopycowLook final : public juce::LookAndFeel_V4
{
public:
    CopycowLook();
    static juce::Font font (float height); // VT323

    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int> parent) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int width, int height) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override {}
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getPopupMenuFont() override { return font (20.0f); }
    juce::Font getLabelFont (juce::Label&) override { return font (19.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (19.0f); }
    juce::Font getAlertWindowTitleFont() override { return font (26.0f); }
    juce::Font getAlertWindowMessageFont() override { return font (19.0f); }
    juce::Font getAlertWindowFont() override { return font (19.0f); }
};
