#include "DeviceParts.h"

static constexpr float knobAngle = juce::MathConstants<float>::pi * 0.75f; // 135 degrees each way

void LitPart::paint (juce::Graphics& g, juce::Rectangle<int> area) const
{
    if (level <= 0.0f)
        return;
    g.setOpacity (level);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (image, area.toFloat());
}

bool LitPart::fadeTo (float target, float amount)
{
    if (juce::exactlyEqual (level, target))
        return false;
    level += (target - level) * amount;
    if (std::abs (level - target) < 0.02f)
        level = target;
    return true;
}

DeviceKnob::DeviceKnob (const juce::String& title, float r)
    : juce::Slider (RotaryHorizontalVerticalDrag, NoTextBox), radius (r)
{
    setTitle (title);
    setRotaryParameters (juce::MathConstants<float>::twoPi - knobAngle, juce::MathConstants<float>::twoPi + knobAngle, true);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

ScreenText::Face::Face() : typeface (juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize)) {}

juce::Font ScreenText::font (float height)
{
    return juce::Font (juce::FontOptions (Keep()->typeface).withPointHeight (height).withFeatureDisabled (juce::FontFeatureTag { "liga" }));
}
float ScreenText::width (const juce::String& t, float height) { return juce::GlyphArrangement::getStringWidth (font (height), t); }
float ScreenText::draw (juce::Graphics& g, const juce::String& text, float x, float y, float height, juce::Colour colour, Align align)
{
    const auto f = font (height);
    const float w = width (text, height);
    x -= align == right ? w : align == centre ? w * 0.5f : 0.0f;
    if (! g.clipRegionIntersects (juce::Rectangle<float> (x - 4, y - height, w + 8, 2 * height).getSmallestIntegerContainer()))
        return x + w;
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (f, text, x, y + (f.getAscent() - f.getDescent()) * 0.5f);
    juce::Path path;
    glyphs.createPath (path);
    g.setColour (colour.withMultipliedAlpha (0.12f));
    g.strokePath (path, juce::PathStrokeType (3.5f));
    g.setColour (colour);
    g.fillPath (path);
    return x + w;
}

void DeviceKnob::showModulated (float position)
{
    const float v = position < 0 ? -1.0f : juce::jlimit (0.0f, 1.0f, position);
    if (std::abs (v - modulated) < 0.004f)
        return;
    modulated = v;
    repaint();
}

void DeviceKnob::paint (juce::Graphics& g)
{
    const auto position = (float) valueToProportionOfLength (getValue());
    if (modulated >= 0.0f && std::abs (modulated - position) > 0.004f)
    {
        const auto angle = [] (float v) { return -knobAngle + 2.0f * knobAngle * v; };
        const auto centre = getLocalBounds().toFloat().getCentre();
        const float r = 0.98f * radius;
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, r, r, 0, angle (position), angle (modulated), true);
        const juce::PathStrokeType round (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (juce::Colour (0x402df5d0));
        g.strokePath (arc, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xff2df5d0));
        g.strokePath (arc, round);
        const auto tip = centre.getPointOnCircumference (r, angle (modulated));
        g.setColour (juce::Colour (0xffe8fffa));
        g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre (tip));
    }
    if (arrowOn)
        copycow::ArrowKeys::glowRing (g, getLocalBounds().toFloat().getCentre(), radius);
    const float width = juce::jmax (3.6f, 0.12f * radius);
    juce::Path p;
    p.addRoundedRectangle (-width / 2, -0.64f * radius, width, 0.35f * radius, width / 2);
    p.applyTransform (juce::AffineTransform::rotation (-knobAngle + 2.0f * knobAngle * position)
                                            .translated (getLocalBounds().toFloat().getCentre()));
    if (arrowOn)
        return copycow::ArrowKeys::glow (g, p, width);
    g.setColour (juce::Colour (0xfff6ecd0));
    g.fillPath (p);
}

void DeviceKnob::arrow (int direction, bool fine)
{
    const juce::ScopedValueSetter<bool> now (byArrow, true, false);
    if (parameter == nullptr)
        setValue (getValue() + direction, juce::sendNotificationSync);
    else
        parameter->setValueNotifyingHost (nextValue ? nextValue (direction, fine) : copycow::ArrowKeys::next (*parameter, direction, fine));
}

bool DeviceKnob::hitTest (int x, int y)
{
    return (float) getLocalBounds().getCentre().getDistanceFrom ({ x, y }) <= radius + 2.0f;
}

DeviceButton::DeviceButton (const juce::String& title, const void* data, int size, juce::Rectangle<float> hitArea)
    : juce::Button (title), lit (data, size), area (hitArea)
{
    setTitle (title);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void DeviceButton::paintButton (juce::Graphics& g, bool, bool) { lit.paint (g, getLocalBounds()); }

bool DeviceButton::hitTest (int x, int y)
{
    return area.contains (juce::Point<int> (x, y).toFloat() - getLocalBounds().toFloat().getCentre());
}

void DeviceButton::update (bool jump)
{
    const bool on = isToggleable() ? getToggleState() : isDown();
    if (lit.fadeTo (on ? 1.0f : 0.0f, jump || on || isToggleable() ? 1.0f : 0.2f))
        repaint();
}
