#include "PluginEditor.h"
#include "ui/Glyphs.h"
using namespace theme;

// ---------------------------------------------------------------- wording
juce::String shownValue (const MooProcessor& proc, int pid)
{
    const float v = proc.value (pid); const bool delay = proc.value (pMode) > 0.5f; const int seed = (int) proc.value (pSeed);
    auto secs = [] (float s) { return s < 1 ? juce::String (juce::roundToInt (s * 1000)) + " ms" : juce::String (s, 2) + " s"; };
    if (pid == pDensity)
    {
        if (delay)
        {
            if (seed == 0) return secs ((float) moo::Engine::bufferSeconds ((int) proc.value (pQuality)) * std::pow (2.0f, -std::abs (v - 0.5f) * 18));
            static const char* n[] = { "x 1/16", "x 1/8", "x 1/4", "x 1/2", "x 1", "x 1", "x 1/3", "x 1/6", "x 1/10", "x 1/16" }; return n[juce::jlimit (0, 9, (int) (v * 10))];
        }
        if (v > 0.48f && v < 0.52f) return "silent";
        if (seed > 0) { static const int dv[] = { 1, 2, 3, 4, 6, 8, 12, 16 }; if (v < 0.5f) { const int q = dv[juce::jlimit (0, 7, (int) (v * 2.15f * 8))]; return q == 1 ? juce::String ("every one") : "1 in " + juce::String (q); } const float c = juce::jmin (1.0f, (v - 0.52f) * 2.15f); return juce::String (juce::roundToInt (c * c * 100)) + " %"; }
        const float hz = v < 0.5f ? 130.8f * std::pow (2.0f, -16 * v) : 65.4f * std::pow (2.0f, -16 * (1 - v)); return (v > 0.5f ? "~ " : "") + (hz < 10 ? juce::String (hz, 1) : juce::String (juce::roundToInt (hz))) + " / s";
    }
    if (pid == pSize) { if (delay) return std::abs (v - 0.5f) < 0.02f ? juce::String ("open") : (v < 0.5f ? "low " : "high ") + juce::String (juce::roundToInt (std::abs (v - 0.5f) * 200)); const float s = moo::Engine::grainSeconds (v); return (s < 0 ? "< " : "") + secs (std::abs (s)); }
    if (pid == pTime && ! delay) return "- " + secs (v * (float) moo::Engine::bufferSeconds ((int) proc.value (pQuality)));
    if (pid == pTime) return "x " + juce::String (juce::roundToInt (1 + 15 * v));
    if (pid == pShape && ! delay) return v < 0.12f ? "hard" : v < 0.42f ? "pluck" : v < 0.78f ? "soft" : "swell";
    return formatValue (pid, v);
}
juce::String shownLabel (const MooProcessor& p, int pid)
{
    if (p.value (pMode) > 0.5f) { if (pid == pSize) return "TONE"; if (pid == pDensity) return p.value (pSeed) > 0.5f ? "DIVIDE" : "LENGTH"; if (pid == pTime) return "MULTIPLY"; if (pid == pShape) return "TREMOLO"; }
    return defOf (pid).label;
}
bool hasNoEffect (const MooProcessor& p, int pid)
{
    const bool delay = p.value (pMode) > 0.5f; const int seed = (int) p.value (pSeed);
    return (pid == pRate && seed != 1) || (pid == pSense && seed != 2) || (delay && (pid == pRSize || pid == pScale || pid == pFlip || pid == pHop || pid == pHiccup || pid == pGlide)) || (p.value (pFreak) < 0.005f && defOf (pid).group == gFreak);
}
// ---------------------------------------------------------------- knob
Knob::Knob (MooProcessor& p, int id, float r, float l) : proc (p), pid (id), radius (r), labelOffset (l), att (p.param (id), *this)
{
    setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setMouseDragSensitivity (defOf (pid).kind == Kind::Choice ? 130 : 200);
    setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier); setTooltip (defOf (pid).tip); setTitle (proc.param (pid).getName (64));
    setDoubleClickReturnValue (true, defOf (pid).def, juce::ModifierKeys::altModifier); setWantsKeyboardFocus (false);
    for (int t = 0; t < kOwnTargets; ++t) if (kTargetPid[t] == pid) target = t; refresh();
}
bool Knob::hitTest (int x, int y) { const juce::Point<float> c ((float) getWidth() / 2, (float) getWidth() / 2); return c.getDistanceFrom ({ (float) x, (float) y }) < radius + 5 || (y > c.y + radius && std::abs ((float) x - c.x) < radius); }
void Knob::mouseDown (const juce::MouseEvent& e) { popup = e.mods.isPopupMenu(); if (popup) menu(); else juce::Slider::mouseDown (e); }
void Knob::mouseDrag (const juce::MouseEvent& e) { if (! popup) juce::Slider::mouseDrag (e); }
void Knob::mouseUp (const juce::MouseEvent& e) { if (popup) { popup = false; return; } juce::Slider::mouseUp (e); if (defOf (pid).kind == Kind::Choice && ! e.mouseWasDraggedSinceMouseDown() && ! e.mods.isAltDown() && e.getNumberOfClicks() == 1) menu(); }
void Knob::menu()
{
    const auto& d = defOf (pid); juce::PopupMenu m; m.addSectionHeader (proc.param (pid).getName (64));
    if (d.kind == Kind::Choice) { for (int i = 0; i < d.choices.size(); ++i) m.addItem (100 + i, d.choices[i], true, i == (int) proc.value (pid)); m.addSeparator(); }
    if (d.group >= 0) m.addItem (1, "Lock against RANDOM", true, proc.locked[(size_t) pid]);
    m.addItem (2, "Reset to default");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe = juce::Component::SafePointer<Knob> (this)] (int r)
    {
        if (safe == nullptr || r == 0) return; auto& p = safe->proc;
        if (r == 1) { auto& l = p.locked[(size_t) safe->pid]; l = ! l; p.changed.sendChangeMessage(); return; }
        auto& q = p.param (safe->pid); q.beginChangeGesture(); q.setValueNotifyingHost (r == 2 ? q.getDefaultValue() : q.convertTo0to1 ((float) (r - 100))); q.endChangeGesture();
    });
}
void Knob::refresh()
{
    const auto l = shownLabel (proc, pid); const bool d = hasNoEffect (proc, pid); const float v = target >= 0 && proc.targetActive (target) ? proc.modded[(size_t) target].load (std::memory_order_relaxed) : -1.0f;
    if (l != label || d != dim || std::abs (v - live) > 0.002f) { label = l; dim = d; live = v; repaint(); }
}
void Knob::paint (juce::Graphics& g)
{
    const juce::Point<float> c ((float) getWidth() / 2, (float) getWidth() / 2); const float now = (float) valueToProportionOfLength (getValue());
    if (live >= 0)      // where MILK-SHAKE holds this control right now
    {
        const auto at = [] (float q) { return juce::degreesToRadians (-135.0f + 270.0f * q); }; const float r = radius * 0.98f; juce::Path p; p.addCentredArc (c.x, c.y, r, r, 0, at (now), at (live), true);
        const juce::Colour glow (0xff2df5d0); g.setColour (glow.withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (glow); g.strokePath (p, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const auto e = c.getPointOnCircumference (r, at (live)); g.setColour (teal.withAlpha (0.3f)); g.fillEllipse (e.x - 6, e.y - 6, 12, 12); g.setColour (juce::Colour (0xffe8fffa)); g.fillEllipse (e.x - 3.2f, e.y - 3.2f, 6.4f, 6.4f);
    }
    drawPointer (g, c, radius, now, dim ? 0.35f : 1.0f, isMouseOverOrDragging());
    hand (g, label, { c.x, c.y + labelOffset }, radius > 50 ? 28.0f : radius > 35 ? 25.0f : 22.0f, ink.withAlpha (dim ? 0.45f : 1.0f));
}

// ---------------------------------------------------------------- lamps, switch, LEDs
ModeSwitch::ModeSwitch (MooProcessor& p) : proc (p) { setTooltip (defOf (pMode).tip); setTitle ("Mode"); }
void ModeSwitch::refresh() { const int m = proc.value (pMode) > 0.5f; if (m != shown) { shown = m; repaint(); } }
void ModeSwitch::mouseDown (const juce::MouseEvent&) { auto& q = proc.param (pMode); q.beginChangeGesture(); q.setValueNotifyingHost (proc.value (pMode) > 0.5f ? 0.0f : 1.0f); q.endChangeGesture(); refresh(); }
void ModeSwitch::paint (juce::Graphics& g) { if (shown == 0) drawLit (g, *this, getLocalBounds().toFloat().withTrimmedBottom (24), 1.0f); hand (g, "MODE", { (float) getWidth() / 2, (float) getHeight() - 12 }, 22, ink); }
void LedRow::paint (juce::Graphics& g)
{
    const float lit = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (level, -60.0f) + 42) / 45) * 14;
    for (int i = 0; i < 14; ++i)
    {
        const float a = juce::jlimit (0.0f, 1.0f, lit - (float) i); if (a <= 0.01f) continue; const juce::Point<float> c (20.0f + 30.0f * (float) i, (float) getHeight() / 2);
        g.saveState(); juce::Path p; p.addEllipse (c.x - 10, c.y - 10, 20, 20); g.reduceClipRegion (p); drawLit (g, *this, { c.x - 11, c.y - 11, 22, 22 }, a); g.restoreState();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff3c1e).withAlpha (0.45f * a), c.x, c.y, juce::Colour (0x00ff140a), c.x + 19, c.y, true)); g.fillEllipse (c.x - 19, c.y - 19, 38, 38);
    }
}

// ---------------------------------------------------------------- display
static constexpr float kX = 16, kSpan = 854, kY = 34, kTall = 176, kMid = kY + kTall / 2;
static const int kTable[3][9] = { { pDensity, pSize, pShape, pTime, pPitch, pRSize, pRShape, pRTime, pRPitch }, { pMode, pSeed, pRate, pSense, pScale, pFreeze, pQuality, pFeedback, pReverb }, { pFreak, pFlip, pHop, pHiccup, pGlide, pWander, pMoo, pMix, pOutput } };
static const float kCol[3][2] = { { 890, 1050 }, { 1066, 1204 }, { 1220, 1324 } };
Display::Display (MooProcessor& p) : proc (p), glass (picture ("reflection.png"))
{
    edit.setFont (screen (20)); edit.setJustificationType (juce::Justification::centredRight); edit.setBorderSize ({ 0, 2, 0, 2 }); addChildComponent (edit);
    edit.onTextChange = [this] { const auto s = edit.getText(); if (editing >= 0 && s.containsAnyOf ("0123456789")) { auto& q = proc.param (editing); q.beginChangeGesture(); q.setValueNotifyingHost (q.convertTo0to1 (parseValue (editing, s))); q.endChangeGesture(); } };
    edit.onEditorHide = [this] { editing = -1; edit.setVisible (false); };
}
juce::Rectangle<float> Display::cellFor (int pid) const { for (int c = 0; c < 3; ++c) for (int r = 0; r < 9; ++r) if (kTable[c][r] == pid) return { kCol[c][0], 9 + 23.6f * (float) r, kCol[c][1] - kCol[c][0], 23.6f }; return {}; }
int Display::valueAt (juce::Point<float> p) const { for (auto& c : kTable) for (int id : c) if (cellFor (id).contains (p)) return id; return -1; }
bool Display::inWave (juce::Point<float> p) const { return p.x < kX + kSpan + 6 && p.y > kY - 6; }
float Display::nameWidth() const { return juce::jlimit (60.0f, 420.0f, juce::GlyphArrangement::getStringWidth (screen (26), proc.presetName)); }
juce::Rectangle<int> Display::nameArea() const { return { 36, 2, (int) nameWidth() + 8, 26 }; }
juce::String Display::getTooltip()
{
    const auto p = getMouseXYRelative().toFloat(); if (const int id = valueAt (p); id >= 0) return defOf (id).tip;
    if (inWave (p)) return "What is in the buffer: now on the left, long ago on the right. Every block is a grain. Pink ones play backwards or have the hiccups. Drag to set TIME.";
    return p.x < 24 ? "Previous preset" : nameArea().toFloat().contains (p) ? "Choose a preset" : p.x < (float) nameArea().getRight() + 24 ? "Next preset" : juce::String();
}
void Display::setTime (float x) { proc.param (pTime).setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (x - kX) / kSpan)); }
void Display::mouseMove (const juce::MouseEvent& e) { setMouseCursor (e.position.y < 28 && e.position.x < (float) nameArea().getRight() + 24 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void Display::mouseDown (const juce::MouseEvent& e)
{
    if (e.position.y < 28) { const int right = nameArea().getRight(); if (e.position.x < 32) onStep (-1); else if (e.position.x < (float) right) onList(); else if (e.position.x < (float) right + 24) onStep (1); return; }
    if (inWave (e.position)) { dragging = true; proc.param (pTime).beginChangeGesture(); setTime (e.position.x); }
}
void Display::mouseDrag (const juce::MouseEvent& e) { if (dragging) setTime (e.position.x); }
void Display::mouseUp (const juce::MouseEvent&) { if (dragging) { dragging = false; proc.param (pTime).endChangeGesture(); } }
void Display::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int id = valueAt (e.position); if (id < 0 || defOf (id).kind == Kind::Choice || defOf (id).kind == Kind::Bool) return;
    editing = id; const auto r = cellFor (id); edit.setBounds (r.withLeft (r.getRight() - 72).toNearestInt()); edit.setVisible (true); edit.setText (formatValue (id, proc.value (id)), juce::dontSendNotification); edit.showEditor(); if (auto* t = edit.getCurrentTextEditor()) t->selectAll();
}
void Display::tick (double dt)
{
    proc.engine.scope (bins); moo::Grain g;
    while (proc.engine.popGrain (g)) if (blocks.size() < 90) blocks.push_back ({ g, 0, juce::jlimit (kY + 4, kY + kTall - 10, kMid - g.semitones / 30 * kTall * 0.45f + (rnd.nextFloat() - 0.5f) * 26) });
    for (auto& s : blocks) s.age += dt;
    blocks.erase (std::remove_if (blocks.begin(), blocks.end(), [] (const Block& s) { return s.age > juce::jmax (0.4, (double) s.g.seconds); }), blocks.end()); repaint();
}
void Display::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(); g.fillAll (screenBg);
    g.setColour (grid.withAlpha (0.8f)); for (int i = 0; i < 9; ++i) g.fillRect (kX + (float) i * kSpan / 8, kY - 2, 0.7f, kTall + 4); for (int i = 0; i < 5; ++i) g.fillRect (kX, kY + (float) i * kTall / 4, kSpan, 0.7f);
    const float step = kSpan / (float) moo::Engine::kBins; g.setColour (bar); for (int i = 0; i < moo::Engine::kBins; ++i) { const float a = juce::jmax (0.8f, kTall * 0.47f * std::pow (juce::jlimit (0.0f, 1.0f, bins[i]), 0.6f)); g.fillRect (kX + (float) i * step, kMid - a, step * 0.72f, a * 2); }
    g.setColour (zero); for (float x = kX; x < kX + kSpan - 4; x += 12) g.fillRect (x, kMid - 0.75f, 6.0f, 1.5f);

    const bool frozen = proc.value (pFreeze) > 0.5f; const float len = (float) moo::Engine::bufferSeconds ((int) proc.value (pQuality));
    g.saveState(); g.reduceClipRegion (juce::Rectangle<float> (kX, kY - 8, kSpan, kTall + 12).toNearestInt());
    for (auto& s : blocks)
    {
        const float life = juce::jmax (0.4f, s.g.seconds), t = (float) s.age / life, speed = std::pow (2.0f, s.g.semitones / 12) * (s.g.reverse ? -1.0f : 1.0f), moved = (frozen ? 0.0f : (float) s.age) - speed * juce::jmin ((float) s.age, s.g.seconds);
        const float bw = juce::jlimit (9.0f, 80.0f, 14 + s.g.seconds * 120), x = kX + kSpan * juce::jlimit (0.0f, 1.0f, s.g.position + moved / len) - bw * 0.3f, a = juce::jmin (1.0f, (1 - t) * 1.6f); const auto c = s.g.reverse || s.g.hiccup ? active : teal;
        g.setColour (c.withAlpha (0.13f * a)); g.fillRect (x - 5, s.y - 9, bw + 10, 18.0f); g.fillRect (x - 2.5f, s.y - 6.5f, bw + 5, 13.0f); g.setColour (c.withAlpha (a)); g.fillRect (x, s.y - 4, bw, 8.0f);
    }
    g.restoreState();
    if (proc.value (pMode) < 0.5f) { const float x = kX + kSpan * proc.value (pTime); g.setColour (active.withAlpha (0.25f)); g.fillRect (x - 4, kY - 2, 8.0f, kTall + 4); g.setColour (active); g.fillRect (x - 1.2f, kY - 2, 2.4f, kTall + 4); g.setColour (dot); g.fillRect (x - 6, kY - 8, 12.0f, 12.0f); }
    g.setFont (screen (18)); g.setColour (scaleText); for (int i = 0; i < 4; ++i) g.drawText (i == 0 ? juce::String ("now") : juce::String (len * (float) i / 4, 1) + " s", juce::Rectangle<float> (kX + 3 + (float) i * kSpan / 4, h - 21, 70, 18), juce::Justification::centredLeft);

    g.setFont (screen (26)); const auto n = nameArea().toFloat(); g.setColour (name); g.drawText ("<", juce::Rectangle<float> (kX, 2, 16, 26), juce::Justification::centredLeft); g.drawText (">", juce::Rectangle<float> (n.getRight() + 4, 2, 16, 26), juce::Justification::centredLeft); g.setColour (teal); g.drawFittedText (proc.presetName, n.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    if (frozen) { g.setColour (dot); g.drawText ("FROZEN MILK", juce::Rectangle<float> (kX + kSpan - 200, 2, 200, 26), juce::Justification::centredRight); }

    g.setColour (grid); g.fillRect (878.0f, 8.0f, 1.0f, h - 16); g.setFont (screen (20));
    for (auto& c : kTable) for (int id : c)
    {
        const auto r = cellFor (id); const float a = hasNoEffect (proc, id) ? 0.42f : 1.0f; auto l = shownLabel (proc, id); if (id >= pRSize && id <= pRPitch) l = proc.param (id).getName (64).toUpperCase();
        g.setColour (name.withAlpha (a)); g.drawText (l, r, juce::Justification::centredLeft);
        if (proc.isLocked (id)) { const float x = r.getX() + juce::GlyphArrangement::getStringWidth (screen (20), l) + 5, y = r.getCentreY(); g.setColour (dot); g.fillRect (x, y - 1, 8.0f, 7.0f); juce::Path p; p.addArc (x + 1.2f, y - 6, 5.6f, 9, -1.5708f, 1.5708f, true); g.strokePath (p, juce::PathStrokeType (1.6f)); }
        if (id != editing) { g.setColour (teal.withAlpha (a)); g.drawText (shownValue (proc, id), r, juce::Justification::centredRight); }
    }
    g.setColour (juce::Colours::black.withAlpha (0.32f)); for (float y = 0; y < h; y += 3) g.fillRect (0.0f, y, w, 1.0f);
    g.setOpacity (1); g.drawImage (glass, getLocalBounds().toFloat());
}

// ---------------------------------------------------------------- editor
constexpr float kFoot = 917;      // middle of the footer
void FootKey::paint (juce::Graphics& g)
{
    if (glyph < 0) return; const auto c = getLocalBounds().toFloat().getCentre();
    if (down || isMouseOver()) { g.setColour (down ? juce::Colours::black.withAlpha (0.35f) : juce::Colours::white.withAlpha (0.12f)); g.fillEllipse (c.x - 9, c.y - 9, 18, 18); }
    auto p = juce::Drawable::parseSVGPath (kGlyph[glyph]); const float s = (glyph < 3 ? 11.0f : 17.0f) / 731.0f; p.applyTransform (juce::AffineTransform::scale (s, -s)); const auto b = p.getBounds();
    p.applyTransform (juce::AffineTransform::translation (c.x - b.getCentreX(), c.y - b.getCentreY())); g.setColour (pointer); g.fillPath (p);
}
void ModSwitch::paint (juce::Graphics& g) { g.setOpacity (1); g.drawImage (picture (proc.drawerOpen ? "mod_down.png" : "mod_up.png"), getLocalBounds().toFloat()); }
static float modX (int m) { return 183.75f + 159.5f * (float) m; }
void MooEditor::Body::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (picture ((juce::String (drawer ? "drawer_" : "main_") + (look == 1 ? "metal.jpg" : look == 2 ? "wood.jpg" : "fur.jpg")).toRawUTF8()), getLocalBounds().toFloat());
    const auto col = look == 3 ? black : white;       // on leather always black
    if (drawer)
    {
        title (g, "title_milkshake.svg", 40, 14, 29, col, look != 3); hand (g, "SHAKES THE WHOLE COW", { 40, 46 }, 17, col, 0, 0.5f, true); handRight (g, "RANDOM", 1220, 34, 18, col); handRight (g, "CLEAR", 1330, 34, 18, col);
        for (int m = 0; m < kMods; ++m) { hand (g, juce::String (m + 1), { modX (m) - 44, 281 }, 19, ink); hand (g, "RATE", { modX (m) - 34, 346 }, 17, ink, 0, 0.5f); hand (g, "DEPTH", { modX (m) + 34, 346 }, 17, ink, 0, 0.5f); }
        return;
    }
    title (g, "title.svg", 40, 25, 54, col, look != 3); hand (g, "CHEWS SOUND INTO GRAINS", { 40, 84 }, 27, col, 0, 0.6f, true);
    handRight (g, "SIZE", 88, kFoot, 22, col); handRight (g, "LOOKS", 693, kFoot, 22, col); handRight (g, "MOD", 1328, kFoot, 22, col);
    // black print with a light edge below: looks engraved
    const auto print = picture ("badge.png"); const juce::Rectangle<float> r ((float) kW - 254, 33, 198, 52);
    g.setColour (juce::Colours::white.withAlpha (0.55f)); g.drawImage (print, r.translated (0, 1), juce::RectanglePlacement::centred, true); g.setColour (juce::Colour (0xff111111)); g.drawImage (print, r, juce::RectanglePlacement::centred, true);
    auto groove = [&] (float x, float y, float w, float h) { g.setColour (juce::Colour (0xff464442)); g.fillRect (x, y, w, h); g.setColour (juce::Colour (0xffdedcd7)); g.fillRect (x + (w < h ? 1.0f : 0.0f), y + (w < h ? 0.0f : 1.0f), w, h); };
    groove (966, 410, 1, 460); groove (44, 684, 906, 1); groove (982, 588, (float) kW - 44 - 982, 1);
    struct T { const char* t; float x, y; }; for (auto& t : { T { "GRAINS", 66, 412 }, T { "FREAK SHOW", 44, 702 }, T { "MILKING", 984, 412 }, T { "RANDOMIZER", 984, 604 }, T { "KEEP THESE AS THEY ARE", 984, 750 } }) hand (g, t.t, { t.x, t.y }, 21, heading, 0, 0.9f, true);
}
void MooEditor::knob (int pid, float x, float y, float r, float labelY)
{
    knobs.push_back (std::make_unique<Knob> (proc, pid, r, labelY - y)); auto& k = *knobs.back(); content.addAndMakeVisible (k); const int w = r > 50 ? 130 : r > 35 ? 122 : 104; k.setBounds ((int) x - w / 2, (int) y - w / 2 - 28, w, (int) (labelY - y) + w / 2 + 20);
    for (int t = 0; t < kOwnTargets; ++t) if (kTargetPid[t] == pid) mapLayer.spots.push_back ({ t, { x, y - 28 }, r + 6, r + 9 });
}
Lamp& MooEditor::lamp (const juce::String& n, float x, float y, float r, const juce::String& tip, std::function<void()> f)
{
    const bool hero = r > 35, mid = r > 25, small = r > 20; lamps.push_back (std::make_unique<Lamp> (proc, n, r, r == 17 ? 0.0f : hero ? 28.0f : mid ? 22.0f : small ? 20.0f : 18.0f, hero ? 56.0f : mid ? 46.0f : small ? 37.0f : 28.0f)); auto& b = *lamps.back();
    const int w = hero ? 150 : mid ? 104 : 84; b.setBounds ((int) x - w / 2, (int) y - w / 2, w, r == 17 ? w : w / 2 + (hero ? 74 : mid ? 60 : small ? 50 : 40)); b.setTooltip (tip); b.onClick = std::move (f); content.addAndMakeVisible (b); return b;
}
MooEditor::MooEditor (MooProcessor& p) : AudioProcessorEditor (p), proc (p), display (p), leds (p), mode (p), modSwitch (p), shaker (p), mapLayer (p)
{
    setLookAndFeel (&look); addAndMakeVisible (content); content.setBounds (0, 0, kW, kDrawerY + kDrawerH);
    for (auto* l : { cases, drawers }) for (int i = 0; i < 3; ++i) { auto& b = l[i]; content.addChildComponent (b); b.setBounds (0, b.drawer ? kDrawerY : 0, kW, b.drawer ? kDrawerH : kH); }
    content.addAndMakeVisible (display); display.setBounds (40, 130, kW - 80, 232); display.onStep = [this] (int d) { step (d); }; display.onList = [this] { menu(); };
    content.addAndMakeVisible (leds); leds.setBounds (kW / 2 - 215, 392, 430, 40); leds.setInterceptsMouseClicks (false, false);
    auto foot = [this] (int glyph, float x, float w, const juce::String& name, const juce::String& tip, std::function<void()> f) { feet.push_back (std::make_unique<FootKey> (glyph, name, tip)); auto& k = *feet.back(); content.addAndMakeVisible (k); k.setBounds (juce::Rectangle<float> (w, 34).withCentre ({ x, kFoot }).toNearestInt()); k.onClick = std::move (f); };
    foot (-1, 64, 52, "Size", "Window size. Click the word for the standard size.", [this] { changeSize (0); }); foot (3, 108, 32, "Smaller", "Smaller window", [this] { changeSize (-1); }); foot (4, 140, 32, "Bigger", "Bigger window", [this] { changeSize (1); });
    static const char* ln[3] = { "Metal", "Wood", "Cowhide" }; for (int k = 0; k < 3; ++k) foot (k, 713 + 32.0f * (float) k, 32, ln[k], ln[k], [this, k] { proc.setLook (k + 1); });
    content.addAndMakeVisible (badge); badge.setBounds (1150, 26, 230, 66);
    content.addAndMakeVisible (modSwitch); modSwitch.setBounds (1360 - 36, (int) kFoot - 39, 72, 78); modSwitch.onClick = [this] { toggleDrawer(); }; foot (-1, 1304, 48, "MOD", modSwitch.getTooltip(), [this] { toggleDrawer(); });

    knob (pDensity, 104, 512, 54, 592); knob (pSize, 234, 512, 54, 592); knob (pTime, 364, 512, 54, 592); knob (pShape, 490, 519, 40, 592); knob (pPitch, 602, 519, 40, 592); knob (pSeed, 712, 526, 29, 592); knob (pRate, 812, 526, 29, 592); knob (pSense, 912, 526, 29, 592);
    knob (pFeedback, 1038, 519, 40, 592); knob (pReverb, 1156, 519, 40, 592); knob (pMix, 1258, 519, 40, 592); knob (pOutput, 1344, 526, 29, 592);
    knob (pFreak, 104, 806, 54, 884); int i = 0; for (int id : { pFlip, pHop, pHiccup, pGlide, pWander, pMoo }) knob (id, 240 + 112 * (float) i++, 814, 40, 884);
    knob (pRSize, 234, 642, 29, 688); knob (pRTime, 364, 642, 29, 688); knob (pRShape, 490, 642, 29, 688); knob (pRPitch, 602, 642, 29, 688); knob (pScale, 712, 642, 29, 688); knob (pQuality, 912, 642, 29, 688);
    content.addAndMakeVisible (mode); mode.setBounds (68, 554, 72, 118); mode.toBack(); for (auto* l : { drawers, cases }) for (int k = 3; --k >= 0;) l[k].toBack();      // under the lettering

    freeze = &lamp ("FREEZE", 812, 614, 29, defOf (pFreeze).tip, {}); freeze->setClickingTogglesState (true); freezeAtt = std::make_unique<juce::ButtonParameterAttachment> (proc.param (pFreeze), *freeze);
    auto col = [] (int k) { return 1038.0f + 102.0f * (float) k; };
    auto* rb = &lamp ("RANDOM", col (0), 668, 40, "Roll the dice", {}); rb->onClick = [this, rb] { rb->flash(); proc.randomize(); };
    static const char* sn[3] = { "SUBTLE", "FULL", "FREAKY" }; static const char* st[3] = { "Moves what is there a little", "A new sound every time", "No mercy" };
    for (int k = 0; k < 3; ++k) styles[k] = &lamp (sn[k], col (k + 1), 662, 21, st[k], [this, k] { proc.style = k; sync(); });
    static const char* gn[kNumGroups] = { "GRAIN", "TIME", "PITCH", "RANDOMS", "FREAK", "SPACE", "MILK" };
    for (int k = 0; k < kNumGroups; ++k) groups[k] = &lamp (gn[k], col (k % 4), 778 + 58.0f * (float) (k / 4), 16, "RANDOM leaves this section alone. Right-click a knob to lock just that one.", [this, k] { auto& l = proc.groupLocked[(size_t) k]; l = ! l; sync(); });
    lamp ("SAVE", 912, 734, 21, "Save as your own preset", [this] { save(); }); undo = &lamp ("UNDO", 912, 818, 21, "Take back the last RANDOM, CLEAR or preset change", [this] { proc.undo(); });

    // the drawer
    content.addChildComponent (shaker); shaker.setBounds (40, kDrawerY + 76, kW - 80, 164); drawerParts.push_back (&shaker);
    auto* dice = &lamp ("Shake", 1246, kDrawerY + 34, 17, "New modulations, sound stays", {}); dice->onClick = [this, dice] { dice->flash(); proc.shake(); }; auto* clear = &lamp ("Clear", 1356, kDrawerY + 34, 17, "All modulations off", {}); clear->onClick = [this, clear] { clear->flash(); proc.clearShake(); }; drawerParts.push_back (dice); drawerParts.push_back (clear);
    for (int m = 0; m < kMods; ++m)
    {
        for (int part : { mRate, mDepth }) { const float r = part == mRate ? 18.0f : 27.0f; modKnobs.push_back (std::make_unique<ModKnob> (proc, m, part, r)); auto& k = *modKnobs.back(); content.addChildComponent (k); k.setBounds (juce::Rectangle<float> (r * 2 + 10, r * 2 + 10).withCentre ({ modX (m) + (part == mRate ? -34.0f : 34.0f), (float) kDrawerY + (part == mRate ? 311.0f : 304.0f) }).toNearestInt()); drawerParts.push_back (&k);
            (part == mRate ? mapLayer.rate : mapLayer.depth).push_back ({ part == mRate ? (int) tNextRate : (int) tNextDepth, k.getBounds().toFloat().getCentre(), r + 3, r + 3 }); }
        modLeds.push_back (std::make_unique<ModLed> (proc, m)); auto& l = *modLeds.back(); content.addChildComponent (l); l.setBounds (juce::Rectangle<float> (30, 30).withCentre ({ modX (m) - 62, (float) kDrawerY + 281 }).toNearestInt()); drawerParts.push_back (&l);
    }
    content.addChildComponent (mapLayer); mapLayer.setBounds (0, 0, kW, kDrawerY + kDrawerH); mapLayer.onDone = [this] { map (-1); }; shaker.onMap = [this] (int m) { map (m); };
    shownLook = proc.look; showBodies(); setResizable (true, true); fitWindow();
    proc.changed.addChangeListener (this); sync(); last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30);
}
void MooEditor::map (int m) { shaker.mapping = m; mapLayer.start (m); }
std::vector<MapLayer::Spot> MapLayer::all() const { auto s = spots; if (mod >= 0) { const auto n = (size_t) ((mod + 1) % kMods); s.push_back (rate[n]); s.push_back (depth[n]); } return s; }
int MapLayer::find (juce::Point<float> p) const { for (auto& s : all()) if (s.at.getDistanceFrom (p) < s.reach) return s.target; return -1; }
bool MapLayer::hitTest (int x, int y) { return mod >= 0 && (y < kH || find ({ (float) x, (float) y }) >= 0); }       // the drawer stays usable
void MapLayer::mouseMove (const juce::MouseEvent& e) { const int n = find (e.position); if (n != over) { over = n; repaint(); } setMouseCursor (n >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
bool MapLayer::keyPressed (const juce::KeyPress& k) { if (k != juce::KeyPress::escapeKey) return false; onDone(); return true; }
void MapLayer::mouseDown (const juce::MouseEvent& e)
{
    const int t = find (e.position); const bool more = e.mods.isShiftDown(); if (t >= 0) proc.assign (mod, t, more);
    if (t < 0 || ! more) onDone(); else repaint();
}
void MapLayer::paint (juce::Graphics& g)
{
    if (mod < 0) return; const auto list = all(); const juce::Rectangle<float> screenArea (40, 130, (float) kW - 80, 232);
    { juce::Path p; p.setUsingNonZeroWinding (false); p.addRoundedRectangle (0, 0, (float) kW, (float) kH, 8); p.addRectangle (screenArea); for (auto& s : spots) p.addEllipse (s.at.x - s.ring, s.at.y - s.ring, s.ring * 2, s.ring * 2); g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillPath (p); }
    for (auto& s : list)
    {
        const auto c = std::abs (proc.amount (mod, s.target)) > 0.004f ? dot : juce::Colour (0xff2df5d0); const bool hot = s.target == over; const juce::Rectangle<float> r (s.at.x - s.ring, s.at.y - s.ring, s.ring * 2, s.ring * 2);
        if (hot) { g.setColour (c.withAlpha (0.2f)); g.fillEllipse (r); } g.setColour (c.withAlpha (0.3f)); g.drawEllipse (r, 8); g.setColour (c); g.drawEllipse (r, hot ? 4.0f : 2.5f);
    }
    const auto line = screenArea.withTop (screenArea.getBottom() - 28); g.setColour (juce::Colour (0xff33205f)); g.fillRect (line); g.setFont (screen (20)); const int base = (int) line.getBottom() - 8;
    g.setColour (dot); g.drawSingleLineText ("MOD " + juce::String (mod + 1), 56, base); g.setColour (teal);
    juce::String text = "CLICK A KNOB WITH A RING"; if (over >= 0) { text = kTargetName[over]; const int n = (mod + 1) % kMods + 1; if (over == tNextRate) text = "NEXT RATE: MOD " + juce::String (n); if (over == tNextDepth) text = "NEXT DEPTH: MOD " + juce::String (n); }
    g.drawSingleLineText (text, 126, base); g.setColour (name); g.drawSingleLineText ("SHIFT ADDS   ESC CANCELS", kW - 56, base, juce::Justification::right);
}
MooEditor::~MooEditor() { proc.changed.removeChangeListener (this); setLookAndFeel (nullptr); }
void MooEditor::showBodies()
{
    const bool d = proc.drawerOpen; for (auto* l : { cases, drawers }) for (int i = 0; i < 3; ++i) l[i].setVisible (i + 1 == shownLook && (d || ! l[i].drawer));
    for (auto* c : drawerParts) c->setVisible (d); keep[0] = picture ("plate_on.jpg"); keep[1] = d ? picture ("drawer_on.jpg") : juce::Image();
}
void MooEditor::fitWindow()
{
    const juce::ScopedValueSetter<bool> guard (resizing, true); const float h = (float) fullHeight(), s = proc.uiScale * kBase;
    getConstrainer()->setFixedAspectRatio (0); setResizeLimits ((int) (kW * kBase * 0.5f), (int) (h * kBase * 0.5f), (int) (kW * kBase * 2), (int) (h * kBase * 2)); getConstrainer()->setFixedAspectRatio ((double) kW / h);
    setSize (juce::roundToInt ((float) kW * s), juce::roundToInt (h * s)); resized();
}
void MooEditor::resized() { const float s = (float) getWidth() / (float) kW; content.setTransform (juce::AffineTransform::scale (s)); if (! resizing) { proc.uiScale = s / kBase; proc.closedScale = 0; } }
void MooEditor::changeSize (int d)
{
    static const int steps[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 }; const int now = juce::roundToInt (proc.uiScale * 100); int n = juce::roundToInt (MooProcessor::kStandardSize * 100);
    if (d > 0) { n = now; for (int s : steps) if (s > now + 1) { n = s; break; } } else if (d < 0) { n = now; for (int i = 8; i >= 0; --i) if (steps[i] < now - 1) { n = steps[i]; break; } }
    proc.uiScale = (float) n / 100; proc.closedScale = 0; fitWindow();
}
void MooEditor::toggleDrawer()
{
    proc.drawerOpen = ! proc.drawerOpen; shaker.close(); map (-1);
    if (proc.drawerOpen)        // the open device is tall: shrink it to fit the screen, and go back when it closes
    {
        proc.closedScale = 0;
        if (const auto* screenInfo = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) { const float most = ((float) screenInfo->userArea.getHeight() - 50) / ((float) fullHeight() * kBase); if (proc.uiScale > most) { proc.closedScale = proc.uiScale; proc.uiScale = juce::jmax (0.5f, std::floor (most * 20) / 20); } }
    }
    else if (proc.closedScale > 0) { proc.uiScale = proc.closedScale; proc.closedScale = 0; }
    showBodies(); fitWindow(); modSwitch.repaint();
}
void MooEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jmin (0.2, (now - last) / 1000); last = now; display.tick (dt);
    const float v = juce::jmax (proc.meter.exchange (0), leds.level * 0.84f); if (std::abs (v - leds.level) > 1e-4f) { leds.level = v; leds.repaint(); }
    if (proc.look != shownLook) { shownLook = proc.look; showBodies(); content.repaint(); }        // at once, no fade
    for (auto& k : knobs) k->refresh(); for (auto& l : lamps) l->tick(); mode.refresh(); shaker.tick(); if (mapLayer.mod >= 0) mapLayer.repaint(); if (proc.drawerOpen) for (auto& l : modLeds) l->tick();
}
void MooEditor::sync()
{
    undo->setEnabled (proc.canUndo()); for (int i = 0; i < 3; ++i) styles[i]->setToggleState (proc.style == i, juce::dontSendNotification);
    for (int i = 0; i < kNumGroups; ++i) groups[i]->setToggleState (proc.groupLocked[(size_t) i], juce::dontSendNotification);
    display.repaint();
}
void MooEditor::step (int d) { const auto l = proc.presets(); const int n = (int) l.size(); int at = -1; for (int i = 0; i < n; ++i) if (l[(size_t) i].name == proc.presetName) { at = i; break; } proc.loadPreset (l[(size_t) (at < 0 ? (d > 0 ? 0 : n - 1) : (at + d + n) % n)]); }
void MooEditor::menu()
{
    const auto l = proc.presets(); juce::PopupMenu m, sub; m.addSectionHeader ("From the barn"); bool own = false, inside = false;
    for (size_t i = 0; i < l.size(); ++i)
    {
        const bool now = l[i].name == proc.presetName; const int id = (int) i + 1;
        if (l[i].factory < 0) { if (! own) { own = true; m.addSectionHeader ("Your own"); } m.addItem (id, l[i].name, true, now); continue; }
        sub.addItem (id, l[i].name, true, now); inside = inside || now;
        if (i + 1 == l.size() || l[i + 1].category != l[i].category) { m.addSubMenu (l[i].category, sub, true, juce::Image(), inside); sub.clear(); inside = false; }
    }
    if (own) { m.addSeparator(); m.addItem (9999, "Show my presets in Finder"); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (display.localAreaToGlobal (display.nameArea())), [safe = juce::Component::SafePointer<MooEditor> (this), l] (int r) { if (safe == nullptr || r == 0) return; if (r == 9999) MooProcessor::presetFolder().revealToUser(); else safe->proc.loadPreset (l[(size_t) r - 1]); });
}
void MooEditor::save()
{
    auto* w = new juce::AlertWindow ("Save preset", "Give it a name. An existing preset of yours with the same name is replaced.", juce::MessageBoxIconType::NoIcon, this); w->setLookAndFeel (&look);
    w->addTextEditor ("n", proc.presetName); w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MooEditor> (this), w] (int r) { if (r == 1 && safe != nullptr) safe->proc.savePreset (w->getTextEditorContents ("n")); w->setLookAndFeel (nullptr); }), true);
}
