#include "Parts.h"
using namespace theme;

void drawLit (juce::Graphics& g, const juce::Component& c, juce::Rectangle<float> r, float alpha)
{
    const auto at = r.translated ((float) c.getX(), (float) c.getY()); juce::Image img; juce::Point<float> origin;
    if (at.getY() >= (float) kDrawerY) { img = picture ("drawer_on.jpg"); origin = { 0, (float) kDrawerY }; }
    else { img = picture ("plate_on.jpg"); origin = { 24, 392 }; }
    const auto s = ((at - origin) * 2.0f).toNearestInt().getIntersection (img.getBounds()); if (s.isEmpty()) return;
    const auto to = s.toFloat().getPosition() / 2.0f + origin - c.getPosition().toFloat();
    g.setOpacity (alpha); g.drawImageTransformed (img.getClippedImage (s), juce::AffineTransform::scale (0.5f).translated (to.x, to.y));
}
void drawPointer (juce::Graphics& g, juce::Point<float> c, float r, float position, float alpha, bool hot)
{
    const float a = juce::degreesToRadians (-135.0f + 270.0f * position), w = juce::jmax (3.6f, 0.12f * r); const juce::Point<float> d (std::sin (a), -std::cos (a));
    juce::Path p; p.startNewSubPath (c + d * 0.29f * r); p.lineTo (c + d * 0.64f * r); const auto line = [w] (float x) { return juce::PathStrokeType (w + x, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour (juce::Colours::black.withAlpha (0.45f * alpha)); g.strokePath (p, line (2)); if (hot) { g.setColour (dot.withAlpha (0.35f)); g.strokePath (p, line (5)); } g.setColour (pointer.withAlpha (alpha)); g.strokePath (p, line (0));
}

// ---------------------------------------------------------------- lamps
Lamp::Lamp (MooProcessor& p, const juce::String& n, float r, float ts, float to) : juce::Button (n), proc (p), radius (r), textSize (ts), textOffset (to) { setWantsKeyboardFocus (false); }
bool Lamp::hitTest (int x, int y) { const juce::Point<float> c ((float) getWidth() / 2, (float) getWidth() / 2); return c.getDistanceFrom ({ (float) x, (float) y }) < radius + 4 || (textSize > 0 && y > c.y + radius && std::abs ((float) x - c.x) < radius + 14); }
void Lamp::tick() { const float to = getToggleState() || isDown() ? 1.0f : 0.0f; if (hold > 0) { --hold; return; } const float n = to > light ? 1.0f : juce::jmax (to, light - 0.22f); if (std::abs (n - light) > 0.001f) { light = n; repaint(); } }
void Lamp::paintButton (juce::Graphics& g, bool over, bool down)
{
    const juce::Point<float> c ((float) getWidth() / 2, (float) getWidth() / 2); const float l = down ? 1.0f : light;
    auto disc = [&] (float r) { return juce::Rectangle<float> (c.x - r, c.y - r, r * 2, r * 2); };
    if (l > 0.01f)
    {
        g.saveState(); juce::Path clip; clip.addEllipse (disc (radius * 1.02f)); g.reduceClipRegion (clip); drawLit (g, *this, disc (radius * 1.06f), l); g.restoreState();
        const float gr = juce::jmin (radius * 1.9f, (float) getWidth() / 2); juce::ColourGradient q (juce::Colour (0xffff3c23).withAlpha (0.42f * l), c.x, c.y, juce::Colour (0x00ff140a), c.x + gr, c.y, true); q.addColour (0.5, juce::Colour (0xffff1e0f).withAlpha (0.26f * l)); g.setGradientFill (q); g.fillEllipse (disc (gr));
    }
    else if (over && isEnabled()) { g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillEllipse (disc (radius * 0.78f)); }
    if (textSize > 0) hand (g, getName(), { c.x, c.y + textOffset }, textSize, ink.withAlpha (isEnabled() ? 1.0f : 0.4f));
}
void ModLed::tick() { const float to = proc.modActive (mod) ? juce::jmin (1.0f, std::abs (proc.mod.out[mod].load (std::memory_order_relaxed)) * 1.6f) : 0.0f; if (std::abs (to - light) > 0.01f) { light = to; repaint(); } }
void ModLed::paint (juce::Graphics& g)
{
    if (light <= 0.01f) return; const auto c = getLocalBounds().toFloat().getCentre(); const float r = (float) getWidth() / 2;
    g.saveState(); juce::Path p; p.addEllipse (c.x - 7.5f, c.y - 7.5f, 15, 15); g.reduceClipRegion (p); drawLit (g, *this, { c.x - 8, c.y - 8, 16, 16 }, light); g.restoreState();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff3c1e).withAlpha (0.45f * light), c.x, c.y, juce::Colour (0x00ff140a), c.x + r, c.y, true)); g.fillEllipse (getLocalBounds().toFloat());
}

// ---------------------------------------------------------------- drawer knobs
ModKnob::ModKnob (MooProcessor& p, int m, int prt, float r) : proc (p), mod (m), part (prt), radius (r), att (p.modParam (m, prt), *this)
{
    setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setMouseDragSensitivity (200); setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier); setWantsKeyboardFocus (false);
    setTitle (p.modParam (m, prt).getName (64)); setDoubleClickReturnValue (true, modDefault (m, prt), juce::ModifierKeys::altModifier);
    setTooltip (prt == mRate ? "Speed of this modulator. For FOLLOW and HIT: how long it takes to fade." : "How far it moves its target. In the middle: no effect. Left: the other way round.");
}
bool ModKnob::hitTest (int x, int y) { return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) < radius + 4; }
void ModKnob::paint (juce::Graphics& g) { drawPointer (g, getLocalBounds().toFloat().getCentre(), radius, (float) valueToProportionOfLength (getValue()), part == mRate && (int) proc.modValue (mod, mShape) == milkshake::Dice ? 0.35f : 1.0f, isMouseOverOrDragging()); }

// ---------------------------------------------------------------- drawer display
static constexpr float kHead = 64, kCol = 159.5f, kRow[6] = { 0, 34, 66, 98, 130, 164 }, kGridHead = 98, kGridCol = (1340 - kGridHead) / (float) kTargets, kGridTop = 24, kGridRow = 17.5f;
static constexpr float kOnX = 8, kOnW = 38, kMapX = 52, kMapW = 42, kMoreX = 103, kKeyY = 135, kKeyH = 24;
static const juce::Colour field { 0xff33205f }, minus { 0xff3a6cff };
Shaker::Shaker (MooProcessor& p) : proc (p), glass (picture ("reflection_drawer.png")) { setOpaque (true); }
void Shaker::tick()
{
    for (int m = 0; m < kMods; ++m) { const float o = proc.mod.out[m].load (std::memory_order_relaxed), d = proc.modValue (m, mDepth); trace[m][pos] = proc.modActive (m) ? (d < 0 ? -o : o) : 0.0f; }
    pos = (pos + 1) & 63; if (isShowing()) repaint();
}
static void put (juce::Graphics& g, const juce::String& t, float x, float base, float size, juce::Colour c, juce::Justification j = juce::Justification::left) { g.setFont (screen (size)); g.setColour (c); g.drawSingleLineText (t, juce::roundToInt (x), juce::roundToInt (base), j); }
void Shaker::paint (juce::Graphics& g)
{
    g.fillAll (screenBg); if (pick >= 0) paintPick (g); else if (grid) paintGrid (g); else paintColumns (g);
    g.setColour (juce::Colours::black.withAlpha (0.32f)); for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
    g.setOpacity (1); g.drawImage (glass, getLocalBounds().toFloat());
}
void Shaker::paintColumns (juce::Graphics& g)
{
    g.setColour (field.withAlpha (0.55f)); g.fillRect (0.0f, 0.0f, kHead, 164.0f); static const char* head[4] = { "MOD", "SHAPE", "TIMING", "TARGET" }; for (int i = 0; i < 4; ++i) put (g, head[i], 7, kRow[i + 1] - 9, 19, dot);
    g.setColour (barHi); g.fillRect (4.0f, kRow[4] + 4, kHead - 8, 26.0f); put (g, "GRID", 15, 155, 21, teal);
    for (int m = 0; m < kMods; ++m)
    {
        const float x = kHead + (float) m * kCol, t = x + 9; const bool on = proc.modActive (m); const float al = on ? 1.0f : 0.42f; const int shape = choice (m, mShape), target = choice (m, mTarget); const bool sync = proc.modValue (m, mSync) > 0.5f;
        g.setColour (field.withAlpha (on ? 0.42f : 0.2f)); g.fillRect (x + 2, 3.0f, kCol - 5, 158.0f); g.setColour ((on ? zero : theme::grid).withAlpha (0.9f)); g.fillRect (x + 2, 3.0f, kCol - 5, 1.5f);
        put (g, juce::String (m + 1), t, 24, 24, dot.withAlpha (al));
        juce::Path p; float lx = 0, ly = 0; for (int k = 0; k < 64; ++k) { lx = t + 18 + (float) k * 1.15f; ly = 17 - trace[m][(pos + k) & 63] * 10; if (k) p.lineTo (lx, ly); else p.startNewSubPath (lx, ly); }
        g.setColour (teal.withAlpha (al)); g.strokePath (p, juce::PathStrokeType (1.7f)); if (on) { g.setColour (dot); g.fillEllipse (lx - 2.6f, ly - 2.6f, 5.2f, 5.2f); }
        const float right = x + kCol - 9; put (g, modAmount (proc.modValue (m, mDepth)), right, 23, 19, name.withAlpha (al), juce::Justification::right);
        put (g, milkshake::kShapeNames[shape], t, kRow[2] - 9, 20, teal.withAlpha (al));
        float tx = t; if (shape != milkshake::Dice) { const juce::String s = sync ? "SYNC" : "FREE"; put (g, s, tx, kRow[3] - 9, 19, name.withAlpha (al)); tx += juce::GlyphArrangement::getStringWidth (screen (19), s) + 8; }
        char v[40]; milkshake::rateText (proc.modValue (m, mRate), sync, shape, v, 40); put (g, v, tx, kRow[3] - 9, 19, teal.withAlpha (al));
        put (g, kTargetName[target], t, kRow[4] - 9, 20, (on ? dot : teal).withAlpha (al));
        int more = 0; for (int k = 0; k < kTargets; ++k) if (k != target && std::abs (proc.amount (m, k)) > 0.004f) ++more; if (more) put (g, "+" + juce::String (more), x + kMoreX, 153, 19, name.withAlpha (al));
        const auto key = [&] (float kx, float kw, const char* text, juce::Colour fill, juce::Colour line, juce::Colour ink2) { const juce::Rectangle<float> b (x + kx, kKeyY, kw, kKeyH); g.setColour (fill); g.fillRect (b); g.setColour (line); g.drawRect (b, 1.5f); put (g, text, b.getCentreX(), kKeyY + 17.5f, 18, ink2, juce::Justification::horizontallyCentred); };
        const bool sw = proc.modOn (m); key (kOnX, kOnW, sw ? "ON" : "OFF", sw ? barHi : juce::Colours::transparentBlack, sw ? barHi : theme::grid, sw ? juce::Colours::white : name);
        const bool waits = mapping == m; key (kMapX, kMapW, "MAP", waits ? (juce::Time::getMillisecondCounter() / 300 % 2 ? barHi : active) : juce::Colours::transparentBlack, waits ? active : zero, waits ? juce::Colours::white : teal);
    }
}
void Shaker::paintPick (juce::Graphics& g)
{
    const bool target = pick & 1; const int m = pick / 2, now = choice (m, target ? mTarget : mShape), n = target ? (int) kTargets : (int) milkshake::kNumShapes; const float w = (float) getWidth(), cw = w / 6;
    g.setColour (field.withAlpha (0.7f)); g.fillRect (0.0f, 0.0f, w, 28.0f); put (g, "MOD " + juce::String (m + 1) + (target ? " TARGET" : " SHAPE"), 12, 21, 23, dot); put (g, "CLOSE", w - 14, 21, 23, name, juce::Justification::right);
    for (int i = 0; i < n; ++i) { const float x = (float) (i % 6) * cw, y = 36 + (float) (i / 6) * 44; g.setColour (i == now ? active.withAlpha (0.55f) : field.withAlpha (0.35f)); g.fillRect (x + 4, y, cw - 8, 36.0f); put (g, target ? kTargetName[i] : milkshake::kShapeNames[i], x + 16, y + 25, 23, teal); }
}
void Shaker::paintGrid (juce::Graphics& g)
{
    const float w = (float) getWidth(); g.setColour (field.withAlpha (0.7f)); g.fillRect (0.0f, 0.0f, w, kGridTop); g.setColour (barHi); g.fillRect (4.0f, 3.0f, kGridHead - 10, 19.0f); put (g, "BACK", 26, 19, 19, teal);
    for (int t = 0; t < kTargets; ++t) put (g, kTargetName[t], kGridHead + ((float) t + 0.5f) * kGridCol, 18, 18, dot, juce::Justification::horizontallyCentred);
    for (int m = 0; m < kMods; ++m)
    {
        const float y = kGridTop + (float) m * kGridRow; const bool on = proc.modActive (m); if (m) { g.setColour (theme::grid.withAlpha (0.6f)); g.fillRect (4.0f, y, w - 8, 0.6f); }
        put (g, juce::String (m + 1) + " " + milkshake::kShapeNames[choice (m, mShape)], 8, y + 14, 17, (on ? teal : name).withAlpha (on ? 1.0f : 0.5f));
        for (int t = 0; t < kTargets; ++t)
        {
            const float sees = proc.modOn (m) ? 1.0f : 0.22f / 0.6f, a = proc.amount (m, t), cx = kGridHead + ((float) t + 0.5f) * kGridCol, half = kGridCol / 2 - 3; g.setColour (field.withAlpha (0.35f)); g.fillRect (cx - half, y + 2, half * 2, 14.0f);
            if (std::abs (a) < 0.004f) { g.setColour (theme::grid); g.fillRect (cx - 2, y + 8, 4.0f, 2.0f); continue; }
            const float e = cx + a * half; g.setColour ((a > 0 ? active : minus).withAlpha (0.6f * sees)); g.fillRect (juce::jmin (cx, e), y + 2, std::abs (e - cx), 14.0f);
            put (g, (a > 0 ? "+" : "") + juce::String (juce::roundToInt (a * 100)), cx, y + 14, 17, (t == choice (m, mTarget) ? juce::Colour (0xfffff08c) : juce::Colours::white).withAlpha (sees < 1 ? 0.5f : 1.0f), juce::Justification::horizontallyCentred);
        }
    }
}
void Shaker::mouseDown (const juce::MouseEvent& e)
{
    const float x = e.position.x, y = e.position.y; drag = nullptr; const auto set = [this] (int m, int part, float v) { MooProcessor::put (proc.modParam (m, part), v); };
    if (pick >= 0)
    {
        if (y < 30) { if (x > (float) getWidth() - 80) pick = -1; repaint(); return; }
        const bool target = pick & 1; const int i = (int) ((y - 36) / 44) * 6 + (int) (x / ((float) getWidth() / 6)), n = target ? (int) kTargets : (int) milkshake::kNumShapes; if (y < 36 || i < 0 || i >= n) return;
        if (target) set (pick / 2, kModParts + i, 0); set (pick / 2, target ? mTarget : mShape, (float) i); pick = -1; repaint(); return;
    }
    if (grid)
    {
        if (y < kGridTop) { if (x < kGridHead) grid = false; repaint(); return; }
        const int m = (int) ((y - kGridTop) / kGridRow); if (m < 0 || m >= kMods) return; if (x < kGridHead) { pick = m * 2; repaint(); return; }
        const int t = juce::jlimit (0, (int) kTargets - 1, (int) ((x - kGridHead) / kGridCol)); if (! proc.hasEffect (m) && choice (m, mTarget) != t) set (m, mTarget, (float) t);      // the first field becomes the main target
        drag = &proc.modParam (m, choice (m, mTarget) == t ? (int) mDepth : kModParts + t); from = drag->convertFrom0to1 (drag->getValue()); moved = false; drag->beginChangeGesture(); return;
    }
    if (x < kHead) { if (y >= kRow[4]) grid = true; repaint(); return; }
    const int m = (int) ((x - kHead) / kCol); if (m >= kMods) return;
    if (y < kRow[2]) pick = m * 2; else if (y < kRow[3]) { if (choice (m, mShape) != milkshake::Dice) set (m, mSync, proc.modValue (m, mSync) > 0.5f ? 0.0f : 1.0f); } else if (y < kRow[4]) pick = m * 2 + 1;
    else { const float k = x - kHead - (float) m * kCol; if (k >= kOnX - 3 && k < kOnX + kOnW + 3) set (m, mOn, proc.modOn (m) ? 0.0f : 1.0f); else if (k >= kMapX - 3 && k < kMapX + kMapW + 3) { if (onMap) onMap (mapping == m ? -1 : m); } else if (k >= kMoreX - 4) grid = true; }
    repaint();
}
void Shaker::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == nullptr || std::abs (e.getDistanceFromDragStartY()) < 3) return; moved = true; const float v = juce::jlimit (-1.0f, 1.0f, from - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 600.0f : 110.0f)); drag->setValueNotifyingHost (drag->convertTo0to1 (std::round (v * 100) / 100));
}
void Shaker::mouseUp (const juce::MouseEvent& e)
{
    if (drag == nullptr) return; if (! moved && e.getNumberOfClicks() == 1 && std::abs (from) < 0.004f) drag->setValueNotifyingHost (drag->convertTo0to1 (0.4f)); drag->endChangeGesture(); drag = nullptr;
}
void Shaker::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! grid || pick >= 0 || drag == nullptr || e.position.x < kGridHead) return; drag->setValueNotifyingHost (drag->convertTo0to1 (0));
}
juce::String Shaker::getTooltip()
{
    const auto p = getMouseXYRelative().toFloat(); if (pick >= 0) return {};
    if (grid) return p.y < kGridTop ? juce::String() : p.x < kGridHead ? "Choose the shape" : "Click: add this target. Drag up or down: amount. Double-click: off.";
    if (p.x < kHead) return p.y >= kRow[4] ? "Table: one modulator, many targets" : juce::String();
    return p.y < kRow[2] ? "Choose the shape" : p.y < kRow[3] ? "In time with the song, or free" : p.y < kRow[4] ? "Choose the target" : [&] { const float k = std::fmod (p.x - kHead, kCol); return k < kOnX + kOnW + 3 ? "Switches this modulator off and on. Its settings stay." : k < kMapX + kMapW + 3 ? "Then click a knob on the device: it becomes the target. With Shift: one more target." : "Table: one modulator, many targets"; }();
}
