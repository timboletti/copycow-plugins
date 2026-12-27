#include "Milkshake.h"
using namespace theme;
using namespace zap;
using namespace juce;

static float word (Graphics& g, const String& t, float x, float midY, float size, Colour c, int align = -1) // -1 left, 0 centre, 1 right
{
    const auto f = screenFont (size); g.setFont (f); g.setColour (c); const float w = textWidth (f, t), x0 = align < 0 ? x : align == 0 ? x - w / 2 : x - w;
    g.drawText (t, Rectangle<float> (x0, midY - size, w + 4, size * 2), Justification::centredLeft, false); return w;
}
static void lit (Graphics& g, float cx, float cy, float r, float alpha, int look) // the same spot of the picture with everything switched on
{
    if (alpha < 0.01f) return; const auto& on = assets().casing (Assets::DrawerOn, look); if (! on.isValid()) return;
    const float k = (float) on.getWidth() / (float) milk::W; const auto src = Rectangle<float> ((cx - r) * k, (cy - r) * k, 2 * r * k, 2 * r * k).toNearestInt(); const auto dst = g.getClipBounds(); ignoreUnused (dst);
    Graphics::ScopedSaveState s (g); Path p; p.addEllipse (0, 0, 2 * r, 2 * r); g.reduceClipRegion (p); g.setOpacity (jmin (1.0f, alpha)); g.drawImage (on, 0, 0, (int) (2 * r), (int) (2 * r), src.getX(), src.getY(), src.getWidth(), src.getHeight());
}
static float modAmount (const State& s, int m, int t) { return jlimit (-1.0f, 1.0f, ((int) s.mod (m, mTarget) == t ? s.mod (m, mDepth) : 0.0f) + s.mod (m, mCell + t)); }
static bool isActive (const State& s, int m) { for (int t = 0; t < kTargets; ++t) if (std::abs (modAmount (s, m, t)) > 0.004f) return true; return false; }
static void put (ZapParam& p, float n) { if (p.getValue() != n) { p.beginChangeGesture(); p.setValueNotifyingHost (n); p.endChangeGesture(); } }

// ---------------------------------------------------------------- knobs, buttons, lamps
struct Milkshake::Knob : Slider
{
    const float r;
    Knob (UiContext& c, int index, float cx, float cy, float radius, bool bipolar) : r (radius), attachment (c.proc.param (index), *this, nullptr)
    {
        setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setVelocityModeParameters (1.0, 1, 0.0, true, ModifierKeys::shiftModifier); setMouseDragSensitivity (200); setWantsKeyboardFocus (false); setMouseCursor (MouseCursor::PointingHandCursor);
        setDoubleClickReturnValue (true, defOf (index).def); setTooltip (bipolar ? "How far the target moves. In the middle nothing moves; double-click puts it there." : "Speed: note values with SYNC, 0.02 to 40 Hz with FREE. For FOLLOW and HIT it is the time to fall.");
        setBounds (Rectangle<float> (cx - r * 1.1f, cy - r * 1.1f, r * 2.2f, r * 2.2f).toNearestInt());
    }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) < r * 1.05f; }
    void paint (Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre(); const float a = (float) (valueToProportionOfLength (getValue()) * 270.0 - 135.0) * MathConstants<float>::pi / 180.0f, sn = std::sin (a), cs = -std::cos (a);
        g.setColour (pointer); g.drawLine (Line<float> (c.x + sn * r * 0.29f, c.y + cs * r * 0.29f, c.x + sn * r * 0.68f, c.y + cs * r * 0.68f), jmax (2.4f, r * 0.11f));
    }
    SliderParameterAttachment attachment;
};
struct Milkshake::Button : juce::Button
{
    const float cx, r = milk::ButtonR; float light = 0; int look = 0;
    Button (const String& n, float x, const String& tip) : juce::Button (n), cx (x) { setTooltip (tip); setMouseCursor (MouseCursor::PointingHandCursor); setBounds (Rectangle<float> (x - r * 1.5f, milk::ButtonY - r * 1.5f, r * 3, r * 3).toNearestInt()); }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) < r * 1.2f; }
    void paintButton (Graphics& g, bool, bool) override { lit (g, cx, milk::ButtonY, r * 1.5f, light, look); }
    void tick() { const float t = isDown() ? 1.0f : light * 0.75f; if (std::abs (t - light) > 0.004f) { light = t; repaint(); } }
};
struct Milkshake::Lamp : Component
{
    const int m; float level = 0; int look = 0; explicit Lamp (int i) : m (i) { setInterceptsMouseClicks (false, false); const float r = milk::LedR * 3; setBounds (Rectangle<float> (milk::column (m) + milk::LedX - r, milk::LedY - r, 2 * r, 2 * r).toNearestInt()); }
    void set (float v) { v = jlimit (0.0f, 1.0f, v); if (std::abs (v - level) > 0.02f) { level = v; repaint(); } }
    void paint (Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre(); const float r = milk::LedR; if (level < 0.02f) return;
        { Graphics::ScopedSaveState s (g); g.addTransform (AffineTransform::translation (c.x - r * 1.5f, c.y - r * 1.5f)); lit (g, milk::column (m) + milk::LedX, milk::LedY, r * 1.5f, level, look); }
        g.setGradientFill (ColourGradient (Colour (0xffff2814).withAlpha (0.45f * level), c, Colour (0x00ff2814), { c.x + r * 3, c.y }, true)); g.fillEllipse (c.x - r * 3, c.y - r * 3, r * 6, r * 6);
    }
};

// ---------------------------------------------------------------- the drawer's screen
struct Milkshake::Display : Component, SettableTooltipClient
{
    UiContext& ctx; ZapProcessor& proc; State s; bool grid = false; int pick = -1; // pick: modulator * 2 + (0 shape, 1 target)
    float trace[kMods][64] {}; int head = 0, drag = -1; float start = 0; bool moved = false;
    explicit Display (UiContext& c) : ctx (c), proc (c.proc), s (c.proc.currentState()) { setBounds (milk::ScreenX, milk::ScreenY, milk::ScreenW, milk::ScreenH); setMouseCursor (MouseCursor::PointingHandCursor); setOpaque (true); }

    void tick (const State& now)
    {
        s = now; head = (head + 1) & 63;
        for (int m = 0; m < kMods; ++m) trace[m][(head + 63) & 63] = s.modOn (m) && isActive (s, m) ? proc.modulation.mod.out[m].load (std::memory_order_relaxed) : 0.0f;
        repaint();
    }
    void paint (Graphics& g) override
    {
        g.fillAll (screenBg); const float w = milk::ScreenW, h = milk::ScreenH;
        if (pick >= 0) paintPick (g); else if (grid) paintGrid (g); else paintColumns (g);
        g.setColour (Colours::black.withAlpha (0.32f)); for (float y = 0; y < h; y += 3) g.fillRect (0.0f, y, w, 1.0f);
    }
    int extras (int m) const { int n = 0; for (int k = 0; k < kTargets; ++k) n += k != (int) s.mod (m, mTarget) && std::abs (modAmount (s, m, k)) > 0.004f; return n; }
    void paintColumns (Graphics& g)
    {
        const bool blink = (Time::getMillisecondCounter() / 300) % 2 == 0;
        using namespace milk; auto mid = [] (int r) { return (Row[r] + Row[r + 1]) / 2; };
        g.setColour (barDark.withAlpha (0.55f)); g.fillRect (0.0f, 0.0f, HeadW, (float) ScreenH); const char* heads[] = { "MOD", "SHAPE", "TIMING", "TARGET" }; for (int i = 0; i < 4; ++i) word (g, heads[i], 7, mid (i), 19, dot);
        g.setColour (bar); g.fillRect (4.0f, Row[4] + 4, HeadW - 8, Row[5] - Row[4] - 8); word (g, "GRID", HeadW / 2, mid (4), 20, curve, 0);
        for (int m = 0; m < kMods; ++m)
        {
            const float x = HeadW + (float) m * ColW, tx = x + 9; const bool isOn = s.modOn (m), act = isOn && isActive (s, m); const float al = act ? 1.0f : 0.42f; const int shape = (int) s.mod (m, mShape), target = (int) s.mod (m, mTarget); const bool sync = s.mod (m, mSync) > 0.5f;
            g.setColour (barDark.withAlpha (act ? 0.42f : 0.2f)); g.fillRect (x + 2, 3.0f, ColW - 5, (float) ScreenH - 6); g.setColour (act ? zero : theme::grid); g.fillRect (x + 2, 3.0f, ColW - 5, 1.5f);
            word (g, String (m + 1), tx, mid (0), 24, dot.withAlpha (al));
            Path p; const float x0 = tx + 17, step = (ColW - 88) / 63; for (int k = 0; k < 64; ++k) { const float px = x0 + (float) k * step, py = mid (0) - trace[m][(head + k) & 63] * 11; if (k == 0) p.startNewSubPath (px, py); else p.lineTo (px, py); }
            g.setColour (curve.withAlpha (al)); g.strokePath (p, PathStrokeType (1.4f)); if (act) { const auto e = p.getCurrentPosition(); g.setColour (dot); g.fillEllipse (e.x - 2.5f, e.y - 2.5f, 5, 5); }
            word (g, String::formatted ("%+d%%", roundToInt (s.mod (m, mDepth) * 100)).replace ("+0%", "0%"), x + ColW - 10, mid (0), 19, name.withAlpha (al), 1);
            word (g, milkshake::kShapeNames[shape], tx, mid (1), 20, curve.withAlpha (al));
            float rx = tx; if (shape != milkshake::Dice) rx += word (g, sync ? "SYNC" : "FREE", tx, mid (2), 19, name.withAlpha (al)) + 6;
            char t[32]; milkshake::rateText (s.mod (m, mRate), sync, shape, t, sizeof t); word (g, t, rx, mid (2), 19, curve.withAlpha (al));
            word (g, targetName (target), tx, mid (3), 20, (act ? dot : curve).withAlpha (al));
            const Rectangle<float> kOn (x + OnX, mid (4) - KeyH / 2, OnW, KeyH), kMap (x + MapX, mid (4) - KeyH / 2, MapW, KeyH); const bool pickNow = ctx.mapping == m;
            if (isOn) { g.setColour (bar); g.fillRect (kOn); } else { g.setColour (theme::grid); g.drawRect (kOn, 1.5f); } word (g, isOn ? "ON" : "OFF", kOn.getCentreX(), kOn.getCentreY(), 18, isOn ? Colours::white : curve, 0);
            if (pickNow) { g.setColour (blink ? hot : bar); g.fillRect (kMap); } else { g.setColour (zero); g.drawRect (kMap, 1.5f); } word (g, "MAP", kMap.getCentreX(), kMap.getCentreY(), 18, pickNow ? Colours::white : curve, 0);
            if (const int more = extras (m); more > 0) word (g, "+" + String (more), x + MoreX, mid (4), 18, name.withAlpha (al));
        }
    }
    void paintPick (Graphics& g)
    {
        const int m = pick / 2; const bool tg = pick & 1; const float w = milk::ScreenW / 6.0f; g.setColour (barDark.withAlpha (0.7f)); g.fillRect (0, 0, milk::ScreenW, 28);
        word (g, "MOD " + String (m + 1) + (tg ? " TARGET" : " SHAPE"), 12, 14, 22, dot); word (g, "CLOSE", milk::ScreenW - 14, 14, 22, name, 1);
        const int n = tg ? kTargets : milkshake::kNumShapes, now = (int) s.mod (m, tg ? mTarget : mShape);
        for (int i = 0; i < n; ++i) { const Rectangle<float> r ((float) (i % 6) * w + 4, 34.0f + (float) (i / 6) * 39.0f, w - 8, 32); g.setColour (i == now ? hot.withAlpha (0.55f) : barDark.withAlpha (0.4f)); g.fillRect (r); word (g, tg ? targetName (i) : milkshake::kShapeNames[i], r.getX() + 10, r.getCentreY(), 23, curve); }
    }
    void paintGrid (Graphics& g)
    {
        using namespace milk; g.setColour (barDark.withAlpha (0.7f)); g.fillRect (0.0f, 0.0f, (float) ScreenW, GridHead); g.setColour (bar); g.fillRect (4.0f, 3.0f, GridNames - 6, GridHead - 5); word (g, "BACK", GridNames / 2, GridHead / 2, 18, curve, 0);
        for (int t = 0; t < kTargets; ++t) word (g, targetName (t), GridNames + ((float) t + 0.5f) * GridCol, GridHead / 2, 16, dot, 0);
        for (int m = 0; m < kMods; ++m)
        {
            const float y = GridHead + (float) m * GridRow, cy = y + GridRow / 2; const bool isOn = s.modOn (m), act = isOn && isActive (s, m); word (g, String (m + 1) + " " + milkshake::kShapeNames[(int) s.mod (m, mShape)], 7, cy, 16, (act ? curve : name).withAlpha (act ? 1.0f : 0.5f));
            for (int t = 0; t < kTargets; ++t)
            {
                const float cx = GridNames + ((float) t + 0.5f) * GridCol, half = GridCol / 2 - 3, a = modAmount (s, m, t); g.setColour (barDark.withAlpha (0.35f)); g.fillRect (cx - half, y + 2, 2 * half, GridRow - 3);
                if (std::abs (a) < 0.004f) { g.setColour (theme::grid); g.fillRect (cx - 1.5f, cy - 1, 3.0f, 2.0f); continue; }
                g.setColour ((a > 0 ? hot : Colour (0xff3a6cff)).withAlpha (isOn ? 0.6f : 0.22f)); g.fillRect (jmin (cx, cx + a * half), y + 2, std::abs (a) * half, GridRow - 3); word (g, String::formatted ("%+d", roundToInt (a * 100)), cx, cy, 16, t == (int) s.mod (m, mTarget) ? Colour (0xfffff08c) : Colours::white, 0);
            }
        }
        for (int t : { kOwnTargets / 2, kOwnTargets }) { g.setColour (hot.withAlpha (0.6f)); g.fillRect (GridNames + (float) t * GridCol - 0.5f, GridHead, 1.0f, GridRow * kMods); }
    }

    int fieldAt (Point<float> p) const // parameter of a table field, or -1
    {
        const int m = (int) std::floor ((p.y - milk::GridHead) / milk::GridRow), t = (int) std::floor ((p.x - milk::GridNames) / milk::GridCol);
        if (p.y < milk::GridHead || m >= kMods || p.x < milk::GridNames || t >= kTargets) return -1;
        return modParam (m, (int) proc.param (modParam (m, mTarget)).value() == t ? (int) mDepth : mCell + t);
    }
    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position; drag = -1; s = proc.currentState();
        if (pick >= 0)
        {
            const int m = pick / 2; const bool tg = pick & 1; if (p.y < 30) { if (p.x > milk::ScreenW - 80) { pick = -1; repaint(); } return; }
            const int c = (int) (p.x / (milk::ScreenW / 6.0f)), r = (int) ((p.y - 34) / 39), i = r * 6 + c; if (p.y < 34 || c > 5 || i >= (tg ? kTargets : milkshake::kNumShapes)) return;
            if (tg) proc.setTarget (m, i); else put (proc.param (modParam (m, mShape)), (float) i / (milkshake::kNumShapes - 1)); pick = -1; repaint(); return;
        }
        if (grid)
        {
            if (p.y < milk::GridHead) { if (p.x < milk::GridNames) { grid = false; repaint(); } return; }
            const int m = (int) ((p.y - milk::GridHead) / milk::GridRow), t = (int) ((p.x - milk::GridNames) / milk::GridCol); if (m >= kMods) return; if (p.x < milk::GridNames) { pick = m * 2; repaint(); return; }
            if (t < kTargets && ! isActive (s, m)) proc.setTarget (m, t); // the first field becomes the main target, more are extras
            drag = fieldAt (p); if (drag >= 0) { auto& q = proc.param (drag); start = q.getValue(); moved = false; q.beginChangeGesture(); } return;
        }
        if (p.x < milk::HeadW) { if (p.y >= milk::Row[4]) { grid = true; repaint(); } return; }
        const int m = jlimit (0, kMods - 1, (int) ((p.x - milk::HeadW) / milk::ColW));
        if (p.y < milk::Row[2]) pick = m * 2; else if (p.y < milk::Row[3]) { if ((int) s.mod (m, mShape) != milkshake::Dice) put (proc.param (modParam (m, mSync)), s.mod (m, mSync) > 0.5f ? 0.0f : 1.0f); }
        else if (p.y < milk::Row[4]) pick = m * 2 + 1;
        else
        {
            const float x = p.x - milk::HeadW - (float) m * milk::ColW;
            if (x < (milk::OnX + milk::OnW + milk::MapX) / 2) put (proc.param (modOnParam (m)), s.modOn (m) ? 0.0f : 1.0f); else if (x < milk::MapX + milk::MapW + 4) { if (ctx.onMap) ctx.onMap (m); } else if (extras (m) > 0) grid = true;
        }
        repaint();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (drag < 0 || (! moved && std::abs (e.getDistanceFromDragStartY()) < 2)) return;
        moved = true; const float n = jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 220.0f)); proc.param (drag).setValueNotifyingHost (std::round (n * 200) / 200);
    }
    void mouseUp (const MouseEvent&) override { if (drag < 0) return; auto& q = proc.param (drag); if (! moved && std::abs (q.getValue() - 0.5f) < 0.002f) q.setValueNotifyingHost (0.7f); q.endChangeGesture(); drag = -1; } // a plain click on an empty field: +40 %
    void mouseDoubleClick (const MouseEvent& e) override { if (grid && pick < 0) if (const int i = fieldAt (e.position); i >= 0) put (proc.param (i), 0.5f); }
    static const char* keyTip (float x) { return x < 44 ? "Switch this modulator off and on. Its settings stay." : x < 90 ? "Pick the target on the instrument: click MAP, then a control. With SHIFT you add more." : ""; }
    String getTooltip() override
    {
        if (pick >= 0) return {}; const auto p = getMouseXYRelative().toFloat(); if (grid) return p.y < milk::GridHead ? String() : String ("Click an empty field to add a target, drag up or down for its amount, double-click to clear it.");
        if (p.x < milk::HeadW) return p.y >= milk::Row[4] ? "The table: every modulator can move several targets." : ""; return p.y < milk::Row[2] ? "Choose the shape." : p.y < milk::Row[3] ? "Switch between SYNC and FREE." : p.y < milk::Row[4] ? "Choose the target." : keyTip (std::fmod (p.x - milk::HeadW, milk::ColW));
    }
};

// ---------------------------------------------------------------- drawer
Milkshake::Milkshake (UiContext& c) : ctx (c)
{
    setSize (milk::W, milk::H); display = std::make_unique<Display> (c); addAndMakeVisible (*display);
    for (int m = 0; m < kMods; ++m)
    {
        const float x = milk::column (m); lamp[m] = std::make_unique<Lamp> (m); addAndMakeVisible (*lamp[m]);
        rate[m] = std::make_unique<Knob> (c, modParam (m, mRate), x + milk::RateX, milk::RateY, milk::RateR, false); addAndMakeVisible (*rate[m]);
        depth[m] = std::make_unique<Knob> (c, modParam (m, mDepth), x + milk::DepthX, milk::DepthY, milk::DepthR, true); addAndMakeVisible (*depth[m]);
    }
    random = std::make_unique<Button> ("MILK-SHAKE random", milk::RandomX, "Shake it: 2 to 5 modulators on different targets. The sound itself stays. UNDO takes it back."); random->onClick = [this] { ctx.proc.randomizeMods(); }; addAndMakeVisible (*random);
    clear = std::make_unique<Button> ("MILK-SHAKE clear", milk::ClearX, "All amounts to zero. Shapes, speeds and targets stay."); clear->onClick = [this] { ctx.proc.clearMods(); }; addAndMakeVisible (*clear);
}
Milkshake::~Milkshake() = default;
void Milkshake::paint (Graphics& g)
{
    drawCasing (g, Assets::DrawerOff, fade, getLocalBounds().toFloat());
    if (auto* t = assets().milkTitle.get()) { const auto b = t->getDrawableBounds(); const float w = milk::TitleH * b.getWidth() / b.getHeight(); t->drawWithin (g, { milk::TitleX, milk::TitleY, w, milk::TitleH }, RectanglePlacement::centred, 1.0f); }
    handText (g, "SHAKES THE WHOLE COW", milk::TitleX, milk::SubY, milk::SubSize, ink, Justification::left);
    for (auto& [t, x] : { std::pair<const char*, float> { "RANDOM", milk::RandomX }, { "CLEAR", milk::ClearX } }) inkText (g, t, x - 26, milk::ButtonY, 18);
    for (int m = 0; m < kMods; ++m) { const float x = milk::column (m); handText (g, String (m + 1), x + milk::NumberX, milk::NumberY, 19, label); handText (g, "RATE", x + milk::RateX, milk::LabelY, milk::LabelSize, label); handText (g, "DEPTH", x + milk::DepthX, milk::LabelY, milk::LabelSize, label); }
}
void Milkshake::setCasing (const Fade& f) { fade = f; random->look = clear->look = f.look(); for (auto& l : lamp) l->look = f.look(); repaint(); }
void Milkshake::showGrid (bool b) { display->grid = b; display->pick = -1; display->repaint(); }
void Milkshake::tick (const State& s)
{
    display->tick (s); random->tick(); clear->tick();
    for (int m = 0; m < kMods; ++m) lamp[m]->set (! s.modOn (m) ? 0.0f : std::abs (ctx.proc.modulation.mod.out[m].load (std::memory_order_relaxed)) * 1.6f);
}

// ---------------------------------------------------------------- arcs
ModArcs::ModArcs (UiContext& c) : ctx (c)
{
    setInterceptsMouseClicks (false, false); setBounds (0, 0, panel::W, panel::H);
    for (int t = 0; t < kOwnTargets; ++t) { const int i = targetIndex (t); for (auto& it : panel::items) if (String (it.id) == String (fullId (i)) || String (it.id) == defOf (i).id) item[t] = &it; }
}
Rectangle<int> ModArcs::area (int t) const { const float r = item[t]->r + 9; return Rectangle<float> (item[t]->x - r, item[t]->y - r, 2 * r, 2 * r).getSmallestIntegerContainer(); }
void ModArcs::tick (const State& s, int shownChannel)
{
    for (int t = 0; t < kOwnTargets; ++t)
    {
        if (item[t] == nullptr) continue;
        const int i = targetIndex (t); bool act = false; for (int m = 0; m < kMods; ++m) act |= s.modOn (m) && std::abs (modAmount (s, m, t)) > 0.004f;
        if (defOf (i).ext && channelOf (i) != shownChannel) act = false; // the lower plate shows one channel at a time
        const float a = toNorm (defOf (i), s.v[i]), b = ctx.proc.modulation.live[t].load (std::memory_order_relaxed);
        if (act != on[t] || (act && (std::abs (a - from[t]) > 0.001f || std::abs (b - to[t]) > 0.002f))) { on[t] = act; from[t] = a; to[t] = b; repaint (area (t)); }
    }
}
void ModArcs::paint (Graphics& g)
{
    for (int t = 0; t < kOwnTargets; ++t)
    {
        if (! on[t]) continue;
        const float r = item[t]->r * 0.98f, cx = item[t]->x, cy = item[t]->y; auto ang = [] (float n) { return (n * 270 - 135) * MathConstants<float>::pi / 180; }; const float a = ang (from[t]), b = ang (to[t]);
        Path p; p.addCentredArc (cx, cy, r, r, 0, a, b, true); g.setColour (curveGlow.withAlpha (0.9f)); g.strokePath (p, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded));
        const float x = cx + std::sin (b) * r, y = cy - std::cos (b) * r; g.setColour (curveGlow.withAlpha (0.25f)); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (x - 3, y - 3, 6, 6);
    }
}

// ---------------------------------------------------------------- MAP
MapLayer::MapLayer (UiContext& c, std::function<void (int)> show) : ctx (c), showChannel (std::move (show))
{
    setBounds (0, 0, panel::W, panel::H + milk::Gap + milk::H); setMouseCursor (MouseCursor::PointingHandCursor); setWantsKeyboardFocus (true); setTitle ("MAP");
    for (int t = 0; t < kOwnTargets; ++t) { const int i = targetIndex (t); for (auto& it : panel::items) if (String (it.id) == String (fullId (i)) || String (it.id) == defOf (i).id) item[t] = &it; }
}
void MapLayer::start (int, int channel) { state = ctx.proc.currentState(); shown = channel; over = -1; setVisible (true); toFront (false); if (isShowing()) grabKeyboardFocus(); repaint(); }
bool MapLayer::reachable (int t) const { return t >= kOwnTargets || (item[t] != nullptr && (! defOf (targetIndex (t)).ext || channelOf (targetIndex (t)) == shown)); } // the lower plate shows one channel at a time
Point<float> MapLayer::centre (int t) const
{
    if (t < kOwnTargets) return { item[t]->x, item[t]->y };
    const float x = milk::column ((ctx.mapping + 1) % kMods), y = (float) (panel::H + milk::Gap); return t == kOwnTargets ? Point<float> (x + milk::RateX, y + milk::RateY) : Point<float> (x + milk::DepthX, y + milk::DepthY); // NEXT RATE, NEXT DEPTH
}
float MapLayer::radius (int t) const { return t < kOwnTargets ? item[t]->r : t == kOwnTargets ? milk::RateR : milk::DepthR; }
int MapLayer::targetAt (Point<float> p) const
{
    int best = -1; float d = 1e9f;
    for (int t = 0; t < kTargets; ++t) if (reachable (t)) { const float q = centre (t).getDistanceFrom (p) - radius (t); if (q <= (t < kOwnTargets ? 9.0f : 3.0f) && q < d) { d = q; best = t; } }
    return best;
}
static Rectangle<float> channelSpot (int c) { return { 48, c == 0 ? 408.0f : 548.0f, 122, 72 }; } // name and small button of a channel plate, without HIT
int MapLayer::channelAt (Point<float> p) const { for (int c = 0; c < 2; ++c) { const auto r = channelSpot (c); if (r.withHeight (30).contains (p) || r.withLeft (120).contains (p)) return c; } return -1; }
bool MapLayer::hitTest (int x, int y) { return ctx.mapping >= 0 && (y < panel::H || targetAt ({ (float) x, (float) y }) >= 0); }
void MapLayer::mouseMove (const MouseEvent& e) { const int t = targetAt (e.position); if (t != over) { over = t; repaint(); } }
void MapLayer::mouseDown (const MouseEvent& e)
{
    const int m = ctx.mapping, t = targetAt (e.position); if (m < 0) return;
    if (t < 0) { if (const int c = channelAt (e.position); c >= 0) showChannel (c); else ctx.onMap (-1); return; }
    ctx.proc.assignTarget (m, t, e.mods.isShiftDown()); if (e.mods.isShiftDown()) { state = ctx.proc.currentState(); repaint(); } else ctx.onMap (-1);
}
bool MapLayer::keyPressed (const KeyPress& k) { if (k != KeyPress::escapeKey) return false; ctx.onMap (-1); return true; }
void MapLayer::paint (Graphics& g)
{
    const int m = ctx.mapping; if (m < 0) return;
    const Rectangle<float> scr (40, 130, 1130, 232); Path dark; dark.setUsingNonZeroWinding (false); dark.addRectangle (0.0f, 0.0f, (float) panel::W, (float) panel::H); dark.addRectangle (scr);
    for (int t = 0; t < kOwnTargets; ++t) if (reachable (t)) { const auto c = centre (t); const float r = radius (t) + 6; dark.addEllipse (c.x - r, c.y - r, 2 * r, 2 * r); }
    for (int c = 0; c < 2; ++c) dark.addEllipse (Rectangle<float> (34, 34).withCentre ({ 144, c == 0 ? 454.0f : 594.0f }));
    g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (dark);
    for (int t = 0; t < kTargets; ++t)
    {
        if (! reachable (t)) continue;
        const auto c = centre (t); const float r = radius (t) + (t < kOwnTargets ? 6.0f : 3.0f); const bool has = std::abs (modAmount (state, m, t)) > 0.004f; const auto col = has ? dot : curveGlow; const Rectangle<float> e (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (col.withAlpha (0.3f)); g.drawEllipse (e, 8); if (t == over) { g.setColour (col.withAlpha (0.2f)); g.fillEllipse (e); } g.setColour (col); g.drawEllipse (e, t == over ? 4.0f : 2.5f);
    }
    auto line = scr.withTop (scr.getBottom() - 28); g.setColour (barDark); g.fillRect (line); const float y = line.getCentreY();
    float x = 52; x += word (g, "MOD " + String (m + 1), x, y, 20, dot) + 14; word (g, over >= 0 ? String (targetName (over)) : "CLICK A CONTROL.  LOWER PLATE: CHANNEL " + String (shown + 1) + ", CLICK A CHANNEL NAME TO CHANGE", x, y, 20, curve); word (g, "SHIFT ADDS   ESC CANCELS", scr.getRight() - 12, y, 20, name, 1);
}
