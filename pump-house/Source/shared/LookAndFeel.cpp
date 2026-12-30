#include "LookAndFeel.h"
#include <BinaryData.h>
#include "arrowkeys.h"

namespace ducks
{
using namespace juce;

DuckLookAndFeel::DuckLookAndFeel()
    : typeface (Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize))
{
    setColour (Label::textColourId, colours::value);
    setColour (Label::textWhenEditingColourId, colours::point);
    setColour (Label::outlineWhenEditingColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, colours::screen);
    setColour (TextEditor::textColourId, colours::point);
    setColour (TextEditor::outlineColourId, Colours::transparentBlack);
    setColour (TextEditor::focusedOutlineColourId, Colours::transparentBlack);
    setColour (TextEditor::highlightColourId, colours::hot.withAlpha (0.5f));
    setColour (TextEditor::highlightedTextColourId, Colours::white);
    setColour (CaretComponent::caretColourId, colours::point);
    setColour (PopupMenu::backgroundColourId, colours::screen);
    setColour (PopupMenu::textColourId, colours::value);
    setColour (PopupMenu::headerTextColourId, colours::name);
    setColour (PopupMenu::highlightedBackgroundColourId, colours::hot);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
}

Font DuckLookAndFeel::font (float size) const { return Font (FontOptions (typeface).withPointHeight (size)); }

void DuckLookAndFeel::strokeGlowing (Graphics& g, const Path& p)
{
    g.setColour (colours::glow.withAlpha (0.25f));
    g.strokePath (p, PathStrokeType (8.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (colours::curve);
    g.strokePath (p, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
}

void DuckLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto c = Rectangle<int> (x, y, w, h).toFloat().getCentre();
    const auto r = (float) jmin (w, h) * 0.5f, width = jmax (3.6f, 0.12f * r);
    const auto angle = start + pos * (end - start);
    Path p;
    p.addRoundedRectangle (-width * 0.5f, -0.64f * r - width * 0.5f, width, 0.35f * r + width, width * 0.5f);
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillPath (p, AffineTransform::rotation (angle).translated (c.x + 1.0f, c.y + 2.0f));
    p.applyTransform (AffineTransform::rotation (angle).translated (c));
    if (const auto* t = dynamic_cast<const copycow::ArrowTarget*> (&s); t != nullptr && t->arrowOn)
    {
        copycow::ArrowKeys::glowRing (g, c, r);
        copycow::ArrowKeys::glow (g, p, width);
        return;
    }
    g.setColour (s.isMouseOverOrDragging() ? Colours::white : colours::pointer);
    g.fillPath (p);
}

TextLayout DuckLookAndFeel::tooltipLayout (const String& text) const
{
    AttributedString s;
    s.append (text, font (18.0f), colours::value);
    TextLayout l;
    l.createLayout (s, 360.0f);
    return l;
}

Rectangle<int> DuckLookAndFeel::getTooltipBounds (const String& text, Point<int> pos, Rectangle<int> area)
{
    const auto l = tooltipLayout (text);
    const auto w = (int) l.getWidth() + 20, h = (int) l.getHeight() + 14;
    return Rectangle<int> (pos.x > area.getCentreX() ? pos.x - w - 12 : pos.x + 20,
                           pos.y > area.getCentreY() ? pos.y - h - 6 : pos.y + 18, w, h).constrainedWithin (area);
}

void DuckLookAndFeel::drawTooltip (Graphics& g, const String& text, int w, int h)
{
    g.fillAll (colours::screen);
    g.setColour (colours::grid);
    g.drawRect (0, 0, w, h);
    tooltipLayout (text).draw (g, Rectangle<float> (10, 7, (float) w - 20, (float) h - 14));
}
}
