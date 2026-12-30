#include "Hardware.h"
#include "BinaryData.h"
using namespace juce;

namespace hw
{
const layout::Control& control (const char* id) { for (auto& c : layout::controls) if (StringRef (c.id) == StringRef (id)) return c; jassertfalse; return layout::controls[0]; }
const layout::Sprite& sprite (const String& id) { for (auto& s : layout::sprites) if (id == s.id) return s; jassertfalse; return layout::sprites[0]; }
Image atlas() { return ImageCache::getFromMemory (BinaryData::zustaende_png, BinaryData::zustaende_pngSize); }

static void drawSprite (Graphics& g, const layout::Sprite& s, Point<float> at, float alpha)
{
    const auto img = atlas(); constexpr int k = layout::spriteScale;
    g.setOpacity (alpha);
    g.drawImageTransformed (img.getClippedImage ({ s.atlasX, 0, roundToInt (s.w * k), roundToInt (s.h * k) }), AffineTransform::scale (1.0f / k).translated (at));
}
static void drawGlow (Graphics& g, Point<float> c, float r, float alpha)
{
    if (alpha <= 0.01f) return;
    const Colour red (255, 40, 20);
    ColourGradient grad (red.withAlpha (.55f * alpha), c.x, c.y, red.withAlpha (0.0f), c.x + r, c.y, true);
    grad.addColour (.5, red.withAlpha (.38f * alpha)); grad.addColour (.75, red.withAlpha (.12f * alpha));
    g.setGradientFill (grad); g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (c));
}

float arrowValue (const RangedAudioParameter& p, int d, bool fine)
{
    const auto& id = p.paramID; const float one = id == pitchfork::id::range ? 1.0f / 96 : id == pitchfork::id::formant ? 1.0f / 24 : id == pitchfork::id::seed ? 1.0f / 9998 : .01f;
    return copycow::ArrowKeys::next (p, d, fine && id != pitchfork::id::range && id != pitchfork::id::seed, one);   // die beiden kennen nur ganze Werte
}

//==============================================================================
Knob::Knob (APVTS& s, const char* pid, const char* lid, const String& tip) : Knob (s, pid, { control (lid).x, control (lid).y }, control (lid).r, tip) {}
Knob::Knob (APVTS& s, const String& pid, Point<float> centre, float r, const String& tip) : Slider (RotaryHorizontalVerticalDrag, NoTextBox), param (*s.getParameter (pid)), radius (r)
{
    setComponentID (pid); setTooltip (tip); setTitle (s.getParameter (pid)->getName (64));
    setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    setBounds (Rectangle<float> (2 * radius + 4, 2 * radius + 4).withCentre (centre).toNearestInt());
    att = std::make_unique<APVTS::SliderAttachment> (s, pid, *this);
}
bool Knob::hitTest (int x, int y) { return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) <= radius + 2; }
void Knob::paint (Graphics& g)
{
    // Mittelpunkt aus dem Layout, damit das Runden der Komponente den Zeiger nicht verschiebt
    const auto c = getLocalBounds().toFloat().getCentre(); const float w = jmax (3.6f, .12f * radius), angle = MathConstants<float>::pi * (-.75f + 1.5f * jlimit (0.0f, 1.0f, (float) valueToProportionOfLength (getValue()) + extra));
    Path p; p.addRoundedRectangle (-.5f * w, -.64f * radius - .5f * w, w, .35f * radius + w, .5f * w);
    const float a = isEnabled() ? 1.0f : .35f; const auto t = AffineTransform::rotation (angle);
    if (arrowOn) { copycow::ArrowKeys::glowRing (g, c, radius); p.applyTransform (t.translated (c)); copycow::ArrowKeys::glow (g, p, w); return; }
    g.setColour (Colours::black.withAlpha (.5f * a)); g.fillPath (p, t.translated (c.x + 1.2f, c.y + 1.4f));
    g.setColour (colours::pointer.withMultipliedAlpha (a)); g.fillPath (p, t.translated (c));
}

//==============================================================================
Toggle::Toggle (APVTS& s, const char* pid, float upValue, const String& tip)
    : Button (pid), param (*s.getParameter (pid)), up (upValue), spr (sprite (pid)),
      att (param, [this] (float v) { isUp = std::abs (param.convertTo0to1 (v) - up) < .5f; repaint(); })
{
    setComponentID (pid); setTooltip (tip); setTitle (param.getName (64)); setBounds (Rectangle<float> (spr.x, spr.y, spr.w, spr.h).toNearestInt()); att.sendInitialUpdate();
}
void Toggle::clicked() { att.setValueAsCompleteGesture (param.convertFrom0to1 (isUp ? 1.0f - up : up)); }
void Toggle::paintButton (Graphics& g, bool, bool) { if (! isUp) drawSprite (g, spr, Point<float> (spr.x, spr.y) - getPosition().toFloat(), 1); }

//==============================================================================
LampButton::LampButton (const char* pid, const String& tip) : Button (pid), spr (sprite (pid))
{
    setComponentID (pid); setTooltip (tip); setBounds (Rectangle<float> (spr.x, spr.y, spr.w, spr.h).expanded (spr.w * .45f).toNearestInt());
}
bool LampButton::hitTest (int x, int y) { return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) <= spr.w * .45f; }
void LampButton::setLight (float t, float speed) { const float n = std::abs (t - light) < .01f ? t : light + (t - light) * speed; if (n != light) { light = n; repaint(); } }
void LampButton::paintButton (Graphics& g, bool, bool down)
{
    const Point<float> pos = Point<float> (spr.x, spr.y) - getPosition().toFloat(), c = pos + Point<float> (spr.w, spr.h) * .5f;
    drawGlow (g, c, spr.w * .9f, light);
    Path clip; clip.addEllipse (Rectangle<float> (spr.w * .97f, spr.w * .97f).withCentre (c));
    Graphics::ScopedSaveState s (g); g.reduceClipRegion (clip);
    if (light > 0) drawSprite (g, spr, pos, light);
    if (down) { g.setColour (Colours::black.withAlpha (.18f)); g.fillEllipse (Rectangle<float> (spr.w * .56f, spr.w * .56f).withCentre (c)); }
}

//==============================================================================
Arc::Arc (const char* lid) : Arc ({ control (lid).x, control (lid).y }, control (lid).r) {}
Arc::Arc (Point<float> centre, float r) : radius (r)
{
    setInterceptsMouseClicks (false, false); setBounds (Rectangle<float> (2 * radius + 16, 2 * radius + 16).withCentre (centre).toNearestInt()); setVisible (false);
}
void Arc::set (bool show, float base, float now)
{
    if (show != isVisible()) setVisible (show);
    if (show && (std::abs (base - from) > .001f || std::abs (now - to) > .001f)) { from = base; to = now; repaint(); }
}
void Arc::paint (Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre(); const float r = radius * .98f, pi = MathConstants<float>::pi; auto angle = [pi] (float v) { return pi * (-.75f + 1.5f * v); };
    Path p; p.addCentredArc (c.x, c.y, r, r, 0, angle (jmin (from, to)), angle (jmax (from, to)), true);
    g.setColour (colours::curveGlow.withAlpha (.28f)); g.strokePath (p, PathStrokeType (7, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (colours::curveGlow); g.strokePath (p, PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded));
    const auto q = c.getPointOnCircumference (r, angle (to));
    g.setColour (colours::curve.withAlpha (.3f)); g.fillEllipse (Rectangle<float> (13, 13).withCentre (q)); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (Rectangle<float> (7, 7).withCentre (q));
}

//==============================================================================
Case::Case (std::array<Jpg, 3> j) : jpgs (j) { setBufferedToImage (true); setOpaque (true); setInterceptsMouseClicks (false, false); }
void Case::paint (Graphics& g) { g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (ImageCache::getFromMemory (jpgs[current].data, jpgs[current].size), getLocalBounds().toFloat()); }
void Case::setLook (int n) { current = (size_t) jlimit (0, 2, n - 1); repaint(); }

Badge::Badge() { setBounds (rect (layout::badge).toNearestInt()); setTooltip (String ("PITCH-FORK ") + JucePlugin_VersionString); }

FooterButton::FooterButton (const String& name, const String& tip, Rectangle<int> area) : Button (name)
{
    setBounds (area); setTitle (name); setTooltip (tip); setMouseCursor (MouseCursor::PointingHandCursor);
}
void FooterButton::paintButton (Graphics& g, bool over, bool down)
{
    if (lever != nullptr) { const auto& s = sprite (lever); drawSprite (g, s, Point<float> (s.x, s.y) - getPosition().toFloat(), 1); }
    else if (round && (over || down)) { g.setColour (down ? Colours::black.withAlpha (.35f) : Colours::white.withAlpha (.16f)); g.fillEllipse (Rectangle<float> (21, 21).withCentre (getLocalBounds().toFloat().getCentre())); }
}

//==============================================================================
Led::Led (const String& sid) : spr (sprite (sid)) { setInterceptsMouseClicks (false, false); setBounds (Rectangle<float> (spr.x, spr.y, spr.w, spr.h).expanded (7).toNearestInt()); }
void Led::paint (Graphics& g)
{
    if (light <= 0) return;
    const auto p = Point<float> (spr.x, spr.y) - getPosition().toFloat(), c = p + Point<float> (spr.w, spr.h) * .5f; drawGlow (g, c, spr.w * .95f, light);
    Path clip; clip.addEllipse (Rectangle<float> (spr.w * .9f, spr.w * .9f).withCentre (c)); g.reduceClipRegion (clip); drawSprite (g, spr, p, light);
}

void Scanlines::paint (Graphics& g)
{
    g.setColour (Colours::black.withAlpha (.32f));
    auto lines = [&g] (Rectangle<float> r) { for (float y = r.getY(); y < r.getBottom(); y += 3) g.fillRect (r.getX(), y, r.getWidth(), 1.0f); };
    if (drawer) { lines (rect (layout::shakeScreen)); return; }
    lines (rect (layout::screen)); for (auto& s : layout::strips) lines (rect (s));
}
}
