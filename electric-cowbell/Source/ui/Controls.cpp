#include "Controls.h"
#include "Glyphs.h"
using namespace theme;
using zap::Kind;
using PK = panel::Kind;
static void drawPointer (juce::Graphics& g, juce::Point<float> c, float r, float degrees, bool hover, bool chosen)
{
    const float a = juce::degreesToRadians (degrees), R = r * 0.73f, len = juce::jmax (7.0f, r * 0.42f), w = juce::jmax (2.6f, r * 0.105f);
    const juce::Point<float> dir (std::sin (a), -std::cos (a)); juce::Path p, shape; p.startNewSubPath (c + dir * (R - len)); p.lineTo (c + dir * R);
    const juce::PathStrokeType st (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    if (chosen) { st.createStrokedPath (shape, p); copycow::ArrowKeys::glowRing (g, c, r); copycow::ArrowKeys::glow (g, shape, w); return; } // for the arrow keys
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.strokePath (p, st, juce::AffineTransform::translation (0.8f, 1.0f)); g.setColour (hover ? juce::Colours::white : pointer); g.strokePath (p, st);
}

struct ParamCell::Dial : juce::Slider, copycow::ArrowTarget
{
    ParamCell& cell; const zap::Def& def; const panel::Item* const item; bool mine = false;
    explicit Dial (ParamCell& c) : cell (c), def (zap::defOf (c.index)), item (c.item)
    {
        setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        setMouseDragSensitivity (isNose() ? 130 : 200); setWantsKeyboardFocus (false); setTooltip (juce::String (juce::CharPointer_UTF8 (def.tip)));
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    bool isNose() const { return item != nullptr && item->kind == PK::Nose; } float drawn = -1;
    void glide() { const float want = zap::toNorm (def, (float) getValue()); if (drawn < 0) drawn = want; if (std::abs (want - drawn) > 0.002f) { drawn += (want - drawn) * 0.45f; if (std::abs (want - drawn) <= 0.002f) drawn = want; repaint(); } }
    bool isSwitch() const { return item != nullptr && (item->kind == PK::Toggle); }
    bool isMute() const { return cell.index < 2 * zap::NumP && cell.index % zap::NumP == zap::pMute; }
    bool upIsZero() const { return def.kind == Kind::Choice || isMute(); } // the lever: up is the first choice, or a channel that plays
    void choose (int v)
    {
        if (isMute()) { cell.ctx.proc.setChannelOn (zap::channelOf (cell.index), v == 0); return; }
        ScopedDragNotification n (*this); setValue (v, juce::sendNotificationSync);
    }
    juce::RangedAudioParameter* arrowParameter() override { return isSwitch() ? nullptr : &cell.ctx.proc.param (cell.index); }
    void arrow (int d, bool fine) override
    {
        auto& p = cell.ctx.proc.param (cell.index); if (isSwitch()) choose ((d > 0) == upIsZero() ? 0 : 1); else p.setValueNotifyingHost (copycow::ArrowKeys::next (p, d, fine));
        cell.ctx.onTouch (cell.index); repaint();
    }
    void mouseEnter (const juce::MouseEvent& e) override { cell.ctx.onTouch (cell.index); juce::Slider::mouseEnter (e); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        mine = true; cell.ctx.onTouch (cell.index);
        if (e.mods.isPopupMenu()) { cell.showMenu(); return; }
        if (isSwitch()) { choose (1 - (int) getValue()); return; }
        if (item == nullptr && def.kind == Kind::Choice) { cell.showMenu(); return; }
        if (item != nullptr && item->kind == PK::Nose) // the letters around it are targets, too
        {
            const auto d = e.position - getLocalBounds().toFloat().getCentre();
            if (d.getDistanceFromOrigin() > item->r + 5) { const float a = juce::radiansToDegrees (std::atan2 (d.x, -d.y)); if (std::abs (a) < 130) choose (juce::jlimit (0, 5, juce::roundToInt ((a + 105) / 42))); return; }
        }
        mine = false; juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! mine) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! mine) { juce::Slider::mouseUp (e); if (isNose() && e.mouseWasClicked()) choose (((int) getValue() + 1) % 6); } mine = false; }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (! isSwitch() && def.kind != Kind::Choice) cell.ctx.onTypeValue (cell.index); }
    void valueChanged() override
    {
        if (isMouseOverOrDragging()) cell.ctx.onTouch (cell.index);
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat(); const float v = zap::toNorm (def, (float) getValue());
        if (item == nullptr)
        {
            g.setColour (isMouseOverOrDragging() ? bar : barDark); g.fillRect (b.reduced (0.5f)); g.setColour (arrowOn ? juce::Colour (copycow::ArrowKeys::core) : bar); g.drawRect (b.reduced (0.5f), arrowOn ? 1.6f : 1.0f);
            g.setColour (curve); g.setFont (screenFont (17)); g.drawText (juce::String (zap::formatValue (def, (float) getValue())).toUpperCase(), b, juce::Justification::centred, false); return;
        }
        const auto c = b.getCentre();
        if (isSwitch())
        {
            const juce::Rectangle<float> d (c.x - item->patch, c.y - item->patch, item->patch * 2, item->patch * 2);
            const bool down = upIsZero() ? v > 0.5f : v < 0.5f;
            if (down) drawPart (g, item->on, d); // the panel is rendered with every lever up
            if (arrowOn) { const float k = item->r, y = c.y + (down ? 1.0f : -1.0f) * 22 * k; juce::Path l; l.addRoundedRectangle (c.x - 5 * k, y - 1.2f, 10 * k, 2.4f, 1.2f); copycow::ArrowKeys::glow (g, l, 2.4f); }
            return;
        }
        if (isNose()) // turns softly into its new position
        {
            auto& im = assets().nose[item->x > (float) panel::BlockX[1] ? 1 : 0]; const int f = juce::roundToInt (juce::jlimit (0.0f, 1.0f, drawn < 0 ? v : drawn) * 48), z = im.getWidth() / 7; const auto d = juce::Rectangle<float> (68, 68).withCentre (c);
            juce::Path round; round.addEllipse (d.reduced (1)); g.reduceClipRegion (round); g.setOpacity (1); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (im, juce::roundToInt (d.getX()), juce::roundToInt (d.getY()), 68, 68, f % 7 * z, f / 7 * z, z, z);
            if (arrowOn) { const float t = 2.4f; copycow::ArrowKeys::glowRing (g, c, 1.02f * item->r); juce::Path l; l.addRectangle (-t * 0.5f, -0.69f * item->r, t, 0.662f * item->r); l.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (-105.0f + 210.0f * (float) f / 48)).translated (c)); copycow::ArrowKeys::glow (g, l, t); }
            return;
        }
        drawPointer (g, c, item->r, -135.0f + 270.0f * v, isMouseOverOrDragging(), arrowOn);
    }
};

ParamCell::ParamCell (UiContext& c, int i, const panel::Item* it, juce::String l) : index (i), ctx (c), item (it), label (it != nullptr ? juce::String (it->label) : l)
{
    auto& p = ctx.proc.param (index); setTitle (p.getName (64));
    dial = std::make_unique<Dial> (*this); dial->setTitle (p.getName (64)); addAndMakeVisible (*dial);
    attachment = std::make_unique<juce::SliderParameterAttachment> (p, *dial);
    dial->setDoubleClickReturnValue (false, 0); 
    if (item != nullptr) placeOnPanel();
}
ParamCell::~ParamCell() = default;
void ParamCell::placeOnPanel()
{
    const float half = item->kind == PK::Nose ? 66.0f : juce::jmax (30.0f, item->r + 6, handWidth (label, 19) * 0.5f + 3), top = item->y - (item->kind == PK::Nose ? 66.0f : juce::jmax (item->r + 4, 30.0f));
    setBounds (juce::Rectangle<float> (item->x - half, top, half * 2, juce::jmax (item->labelY + 12, item->y + 40) - top).toNearestInt());
}
float ParamCell::fieldWidth (int i, const juce::String& l)
{
    const auto f = screenFont (17); float w = 0; const auto& d = zap::defOf (i);
    if (d.kind == Kind::Choice) for (auto* c : d.choices) w = juce::jmax (w, textWidth (f, c)); else w = juce::jmax (textWidth (f, zap::formatValue (d, d.hi)), textWidth (f, "C#-2"));
    return textWidth (f, l) + 5 + w + 12;
}
void ParamCell::resized()
{
    if (item == nullptr) { const int x = (int) std::ceil (textWidth (screenFont (17), label)) + 5; dial->setBounds (x, 0, getWidth() - x, getHeight()); return; }
    const float h = item->kind == PK::Nose ? 65.0f : item->kind == PK::Knob ? item->r + 2 : 36.0f, w = item->kind == PK::Toggle ? 26.0f : h;
    dial->setBounds (juce::Rectangle<float> (item->x - w - (float) getX(), item->y - h - (float) getY(), w * 2, h * 2).toNearestInt());
}
void ParamCell::paint (juce::Graphics& g)
{
    if (item == nullptr) { g.setColour (name.withAlpha (connected ? 1.0f : 0.5f)); g.setFont (screenFont (17)); g.drawText (label, getLocalBounds(), juce::Justification::centredLeft, false); return; }
    g.setOrigin (-getX(), -getY()); const auto col = theme::label.withAlpha (connected ? 1.0f : 0.45f);
    if (label.isNotEmpty()) handText (g, label, item->x, item->labelY, item->r > 26 ? 19.0f : item->r < 21.5f ? 15.0f : 17.0f, col);
    if (item->kind == PK::Nose) for (int n = 0; n < 6; ++n)
    {
        const float a = juce::degreesToRadians (-105.0f + 42.0f * (float) n); handText (g, juce::String::charToString ((juce::juce_wchar) ('A' + n)), item->x + std::sin (a) * (item->r + 28), item->y - std::cos (a) * (item->r + 27), 16, col);
    }
}
void ParamCell::glide() { if (dial->isNose()) dial->glide(); }
void Led::paint (juce::Graphics& g)
{
    if (light < 0.02f) return; const auto c = getLocalBounds().toFloat().getCentre(); const float r = item.r;
    g.setOpacity (light); drawPart (g, item.on, juce::Rectangle<float> (item.patch * 2, item.patch * 2).withCentre (c)); g.setOpacity (1);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff2814).withAlpha (0.5f * light), c, juce::Colour (0x00ff2814), { c.x + r * 2.7f, c.y }, true)); g.fillEllipse (juce::Rectangle<float> (r * 5.4f, r * 5.4f).withCentre (c));
}
void ParamCell::setConnected (bool c) { if (connected == c) return; connected = c; dial->setAlpha (c || (item != nullptr && dial->isSwitch()) ? 1.0f : 0.4f); repaint(); }
void ParamCell::showMenu()
{
    auto& p = ctx.proc.param (index); juce::PopupMenu m; m.addSectionHeader (p.getName (64).toUpperCase());
    if (p.def.kind == Kind::Choice) { const int now = (int) p.value(); for (int i = 0; i < (int) p.def.choices.size(); ++i) m.addItem (100 + i, p.def.choices[(size_t) i], true, i == now); m.addSeparator(); }
    else if (p.def.kind != Kind::Bool) m.addItem (4, "Type a value");
    m.addItem (2, "Reset to default");
    if (const int cc = ZapProcessor::ccForParam (index); cc >= 0) { m.addSeparator(); m.addItem (3, "MIDI CC " + juce::String (cc), false); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (dial.get()), [safe = juce::Component::SafePointer<ParamCell> (this)] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& q = safe->ctx.proc.param (safe->index); auto put = [&q] (float n) { q.beginChangeGesture(); q.setValueNotifyingHost (n); q.endChangeGesture(); };
        if (r == 2) put (q.getDefaultValue()); else if (r == 4) safe->ctx.onTypeValue (safe->index); else if (r >= 100) put (zap::toNorm (q.def, (float) (r - 100)));
    });
}

AmountKnob::AmountKnob (const panel::Item& i) : item (i)
{
    setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setRange (0, 1, 0.01); setDoubleClickReturnValue (true, 0.8); setMouseDragSensitivity (200); setWantsKeyboardFocus (false); setMouseCursor (juce::MouseCursor::PointingHandCursor);
    const float h = i.r + 2; setBounds (juce::Rectangle<float> (i.x - h, i.y - h, 2 * h, 2 * h).toNearestInt()); setTitle ("Random amount"); setTooltip ("How far RANDOM goes. Left: small changes. Right: a new sound. Far right: no rules.");
}
void AmountKnob::paint (juce::Graphics& g) { drawPointer (g, getLocalBounds().toFloat().getCentre(), item.r, -135.0f + 270.0f * (float) getValue(), isMouseOverOrDragging(), arrowOn); }
SoundPicker::SoundPicker()
{
    setBounds (panel::Lcd[0], panel::Lcd[1], panel::Lcd[2], panel::Lcd[3]); setTitle ("Random sound"); const int n = (int) zap::Sound::Count;
    auto add = [this] (Button& b, const char* t, juce::Rectangle<int> r, const char* tip, std::function<void()> f) { b.setButtonText (t); b.setBounds (r); b.setTooltip (tip); b.onClick = std::move (f); addAndMakeVisible (b); };
    add (prev, "<", { 3, 4, 22, 22 }, "The kind of sound before.", [this, n] { onChange ((now + n - 1) % n); }); add (next, ">", { getWidth() - 25, 4, 22, 22 }, "The next kind of sound.", [this, n] { onChange ((now + 1) % n); });
    add (name, "", { 28, 4, getWidth() - 56, 22 }, "The kind of sound RANDOM aims for.", [this, n, self = juce::Component::SafePointer<SoundPicker> (this)]
    {
        juce::PopupMenu m; for (int i = 0; i < n; ++i) m.addItem (i + 1, juce::String (zap::soundName ((zap::Sound) i)).toUpperCase(), true, i == now);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (name), [safe = self] (int r) { if (safe != nullptr && r > 0) safe->onChange (r - 1); });
    });
}
void SoundPicker::set (int s) { now = s; name.setButtonText (juce::String (zap::soundName ((zap::Sound) s)).toUpperCase().replace ("ELECTRO PERCUSSION", "ELECTRO PERC").replace ("NOISE PERCUSSION", "NOISE PERC")); }
void SoundPicker::paint (juce::Graphics& g) { g.fillAll (screenBg); }
void SoundPicker::paintOverChildren (juce::Graphics& g) { g.setColour (juce::Colours::black.withAlpha (0.32f)); for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1); }

static void redGlow (juce::Graphics& g, juce::Point<float> c, float r, float a)
{
    if (a < 0.01f) return;
    const juce::Colour red (255, 40, 20); juce::ColourGradient gr (red.withAlpha (a), c.x, c.y, red.withAlpha (0.0f), c.x + r, c.y, true); gr.addColour (0.45, red.withAlpha (a * 0.75f)); g.setGradientFill (gr); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
}
void RedButton::paintButton (juce::Graphics& g, bool, bool down)
{
    const auto b = getLocalBounds().toFloat(); const float a = down ? 1.0f : light; drawPart (g, item.on, b, a); redGlow (g, b.getCentre(), item.r * 1.42f, 0.30f * a);
}
void RedButton::tick (float drive) { const float n = juce::jmax (isDown() ? 1.0f : 0.0f, drive, light * 0.78f); if (std::abs (n - light) > 0.004f) { light = n < 0.02f ? 0 : n; repaint(); } }
void LevelBars::push (float l, float r)
{
    const float in[] = { l, r };
    for (int k = 0; k < 2; ++k) { level[k] = juce::jmax (in[k], level[k] * 0.84f); held[k] = juce::jmax (level[k], held[k] * 0.975f); const int a = stepsOf (level[k]), b = stepsOf (held[k]); if (a != shown[k] || b != top[k]) { shown[k] = a; top[k] = b; repaint(); } }
}
void LevelBars::paint (juce::Graphics& g)
{
    for (int k = 0; k < 2; ++k)
    {
        const float x = (float) k * 20; // steps of 6: the dark lines of the screen fall into the gaps
        for (int i = 0; i < Steps; ++i) { const auto c = i >= 18 ? hot : i >= 15 ? dot : curve; g.setColour (c.withAlpha (i < shown[k] || (top[k] > 0 && i == top[k] - 1) ? 1.0f : 0.13f)); g.fillRect (x, 114.0f - (float) i * 6, 16.0f, 4.0f); }
        g.setColour (name); g.setFont (screenFont (17)); g.drawText (k ? "R" : "L", (int) x, 122, 16, 16, juce::Justification::centred, false);
    }
}

FootButton::FootButton (const char* glyph, float capHeight, float x, float width, const juce::String& n, const juce::String& tip) : sign (juce::Drawable::parseSVGPath (glyph))
{
    setBounds (juce::Rectangle<float> (x - width / 2, panel::FootY - 17, width, 34).toNearestInt()); setTitle (n); setTooltip (tip); setMouseCursor (juce::MouseCursor::PointingHandCursor);
    const float k = capHeight / glyphs::cap; const auto b = sign.getBounds(); sign.applyTransform (juce::AffineTransform::translation (-b.getCentreX(), -b.getCentreY()).scaled (k).translated (x - (float) getX(), panel::FootY - (float) getY()));
}
void FootButton::paint (juce::Graphics& g)
{
    if (down) { g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillEllipse (juce::Rectangle<float> (20, 20).withCentre (sign.getBounds().getCentre())); }
    g.setColour (pointer); g.fillPath (sign);
}
void ModLever::paint (juce::Graphics& g)
{
    if (! open) return;
    const juce::Point<float> c (item.x - (float) getX(), item.y - (float) getY()); drawPart (g, look == 0 ? item.on : look == 1 ? item.wood : item.fur, { c.x - item.patch, c.y - item.patch, item.patch * 2, item.patch * 2 });
}
