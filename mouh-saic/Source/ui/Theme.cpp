#include "Theme.h"
#include <BinaryData.h>
namespace theme
{
static juce::Typeface::Ptr face (int i)
{
    static juce::Typeface::Ptr f[2] = {
        juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize),
        juce::Typeface::createSystemTypefaceFor (BinaryData::BILLETimRegularclean_ttf, BinaryData::BILLETimRegularclean_ttfSize) };
    return f[i];
}
static juce::Font font (int i, float s) { return juce::Font (juce::FontOptions (face (i)).withPointHeight (s)); }
juce::Font screen (float s) { return font (0, s); }
static const char* resource (const char* file, int& size)
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i) if (juce::String (BinaryData::originalFilenames[i]) == file) return BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
    jassertfalse; size = 0; return nullptr;
}
juce::Image picture (const char* file) { int n = 0; const auto* d = resource (file, n); return d != nullptr ? juce::ImageCache::getFromMemory (d, n) : juce::Image(); }
juce::Path lettering (const char* file)
{
    int n = 0; const auto* d = resource (file, n); if (d == nullptr) return {};
    const auto x = juce::parseXML (juce::String::fromUTF8 (d, n)); if (x == nullptr) return {};
    const auto* p = x->getChildByName ("path"); return p != nullptr ? juce::Drawable::parseSVGPath (p->getStringAttribute ("d")) : juce::Path();
}
static juce::Path outline (int i, const juce::String& t, float size)
{
    juce::GlyphArrangement a; a.addLineOfText (font (i, size), t, 0, 0); juce::Path p; a.createPath (p); return p;
}
void title (juce::Graphics& g, const char* file, float x, float top, float size, juce::Colour colour, bool shadow)
{
    auto p = lettering (file); const auto b = p.getBounds(); p.applyTransform (juce::AffineTransform::translation (-b.getX(), -b.getY()).scaled (size / 1000.0f).translated (x, top));
    if (shadow) { g.setColour (juce::Colours::black.withAlpha (0.28f)); g.fillPath (p, juce::AffineTransform::translation (1, 1.5f)); }
    g.setColour (colour); g.fillPath (p);
}
void hand (juce::Graphics& g, const juce::String& t, juce::Point<float> c, float size, juce::Colour col, float deg, float line, bool left)
{
    auto p = outline (1, t.toUpperCase(), size); if (p.isEmpty()) return;
    const auto b = p.getBounds();
    // Centre on the letters, not on the box: the hand-drawn glyphs have uneven heights.
    p.applyTransform (juce::AffineTransform::translation (left ? c.x - b.getX() : c.x - b.getCentreX(), c.y - b.getCentreY()).rotated (juce::degreesToRadians (deg), c.x, c.y));
    g.setColour (col); g.fillPath (p); g.strokePath (p, juce::PathStrokeType (line, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void handRight (juce::Graphics& g, const juce::String& t, float right, float cy, float size, juce::Colour col) { hand (g, t, { right - outline (1, t, size).getBounds().getWidth() / 2, cy }, size, col, 0, 0.5f); }

Look::Look()
{
    setDefaultSansSerifTypeface (face (0));
    using juce::PopupMenu; using juce::AlertWindow; using juce::TextEditor; using juce::Label;
    setColour (PopupMenu::backgroundColourId, screenBg); setColour (PopupMenu::textColourId, teal); setColour (PopupMenu::headerTextColourId, name);
    setColour (PopupMenu::highlightedBackgroundColourId, active); setColour (PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (AlertWindow::backgroundColourId, screenBg); setColour (AlertWindow::textColourId, teal); setColour (AlertWindow::outlineColourId, zero);
    setColour (TextEditor::backgroundColourId, juce::Colour (0xff140f33)); setColour (TextEditor::textColourId, teal); setColour (TextEditor::outlineColourId, grid); setColour (TextEditor::focusedOutlineColourId, active);
    setColour (TextEditor::highlightColourId, active); setColour (TextEditor::highlightedTextColourId, juce::Colours::white); setColour (juce::CaretComponent::caretColourId, dot);
    setColour (Label::textColourId, teal); setColour (Label::textWhenEditingColourId, teal); setColour (Label::backgroundWhenEditingColourId, juce::Colour (0xff140f33)); setColour (Label::outlineWhenEditingColourId, active);
    setColour (juce::TextButton::textColourOffId, teal); setColour (juce::TextButton::textColourOnId, teal);
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1); g.setColour (down ? active : over ? barHi : bar); g.fillRect (r); g.setColour (zero); g.drawRect (r, 1.0f);
}
static juce::TextLayout tipLayout (const juce::String& t, float w) { juce::AttributedString s; s.append (t, screen (18), teal); juce::TextLayout l; l.createLayout (s, w); return l; }
juce::Rectangle<int> Look::getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> area)
{
    const auto l = tipLayout (t, 310); const int w = (int) std::ceil (l.getWidth()) + 20, h = (int) std::ceil (l.getHeight()) + 14;
    return juce::Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area);
}
void Look::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.fillAll (screenBg); g.setColour (zero); g.drawRect (0, 0, w, h, 1); tipLayout (t, (float) w - 20).draw (g, juce::Rectangle<float> (10, 6, (float) w - 20, (float) h - 10));
}
}
