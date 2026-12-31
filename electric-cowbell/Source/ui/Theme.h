// The COPYCOW look: assets, colours, handwriting, screen font.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace theme
{
const juce::Colour label { 0xfff4efe2 }, sand { 0xffc9c2b0 }, pointer { 0xfff6ecd0 }; // on the plates, names of the plates, signs on the small buttons
const juce::Colour screenBg { 0xff08080a }, grid { 0xff34363e }, zero { 0xff555862 }, curve { 0xfff2f3f6 }, curveGlow { 0xffff7a10 }; // one accent colour, everything else white and cool grey
const juce::Colour barDark { 0xff24252b }, bar { 0xff3a3c45 }, hot { 0xffff7a10 }, dot { 0xffff7a10 }, name { 0xff9a9ca6 };

const juce::Colour ink { 0xfff2f3f6 }; // writing on the casing, the name itself is orange

struct Assets
{
    Assets();
    enum Picture { Panel, DrawerOff, DrawerOn };
    const juce::Image& casing (Picture, int look); // 0 metal, 1 wood, 2 fur and leather; decoded when first shown
    juce::Image parts; juce::Typeface::Ptr hand, screen; std::unique_ptr<juce::Drawable> badge, badgeEdge, title, milkTitle; juce::Image percent, nose[2];
private:
    juce::Image pictures[3][3];
};
Assets& assets();
juce::Font screenFont (float size);
float textWidth (const juce::Font&, const juce::String&);
// Tim's handwriting has no punctuation: a slash is drawn as a stroke
void handText (juce::Graphics&, const juce::String&, float x, float y, float size, juce::Colour, juce::Justification = juce::Justification::centred);
float handWidth (const juce::String&, float size);
void drawPart (juce::Graphics&, const int (&atlas)[4], juce::Rectangle<float> dest, float alpha = 1.0f);
struct Fade { int from = 0, to = 0; float mix = 1; int look() const { return mix > 0.5f ? to : from; } }; // from one look to the other
void drawCasing (juce::Graphics&, Assets::Picture, const Fade&, juce::Rectangle<float>);
void plateSign (juce::Graphics&, const juce::String&, float x, float y); // the small black sign at the top left of a plate, the same on every COPYCOW device
void inkText (juce::Graphics&, const juce::String&, float rightX, float y, float size, juce::Colour);
void drawTitle (juce::Graphics&, const juce::Drawable&, juce::Rectangle<float>, juce::RectanglePlacement, juce::Colour); // handwriting, right-aligned, centred on what is visible

struct Look : juce::LookAndFeel_V4 // everything that lives on the screen, plus menus and dialogs
{
    Look();
    juce::Font getPopupMenuFont() override { return screenFont (20); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return screenFont (17); }
    juce::Font getAlertWindowTitleFont() override { return screenFont (26); }
    juce::Font getAlertWindowMessageFont() override { return screenFont (20); }
    juce::Font getAlertWindowFont() override { return screenFont (20); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return screenFont (17); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
};
}
