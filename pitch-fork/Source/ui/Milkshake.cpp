#include "Milkshake.h"
#include "BinaryData.h"
using namespace juce;
using namespace pitchfork;
namespace ms = milkshake;

static const Colour violetDark (0xff33205f), violetKey (0xff5b2f9c), blue (0xff3a6cff);

ShakeScreen::ShakeScreen (PitchForkProcessor& p) : proc (p)
{
    setTooltip ("Click a shape, timing or target to change it. ON switches a modulator, MAP lets you click the knob it should move. GRID sends one modulator to several targets.");
    proc.readShake (now); preview.prepare (kOwnTargets);
}
bool ShakeScreen::active (const ms::Slot& s) { for (int t = 0; t < kAllTargets; ++t) if (std::abs (amount (s, t)) >= .004f) return true; return false; }

void ShakeScreen::tick (const ms::Settings& s, bool changed)
{
    now = s; for (int i = 0; i < ms::kMods; ++i) if (const bool o = proc.modOn (i); o != on[(size_t) i]) { on[(size_t) i] = o; changed = true; }
    tracePos = (tracePos + 1) & 63; bool any = false;
    { auto shown = s; for (auto& q : shown.slot) { q.depth = 1; q.target = 0; for (auto& e : q.extra) e = 0; } const float ph = proc.core.uiPhase; if (ph < lastPhase) preview.hit(); lastPhase = ph; preview.process (1 / 30.0, shown, { false, 0, proc.hostBpm.load() }, 0); }
    for (int i = 0; i < ms::kMods; ++i)
    {
        const bool lit = live (i); any = any || lit;
        const float o = (active (s.slot[i]) ? proc.core.shake.out[i] : preview.out[i]).load (std::memory_order_relaxed);
        trace[(size_t) i][(size_t) ((tracePos + 63) & 63)] = lit ? (s.slot[i].depth < 0 ? -o : o) : 0.0f;
    }
    if (changed) repaint(); else if (view == View::normal && any) repaint (0, 0, getWidth(), rows[1]);
    if (waiting >= 0 && (tracePos & 7) == 0) repaint (0, rows[4], getWidth(), rows[5] - rows[4]);
}

void ShakeScreen::text (Graphics& g, const String& t, float x, float y, float size, Colour c, Justification j) const
{
    g.setColour (c); g.setFont (CopycowLook::font (size));
    g.drawText (t, j.testFlags (Justification::left) ? Rectangle<float> (x, y - 12, 400, 24) : j.testFlags (Justification::right) ? Rectangle<float> (x - 400, y - 12, 400, 24) : Rectangle<float> (x - 200, y - 12, 400, 24), j, false);
}

void ShakeScreen::paint (Graphics& g) { view == View::grid ? paintGrid (g) : view == View::picker ? paintPicker (g) : paintNormal (g); }

void ShakeScreen::paintNormal (Graphics& g)
{
    using namespace colours;
    const float w = ((float) getWidth() - head) / ms::kMods, h = (float) getHeight();
    g.setColour (violetDark.withAlpha (.55f)); g.fillRect (0.0f, 0.0f, head, h);
    static const char* titles[] = { "MOD", "SHAPE", "TIMING", "TARGET" };
    for (int i = 0; i < 4; ++i) text (g, titles[i], 7, (float) (rows[i] + rows[i + 1]) * .5f, 18, dot);
    g.setColour (violetKey); g.fillRect (4.0f, (float) rows[4] + 4, head - 8, 26.0f); text (g, "GRID", head / 2, (float) rows[4] + 17, 20, curve, Justification::centred);
    for (int i = 0; i < ms::kMods; ++i)
    {
        const auto& s = now.slot[i]; const bool enabled = on[(size_t) i], lit = live (i); const float a = lit ? 1.0f : .42f, x = head + (float) i * w;
        g.setColour (violetDark.withAlpha (lit ? .42f : .2f)); g.fillRect (x + 2, 3.0f, w - 5, h - 6);
        g.setColour ((lit ? zero : grid).withAlpha (.9f)); g.fillRect (x + 2, 3.0f, w - 5, 1.5f);
        text (g, String (i + 1), x + 8, 18, 22, dot.withAlpha (a));
        Path p; for (int k = 0; k < 64; ++k) { const Point<float> q (x + 24 + (float) k * .9f, 18 - jlimit (-1.0f, 1.0f, trace[(size_t) i][(size_t) ((tracePos + k) & 63)]) * 10); k ? p.lineTo (q) : p.startNewSubPath (q); }
        g.setColour (curve.withAlpha (a)); g.strokePath (p, PathStrokeType (1.8f)); if (lit) { g.setColour (dot); g.fillEllipse (Rectangle<float> (6, 6).withCentre (p.getCurrentPosition())); }
        const int d = roundToInt (s.depth * 100); text (g, (d > 0 ? "+" : "") + String (d) + "%", x + w - 8, 18, 18, name.withAlpha (a), Justification::centredRight);
        text (g, ms::kShapeNames[s.shape], x + 8, 50, 19, curve.withAlpha (a));
        char r[24]; ms::rateText (s.rate, s.sync, s.shape, r, sizeof (r));
        if (s.shape == ms::Dice) text (g, r, x + 8, 82, 18, curve.withAlpha (a)); else { text (g, s.sync ? "SYNC" : "FREE", x + 8, 82, 18, name.withAlpha (a)); text (g, r, x + 44, 82, 18, curve.withAlpha (a)); }
        text (g, kTargetNames[s.target], x + 8, 114, 19, (lit ? dot : curve).withAlpha (a));
        int more = 0; for (int t = 0; t < kAllTargets; ++t) if (t != s.target && std::abs (amount (s, t)) >= .004f) ++more;
        const bool wait = waiting == i, blink = (tracePos & 8) != 0;
        auto key = [&] (const char* t, float left, float width, bool filled, Colour c) { const Rectangle<float> b (x + left, (float) rows[4] + 5, width, 24); g.setColour (c.withAlpha (filled ? 1.0f : .75f)); if (filled) g.fillRect (b); else g.drawRect (b, 1.0f); text (g, t, b.getCentreX(), b.getCentreY() + .5f, 18, filled ? Colours::white : name.withAlpha (.7f), Justification::centred); };
        key (enabled ? "ON" : "OFF", 6, 36, enabled, enabled ? violetKey : grid);
        key ("MAP", 46, 40, wait, wait ? (blink ? colours::active : violetKey) : zero);
        if (more > 0) text (g, "+" + String (more), x + 94, 147, 19, name);
    }
}

void ShakeScreen::paintPicker (Graphics& g)
{
    using namespace colours;
    const float w = (float) getWidth() / 6; g.setColour (violetDark.withAlpha (.7f)); g.fillRect (0, 0, getWidth(), 28);
    text (g, "MOD " + String (pickSlot + 1) + (pickTarget ? " TARGET" : " SHAPE"), 12, 14, 22, dot); text (g, "CLOSE", (float) getWidth() - 12, 14, 22, name, Justification::centredRight);
    const auto& s = now.slot[pickSlot];
    for (int i = 0, n = pickTarget ? (int) kAllTargets : (int) ms::kNumShapes; i < n; ++i)
    {
        const float x = (float) (i % 6) * w, y = 34 + (float) (i / 6) * 42;
        if (i == (pickTarget ? s.target : s.shape)) { g.setColour (colours::active.withAlpha (.55f)); g.fillRect (x + 4, y, w - 8, 34.0f); }
        text (g, pickTarget ? kTargetNames[i] : ms::kShapeNames[i], x + 14, y + 17, 23, curve);
    }
}

void ShakeScreen::paintGrid (Graphics& g)
{
    using namespace colours;
    const float c = cellWidth(); g.setColour (violetDark.withAlpha (.7f)); g.fillRect (0.0f, 0.0f, (float) getWidth(), gridTop);
    g.setColour (violetKey); g.fillRect (4.0f, 3.0f, gridHead - 10, gridTop - 5); text (g, "BACK", gridHead / 2 - 1, 12.5f, 18, curve, Justification::centred);
    for (int t = 0; t < kAllTargets; ++t) text (g, kTargetNames[t], gridHead + ((float) t + .5f) * c, 13, 16, dot, Justification::centred);
    for (int i = 0; i < ms::kMods; ++i)
    {
        const auto& s = now.slot[i]; const bool lit = live (i); const float y = gridTop + (float) i * gridRow;
        text (g, String (i + 1) + " " + ms::kShapeNames[s.shape], 7, y + 9, 16, lit ? curve : name.withAlpha (.5f));
        if (i > 0) { g.setColour (grid.withAlpha (.6f)); g.fillRect (4.0f, y, (float) getWidth() - 8, .6f); }
        for (int t = 0; t < kAllTargets; ++t)
        {
            const float a = amount (s, t), x = gridHead + ((float) t + .5f) * c; g.setColour (violetDark.withAlpha (.35f)); g.fillRect (x - c / 2 + 3, y + 2, c - 6, 14.0f);
            if (std::abs (a) < .004f) { g.setColour (grid); g.fillRect (x - 1.5f, y + 8, 3.0f, 2.0f); continue; }
            const float e = x + a * (c / 2 - 3); g.setColour ((a > 0 ? colours::active : blue).withAlpha (lit ? .6f : .22f)); g.fillRect (jmin (x, e), y + 2, std::abs (e - x), 14.0f);
            const int v = roundToInt (a * 100); text (g, (v > 0 ? "+" : "") + String (v), x, y + 9, 16, t == s.target ? Colour (0xfffff08c) : Colours::white, Justification::centred);
        }
    }
}

bool ShakeScreen::cellAt (Point<float> p, int& slot, int& target) const
{
    slot = (int) std::floor ((p.y - gridTop) / gridRow); target = (int) std::floor ((p.x - gridHead) / cellWidth());
    return p.y >= gridTop && p.x >= gridHead && isPositiveAndBelow (slot, (int) ms::kMods) && isPositiveAndBelow (target, (int) kAllTargets);
}

void ShakeScreen::setMapping (int m) { if (m == waiting) return; waiting = m; repaint(); if (onMapping) onMapping(); }

void ShakeScreen::choose (int slot, bool target, int index)
{
    if (target) proc.setParam (id::modTo (slot + 1, index), 0); // sonst zaehlt das neue Hauptziel doppelt
    proc.setParam (id::mod (slot + 1, target ? "Target" : "Shape"), (float) index);
    view = before; proc.readShake (now); repaint();
}

void ShakeScreen::mouseDown (const MouseEvent& e)
{
    proc.readShake (now); const auto p = e.position; dragging = nullptr; const int was = waiting; setMapping (-1);
    auto pick = [this] (int slot, bool target) { before = view; view = View::picker; pickSlot = slot; pickTarget = target; repaint(); };
    if (view == View::picker)
    {
        if (p.y < 30) { if (p.x > (float) getWidth() - 80) { view = before; repaint(); } return; }
        const int c = (int) (p.x / ((float) getWidth() / 6)), r = (int) std::floor ((p.y - 34) / 42), i = r * 6 + c;
        if (c >= 0 && c < 6 && r >= 0 && i < (pickTarget ? (int) kAllTargets : (int) ms::kNumShapes)) choose (pickSlot, pickTarget, i);
        return;
    }
    if (view == View::grid)
    {
        if (p.y < gridTop) { if (p.x < gridHead) { view = View::normal; repaint(); } return; }
        int s, t;
        if (! cellAt (p, s, t)) { if (p.x < gridHead && isPositiveAndBelow (s, (int) ms::kMods)) pick (s, false); return; }
        // Erstes Feld eines stillen Modulators wird sein Hauptziel
        if (! active (now.slot[s]) && now.slot[s].target != t) { proc.setParam (id::mod (s + 1, "Target"), (float) t); proc.readShake (now); }
        dragging = proc.state.getParameter (now.slot[s].target == t ? id::mod (s + 1, "Depth") : id::modTo (s + 1, t));
        dragStart = dragging->convertFrom0to1 (dragging->getValue()); moved = false; dragging->beginChangeGesture();
        return;
    }
    if (p.x < head) { if (p.y >= (float) rows[4]) { view = View::grid; repaint(); } return; }
    const int s = jlimit (0, ms::kMods - 1, (int) ((p.x - head) / (((float) getWidth() - head) / ms::kMods)));
    if (p.y < (float) rows[2]) pick (s, false);
    else if (p.y < (float) rows[3]) { if (now.slot[s].shape != ms::Dice) proc.setParam (id::mod (s + 1, "Sync"), now.slot[s].sync ? 0.0f : 1.0f); }
    else if (p.y < (float) rows[4]) pick (s, true);
    else
    {
        const float x = std::fmod (p.x - head, ((float) getWidth() - head) / ms::kMods); int more = 0;
        for (int t = 0; t < kAllTargets; ++t) if (t != now.slot[s].target && std::abs (amount (now.slot[s], t)) >= .004f) ++more;
        if (x < 44)
        {   // ohne Wirkung startet der Klick mit +40 %, sonst schaltet er nur um
            const bool idle = ! active (now.slot[s]), was2 = proc.modOn (s); if (idle) proc.setParam (id::mod (s + 1, "Depth"), .4f);
            if (! idle || ! was2) proc.setParam (id::mod (s + 1, "On"), was2 ? 0.0f : 1.0f);
            on[(size_t) s] = proc.modOn (s); proc.readShake (now); repaint();
        }
        else if (x < 90) { if (was != s) setMapping (s); }
        else if (more > 0) { view = View::grid; repaint(); }
    }
}

void ShakeScreen::mouseDrag (const MouseEvent& e)
{
    if (dragging == nullptr) return;
    const float dy = (float) -e.getDistanceFromDragStartY(); if (! moved && std::abs (dy) < 2) return;
    moved = true; dragging->setValueNotifyingHost (dragging->convertTo0to1 (jlimit (-1.0f, 1.0f, std::round ((dragStart + dy / (e.mods.isShiftDown() ? 600.0f : 110.0f)) * 100) / 100)));
}

void ShakeScreen::mouseUp (const MouseEvent& e)
{
    if (dragging == nullptr) return;
    if (! moved && e.getNumberOfClicks() < 2 && std::abs (dragStart) < .004f) dragging->setValueNotifyingHost (dragging->convertTo0to1 (.4f)); // Klick ins leere Feld
    dragging->endChangeGesture(); dragging = nullptr;
}

void ShakeScreen::mouseDoubleClick (const MouseEvent& e)
{
    int s, t; if (view != View::grid || ! cellAt (e.position, s, t)) return;
    proc.readShake (now); if (now.slot[s].target == t) proc.setParam (id::mod (s + 1, "Depth"), 0); proc.setParam (id::modTo (s + 1, t), 0);
}

//==============================================================================
ShakeDrawer::ShakeDrawer (PitchForkProcessor& p) : panel ({ { { BinaryData::schublade_metall_jpg, BinaryData::schublade_metall_jpgSize }, { BinaryData::schublade_holz_jpg, BinaryData::schublade_holz_jpgSize }, { BinaryData::schublade_fell_jpg, BinaryData::schublade_fell_jpgSize } } }), screen (p), proc (p),
    random ("shakeRandom", "Stirs up a new set of modulations. Your knobs stay where they are."), clear ("shakeClear", "Sets all modulation amounts to zero. Shapes, rates and targets stay.")
{
    setSize (layout::width, layout::shakeHeight);
    addAndMakeVisible (panel); panel.setBounds (getLocalBounds());
    for (auto* b : { &random, &clear }) addAndMakeVisible (b);
    random.setTitle ("Milk-Shake random"); clear.setTitle ("Milk-Shake clear");
    random.onClick = [this] { proc.randomiseShake(); flash[0] = 1; }; clear.onClick = [this] { proc.clearShake(); flash[1] = 1; };
    for (int i = 0; i < ms::kMods; ++i)
    {
        addAndMakeVisible (leds.add (new hw::Led ("shakeLed" + String (i))));
        const float x = layout::shakeColumns[i];
        addAndMakeVisible (knobs.add (new hw::Knob (proc.state, id::mod (i + 1, "Rate"), { x + layout::shakeRateX, layout::shakeRateY }, layout::shakeRateR, "Speed of the movement. For FOLLOW and HIT it sets how long they ring out.")));
        addAndMakeVisible (knobs.add (new hw::Knob (proc.state, id::mod (i + 1, "Depth"), { x + layout::shakeDepthX, layout::shakeDepthY }, layout::shakeDepthR, "How strongly it moves the target. Centre is off, left is upside down.")));
    }
    addAndMakeVisible (screen); screen.setBounds (hw::rect (layout::shakeScreen).toNearestInt());
    addAndMakeVisible (scan); scan.setBounds (getLocalBounds());
}

void ShakeDrawer::tick (const ms::Settings& s, bool changed, bool bypassed)
{
    screen.tick (s, changed); screen.setAlpha (bypassed ? .35f : 1.0f);
    for (int i = 0; i < ms::kMods; ++i) leds[i]->set (bypassed || ! proc.modOn (i) || ! ShakeScreen::active (s.slot[i]) ? 0.0f : jlimit (0.0f, 1.0f, std::abs (proc.core.shake.out[i].load (std::memory_order_relaxed)) * 1.6f));
    random.setLight (flash[0], .8f); clear.setLight (flash[1], .8f); for (auto& f : flash) f = f < .05f ? 0.0f : f * .75f;
}

//==============================================================================
MapOverlay::MapOverlay (PitchForkProcessor& p) : proc (p)
{
    static const char* const ids[] = { id::depth, id::smoothing, id::mutate, id::drift, id::phase, id::stereoSpread, id::formant, id::drive, id::mix, id::gain, id::rate }; // Reihenfolge wie ModTarget ab tDepth
    for (int i = 0; i < (int) std::size (ids); ++i) { const auto& c = hw::control (ids[i]); spots.push_back ({ tDepth + i, { c.x, c.y }, c.r }); }
    { const auto& c = hw::control (id::range); spots.push_back ({ tDepth, { c.x, c.y }, c.r }); } // Range wirkt genau wie Depth
    setWantsKeyboardFocus (true); setMouseCursor (MouseCursor::PointingHandCursor); setTitle ("Map modulator");
}

void MapOverlay::begin (int m) { modulator = m; hover = -1; setVisible (true); toFront (false); if (isShowing()) grabKeyboardFocus(); repaint(); }

std::array<MapOverlay::Spot, 2> MapOverlay::nextSpots() const
{
    const float x = layout::shakeColumns[(modulator + 1) % ms::kMods], y = (float) (layout::height + 8);
    return { { { tNextRate, { x + layout::shakeRateX, y + layout::shakeRateY }, layout::shakeRateR }, { tNextDepth, { x + layout::shakeDepthX, y + layout::shakeDepthY }, layout::shakeDepthR } } };
}

bool MapOverlay::hitTest (int x, int y)
{
    if (y < layout::height) return true;
    for (auto& s : nextSpots()) if (s.centre.getDistanceFrom (Point<int> (x, y).toFloat()) <= s.radius + 3) return true;
    return false;
}

int MapOverlay::targetAt (Point<float> p) const
{
    for (auto& s : nextSpots()) if (s.centre.getDistanceFrom (p) <= s.radius + 3) return s.target;
    for (auto& s : spots) if (s.centre.getDistanceFrom (p) <= s.radius + 9) return s.target;
    return hw::rect (layout::screen).contains (p) ? (int) tPitch : -1;
}

void MapOverlay::paint (Graphics& g)
{
    milkshake::Settings all; proc.readShake (all); const auto& slot = all.slot[modulator]; const auto screen = hw::rect (layout::screen);
    Path dim; dim.setUsingNonZeroWinding (false); dim.addRectangle (getLocalBounds().withHeight (layout::height)); dim.addRectangle (screen);
    for (auto& s : spots) dim.addEllipse (Rectangle<float> (2 * s.radius + 14, 2 * s.radius + 14).withCentre (s.centre));
    g.setColour (Colours::black.withAlpha (.5f)); g.fillPath (dim);
    auto colourFor = [&] (int t) { return std::abs (milkshake::amount (slot, t)) >= .004f ? colours::dot : colours::curveGlow; };
    auto ring = [&] (const Path& p, int t) { const auto c = colourFor (t); if (hover == t) { g.setColour (c.withAlpha (.2f)); g.fillPath (p); } g.setColour (c.withAlpha (.3f)); g.strokePath (p, PathStrokeType (hover == t ? 11.0f : 8.0f)); g.setColour (c); g.strokePath (p, PathStrokeType (hover == t ? 4.0f : 2.5f)); };
    for (auto& s : spots) { Path p; p.addEllipse (Rectangle<float> (2 * s.radius + 12, 2 * s.radius + 12).withCentre (s.centre)); ring (p, s.target); }
    for (auto& s : nextSpots()) { Path p; p.addEllipse (Rectangle<float> (2 * s.radius + 6, 2 * s.radius + 6).withCentre (s.centre)); ring (p, s.target); }
    { Path p; p.addRectangle (screen.reduced (3)); ring (p, tPitch); }
    const auto bar = screen.withTop (screen.getBottom() - 40).reduced (10, 6); g.setColour (violetDark.withAlpha (.95f)); g.fillRect (bar);
    g.setFont (CopycowLook::font (20)); g.setColour (colours::dot); g.drawText ("MOD " + String (modulator + 1), bar.reduced (12, 0), Justification::centredLeft);
    g.setColour (colours::curve); g.drawText (hover >= 0 ? String ("-> ") + kTargetNames[hover] + (hover == tNextRate || hover == tNextDepth ? " (MOD " + String ((modulator + 1) % ms::kMods + 1) + ")" : hover == tDepth ? String (" (SAME AS RANGE)") : String()) : String ("CLICK A GLOWING KNOB, OR THIS DISPLAY FOR PITCH"), bar.reduced (12, 0).withTrimmedLeft (60), Justification::centredLeft);
    g.setColour (colours::name); g.drawText ("SHIFT ADDS   ESC CANCELS", bar.reduced (12, 0), Justification::centredRight);
}

void MapOverlay::mouseMove (const MouseEvent& e) { if (const int t = targetAt (e.position); t != hover) { hover = t; repaint(); } }
void MapOverlay::mouseDown (const MouseEvent& e)
{
    const int t = targetAt (e.position); const bool add = e.mods.isShiftDown();
    if (t >= 0) proc.mapTarget (modulator, t, add);
    if (t >= 0 && add) repaint(); else if (onDone) onDone();   // mit Umschalt geht es weiter
}
bool MapOverlay::keyPressed (const KeyPress& k) { if (k != KeyPress::escapeKey) return false; if (onDone) onDone(); return true; }
