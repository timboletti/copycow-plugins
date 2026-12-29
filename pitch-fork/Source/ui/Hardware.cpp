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

//==============================================================================
Knob::Knob (APVTS& s, const char* pid, const char* lid, const String& tip) : Knob (s, pid, { control (lid).x, control (lid).y }, control (lid).r, tip) {}
Knob::Knob (APVTS& s, const String& pid, Point<float> centre, float r, const String& tip) : Slider (RotaryHorizontalVerticalDrag, NoTextBox), radius (r)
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
    const auto c = getLocalBounds().toFloat().getCentre(); const float w = jmax (3.6f, .12f * radius), angle = MathConstants<float>::pi * (-.75f + 1.5f * (float) valueToProportionOfLength (getValue()));
    Path p; p.addRoundedRectangle (-.5f * w, -.64f * radius - .5f * w, w, .35f * radius + w, .5f * w);
    const float a = isEnabled() ? 1.0f : .35f; const auto t = AffineTransform::rotation (angle);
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

//==============================================================================
Leds::Leds()
{
    const auto &a = sprite ("led0"), &b = sprite ("led7"); setInterceptsMouseClicks (false, false);
    setBounds (Rectangle<float> (a.x, a.y, b.x + b.w - a.x, a.h).expanded (10).toNearestInt()); origin = getPosition().toFloat();
}
void Leds::setLevel (float amount)
{
    bool changed = false;
    for (size_t i = 0; i < light.size(); ++i) { const float t = jlimit (0.0f, 1.0f, amount * 8 - (float) i), n = std::abs (t - light[i]) < .02f ? t : light[i] + (t - light[i]) * (t > light[i] ? .7f : .3f); changed = changed || n != light[i]; light[i] = n; }
    if (changed) repaint();
}
void Leds::paint (Graphics& g)
{
    for (size_t i = 0; i < light.size(); ++i)
        if (light[i] > 0) { const auto& s = sprite ("led" + String ((int) i)); const auto p = Point<float> (s.x, s.y) - origin; const auto c = p + Point<float> (s.w, s.h) * .5f; drawGlow (g, c, 15, light[i]);
            Path clip; clip.addEllipse (Rectangle<float> (16, 16).withCentre (c)); Graphics::ScopedSaveState state (g); g.reduceClipRegion (clip); drawSprite (g, s, p, light[i]); }
}

//==============================================================================
Value::Value (APVTS& s, const char* pid, const char* lid) : param (*s.getParameter (pid)), att (param, [this] (float) { repaint(); })
{
    setComponentID (pid);
    const auto& c = control (lid); const bool quality = String (pid) == pitchfork::id::quality; // laengster Text (HIGH QUALITY) braucht Platz nach links
    setBounds (Rectangle<float> (quality ? 94.0f : c.valueW - 2, 18).withCentre ({ c.valueX - (quality ? 8.0f : 0.0f), c.valueY }).toNearestInt());
    setMouseCursor (MouseCursor::PointingHandCursor); setTitle (param.getName (64) + " value");
    setTooltip (dynamic_cast<AudioParameterChoice*> (&param) != nullptr ? "Click to choose from a list" : dynamic_cast<AudioParameterBool*> (&param) != nullptr ? "Click to switch" : "Click to type a value");
}
String Value::text() const
{
    if (param.paramID == pitchfork::id::bypass) return param.getValue() > .5f ? "OFF" : "ON"; // der Taster heisst ON
    const auto t = param.getCurrentValueAsText();
    return dynamic_cast<AudioParameterChoice*> (&param) != nullptr || dynamic_cast<AudioParameterBool*> (&param) != nullptr ? t.toUpperCase() : t;
}
void Value::paint (Graphics& g)
{
    if (editor) return;
    if (hot) { g.setColour (colours::value); g.fillRect (getLocalBounds().toFloat().withSizeKeepingCentre (jmin ((float) getWidth(), (float) text().length() * 7.4f + 8), 17)); }
    g.setColour ((hot ? colours::display : isMouseOver() ? Colours::white : colours::value).withMultipliedAlpha (isEnabled() ? 1.0f : .4f));
    g.setFont (CopycowLook::font (18)); g.drawText (text(), getLocalBounds(), Justification::centred, false);
}
void Value::mouseUp (const MouseEvent& e)
{
    if (! contains (e.getPosition()) || ! isEnabled()) return;
    if (auto* c = dynamic_cast<AudioParameterChoice*> (&param))
    {
        PopupMenu m; for (int i = 0; i < c->choices.size(); ++i) m.addItem (c->choices[i], true, i == c->getIndex(), [safe = SafePointer<Value> (this), i] { if (safe) safe->att.setValueAsCompleteGesture ((float) i); });
        m.setLookAndFeel (&getLookAndFeel()); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this));
    }
    else if (dynamic_cast<AudioParameterBool*> (&param) != nullptr) att.setValueAsCompleteGesture (param.getValue() > .5f ? 0.0f : 1.0f);
    else edit();
}
void Value::edit()
{
    editor = std::make_unique<TextEditor>(); editor->setFont (CopycowLook::font (18)); editor->setJustification (Justification::centred); editor->setBorder ({}); editor->setIndents (2, 0);
    editor->setText (text(), false); addAndMakeVisible (*editor); editor->setBounds (getLocalBounds()); editor->selectAll(); editor->grabKeyboardFocus();
    editor->onReturnKey = [this] { closeEditor (true); }; editor->onEscapeKey = [this] { closeEditor (false); }; editor->onFocusLost = [this] { closeEditor (true); };
}
void Value::closeEditor (bool apply)
{
    if (! editor) return;
    auto old = std::move (editor); // zuerst abkoppeln, sonst ruft der Fokusverlust erneut hierher
    old->onFocusLost = nullptr;
    const auto t = old->getText();
    if (apply && t != text() && t.containsAnyOf ("0123456789")) att.setValueAsCompleteGesture (param.convertFrom0to1 (param.getValueForText (t)));
    MessageManager::callAsync ([e = std::shared_ptr<TextEditor> (std::move (old))] { e->setVisible (false); });
    repaint();
}

void Scanlines::paint (Graphics& g)
{
    g.setColour (Colours::black.withAlpha (.32f));
    auto lines = [&g] (Rectangle<float> r) { for (float y = r.getY(); y < r.getBottom(); y += 3) g.fillRect (r.getX(), y, r.getWidth(), 1.0f); };
    if (drawer) { lines (rect (layout::shakeScreen)); return; }
    lines (rect (layout::screen)); for (auto& s : layout::strips) lines (rect (s));
}
}
