#include "CurveEditor.h"
using namespace juce;
using namespace pitchfork;

CurveEditor::CurveEditor (PitchForkProcessor& p) : proc (p)
{
    setTooltip ("Double-click: add or remove a point. Drag a line up or down to bend it. Right-click for steps. Hold Alt to ignore the grid.");
    addAndMakeVisible (fields); addAndMakeVisible (still); addAndMakeVisible (moving);
    fieldsKey.setTooltip ("Hills behind the curve rise and fall with the pitch. Click for off, calm or lively."); fieldsKey.setTitle ("Fields"); addAndMakeVisible (fieldsKey);
    fieldsKey.onClick = [this] { proc.chooseFields ((proc.fields + 1) % Fields::numModes); setFields (proc.fields); }; setFields (proc.fields);
    proc.addChangeListener (this);
    refresh();
    startTimerHz (40);
}
CurveEditor::~CurveEditor() { proc.removeChangeListener (this); }

void CurveEditor::setFields (int m) { fields.setMode (m); fieldsKey.setButtonText (Fields::name (m)); }

void CurveEditor::refresh() { if (fieldsKey.getButtonText() != Fields::name (proc.fields)) setFields (proc.fields); if (dragPoint < 0 && dragSeg < 0 && lastScratch < 0) { curve = proc.getCurve(); hoverPoint = hoverSeg = -1; } redraw(); }

void CurveEditor::bounceFields (float phase, float wet)
{
    // Jeder Step, den die Abspielposition erreicht, stoesst sein Stueck Boden an. Bei schnellen Raten koennen es mehrere pro Bild sein
    const int now = jlimit (0, grid - 1, (int) (phase * (float) grid)); const bool again = phase < lastPhase; lastPhase = phase;
    if (now == lastStep && ! again) return;
    int from = lastStep < 0 || lastStep >= grid ? now : (lastStep + 1) % grid; if (again && now == lastStep) from = now;
    const float amount = value (id::depth) * .01f * value (id::motion) * .01f * wet * (value (id::range) < 0 ? -1.0f : 1.0f) * (value (id::range) == 0 ? 0.0f : 1.0f);
    if (proc.core.uiActive) for (int s = from, n = 0; n < grid; s = (s + 1) % grid, ++n) { const float x = ((float) s + .5f) / (float) grid; fields.step (x, 1.0f / (float) grid, valueAt (x) * amount); if (s == now) break; }
    lastStep = now;
}

void CurveEditor::updatePlayhead()
{
    // Nur neu zeichnen, wenn sich Sichtbares geaendert hat
    const float ph = proc.core.uiPhase, l = proc.core.uiSemiL, r = proc.core.uiSemiR, ra = value (id::range), mu = value (id::mutate), de = value (id::depth); const int se = (int) value (id::seed); const bool ac = proc.core.uiActive;
    if (const float wet = value (id::mix) * .01f; value (id::bypass) < .5f) { if (ph != shownPhase) bounceFields (ph, wet); fields.tick (l / jmax (3.0f, std::abs (ra)) * wet, ph != shownPhase); }
    if (ph == shownPhase && l == shownL && r == shownR && ra == shownRange && mu == shownMutate && se == shownSeed && de == shownDepth && ac == shownActive) return;
    if (ra != shownRange || mu != shownMutate || se != shownSeed || de != shownDepth) still.repaint();
    shownPhase = ph; shownL = l; shownR = r; shownRange = ra; shownMutate = mu; shownSeed = se; shownDepth = de; shownActive = ac;
    moving.repaint();
}

float CurveEditor::snapY (float y, const ModifierKeys& m) const
{
    if (m.isAltDown()) return y;
    const float range = std::abs (value (id::range));
    if (range >= 1.0f) { const float s = std::round (y * range) / range; return jlimit (-1.0f, 1.0f, s); } // ganze Halbtoene
    return std::round (y * 20) / 20;
}

int CurveEditor::pointAt (Point<float> p) const
{
    int best = -1; float d = 11;
    for (int i = 0; i < curve.num; ++i) if (const float q = p.getDistanceFrom ({ px (curve.pts[(size_t) i].x), py (curve.pts[(size_t) i].y) }); q < d) { d = q; best = i; }
    return best;
}
int CurveEditor::segmentAt (float x) const { for (int i = curve.num - 2; i >= 0; --i) if (curve.pts[(size_t) i].x <= x) return i; return 0; }

Path CurveEditor::curvePath (float m) const
{
    Path p; const auto seed = (uint32_t) value (id::seed); const int n = jmax (200, (int) plot().getWidth());
    for (int i = 0; i <= n; ++i) { const float x = (float) i / (float) n, y = m > 0 ? evaluateMutated (curve, jmin (x, .99999f), m, seed) : curve.evaluate (x); i == 0 ? p.startNewSubPath (px (x), py (y)) : p.lineTo (px (x), py (y)); }
    return p;
}

float CurveEditor::valueAt (float x) const
{
    const float m = value (id::mutate) * .01f;
    return m > 0 ? evaluateMutated (curve, jmin (x, .99999f), m, (uint32_t) value (id::seed)) : curve.evaluate (x);
}

void CurveEditor::paintCurve (Graphics& g, const Path& p) const
{
    g.setColour (colours::curveGlow.withAlpha (.25f)); g.strokePath (p, PathStrokeType (8, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (colours::curve); g.strokePath (p, PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded));
}

static Rectangle<float> barRect (float x0, float x1, float y0, float y) { return { x0 + 2, jmin (y0, y), x1 - x0 - 4, std::abs (y - y0) }; }

void CurveEditor::paintStill (Graphics& g)
{
    using colours::violet; using colours::zero; using colours::curveGlow; using colours::display; using colours::bar; using colours::active; using colours::dot; using colours::name;
    const auto r = plot(); const float range = value (id::range), mutate = value (id::mutate) * .01f;
    for (int i = 0; i < grid; ++i)
        if (const float v = valueAt (((float) i + .5f) / (float) grid); std::abs (v) > .005f)
        { g.setColour (bar); g.fillRect (barRect (px ((float) i / (float) grid), px ((float) (i + 1) / (float) grid), py (0), py (v))); }
    for (int i = 0; i <= grid; ++i)
    {
        g.setColour (colours::grid.withAlpha (i % jmax (1, grid / 4) == 0 ? 1.0f : .5f)); g.fillRect (px ((float) i / (float) grid) - .5f, r.getY(), 1.0f, r.getHeight());
    }
    g.setFont (CopycowLook::font (16));
    for (float y : { 1.0f, .5f, 0.0f, -.5f, -1.0f })
    {
        if (y != 0) { g.setColour (colours::grid); g.fillRect (r.getX(), py (y) - .5f, r.getWidth(), 1.0f); }
        const float st = y * range; const auto text = range == 0 || y == 0 ? String ("0") : (st > 0 ? "+" : "") + (std::abs (range) < 2 ? String (roundToInt (st * 100)) + " ct" : String (st, std::abs (st - std::round (st)) < .05f ? 0 : 1) + " st");
        g.setColour (violet); g.drawText (text, Rectangle<float> (0, py (y) - 9, 54, 18), Justification::centredRight);
    }
    const float dash[] = { 6, 4 }; g.setColour (zero); g.drawDashedLine ({ r.getX(), py (0), r.getRight(), py (0) }, dash, 2, 1);

    const auto base = curvePath (0);
    if (mutate > 0) { g.setColour (zero); g.strokePath (base, PathStrokeType (1.4f)); }
    if (hoverSeg >= 0 && hoverSeg < curve.num - 1 && tool == Tool::point)
    {
        Graphics::ScopedSaveState s (g); const float a = px (curve.pts[(size_t) hoverSeg].x), b = px (curve.pts[(size_t) hoverSeg + 1].x);
        g.reduceClipRegion (Rectangle<float> (a, 0, b - a, (float) getHeight()).toNearestInt()); g.setColour (curveGlow.withAlpha (.35f)); g.strokePath (base, PathStrokeType (14));
    }
    paintCurve (g, mutate > 0 ? curvePath (mutate) : base);
    paintPoints (g);
    g.setColour (colours::grid); g.fillRect (0, 0, getWidth(), 1); // Trennlinie zur Menuezeile
}

void CurveEditor::paintPoints (Graphics& g) const
{
    using colours::display;
    for (int i = 0; i < curve.num; ++i)
    {
        const auto& p = curve.pts[(size_t) i]; const bool hot = i == hoverPoint || i == dragPoint; const float s = hot ? 6.0f : 4.0f; const auto e = Rectangle<float> (2 * s, 2 * s).withCentre ({ px (p.x), py (p.y) });
        g.setColour (hot || p.step ? colours::curve : display); g.fillRect (e); g.setColour (colours::curve); g.drawRect (e, 2);
    }
}

void CurveEditor::paintMoving (Graphics& g)
{
    using colours::violet; using colours::zero; using colours::curveGlow; using colours::display; using colours::bar; using colours::active; using colours::dot; using colours::name;
    const auto r = plot(); const float range = value (id::range), ph = jlimit (0.0f, 1.0f, shownPhase), x = px (ph), alpha = shownActive ? 1.0f : .35f;
    const int step = jlimit (0, grid - 1, (int) (ph * (float) grid)); const float x0 = px ((float) step / (float) grid), x1 = px ((float) (step + 1) / (float) grid);
    if (const float v = valueAt (((float) step + .5f) / (float) grid); std::abs (v) > .005f)
    {
        g.setColour (active.withAlpha (.75f * alpha)); g.fillRect (barRect (x0, x1, py (0), py (v)));
        Graphics::ScopedSaveState s (g); g.reduceClipRegion (Rectangle<float> (x0, 0, x1 - x0, (float) getHeight()).toNearestInt()); paintCurve (g, curvePath (value (id::mutate) * .01f)); paintPoints (g);
    }
    g.setColour (active.withAlpha (alpha)); g.fillRect (x - 1.5f, r.getY(), 3.0f, r.getHeight());
    auto mark = [&] (float st, Colour c) { g.setColour (c.withAlpha (alpha)); g.fillRect (Rectangle<float> (12, 12).withCentre ({ x, jlimit (r.getY(), r.getBottom(), py (range == 0 ? 0.0f : jlimit (-1.0f, 1.0f, st / range))) })); };
    const bool split = std::abs (shownL - shownR) > .001f;
    if (split) mark (shownR, name);
    mark (shownL, dot);
    auto label = [] (float st) { return (st > 0.005f ? "+" : "") + String (std::abs (st) < .005f ? 0.0f : st, 2) + " st"; };
    auto readout = [&] (const String& t, float y, Colour c) { const auto b = Rectangle<float> (r.getRight() - 158, r.getY() + y, 150, 26); g.setColour (display.withAlpha (.7f)); g.fillRect (b.withTrimmedLeft (30)); g.setColour (c); g.setFont (CopycowLook::font (30)); g.drawText (t, b, Justification::centredRight); };
    readout ((split ? "L " : "") + label (shownL), 3, colours::value);
    if (split) readout ("R " + label (shownR), 29, name);
    if (dragPoint >= 0 && dragPoint < curve.num)
    {
        const auto& p = curve.pts[(size_t) dragPoint]; const auto b = Rectangle<float> (84, 20).withCentre ({ jlimit (r.getX() + 42, r.getRight() - 42, px (p.x)), py (p.y) > r.getY() + 34 ? py (p.y) - 22 : py (p.y) + 22 });
        g.setColour (dot); g.fillRect (b); g.setColour (display); g.setFont (CopycowLook::font (19)); g.drawText (label (p.y * range), b, Justification::centred);
    }
}

void CurveEditor::mouseMove (const MouseEvent& e)
{
    const int hp = tool == Tool::point ? pointAt (e.position) : -1; int hs = -1;
    if (tool == Tool::point && hp < 0 && plot().contains (e.position)) { const float x = ux (e.position.x); if (std::abs (py (curve.evaluate (x)) - e.position.y) < 14 && ! curve.pts[(size_t) segmentAt (x)].step) hs = segmentAt (x); }
    setMouseCursor (hp >= 0 ? MouseCursor::DraggingHandCursor : hs >= 0 ? MouseCursor::UpDownResizeCursor : tool == Tool::point ? MouseCursor::NormalCursor : MouseCursor::CrosshairCursor);
    if (hp != hoverPoint || hs != hoverSeg) { hoverPoint = hp; hoverSeg = hs; redraw(); }
}
void CurveEditor::mouseExit (const MouseEvent&) { hoverPoint = hoverSeg = -1; redraw(); }

void CurveEditor::mouseDown (const MouseEvent& e)
{
    mouseMove (e);
    if (e.mods.isPopupMenu()) { showMenu (pointAt (e.position), segmentAt (ux (e.position.x))); return; }
    if (tool == Tool::point)
    {
        dragPoint = hoverPoint; dragSeg = dragPoint < 0 ? hoverSeg : -1;
        if (dragPoint >= 0 || dragSeg >= 0) proc.pushUndo();
        if (dragSeg >= 0) dragStartTension = curve.pts[(size_t) dragSeg].tension;
        return;
    }
    proc.pushUndo();
    lastScratch = -1;
    if (tool == Tool::steps) { lastScratch = 0; paintSteps (e); } else drawFree (e);
}

void CurveEditor::mouseDrag (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    if (tool == Tool::steps) { if (lastScratch >= 0) paintSteps (e); return; }
    if (tool == Tool::draw) { if (lastScratch >= 0) drawFree (e); return; }
    if (dragPoint >= 0)
    {
        auto& p = curve.pts[(size_t) dragPoint];
        if (dragPoint > 0 && dragPoint < curve.num - 1) p.x = jlimit (curve.pts[(size_t) dragPoint - 1].x, curve.pts[(size_t) dragPoint + 1].x, snapX (ux (e.position.x), e.mods));
        p.y = snapY (uy (e.position.y), e.mods);
        commit(); redraw();
    }
    else if (dragSeg >= 0)
    {
        auto& a = curve.pts[(size_t) dragSeg]; const auto& b = curve.pts[(size_t) dragSeg + 1];
        const float dir = b.y >= a.y ? 1.0f : -1.0f; // Ziehen nach oben hebt die Linie immer an
        a.tension = jlimit (-1.0f, 1.0f, dragStartTension + dir * (float) e.getDistanceFromDragStartY() / 120.0f);
        if (std::abs (a.tension) < .03f) a.tension = 0;
        commit(); redraw();
    }
}

void CurveEditor::mouseUp (const MouseEvent&) { dragPoint = dragSeg = lastScratch = -1; refresh(); }

void CurveEditor::mouseDoubleClick (const MouseEvent& e)
{
    if (tool != Tool::point || e.mods.isPopupMenu()) return;
    const int p = pointAt (e.position);
    dragPoint = dragSeg = -1;
    if (p > 0 && p < curve.num - 1) { for (int i = p; i < curve.num - 1; ++i) curve.pts[(size_t) i] = curve.pts[(size_t) i + 1]; --curve.num; }
    else if (p < 0 && curve.num < Curve::maxPoints)
    {
        const float x = snapX (ux (e.position.x), e.mods); if (x <= 0 || x >= 1) return;
        const bool step = curve.pts[(size_t) segmentAt (x)].step;
        curve.add ({ x, snapY (uy (e.position.y), e.mods), 0, step }); curve.sanitise();
    }
    else return;
    proc.setCurve (curve, true);
}

void CurveEditor::paintSteps (const MouseEvent& e)
{
    // Kurve bei Bedarf in Stufen im aktuellen Raster umwandeln
    bool isGrid = curve.num == grid + 1;
    for (int i = 0; isGrid && i < grid; ++i) isGrid = curve.pts[(size_t) i].step && std::abs (curve.pts[(size_t) i].x - (float) i / (float) grid) < 1e-4f;
    if (! isGrid)
    {
        Curve c; for (int i = 0; i < grid; ++i) c.add ({ (float) i / (float) grid, snapY (curve.evaluate (((float) i + .5f) / (float) grid), {}), 0, true });
        c.add ({ 1, 0 }); curve = c;
    }
    curve.pts[(size_t) jmin (grid - 1, (int) (ux (e.position.x) * (float) grid))].y = snapY (uy (e.position.y), e.mods);
    commit(); redraw();
}

void CurveEditor::drawFree (const MouseEvent& e)
{
    const int n = (int) scratch.size(), i = jmin (n - 1, (int) (ux (e.position.x) * (float) n)); const float y = uy (e.position.y);
    if (lastScratch < 0) { for (int k = 0; k < n; ++k) scratch[(size_t) k] = curve.evaluate (((float) k) / (float) (n - 1)); lastScratch = i; }
    // Schnelle Mausbewegungen lueckenlos fuellen
    const int a = jmin (i, lastScratch), b = jmax (i, lastScratch); const float from = scratch[(size_t) lastScratch];
    for (int k = a; k <= b; ++k) scratch[(size_t) k] = i == lastScratch ? y : jmap ((float) k, (float) lastScratch, (float) i, from, y);
    lastScratch = i;
    Curve c; for (int k = 0; k < n; ++k) c.add ({ (float) k / (float) (n - 1), scratch[(size_t) k] });
    c.sanitise(); curve = c; commit(); redraw();
}

void CurveEditor::showMenu (int point, int seg)
{
    PopupMenu m; const bool step = curve.pts[(size_t) seg].step;
    m.addItem ("Hold value (step)", true, step, [this, seg] { auto c = proc.getCurve(); if (seg < c.num) { c.pts[(size_t) seg].step = ! c.pts[(size_t) seg].step; proc.setCurve (c, true); } });
    m.addItem ("Straighten line", ! step, false, [this, seg] { auto c = proc.getCurve(); if (seg < c.num) { c.pts[(size_t) seg].tension = 0; proc.setCurve (c, true); } });
    m.addItem ("Delete point", point > 0 && point < curve.num - 1, false, [this, point] { auto c = proc.getCurve(); if (point < c.num - 1) { for (int i = point; i < c.num - 1; ++i) c.pts[(size_t) i] = c.pts[(size_t) i + 1]; --c.num; proc.setCurve (c, true); } });
    m.addSeparator();
    m.addItem ("Flip up/down", [this] { auto c = proc.getCurve(); for (int i = 0; i < c.num; ++i) c.pts[(size_t) i].y *= -1; proc.setCurve (c, true); });
    m.addItem ("Reverse", [this] { auto c = proc.getCurve(), r = c; for (int i = 0; i < c.num; ++i) { auto& q = r.pts[(size_t) i]; q = c.pts[(size_t) (c.num - 1 - i)]; q.x = 1 - q.x; const auto& s = c.pts[(size_t) jmax (0, c.num - 2 - i)]; q.tension = -s.tension; q.step = s.step; if (s.step && i < c.num - 1) q.y = s.y; } proc.setCurve (r, true); });
    m.addItem ("Make every segment a step", [this] { auto c = proc.getCurve(); for (int i = 0; i < c.num; ++i) c.pts[(size_t) i].step = true; proc.setCurve (c, true); });
    m.addItem ("Make every segment a line", [this] { auto c = proc.getCurve(); for (int i = 0; i < c.num; ++i) c.pts[(size_t) i].step = false; proc.setCurve (c, true); });
    m.showMenuAsync (PopupMenu::Options().withMousePosition().withParentComponent (getTopLevelComponent()));
}
