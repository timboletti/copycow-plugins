#include "Controls.h"
#include "Glyphs.h"
using namespace theme;
using zap::Kind;
using PK = panel::Kind;

struct ParamCell::Dial : juce::Slider
{
    ParamCell& cell; const zap::Def& def; const panel::Item* const item; bool mine = false; int pair = -1; float pair0 = 0, own0 = 0;
    explicit Dial (ParamCell& c) : cell (c), def (zap::defOf (c.index)), item (c.item)
    {
        setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        setMouseDragSensitivity (item != nullptr && item->kind == PK::Dial ? 130 : 200); setWantsKeyboardFocus (false); setTooltip (juce::String (juce::CharPointer_UTF8 (def.tip)));
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    bool isSwitch() const { return item != nullptr && (item->kind == PK::Toggle || item->kind == PK::Toggle3); }
    void choose (int v) { ScopedDragNotification n (*this); setValue (v, juce::sendNotificationSync); }
    void mouseEnter (const juce::MouseEvent& e) override { cell.ctx.onTouch (cell.index); juce::Slider::mouseEnter (e); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        mine = true; cell.ctx.onTouch (cell.index); cell.ctx.onGrab (cell.index);
        if (e.mods.isPopupMenu()) { cell.showMenu(); return; }
        if (isSwitch())
        {
            if (item->kind == PK::Toggle3) choose (juce::jlimit (0, 2, (int) (e.position.y / (float) getHeight() * 3))); else choose (1 - (int) getValue());
            return;
        }
        if (item == nullptr && def.kind == Kind::Choice) { cell.showMenu(); return; }
        if (item != nullptr && item->kind == PK::Dial) // the letters around the dial are targets, too
        {
            const auto d = e.position - getLocalBounds().toFloat().getCentre();
            if (d.getDistanceFromOrigin() > item->r + 3) { const float a = juce::radiansToDegrees (std::atan2 (d.x, -d.y)); if (std::abs (a) < 95) choose (juce::jlimit (0, 5, juce::roundToInt ((a + 75) / 30))); return; }
        }
        mine = false; juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! mine) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! mine) juce::Slider::mouseUp (e); mine = false; }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (! isSwitch() && def.kind != Kind::Choice) cell.ctx.onTypeValue (cell.index); }
    // CHANNEL on 1 + 2: the other channel moves along. Knobs keep their distance, switches and choices become equal.
    void startedDragging() override { pair = cell.ctx.partner (cell.index); if (pair >= 0) { auto& q = cell.ctx.proc.param (pair); pair0 = q.getValue(); own0 = zap::toNorm (def, (float) getValue()); q.beginChangeGesture(); } }
    void stoppedDragging() override { if (pair >= 0) cell.ctx.proc.param (pair).endChangeGesture(); pair = -1; }
    void valueChanged() override
    {
        if (isMouseOverOrDragging()) cell.ctx.onTouch (cell.index);
        if (pair < 0) return;
        const float now = zap::toNorm (def, (float) getValue()), n = def.kind == Kind::Float ? juce::jlimit (0.0f, 1.0f, pair0 + now - own0) : now; auto& q = cell.ctx.proc.param (pair); if (q.getValue() != n) q.setValueNotifyingHost (n);
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat(); const float v = zap::toNorm (def, (float) getValue());
        if (item == nullptr)
        {
            g.setColour (isMouseOverOrDragging() ? bar : barDark); g.fillRect (b.reduced (0.5f)); g.setColour (bar); g.drawRect (b.reduced (0.5f), 1.0f);
            g.setColour (curve); g.setFont (screenFont (17)); g.drawText (juce::String (zap::formatValue (def, (float) getValue())).toUpperCase(), b, juce::Justification::centred, false); return;
        }
        const auto c = b.getCentre();
        if (isSwitch())
        {
            const juce::Rectangle<float> d (c.x - item->patch, c.y - item->patch, item->patch * 2, item->patch * 2);
            // the panel is rendered with every lever up
            if (item->kind == PK::Toggle3) { if (v > 0.75f) drawPart (g, item->on, d); else if (v > 0.25f) drawPart (g, item->mid, d); }
            else if ((v < 0.5f) != (cell.index % zap::NumP == zap::pMute && cell.index < 2 * zap::NumP)) drawPart (g, item->on, d); // MUTE is shown as on / off: lever up means the channel plays
            return;
        }
        const float a = juce::degreesToRadians (item->kind == PK::Dial ? -75.0f + 150.0f * v : -135.0f + 270.0f * v), R = item->r * 0.73f, len = juce::jmax (7.0f, item->r * 0.42f), w = juce::jmax (2.6f, item->r * 0.105f);
        const juce::Point<float> dir (std::sin (a), -std::cos (a)); juce::Path p; p.startNewSubPath (c + dir * (R - len)); p.lineTo (c + dir * R);
        const juce::PathStrokeType st (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.strokePath (p, st, juce::AffineTransform::translation (0.8f, 1.0f)); g.setColour (isMouseOverOrDragging() ? juce::Colours::white : pointer); g.strokePath (p, st);
    }
};

ParamCell::ParamCell (UiContext& c, int i, const panel::Item* it, juce::String l) : index (i), ctx (c), item (it), label (it != nullptr ? juce::String (it->label) : l)
{
    auto& p = ctx.proc.param (index); setTitle (p.getName (64));
    dial = std::make_unique<Dial> (*this); dial->setTitle (p.getName (64)); addAndMakeVisible (*dial);
    attachment = std::make_unique<juce::SliderParameterAttachment> (p, *dial);
    dial->setDoubleClickReturnValue (false, 0); addChildComponent (shield); ctx.proc.stateChanged.addChangeListener (this);
    if (item != nullptr) placeOnPanel();
}
ParamCell::~ParamCell() { ctx.proc.stateChanged.removeChangeListener (this); }
void ParamCell::placeOnPanel()
{
    const float half = item->kind == PK::Dial ? 56.0f : juce::jmax (30.0f, item->r + 6, handWidth (label, 19) * 0.5f + 3), top = item->y - (item->kind == PK::Dial ? 56.0f : juce::jmax (item->r + 4, 30.0f));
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
    shield.setBounds (getLocalBounds());
    if (item == nullptr) { const int x = (int) std::ceil (textWidth (screenFont (17), label)) + 5; dial->setBounds (x, 0, getWidth() - x, getHeight()); return; }
    const float h = item->kind == PK::Dial ? 55.0f : item->kind == PK::Knob ? item->r + 2 : 36.0f, w = item->kind == PK::Toggle || item->kind == PK::Toggle3 ? 26.0f : h;
    dial->setBounds (juce::Rectangle<float> (item->x - w - (float) getX(), item->y - h - (float) getY(), w * 2, h * 2).toNearestInt());
}
void ParamCell::paint (juce::Graphics& g)
{
    if (item == nullptr) { g.setColour (name.withAlpha (connected ? 1.0f : 0.5f)); g.setFont (screenFont (17)); g.drawText (label, getLocalBounds(), juce::Justification::centredLeft, false); return; }
    g.setOrigin (-getX(), -getY()); const auto col = theme::label.withAlpha (connected ? 1.0f : 0.45f);
    const auto id = juce::String (item->id).fromFirstOccurrenceOf ("_", false, false);
    const float size = item->y > 660 || id == "pan" || id == "sense" || id == "pedal" || id == "mute" ? 17.0f : 19.0f;
    const float nudge = juce::String (item->id) == "spread" ? -6.0f : juce::String (item->id) == "flt_type" ? 5.0f : 0.0f; // clear of the corner screws
    if (label.isNotEmpty()) handText (g, label, item->x + nudge, item->labelY, size, col);
    if (item->kind == PK::Dial) for (int n = 0; n < 6; ++n)
    {
        const float a = juce::degreesToRadians (-75.0f + 30.0f * (float) n); handText (g, juce::String::charToString ((juce::juce_wchar) ('A' + n)), item->x + std::sin (a) * (item->r + 15), item->y - std::cos (a) * (item->r + 15), 17, col);
    }
}
void ParamCell::paintOverChildren (juce::Graphics& g)
{
    const bool can = zap::defOf (index).rnd, locked = can && ctx.proc.locks.isLocked (index);
    if (shield.isVisible()) { g.setColour ((locked ? hot : curveGlow).withAlpha (shield.isMouseOver() ? 0.42f : locked ? 0.34f : 0.16f)); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1), 5); }
    if (! locked || item == nullptr) return;
    g.setOrigin (-getX(), -getY());
    const bool round = item->kind == PK::Knob || item->kind == PK::Dial;
    padlock (g, item->x + (round ? item->r - 3 : 16.0f), item->y + (round ? item->r - 3 : 14.0f), lockRed);
}
void ParamCell::setConnected (bool c) { if (connected == c) return; connected = c; dial->setAlpha (c || (item != nullptr && dial->isSwitch()) ? 1.0f : 0.4f); repaint(); }
void ParamCell::setLockMode (bool on) { shield.setVisible (on && zap::defOf (index).rnd); shield.setMouseCursor (juce::MouseCursor::PointingHandCursor); shield.toFront (false); repaint(); }
void ParamCell::toggleLock() { auto& l = ctx.proc.locks.param[(size_t) index]; l = ! l; ctx.proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); repaint(); }
void ParamCell::showMenu()
{
    auto& p = ctx.proc.param (index); juce::PopupMenu m; m.addSectionHeader (p.getName (64).toUpperCase());
    if (p.def.kind == Kind::Choice) { const int now = (int) p.value(); for (int i = 0; i < (int) p.def.choices.size(); ++i) m.addItem (100 + i, p.def.choices[(size_t) i], true, i == now); m.addSeparator(); }
    else if (p.def.kind != Kind::Bool) m.addItem (4, "Type a value");
    if (p.def.rnd) m.addItem (1, "Lock against RANDOM", true, ctx.proc.locks.param[(size_t) index]);
    m.addItem (2, "Reset to default");
    if (const int cc = ZapProcessor::ccForParam (index); cc >= 0) { m.addSeparator(); m.addItem (3, "MIDI CC " + juce::String (cc), false); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (dial.get()), [safe = juce::Component::SafePointer<ParamCell> (this)] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& q = safe->ctx.proc.param (safe->index); const int other = safe->ctx.partner (safe->index); auto put = [&] (float n) { for (int i : { safe->index, other }) if (i >= 0) { auto& w = safe->ctx.proc.param (i); w.beginChangeGesture(); w.setValueNotifyingHost (n); w.endChangeGesture(); } };
        if (r == 1) safe->toggleLock(); else if (r == 2) put (q.getDefaultValue()); else if (r == 4) safe->ctx.onTypeValue (safe->index); else if (r >= 100) put (zap::toNorm (q.def, (float) (r - 100)));
    });
}

void ChannelTag::paint (juce::Graphics& g)
{
    const auto& d = *assets().channel[ch]; const auto b = d.getDrawableBounds(); const float cap = 11.5f, width = cap * b.getWidth() / b.getHeight(); // Heavitas, as an outline
    d.drawWithin (g, { 13, 14 - cap / 2, width, cap }, juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid, 1.0f);
}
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
void Led::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre(); drawPart (g, look == 0 ? item.on : look == 1 ? item.wood : item.fur, { c.x - item.patch, c.y - item.patch, item.patch * 2, item.patch * 2 }, level); redGlow (g, c, item.r * 2.8f, 0.5f * level);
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
