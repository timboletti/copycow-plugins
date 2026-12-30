#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <DesignData.h>
#include "../Core/Pattern.h"

/*  COPYCOW device design: colours, fonts and geometry.
    The positions below must match Design/layout.json, from which the housing was rendered. */
namespace theme
{
using juce::Colour;

// Retro display
const Colour screen { 0xff08061a }, raster { 0xff3b2f78 }, violet { 0xff7a5cff }, neon { 0xff7dffe6 }, neonGlow { 0xff2df5d0 };
const Colour barDark { 0xff33205f }, bar { 0xff5b2f9c }, pink { 0xffff3d8b }, pinkText { 0xffff6ba6 }, yellow { 0xffffe45c };
// Housing
const Colour lettering { 0xffffffff }, black { 0xff111111 }, ink { 0xff14110f }, pointer { 0xfff6ecd0 }, ledGlow { 0xffff2814 };

constexpr int width = 1240, height = 902;
constexpr float footerY = 873.0f;
constexpr float startScale = 0.9f;                // size of new instances: 1116 x 736. A click on SIZE returns to it
constexpr int numLooks = 3;                       // 0 metal, 1 wood, 2 cowhide. Saved as 1, 2, 3
constexpr const char* lookNames[] = { "Metal", "Wood", "Cowhide" };
constexpr int gutter = 84;
const juce::Rectangle<int> screenArea { 40, 130, 1084, 318 }, meterArea { 1160, 130, 40, 318 }, gridArea { 50, 187, 1064, 232 }, miniArea { 882, 486, 300, 25 };

/** Name, subtitle and footer: white on paint and wood, black on leather. */
inline Colour letteringFor (int look) { return look == 2 ? black : lettering; }

inline float cellX (int i)  { return 36.0f + 89.8462f * ((float) i + 0.5f); }

inline juce::Typeface::Ptr face (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); }
inline juce::Font lcd (float px)
{
    static const auto f = face (DesignData::VT323Regular_ttf, DesignData::VT323Regular_ttfSize);
    return juce::Font (juce::FontOptions (f).withPointHeight (px));
}
inline juce::Font hand (float px)
{
    static const auto f = face (DesignData::BILLETim_ttf, DesignData::BILLETim_ttfSize);
    return juce::Font (juce::FontOptions (f).withPointHeight (px));
}
inline float textWidth (const juce::Font& f, const juce::String& t) { return juce::GlyphArrangement::getStringWidth (f, t); }

/** Black label with cream handwriting: names a plate. Same drawing as in MOO-BIUS. */
inline void drawTag (juce::Graphics& g, const juce::String& t, float x, float y)
{
    const auto f = hand (18.0f); juce::GlyphArrangement a; float at = 0;
    for (int i = 0; i < t.length(); ++i) { const juce::String c = t.substring (i, i + 1); a.addLineOfText (f, c, at, 0); at += textWidth (f, c) + 1.5f; }
    juce::Path p; a.createPath (p); const auto b = p.getBounds(); const juce::Rectangle<float> r (x, y, b.getWidth() + 22, 23);
    g.setColour (juce::Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r.translated (1, 2).expanded (1), 3);
    g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (1, 1.5f), 2);
    g.setGradientFill (juce::ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2);
    g.setColour (juce::Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
    p.applyTransform (juce::AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY()));
    g.setColour (Colour (0xfff6ecd0)); g.fillPath (p); g.strokePath (p, juce::PathStrokeType (0.5f));
}

/** The handwriting font is thin, so it gets a fine outline in its own colour. */
inline void drawHand (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float px, Colour c,
                      juce::Justification j = juce::Justification::centred, float stroke = 0.6f)
{
    const float w = textWidth (hand (px), text);
    if (w > area.getWidth()) px *= area.getWidth() / w;
    juce::GlyphArrangement ga;
    ga.addFittedText (hand (px), text, area.getX() - 40, area.getY(), area.getWidth() + (j.testFlags (juce::Justification::left) ? 200.0f : 80.0f), area.getHeight(), j, 1, 1.0f);
    juce::Path p;
    ga.createPath (p);
    if (j.testFlags (juce::Justification::left)) p.applyTransform (juce::AffineTransform::translation (40, 0));
    if (j.testFlags (juce::Justification::right)) p.applyTransform (juce::AffineTransform::translation (-40, 0));
    g.setColour (c);
    g.fillPath (p);
    g.strokePath (p, juce::PathStrokeType (stroke));
}

/** Handwriting placed by what is really visible: `x` is the left (or right) edge, `y` the middle of the word. */
inline void drawHandAt (juce::Graphics& g, const juce::String& text, float x, float y, float px, Colour c, bool right = false, float stroke = 0.7f)
{
    juce::GlyphArrangement ga; ga.addLineOfText (hand (px), text, 0, 0);
    juce::Path p; ga.createPath (p);
    const auto b = p.getBounds();
    p.applyTransform (juce::AffineTransform::translation (x - (right ? b.getRight() : b.getX()), y - b.getCentreY()));
    g.setColour (c); g.fillPath (p); g.strokePath (p, juce::PathStrokeType (stroke));
}

inline Colour typeColour (int t)
{
    static const Colour c[] = { bar, Colour (0xff2c5fae), Colour (0xff1c8578), Colour (0xff9a7a22), Colour (0xff8c2f8f) };
    return c[juce::jlimit (0, 4, t)];
}
inline const char* typeName (int t)  { static const char* n[] = { "Lowpass", "Highpass", "Bandpass", "Notch", "Ladder" }; return n[juce::jlimit (0, 4, t)]; }
inline const char* typeShort (int t) { static const char* n[] = { "LP", "HP", "BP", "NOTCH", "LADDER" }; return n[juce::jlimit (0, 4, t)]; }

inline juce::String hz (float norm)
{
    const float f = fs::normToHz (norm);
    return f >= 9950 ? juce::String (juce::roundToInt (f / 1000.0f)) + "k" : f >= 1000 ? juce::String (f / 1000.0f, 1) + "k" : juce::String (juce::roundToInt (f));
}

#define FF_PICTURE(name) juce::ImageCache::getFromMemory (DesignData::name, DesignData::name##Size)
/** The three housings: paint, wood, cowhide. Everything except the housing itself is the same in all of them. */
inline const juce::Image& housing (int look)
{
    static const juce::Image i[] = { FF_PICTURE (device_jpg), FF_PICTURE (device_wood_jpg), FF_PICTURE (device_fur_jpg) };
    return i[look];
}
/** Second state of buttons (lit), LEDs (lit) and switches (lever down), feathered, same geometry as the housing. */
inline const juce::Image& states (int look = 0)
{
    static const juce::Image i[] = { FF_PICTURE (states_png), FF_PICTURE (states_wood_png), FF_PICTURE (states_fur_png) };
    return i[look];
}
inline const juce::Image& drawerHousing (int look)
{
    static const juce::Image i[] = { FF_PICTURE (drawer_jpg), FF_PICTURE (drawer_wood_jpg), FF_PICTURE (drawer_fur_jpg) };
    return i[look];
}
inline const juce::Image& drawerStates (int look = 0)
{
    static const juce::Image i[] = { FF_PICTURE (drawer_states_png), FF_PICTURE (drawer_states_wood_png), FF_PICTURE (drawer_states_fur_png) };
    return i[look];
}
/** The lever that opens MILKSHAKE, with its shadow. */
inline const juce::Image& lamp (bool on)
{
    static const juce::Image i[] = { FF_PICTURE (led_off_png), FF_PICTURE (led_on_png) };
    return i[on ? 1 : 0];
}
inline const juce::Image& toggle (bool down)
{
    static const juce::Image i[] = { FF_PICTURE (toggle_up_png), FF_PICTURE (toggle_down_png) };
    return i[down ? 1 : 0];
}
#undef FF_PICTURE

/** Heavitas lettering, stored as an outline, with a soft shadow. */
inline void drawTitle (juce::Graphics& g, const char* svg, int size, juce::Rectangle<float> area, Colour colour)
{
    auto title = juce::Drawable::createFromImageData (svg, (size_t) size);
    if (title == nullptr) return;
    const auto place = juce::RectanglePlacement (juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid);
    if (colour == lettering)
    {
        auto shadow = title->createCopy();
        shadow->replaceColour (lettering, juce::Colours::black);
        shadow->drawWithin (g, area.translated (1.8f, 2.2f), place, 0.35f);
    }
    title->replaceColour (lettering, colour);
    title->drawWithin (g, area, place, 1.0f);
}

/** COPYCOW with the cow's head on the metal plaque: black print with a light lower edge, so it looks engraved. */
inline void drawPlaque (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto print = juce::Drawable::createFromImageData (DesignData::badge_svg, DesignData::badge_svgSize);
    if (print == nullptr) return;
    auto edge = print->createCopy();
    edge->replaceColour (juce::Colour (0xff111111), juce::Colours::white);
    edge->drawWithin (g, area.translated (0, 1), juce::RectanglePlacement::centred, 0.55f);
    print->drawWithin (g, area, juce::RectanglePlacement::centred, 1.0f);
}

/** Blends the second state of one part over the housing. `area` is in window units. */
inline void drawState (juce::Graphics& g, juce::Rectangle<int> area, juce::Point<int> target, float amount, const juce::Image& img = states())
{
    if (amount <= 0.004f) return;
    constexpr float s = 2.0f;                                     // all pictures are twice the size of the window
    const auto src = (area.toFloat() * s).getSmallestIntegerContainer();
    g.setOpacity (juce::jmin (1.0f, amount));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (img, target.x, target.y, area.getWidth(), area.getHeight(), src.getX(), src.getY(), src.getWidth(), src.getHeight());
    g.setOpacity (1.0f);
}
inline void drawGlow (juce::Graphics& g, juce::Point<float> c, float r, float amount)
{
    if (amount <= 0.004f) return;
    juce::ColourGradient grad (ledGlow.withAlpha (0.42f * amount), c, ledGlow.withAlpha (0.0f), c.translated (r, 0), true);
    grad.addColour (0.45, ledGlow.withAlpha (0.16f * amount));
    g.setGradientFill (grad);
    g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c));
}
/** Holds the housings of all looks and shows one of them. */
class LookSwitcher
{
public:
    void add (juce::Component& c) { layer.push_back (&c); c.setVisible (layer.size() == 1); }
    void show (int look) { for (int i = 0; i < (int) layer.size(); ++i) layer[(size_t) i]->setVisible (i == look); }
private:
    std::vector<juce::Component*> layer;
};
} // namespace theme

/** Menus, display fields and text entry in the look of the retro screen. */
class FilterFarmLook : public juce::LookAndFeel_V4
{
public:
    FilterFarmLook()
    {
        using namespace juce;
        const auto clear = Colours::transparentBlack;
        setColour (ResizableWindow::backgroundColourId, theme::screen);
        setColour (Label::textColourId, theme::neon);
        setColour (ComboBox::textColourId, theme::neon);
        setColour (ComboBox::backgroundColourId, clear);
        setColour (ComboBox::outlineColourId, clear);
        setColour (TextButton::buttonColourId, clear);
        setColour (TextButton::textColourOffId, theme::pinkText);
        setColour (TextButton::textColourOnId, theme::screen);
        setColour (PopupMenu::backgroundColourId, theme::screen);
        setColour (PopupMenu::textColourId, theme::neon);
        setColour (PopupMenu::headerTextColourId, theme::pinkText);
        setColour (PopupMenu::highlightedBackgroundColourId, theme::bar);
        setColour (PopupMenu::highlightedTextColourId, Colours::white);
        setColour (TextEditor::backgroundColourId, theme::barDark);
        setColour (TextEditor::textColourId, theme::neon);
        setColour (TextEditor::highlightColourId, theme::pink.withAlpha (0.5f));
        setColour (TextEditor::outlineColourId, theme::pink);
        setColour (TextEditor::focusedOutlineColourId, theme::pink);
        setColour (CaretComponent::caretColourId, theme::yellow);
        setColour (TooltipWindow::backgroundColourId, theme::screen);
        setColour (TooltipWindow::textColourId, theme::neon);
        setColour (TooltipWindow::outlineColourId, theme::violet);
    }

    static constexpr float textSize = 20.0f;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return theme::lcd (textSize); }
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox& box, juce::Label& label) override
    {
        const auto o = juce::LookAndFeel_V4::getOptionsForComboBoxPopupMenu (box, label);
        return box.getNumItems() > 16 ? o.withMinimumNumColumns (3) : o;               // the step lengths
    }
    juce::Font getPopupMenuFont() override { return theme::lcd (20.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return theme::lcd (textSize); }

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (theme::screen);
        g.setColour (theme::violet);
        g.drawRect (0, 0, w, h, 1);
    }
    juce::Rectangle<int> getTooltipBounds (const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent) override
    {
        const auto r = tooltipLayout (tip).second;
        return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - r.x - 16 : pos.x + 20, pos.y > parent.getCentreY() ? pos.y - r.y - 8 : pos.y + 18, r.x, r.y).constrainedWithin (parent);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& tip, int w, int h) override
    {
        g.fillAll (theme::screen);
        g.setColour (theme::violet); g.drawRect (0, 0, w, h, 1);
        tooltipLayout (tip).first.draw (g, juce::Rectangle<int> (w, h).reduced (8, 6).toFloat());
    }

    /** Display field: pink name, cyan value. The name is stored in the box's "caption" property. */
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<int> (w, h).toFloat();
        if (box.isMouseOver (true) || box.hasKeyboardFocus (true)) { g.setColour (theme::barDark); g.fillRect (r); }
        g.setFont (theme::lcd (textSize));
        g.setColour (theme::pinkText);
        g.drawText (box.getProperties()["caption"].toString(), r.withTrimmedLeft (4), juce::Justification::centredLeft, false);
    }
    /** Hint in an empty field, behind the caption like any other value. */
    void drawComboBoxTextWhenNothingSelected (juce::Graphics& g, juce::ComboBox& box, juce::Label& label) override
    {
        g.setColour (theme::neon.withAlpha (0.5f));
        g.setFont (getComboBoxFont (box));
        g.drawText (box.getTextWhenNothingSelected(), label.getBounds(), juce::Justification::centredLeft, true);
    }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& l) override
    {
        const auto cap = box.getProperties()["caption"].toString();
        const int x = 4 + (cap.isEmpty() ? 0 : juce::roundToInt (theme::textWidth (theme::lcd (textSize), cap + " ")));
        l.setBounds (x, 0, box.getWidth() - x, box.getHeight());
        l.setBorderSize ({ 0, 0, 0, 0 });
        l.setFont (getComboBoxFont (box));
        l.setMinimumHorizontalScale (0.75f);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (0.5f, 2.5f);
        if (b.getToggleState()) { g.setColour (theme::neon); g.fillRect (r); }
        else if (over || down || b.hasKeyboardFocus (true)) { g.setColour (down ? theme::bar : theme::barDark); g.fillRect (r); }
        g.setColour (b.getToggleState() ? theme::neon : theme::bar);
        g.drawRect (r, 1.0f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setFont (theme::lcd (textSize));
        g.setColour (b.findColour (b.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.35f));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
    }

private:
    static std::pair<juce::TextLayout, juce::Point<int>> tooltipLayout (const juce::String& tip)
    {
        juce::AttributedString s; s.append (tip, theme::lcd (18.0f), theme::neon); s.setWordWrap (juce::AttributedString::byWord);
        juce::TextLayout l; l.createLayout (s, 340.0f);
        return { l, { juce::roundToInt (std::ceil (l.getWidth())) + 18, juce::roundToInt (std::ceil (l.getHeight())) + 12 } };
    }
};
