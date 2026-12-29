#include "Milkshake.h"
#include "BinaryData.h"
using namespace juce;
using namespace pitchfork;
namespace ms = milkshake;

static const Colour violetDark (0xff33205f), violetKey (0xff5b2f9c), blue (0xff3a6cff);
static constexpr float curveLeft = 28, curveRight = 160, curveMid = 39, curveReach = 30;   // Kurve in ihrer Zeile

ShakeScreen::ShakeScreen (PitchForkProcessor& p) : proc (p) { setMouseCursor (MouseCursor::PointingHandCursor); proc.readShake (now); preview.prepare (kOwnTargets); }
bool ShakeScreen::active (const ms::Slot& s) { for (int t = 0; t < kAllTargets; ++t) if (std::abs (amount (s, t)) >= .004f) return true; return false; }

void ShakeScreen::tick (const ms::Settings& s, bool changed)
{
    now = s; for (int i = 0; i < ms::kMods; ++i) if (const bool o = proc.modOn (i); o != on[(size_t) i]) { on[(size_t) i] = o; changed = true; }
    const auto at = (size_t) tracePos; tracePos = (tracePos + 1) % points;
    {   // Ohne Wirkung rechnet der Klangteil nichts, dann laeuft die Form hier mit
        auto shown = s; for (auto& q : shown.slot) { q.depth = 0; for (auto& e : q.extra) e = 0; }
        const float ph = proc.core.uiPhase; if (ph < lastPhase) preview.hit(); lastPhase = ph;
        preview.process (1 / 30.0, shown, { false, 0, proc.hostBpm.load() }, 0);
    }
    const bool running = PitchForkCore::shakeActive (proc.currentParams().shake);
    for (int i = 0; i < ms::kMods; ++i)
    {
        const float o = proc.core.shake.out[i].load (std::memory_order_relaxed); const auto& q = s.slot[i];
        wave[(size_t) i][at] = (running ? proc.core.shake.wave[i] : preview.wave[i]).load (std::memory_order_relaxed);
        trace[(size_t) i][at] = on[(size_t) i] ? jlimit (-1.0f, 1.0f, (q.depth < 0 ? -o : o) * (float) q.range) : 0.0f;
    }
    if (changed || view == View::normal) repaint();
}

void ShakeScreen::text (Graphics& g, const String& t, float x, float y, float size, Colour c, Justification j)
{
    g.setColour (c); g.setFont (CopycowLook::font (size));
    g.drawText (t, Rectangle<float> (j.testFlags (Justification::left) ? x : j.testFlags (Justification::right) ? x - 300 : x - 150, y - 12, 300, 24), j, false);
}

void ShakeScreen::paint (Graphics& g) { view == View::grid ? paintGrid (g) : view == View::picker ? paintPicker (g) : paintNormal (g); }

void ShakeScreen::paintNormal (Graphics& g)
{
    using namespace colours;
    const float w = (float) getWidth(), right = w - 9; const auto r = Justification::centredRight, m = Justification::centred;
    text (g, "MODULATORS", 10, 15, 19, dot); g.setColour (violetKey); g.fillRect (w - 58, 5.0f, 52.0f, 21.0f); text (g, "GRID", w - 32, 15.5f, 19, curve, m);
    for (int i = 0; i < ms::kMods; ++i)
    {
        const auto& s = now.slot[i]; const bool lit = on[(size_t) i]; const float a = lit ? 1.0f : .42f, y = rowTop (i);
        g.setColour (violetDark.withAlpha (lit ? .42f : .2f)); g.fillRect (4.0f, y + 2, w - 8, row - 4);
        g.setColour ((lit ? zero : grid).withAlpha (.9f)); g.fillRect (4.0f, y + 2, w - 8, 1.5f);
        // Matt die ganze Form, hell das, was am Ziel ankommt
        const bool up = ms::isUnipolar (s.shape); const float sign = s.depth < 0 ? -1.0f : 1.0f, mid = y + curveMid, base = up ? mid + sign * curveReach : mid, tall = up ? 2 * curveReach : curveReach;
        g.setColour (Colour (0xff0b0820).withAlpha (.75f)); g.fillRect (curveLeft - 2, y + 6, curveRight - curveLeft + 6, 2 * curveReach + 6);
        g.setColour (zero.withAlpha (.3f * a)); for (float x = curveLeft; x < curveRight; x += 7) g.fillRect (x, base - (up ? sign : .5f), 3.0f, 1.0f);
        Path full, line, fill; Point<float> tip; fill.startNewSubPath (curveLeft, base);
        for (int k = 0; k < points; ++k)
        {
            const auto n = (size_t) ((tracePos + k) % points); const float x = curveLeft + (curveRight - curveLeft) * (float) k / (points - 1);
            const Point<float> q (x, jlimit (mid - curveReach, mid + curveReach, base - sign * wave[(size_t) i][n] * tall)); tip = { x, jlimit (mid - curveReach, mid + curveReach, base - trace[(size_t) i][n] * tall) };
            if (k == 0) { full.startNewSubPath (q); line.startNewSubPath (tip); } else { full.lineTo (q); line.lineTo (tip); } fill.lineTo (tip);
        }
        fill.lineTo (curveRight, base); fill.closeSubPath(); g.setColour (zero.withAlpha (.55f * a)); g.strokePath (full, PathStrokeType (1.2f));
        if (lit)
        {
            g.setColour (curve.withAlpha (.16f)); g.fillPath (fill); g.setColour (curve); g.strokePath (line, PathStrokeType (2.2f, PathStrokeType::curved));
            g.setColour (dot.withAlpha (.3f)); g.fillEllipse (Rectangle<float> (12, 12).withCentre (tip)); g.setColour (dot); g.fillEllipse (Rectangle<float> (6.4f, 6.4f).withCentre (tip));
        }
        text (g, String (i + 1), 10, y + 16, 22, dot.withAlpha (a));
        int more = 0; for (int t = 0; t < kAllTargets; ++t) if (t != s.target && std::abs (amount (s, t)) >= .004f) ++more; if (more > 0) text (g, "+" + String (more), 7, y + 53, 17, name);
        const int d = roundToInt (s.depth * 100) * s.range; text (g, (d > 0 ? "+" : "") + String (d) + "%", right, y + 16, 19, name.withAlpha (a), r);
        char t[24]; ms::rateText (s.rate, s.sync, s.shape, t, sizeof (t)); const bool dice = s.shape == ms::Dice;
        if (! dice) text (g, s.sync ? "SYNC" : "FREE", right, y + 36, 17, name.withAlpha (.8f * a), r); text (g, t, right, y + (dice ? 44 : 55), 19, curve.withAlpha (a), r);
        // Eine Zeile: ON, MAP, Ziel, Form
        const Rectangle<float> bOn (8, y + 75, 28, 18), bMap (40, y + 75, 34, 18); const float by = y + 84.5f; const bool wait = waiting == i;
        g.setColour (lit ? violetKey : grid); if (lit) g.fillRect (bOn); else g.drawRect (bOn, 1.0f); text (g, lit ? "ON" : "OFF", bOn.getCentreX(), by, 18, lit ? Colours::white : violet, m);
        if (wait) { g.setColour ((tracePos & 8) != 0 ? colours::active : violetKey); g.fillRect (bMap); } else { g.setColour (zero.withAlpha (lit ? 1.0f : .6f)); g.drawRect (bMap, 1.0f); } text (g, "MAP", bMap.getCentreX(), by, 18, wait ? Colours::white : curve.withAlpha (lit ? 1.0f : .6f), m);
        text (g, kTargetNames[s.target], 81, by, 18, (lit ? dot : curve).withAlpha (a)); text (g, ms::kShapeNames[s.shape], right, by, 18, curve.withAlpha (a), r);
    }
}

int ShakeScreen::listSize() const { return list == List::target ? (int) kAllTargets : list == List::time ? ms::kNumNotes : (int) ms::kNumShapes; }
int ShakeScreen::pickAt (Point<float> p) const { if (p.y < pickTop - 2) return -1; const int i = (int) ((p.y - pickTop + 2) / pickRow) * 2 + (p.x > (float) getWidth() * .5f ? 1 : 0); return i < listSize() ? i : -2; }

void ShakeScreen::paintPicker (Graphics& g)
{
    using namespace colours;
    const auto& s = now.slot[pickSlot]; const float w = (float) getWidth() * .5f; const int current = list == List::target ? s.target : list == List::shape ? s.shape : s.sync ? ms::noteIndex (s.rate) : -1;
    text (g, "MOD " + String (pickSlot + 1) + (list == List::target ? " TARGET" : list == List::shape ? " SHAPE" : " TIME"), 10, 16, 20, dot); text (g, "CLOSE", (float) getWidth() - 10, 16, 20, curve, Justification::centredRight);
    for (int i = 0; i < listSize(); ++i)
    {
        const float x = (float) (i % 2) * w, y = pickTop + (float) (i / 2) * pickRow;
        if (i == current) { g.setColour (colours::active.withAlpha (.55f)); g.fillRect (x + 5, y, w - 9, pickRow - 6); }
        text (g, list == List::target ? kTargetNames[i] : list == List::shape ? ms::kShapeNames[i] : ms::kNoteNames[i], x + 11, y + 15, 20, i == current ? Colours::white : list == List::target && i >= kOwnTargets ? name : curve);
    }
}

// Spalten sind die Modulatoren, Zeilen die Ziele. Balken steigen oder fallen wie beim Ziehen
void ShakeScreen::paintGrid (Graphics& g)
{
    using namespace colours;
    const float c = columnWidth(), h = gridRow(), half = h * .5f - 1.5f; const auto m = Justification::centred;
    g.setColour (violetDark.withAlpha (.7f)); g.fillRect (3.0f, 3.0f, (float) getWidth() - 6, head - 4); g.setColour (violetKey); g.fillRect (5.0f, 5.0f, gridNames - 10, head - 8); text (g, "BACK", gridNames * .5f, 15, 18, curve, m);
    for (int i = 0; i < ms::kMods; ++i) text (g, String (i + 1), cell (i, 0).x, 15, 19, on[(size_t) i] ? dot : name.withAlpha (.5f), m);
    for (int t = 0; t < kAllTargets; ++t)
    {
        const float y = cell (0, t).y; text (g, kTargetNames[t], 6, y, 15, t < kOwnTargets ? curve : name);
        for (int i = 0; i < ms::kMods; ++i)
        {
            const auto& s = now.slot[i]; const float a = amount (s, t), x = cell (i, t).x, w = c - 2;
            g.setColour (violetDark.withAlpha (.35f)); g.fillRect (x - w / 2, y - half, w, 2 * half);
            if (std::abs (a) < .004f) { g.setColour (zero.withAlpha (.6f)); g.fillRect (x - 1.5f, y - 1, 3.0f, 2.0f); continue; }
            g.setColour ((a > 0 ? colours::active : blue).withAlpha (on[(size_t) i] ? .75f : .25f)); g.fillRect (x - w / 2, a > 0 ? y - a * half : y, w, std::abs (a) * half);
            text (g, String (std::abs (roundToInt (a * 100) * s.range)), x + .5f, y, 14, t == s.target ? Colour (0xfffff08c) : Colours::white, m);
        }
    }
}

bool ShakeScreen::cellAt (Point<float> p, int& slot, int& target) const
{
    slot = (int) std::floor ((p.x - gridNames) / columnWidth()); target = (int) std::floor ((p.y - head) / gridRow());
    return p.y >= head && p.x >= gridNames && isPositiveAndBelow (slot, (int) ms::kMods) && isPositiveAndBelow (target, (int) kAllTargets);
}

String ShakeScreen::tipAt (Point<float> p) const
{
    static const char* const shapes[] = { "Smooth wave up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "Jumps to a new random value every time.", "Wanders smoothly between random values.", "Follows the volume of the input: loud pushes it up.", "Jumps up when the curve starts over, then falls back.", "Rolls a new value each time the curve starts over." };
    static const char* const own[] = { "Moves the pitch in semitones: a whole octave up and down at 100 %.", "How strongly the curve bends the pitch.", "How round the corners of the curve are.", "How much the curve is warped.", "How much the pitch wanders like an old tape.", "Shifts the curve against the beat.", "Detune between left and right.", "Smaller or bigger voice.", "Saturation.", "Balance of original and pitched signal.", "Output level.", "Length of one pass of the curve.",
        "Fine tuning, up to one semitone.", "All pitch movement at once.", "Small differences from pass to pass.", "Chance of random jumps.", "How slowly the pitch leaves the original note.", "How slowly the pitch returns.", "Stretches the curve, x1 to x8.", "Level that restarts the curve. Only works with RETRIGGER on AUDIO.", "How much later the right side follows.", "Strength of the LFO next to the curve.", "Speed of the LFO next to the curve.", "Staggers and misses the note.", "Late, saggy and dull.", "Octave jumps, left and right drift apart." };
    static_assert (std::size (own) == (size_t) kOwnTargets && std::size (shapes) == (size_t) ms::kNumShapes);
    if (waiting >= 0) return {};
    auto target = [] (int t) { return t < kOwnTargets ? String (own[t]) : t < tModDepth ? "Speed of modulator " + String (t - tModRate + 1) + "." : "Depth of modulator " + String (t - tModDepth + 1) + "."; };
    if (view == View::picker) { const int i = pickAt (p); return i == -1 ? (p.x > (float) getWidth() - 70 ? "Back without changing anything." : "") : i < 0 ? String() : list == List::time ? "Runs at this speed, in time with the song. T means triplet." : list == List::shape ? String (shapes[i]) : target (i); }
    if (view == View::grid) { int s, t; if (cellAt (p, s, t)) return target (t) + " Drag up or down for modulator " + String (s + 1) + ", double-click clears it."; return p.y < head ? (p.x < gridNames ? "Back to the eight modulators." : "Each column is one modulator. Click to pick another shape.") : isPositiveAndBelow (t, (int) kAllTargets) ? target (t) : String(); }
    if (p.y < head) return p.x > (float) getWidth() - 60 ? "Every modulator and every target in one table." : "";
    const int s = (int) ((p.y - head) / row); if (s >= ms::kMods) return {}; const float y = p.y - rowTop (s); const auto& q = now.slot[s];
    if (y < low) return p.x < curveRight + 6 ? String (shapes[q.shape]) + " Bright is what arrives, dim is the full shape. Click for other shapes." : y < 27 ? "How far it moves the target. Click for the table with all targets." : q.shape == ms::Dice ? "Rolls when the curve starts over, so it has no speed." : y < 46 ? "SYNC follows the song, FREE does not. Click to switch." : "Its speed. Click for the list of note values.";
    return p.x < 39 ? "This modulator on or off. All its settings stay." : p.x < 78 ? "Click MAP, then the knob you want to move. Shift adds more knobs, Esc cancels." : p.x < 156 ? target (q.target) + " Click to pick another target." : "Its shape. Click to pick another one.";
}

void ShakeScreen::setMapping (int m) { if (m == waiting) return; waiting = m; repaint(); if (onMapping) onMapping(); }

void ShakeScreen::mouseDown (const MouseEvent& e)
{
    proc.readShake (now); const auto p = e.position; dragging = nullptr; const int was = waiting; setMapping (-1); repaint();
    auto open = [this] (int slot, List l) { before = view; view = View::picker; pickSlot = slot; list = l; };
    if (view == View::picker)
    {
        const int i = pickAt (p); if (i == -1) { if (p.x > (float) getWidth() - 70) view = before; return; } if (i < 0) return;
        const int m = pickSlot + 1;
        if (list == List::time) { proc.setParam (id::mod (m, "Sync"), 1); proc.setParam (id::mod (m, "Rate"), (float) i / (ms::kNumNotes - 1)); }
        else { if (list == List::target) proc.setParam (id::modTo (m, i), 0); proc.setParam (id::mod (m, list == List::target ? "Target" : "Shape"), (float) i); } // sonst zaehlt das neue Hauptziel doppelt
        view = before; proc.readShake (now); return;
    }
    if (view == View::grid)
    {
        int s, t;
        if (! cellAt (p, s, t)) { if (p.y < head) { if (p.x < gridNames) view = View::normal; else if (isPositiveAndBelow (s, (int) ms::kMods)) open (s, List::shape); } return; }
        // Erstes Feld eines stillen Modulators wird sein Hauptziel
        if (! active (now.slot[s]) && now.slot[s].target != t) { proc.setParam (id::mod (s + 1, "Target"), (float) t); proc.readShake (now); }
        dragging = proc.state.getParameter (now.slot[s].target == t ? id::mod (s + 1, "Depth") : id::modTo (s + 1, t));
        dragStart = dragging->convertFrom0to1 (dragging->getValue()); moved = false; dragging->beginChangeGesture(); return;
    }
    if (p.y < head) { if (p.x > (float) getWidth() - 62) view = View::grid; return; }
    const int s = (int) ((p.y - head) / row); if (s >= ms::kMods) return; const float y = p.y - rowTop (s); const auto& q = now.slot[s];
    if (y < low)
    {
        if (p.x < curveRight + 6) open (s, List::shape); else if (y < 27) view = View::grid;
        else if (q.shape != ms::Dice) { if (y < 46) proc.setParam (id::mod (s + 1, "Sync"), q.sync ? 0.0f : 1.0f); else open (s, List::time); }
    }
    else if (p.x < 39)
    {   // ohne Wirkung startet der Klick mit +40 %, sonst schaltet er nur um
        const bool idle = ! active (q), was2 = proc.modOn (s); if (idle) proc.setParam (id::mod (s + 1, "Depth"), .4f);
        if (! idle || ! was2) proc.setParam (id::mod (s + 1, "On"), was2 ? 0.0f : 1.0f);
        on[(size_t) s] = proc.modOn (s);
    }
    else if (p.x < 78) { if (was != s) setMapping (s); }
    else open (s, p.x < 156 ? List::target : List::shape);
    proc.readShake (now);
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
static float rowY (int i) { return layout::shakeTop + layout::shakeRow * (float) i; }

ShakeRange::ShakeRange (PitchForkProcessor& p, int slot) : param (*p.state.getParameter (id::mod (slot + 1, "Range"))), att (param, [this] (float) { repaint(); })
{
    const int y = roundToInt (rowY (slot)) + 6; setBounds (roundToInt (layout::shakeRangeX) - 17, y, 34, 80); bottom = rowY (slot) + layout::shakeRangeY - (float) y;
    setTitle ("Mod " + String (slot + 1) + " range"); setTooltip ("Multiplies DEPTH, up to four times. Pitch then moves up to four octaves, knobs still stop at their ends."); setMouseCursor (MouseCursor::PointingHandCursor);
}
void ShakeRange::paint (Graphics& g)
{
    const float x = (float) getWidth() * .5f, end = bottom - 3 * notch, y = bottom - notch * (float) value();
    auto bar = [&g] (float cx, float a, float b, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (cx - r, a - r, 2 * r, b - a + 2 * r, r); };
    bar (x + .7f, end, bottom, 4.3f, Colours::white.withAlpha (.35f)); bar (x, end, bottom, 4, Colour (0xff161518)); for (int i = 0; i < 4; ++i) bar (x, bottom - notch * (float) i, bottom - notch * (float) i, .9f, Colour (0xff8a8890));
    auto cap = [&g] (float cx, float cy, float w, float h, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (cx - w * .5f, cy - h * .5f, w, h, r); };
    cap (x + 1, y + 1.5f, 15, 11, 4.5f, Colours::black.withAlpha (.35f)); cap (x, y, 15, 10.5f, 4.5f, Colour (0xff0c0c0e)); cap (x, y - .5f, 13, 8, 3.5f, Colour (0xff4a4950)); cap (x, y + .7f, 12.5f, 6.5f, 3, Colour (0xff2b2a2f)); cap (x, y, 7.5f, 1.8f, .9f, colours::pointer);
    const auto img = ImageCache::getFromMemory (BinaryData::prozent_png, BinaryData::prozent_pngSize); g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImageTransformed (img.getClippedImage ({ 0, 28 * value(), 64, 28 }), AffineTransform::scale (.5f).translated (x - 16, bottom + 14)); // die Handschrift hat kein Prozentzeichen
}
void ShakeRange::mouseDown (const MouseEvent& e) { att.beginGesture(); if (e.position.y > bottom + 9) choose ((value() + 1) % 4); else choose (roundToInt ((bottom - e.position.y) / notch)); }
void ShakeRange::mouseDrag (const MouseEvent& e) { if (e.getDistanceFromDragStart() > 3) choose (roundToInt ((bottom - e.position.y) / notch)); }

//==============================================================================
ShakeDrawer::ShakeDrawer (PitchForkProcessor& p) : panel ({ { { BinaryData::schublade_metall_jpg, BinaryData::schublade_metall_jpgSize }, { BinaryData::schublade_holz_jpg, BinaryData::schublade_holz_jpgSize }, { BinaryData::schublade_fell_jpg, BinaryData::schublade_fell_jpgSize } } }), screen (p), proc (p),
    random ("shakeRandom", "Stirs up a new set of modulations. Your knobs stay where they are."), clear ("shakeClear", "Sets all amounts to zero and all sliders to 100 %. Shapes, speeds and targets stay.")
{
    setSize (layout::shakeWidth, layout::height);
    addAndMakeVisible (panel); panel.setBounds (getLocalBounds());
    for (auto* b : { &random, &clear }) addAndMakeVisible (b);
    random.setTitle ("Milk-Shake random"); clear.setTitle ("Milk-Shake clear");
    random.onClick = [this] { proc.randomiseShake(); flash[0] = 1; }; clear.onClick = [this] { proc.clearShake(); flash[1] = 1; };
    for (int i = 0; i < ms::kMods; ++i)
    {
        addAndMakeVisible (leds.add (new hw::Led ("shakeLed" + String (i))));
        const Point<float> rate (layout::shakeRateX, rowY (i) + layout::shakeRateY), depth (layout::shakeDepthX, rowY (i) + layout::shakeDepthY);
        addAndMakeVisible (knobs.add (new hw::Knob (proc.state, id::mod (i + 1, "Rate"), rate, layout::shakeRateR, "Speed. SYNC locks it to note values, FREE lets it run on its own. FOLLOW and HIT: how fast it falls back.")));
        addAndMakeVisible (knobs.add (new hw::Knob (proc.state, id::mod (i + 1, "Depth"), depth, layout::shakeDepthR, "How far the target moves. In the middle nothing moves, left of it goes the other way.")));
        for (auto [c, r] : { std::pair (rate, layout::shakeRateR), std::pair (depth, layout::shakeDepthR) }) addChildComponent (arcs.add (new hw::Arc (c, r)));
        addAndMakeVisible (ranges.add (new ShakeRange (proc, i)));
    }
    addAndMakeVisible (screen); screen.setBounds (hw::rect (layout::shakeScreen).toNearestInt());
    addAndMakeVisible (scan); scan.setBounds (getLocalBounds());
}

void ShakeDrawer::tick (const ms::Settings& s, bool changed, bool bypassed)
{
    screen.tick (s, changed); screen.setAlpha (bypassed ? .35f : 1.0f);
    for (int i = 0; i < ms::kMods; ++i)
    {
        auto load = [] (const std::atomic<float>& a) { return a.load (std::memory_order_relaxed); };
        leds[i]->set (bypassed || ! proc.modOn (i) || ! ShakeScreen::active (s.slot[i]) ? 0.0f : jlimit (0.0f, 1.0f, std::abs (load (proc.core.shake.out[i])) * 1.6f));
        // Leuchtboegen, wenn ein anderer Modulator hier dreht
        const float rate = load (proc.core.shake.rateMod[i]), depth = load (proc.core.shake.depthMod[i]) * .5f, d = s.slot[i].depth * .5f + .5f;
        arcs[2 * i]->set (! bypassed && std::abs (rate) > .004f, s.slot[i].rate, jlimit (0.0f, 1.0f, s.slot[i].rate + rate)); arcs[2 * i + 1]->set (! bypassed && std::abs (depth) > .004f, d, jlimit (0.0f, 1.0f, d + depth));
    }
    random.setLight (flash[0], .8f); clear.setLight (flash[1], .8f); for (auto& f : flash) f = f < .05f ? 0.0f : f * .75f;
}

//==============================================================================
MapOverlay::MapOverlay (PitchForkProcessor& p) : proc (p)
{
    for (auto [t, pid] : { std::pair<int, const char*> (tPitch, id::range), { tSmooth, id::smoothing }, { tRate, id::rate }, { tFormant, id::formant }, { tDrive, id::drive }, { tDrunk, id::drunk }, { tStoned, id::stoned }, { tSpaced, id::spaced },
        { tMutate, id::mutate }, { tOffset, id::stereoOffset }, { tSpread, id::stereoSpread }, { tMix, id::mix }, { tLevel, id::gain } }) { const auto& c = hw::control (pid); spots.push_back ({ t, { c.x, c.y }, c.r, 3, 5 }); }
    const float x = layout::width + layout::shakeGap;
    for (int i = 0; i < ms::kMods; ++i)
    {
        spots.push_back ({ tModRate + i, { x + layout::shakeRateX, rowY (i) + layout::shakeRateY }, layout::shakeRateR, 2, 3 });
        spots.push_back ({ tModDepth + i, { x + layout::shakeDepthX, rowY (i) + layout::shakeDepthY }, layout::shakeDepthR, 2, 3 });
    }
    setWantsKeyboardFocus (true); setMouseCursor (MouseCursor::PointingHandCursor); setTitle ("Map modulator");
}

void MapOverlay::begin (int m) { modulator = m; hover = -1; setVisible (true); toFront (false); if (isShowing()) grabKeyboardFocus(); repaint(); }
bool MapOverlay::hitTest (int x, int y) { const auto p = Point<int> (x, y).toFloat(); return ! moreArea.contains (p) && (x < layout::width || targetAt (p) >= 0); }

int MapOverlay::targetAt (Point<float> p) const
{
    for (auto& s : spots) if (s.centre.getDistanceFrom (p) <= s.radius + s.reach) return s.target;
    for (auto& f : fields) if (f.area.contains (p)) return f.target;
    return ! page && hw::rect (layout::screen).withTrimmedTop (32).withTrimmedBottom (33).contains (p) ? (int) tPitch : -1;
}

void MapOverlay::paint (Graphics& g)
{
    ms::Settings all; proc.readShake (all); const auto& slot = all.slot[modulator]; const auto screen = hw::rect (layout::screen);
    Path dim; dim.setUsingNonZeroWinding (false); dim.addRectangle (getLocalBounds().withWidth (layout::width)); dim.addRectangle (screen);
    auto round = [] (const Spot& s, float gap) { return Rectangle<float> (2 * (s.radius + gap), 2 * (s.radius + gap)).withCentre (s.centre); };
    for (auto& s : spots) if (s.centre.x < layout::width) dim.addEllipse (round (s, s.gap));
    g.setColour (Colours::black.withAlpha (.5f)); g.fillPath (dim);
    auto ring = [&] (const Path& p, int t, float scale) { const auto c = std::abs (ms::amount (slot, t)) >= .004f ? colours::dot : colours::curveGlow; if (hover == t) { g.setColour (c.withAlpha (.2f)); g.fillPath (p); } g.setColour (c.withAlpha (.3f)); g.strokePath (p, PathStrokeType ((hover == t ? 11.0f : 8.0f) * scale)); g.setColour (c); g.strokePath (p, PathStrokeType (hover == t ? 4.0f : 2.5f)); };
    for (auto& s : spots) { Path p; p.addEllipse (round (s, s.gap)); ring (p, s.target, s.gap < 4 ? .7f : 1.0f); }
    if (! page) { Path p; p.addRectangle (screen.withTrimmedTop (32).withTrimmedBottom (33).reduced (3)); ring (p, tPitch, 1); }
    for (auto& f : fields) { Path p; p.addRectangle (f.area); ring (p, f.target, .5f); }
    const auto bar = screen.withHeight (32); g.setColour (violetDark); g.fillRect (bar);
    g.setFont (CopycowLook::font (20)); g.setColour (colours::dot); g.drawText ("MOD " + String (modulator + 1), bar.reduced (12, 0), Justification::centredLeft);
    g.setColour (colours::curve); g.drawText (hover >= 0 ? String ("-> ") + kTargetNames[hover] + "" : String (page ? "CLICK A GLOWING KNOB OR SLIDER" : "CLICK A GLOWING KNOB. MORE HAS THE REST"), bar.reduced (12, 0).withTrimmedLeft (60), Justification::centredLeft);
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
