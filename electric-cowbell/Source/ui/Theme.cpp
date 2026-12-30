#include "Theme.h"
#include <BinaryData.h>
namespace theme
{
Assets::Assets()
{
    parts = juce::ImageFileFormat::loadFrom (BinaryData::parts_png, (size_t) BinaryData::parts_pngSize);
    milkTitle = juce::Drawable::createFromImageData (BinaryData::milkshake_svg, (size_t) BinaryData::milkshake_svgSize);
    hand = juce::Typeface::createSystemTypefaceFor (BinaryData::BilleTim_ttf, (size_t) BinaryData::BilleTim_ttfSize);
    screen = juce::Typeface::createSystemTypefaceFor (BinaryData::VT323_ttf, (size_t) BinaryData::VT323_ttfSize);
    title = juce::Drawable::createFromImageData (BinaryData::title_svg, (size_t) BinaryData::title_svgSize);
    badge = juce::Drawable::createFromImageData (BinaryData::badge_svg, (size_t) BinaryData::badge_svgSize); badgeEdge = badge->createCopy(); badgeEdge->replaceColour (juce::Colour (0xff111111), juce::Colours::white);
    nose[0] = juce::ImageFileFormat::loadFrom (BinaryData::nose1_jpg, (size_t) BinaryData::nose1_jpgSize); nose[1] = juce::ImageFileFormat::loadFrom (BinaryData::nose2_jpg, (size_t) BinaryData::nose2_jpgSize);
    percent = juce::ImageFileFormat::loadFrom (BinaryData::percent_png, (size_t) BinaryData::percent_pngSize);
}
const juce::Image& Assets::casing (Picture p, int look)
{
    auto& im = pictures[p][look]; if (im.isValid()) return im;
    struct Data { const char* d; int n; }; const Data data[3][3] = { { { BinaryData::panel_jpg, BinaryData::panel_jpgSize }, { BinaryData::panel_wood_jpg, BinaryData::panel_wood_jpgSize }, { BinaryData::panel_fur_jpg, BinaryData::panel_fur_jpgSize } }, { { BinaryData::milk_off_jpg, BinaryData::milk_off_jpgSize }, { BinaryData::milk_off_wood_jpg, BinaryData::milk_off_wood_jpgSize }, { BinaryData::milk_off_fur_jpg, BinaryData::milk_off_fur_jpgSize } }, { { BinaryData::milk_on_jpg, BinaryData::milk_on_jpgSize }, { BinaryData::milk_on_wood_jpg, BinaryData::milk_on_wood_jpgSize }, { BinaryData::milk_on_fur_jpg, BinaryData::milk_on_fur_jpgSize } } };
    im = juce::ImageFileFormat::loadFrom (data[p][look].d, (size_t) data[p][look].n);
    return im;
}
Assets& assets() { static juce::SharedResourcePointer<Assets> a; return *a; }
juce::Font screenFont (float s) { return juce::Font (juce::FontOptions (assets().screen).withPointHeight (s)); }
static juce::Font handFont (float s) { return juce::Font (juce::FontOptions (assets().hand).withPointHeight (s)); }
float textWidth (const juce::Font& f, const juce::String& t) { return juce::GlyphArrangement::getStringWidth (f, t); }
float handWidth (const juce::String& t, float s) { return textWidth (handFont (s), t.replace ("/", "")) + (t.containsChar ('/') ? s * 0.42f : 0.0f); }

static void inked (juce::Graphics& g, const juce::String& t, float x, float midY, float s)
{
    juce::GlyphArrangement a; a.addLineOfText (handFont (s), t, x, midY + s * 0.36f); // capitals only: centre on their height
    juce::Path p; a.createPath (p); g.fillPath (p); g.strokePath (p, juce::PathStrokeType (1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void handText (juce::Graphics& g, const juce::String& t, float x, float y, float s, juce::Colour c, juce::Justification j)
{
    g.setColour (c); const float w = handWidth (t, s); float x0 = j.testFlags (juce::Justification::left) ? x : x - w * 0.5f;
    if (! t.containsChar ('/')) { inked (g, t, x0, y, s); return; }
    const auto a = t.upToFirstOccurrenceOf ("/", false, false), b = t.fromFirstOccurrenceOf ("/", false, false); const float wa = textWidth (handFont (s), a), gap = s * 0.42f;
    inked (g, a, x0, y, s); g.drawLine (x0 + wa + gap * 0.2f, y + s * 0.36f, x0 + wa + gap * 0.8f, y - s * 0.40f, 1.7f); inked (g, b, x0 + wa + gap, y, s);
}
void drawPart (juce::Graphics& g, const int (&a)[4], juce::Rectangle<float> d, float alpha)
{
    if (a[2] <= 0 || alpha < 0.004f) return;
    juce::Graphics::ScopedSaveState s (g); g.setOpacity (juce::jmin (1.0f, alpha)); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (assets().parts.getClippedImage ({ a[0], a[1], a[2], a[3] }), juce::AffineTransform::scale (d.getWidth() / (float) a[2], d.getHeight() / (float) a[3]).translated (d.getX(), d.getY()));
}
void drawCasing (juce::Graphics& g, Assets::Picture p, const Fade& f, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState s (g); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); if (f.mix < 1) g.drawImage (assets().casing (p, f.from), r);
    if (f.mix > 0) { g.setOpacity (f.mix); g.drawImage (assets().casing (p, f.to), r); }
}
void inkText (juce::Graphics& g, const juce::String& t, float right, float y, float s)
{
    juce::GlyphArrangement a; a.addLineOfText (handFont (s), t, 0, 0); juce::Path p; a.createPath (p); const auto b = p.getBounds(); p.applyTransform (juce::AffineTransform::translation (right - b.getRight(), y - b.getCentreY()));
    g.setColour (ink); g.fillPath (p); g.strokePath (p, juce::PathStrokeType (1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void plateSign (juce::Graphics& g, const juce::String& t, float x, float y)
{
    using juce::Colour; const auto f = handFont (18); juce::GlyphArrangement a; float at = 0; for (int i = 0; i < t.length(); ++i) { const auto c = t.substring (i, i + 1); a.addLineOfText (f, c, at, 0); at += textWidth (f, c) + 1.5f; }
    juce::Path p; a.createPath (p); const auto b = p.getBounds(); const juce::Rectangle<float> r (x, y, b.getWidth() + 22, 23);
    g.setColour (juce::Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r.translated (1, 2).expanded (1), 3); g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (1, 1.5f), 2);
    g.setGradientFill (juce::ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2); g.setColour (juce::Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
    p.applyTransform (juce::AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY())); g.setColour (pointer); g.fillPath (p); g.strokePath (p, juce::PathStrokeType (0.5f));
}
Look::Look()
{
    setDefaultSansSerifTypeface (assets().screen);
    setColour (juce::PopupMenu::backgroundColourId, screenBg); setColour (juce::PopupMenu::textColourId, curve); setColour (juce::PopupMenu::headerTextColourId, name);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, hot); setColour (juce::PopupMenu::highlightedTextColourId, screenBg);
    setColour (juce::AlertWindow::backgroundColourId, screenBg); setColour (juce::AlertWindow::textColourId, curve); setColour (juce::AlertWindow::outlineColourId, bar);
    setColour (juce::TextEditor::backgroundColourId, barDark); setColour (juce::TextEditor::textColourId, curve); setColour (juce::TextEditor::outlineColourId, bar); setColour (juce::TextEditor::focusedOutlineColourId, hot);
    setColour (juce::TextEditor::highlightColourId, hot); setColour (juce::TextEditor::highlightedTextColourId, screenBg); setColour (juce::CaretComponent::caretColourId, dot);
    setColour (juce::ComboBox::textColourId, curve); setColour (juce::Label::textColourId, curve);
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f); const bool on = b.getToggleState(); const float a = b.isEnabled() ? 1.0f : 0.4f;
    g.setColour ((on ? hot : down ? bar.brighter (0.4f) : over ? bar : barDark).withMultipliedAlpha (a)); g.fillRect (r);
    g.setColour ((on ? hot : bar).withMultipliedAlpha (a)); g.drawRect (r, 1.0f);
}
void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour ((b.getToggleState() ? screenBg : curve).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f)); g.setFont (screenFont (b.getHeight() > 30 ? 20.0f : 17.0f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), juce::Justification::centred, 1, 0.7f);
}
void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    const juce::Rectangle<float> r (0.5f, 0.5f, (float) w - 1, (float) h - 1); g.setColour (b.isMouseOver (true) ? bar : barDark); g.fillRect (r); g.setColour (bar); g.drawRect (r, 1.0f);
    juce::Path p; const float x = (float) w - 13, y = (float) h * 0.5f; p.addTriangle (x - 5, y - 3, x + 5, y - 3, x, y + 4); g.setColour (curve); g.fillPath (p);
}
void Look::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (4, 0, b.getWidth() - 24, b.getHeight()); l.setFont (getComboBoxFont (b)); l.setJustificationType (juce::Justification::centred); }
void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cy = (float) y + (float) h * 0.5f; g.setColour (barDark); g.fillRect ((float) x, cy - 4, (float) w, 8.0f); g.setColour (curve); g.fillRect ((float) x, cy - 4, pos - (float) x, 8.0f); g.setColour (dot); g.fillRect (pos - 4, cy - 8, 8.0f, 16.0f);
}
static juce::TextLayout tipLayout (const juce::String& t, float w) { juce::AttributedString s; s.setJustification (juce::Justification::topLeft); s.append (t, screenFont (18), curve); juce::TextLayout l; l.createLayout (s, w); return l; }
juce::Rectangle<int> Look::getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> area)
{
    const auto l = tipLayout (t, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12;
    return juce::Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area);
}
void Look::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) { g.fillAll (screenBg); g.setColour (curve); g.drawRect (0, 0, w, h, 1); tipLayout (t, (float) w - 18).draw (g, juce::Rectangle<float> (9, 5, (float) w - 18, (float) h - 8)); }
}
