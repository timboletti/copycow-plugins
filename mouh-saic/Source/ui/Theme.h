#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
// The COPYCOW family look: colours, fonts and the photographed parts of the device.
namespace theme
{
const juce::Colour screenBg { 0xff08061a }, grid { 0xff3b2f78 }, zero { 0xff7a5cff }, bar { 0xff422a7a }, barHi { 0xff5b2f9c };
const juce::Colour teal { 0xff7dffe6 }, active { 0xffff3d8b }, dot { 0xffffe45c }, name { 0xffff6ba6 }, scaleText { 0xff9682e6 };
const juce::Colour white { 0xffffffff }, black { 0xff111111 }, ink { 0xff14110f }, heading { 0xff781034 }, pointer { 0xfff6ecd0 };
juce::Font screen (float size);                                  // VT323
juce::Image picture (const char* fileName);                       // the rendered parts of the device, by resource name
juce::Path lettering (const char* svgFile);                      // Heavitas title as an outline, 1000 units per em
void title (juce::Graphics&, const char* svgFile, float x, float top, float size, juce::Colour, bool shadow = true);
// BILLE-Tim: capitals and digits only, thickened with an outline.
void hand (juce::Graphics&, const juce::String&, juce::Point<float> centre, float size, juce::Colour, float degrees = 0, float outline = 0.6f, bool leftAligned = false);
void handRight (juce::Graphics&, const juce::String&, float right, float centreY, float size, juce::Colour);

struct Look : juce::LookAndFeel_V4
{
    Look();
    juce::Font getPopupMenuFont() override { return screen (20); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return screen (20); }
    juce::Font getAlertWindowTitleFont() override { return screen (26); }
    juce::Font getAlertWindowMessageFont() override { return screen (19); }
    juce::Font getAlertWindowFont() override { return screen (20); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
};
}
