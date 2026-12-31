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

// ---------------------------------------------------------------- knobs, sliders, buttons, lamps
struct Milkshake::Knob : Slider, copycow::ArrowTarget
{
    RangedAudioParameter* arrowParameter() override { return &proc.param (modParam (m, isDepth ? mDepth : mRate)); } void arrow (int d, bool fine) override { auto& p = proc.param (modParam (m, isDepth ? mDepth : mRate)); p.setValueNotifyingHost (copycow::ArrowKeys::next (p, d, fine)); repaint(); }
    const float r; const int m; const bool isDepth; ZapProcessor& proc; float shown = 0;
    Knob (UiContext& c, int mod, bool depthKnob) : r (depthKnob ? milk::DepthR : milk::RateR), m (mod), isDepth (depthKnob), proc (c.proc), attachment (c.proc.param (modParam (mod, depthKnob ? mDepth : mRate)), *this, nullptr)
    {
        const int index = modParam (m, isDepth ? mDepth : mRate); setTitle (c.proc.param (index).getName (64));
        setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setVelocityModeParameters (1.0, 1, 0.0, true, ModifierKeys::shiftModifier); setMouseDragSensitivity (200); setWantsKeyboardFocus (false); setMouseCursor (MouseCursor::PointingHandCursor); setDoubleClickReturnValue (true, defOf (index).def);
        const float x = isDepth ? milk::DepthX : milk::RateX, y = milk::row (m) + (isDepth ? milk::DepthY : milk::RateY), h = r * 1.1f; setBounds (Rectangle<float> (x - h, y - h, 2 * h, 2 * h).toNearestInt());
    }
    String getTooltip() override
    {
        if (isDepth) return "How far the target moves. In the middle nothing moves, left of it goes the other way.";
        const int s = (int) proc.param (modParam (m, mShape)).value(); return s == milkshake::Dice ? "Does nothing here: DICE rolls on every hit." : s == milkshake::Follow || s == milkshake::Hit ? "How fast it falls back." : "Speed. In SYNC it locks to note values, in FREE it runs on its own.";
    }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) < r * 1.05f; }
    void push (float v) { if (std::abs (v) < 0.004f) v = 0; if (std::abs (v - shown) > 0.003f || (v == 0 && shown != 0)) { shown = v; repaint(); } } // how far another modulator moves this knob
    void paint (Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre(); const float n = (float) valueToProportionOfLength (getValue()); auto rad = [] (float x) { return degreesToRadians (-135.0f + 270.0f * x); };
        if (shown != 0)
        {
            const float to = jlimit (0.0f, 1.0f, n + shown); Path arc; arc.addCentredArc (c.x, c.y, r * 0.92f, r * 0.92f, 0, rad (jmin (n, to)), rad (jmax (n, to)), true);
            g.setColour (curveGlow.withAlpha (0.9f)); g.strokePath (arc, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded)); const auto t = c.getPointOnCircumference (r * 0.92f, rad (to)); g.setColour (Colour (0xfffff6e0)); g.fillEllipse (t.x - 2.4f, t.y - 2.4f, 4.8f, 4.8f);
        }
        const float w = jmax (3.0f, r * 0.12f); Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f); p.applyTransform (AffineTransform::rotation (rad (n)).translated (c)); if (arrowOn) { copycow::ArrowKeys::glowRing (g, c, r); copycow::ArrowKeys::glow (g, p, w); } else { g.setColour (hot); g.fillPath (p); }
    }
    SliderParameterAttachment attachment;
};
struct Milkshake::Range : Component, SettableTooltipClient, copycow::ArrowTarget // 100 to 400 %
{
    RangedAudioParameter* arrowParameter() override { return &param; } void arrow (int d, bool) override { set (value() + d); }
    static constexpr float Bottom = 40, Notch = 10; ZapParam& param; int shown = -1;
    Range (UiContext& c, int m) : param (c.proc.param (modRangeParam (m)))
    {
        setTitle (param.getName (64)); setTooltip ("Multiplies DEPTH: up to four times stronger."); setMouseCursor (MouseCursor::PointingHandCursor); setBounds ((int) milk::RangeX, roundToInt (milk::row (m)) + 3, 34, 68);
    }
    int value() const { return (int) param.value(); }
    void tick() { if (shown != value()) repaint(); }
    void set (int v) { v = jlimit (0, 3, v); if (v != value()) { param.setValueNotifyingHost ((float) v / 3); repaint(); } }
    void paint (Graphics& g) override
    {
        shown = value(); auto rod = [&g] (float x, float a, float b, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (x - r, a - r, 2 * r, b - a + 2 * r, r); }; const float x = (float) getWidth() * 0.5f, y = Bottom - Notch * (float) shown, end = Bottom - 3 * Notch;
        rod (x + 0.7f, end, Bottom, 4.3f, Colours::white.withAlpha (0.35f)); rod (x, end, Bottom, 4, Colour (0xff161518)); for (int i = 0; i < 4; ++i) { const float p = Bottom - Notch * (float) i; rod (x, p, p, 0.9f, Colour (0xff8a8890)); }
        auto cap = [&g] (float cx, float cy, float w, float h, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (cx - w * 0.5f, cy - h * 0.5f, w, h, r); }; cap (x + 1, y + 1.5f, 15, 11, 4.5f, Colours::black.withAlpha (0.35f)); cap (x, y, 15, 10.5f, 4.5f, Colour (0xff0c0c0e)); cap (x, y - 0.5f, 13, 8, 3.5f, Colour (0xff4a4950)); cap (x, y + 0.7f, 12.5f, 6.5f, 3, Colour (0xff2b2a2f)); if (arrowOn) { Path l; l.addRoundedRectangle (x - 3.75f, y - 0.9f, 7.5f, 1.8f, 0.9f); copycow::ArrowKeys::glow (g, l, 1.8f); } else cap (x, y, 7.5f, 1.8f, 0.9f, pointer);
        g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (assets().percent, roundToInt (x) - 16, 51, 32, 14, 0, 28 * shown, 64, 28);
    }
    void slide (float y) { set (roundToInt ((Bottom - y) / Notch)); }
    void mouseDown (const MouseEvent& e) override { param.beginChangeGesture(); if (e.position.y > 49) set ((value() + 1) % 4); else slide (e.position.y); }
    void mouseDrag (const MouseEvent& e) override { if (e.getDistanceFromDragStart() > 3) slide (e.position.y); }
    void mouseUp (const MouseEvent&) override { param.endChangeGesture(); }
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
    const float y; float level = 0; int look = 0; explicit Lamp (int i) : y (milk::row (i) + milk::LedY) { setInterceptsMouseClicks (false, false); const float r = milk::LedR * 3; setBounds (Rectangle<float> (milk::LedX - r, y - r, 2 * r, 2 * r).toNearestInt()); }
    void set (float v) { v = jlimit (0.0f, 1.0f, v); if (std::abs (v - level) > 0.02f) { level = v; repaint(); } }
    void paint (Graphics& g) override
    {
        const float r = milk::LedR; if (level < 0.02f) return; const Point<float> c (milk::LedX - (float) getX(), y - (float) getY());
        { Graphics::ScopedSaveState s (g); g.addTransform (AffineTransform::translation (c.x - r * 1.5f, c.y - r * 1.5f)); lit (g, milk::LedX, y, r * 1.5f, level, look); }
        g.setGradientFill (ColourGradient (Colour (0xffff7a10).withAlpha (0.45f * level), c, Colour (0x00ff7a10), { c.x + r * 2.6f, c.y }, true)); g.fillEllipse (c.x - r * 2.6f, c.y - r * 2.6f, r * 5.2f, r * 5.2f);
    }
};

// ---------------------------------------------------------------- the drawer's screen: a head line, then eight rows beside their plates
struct Milkshake::Display : Component, TooltipClient
{
    static constexpr float PW = milk::ScreenW, PH = milk::ScreenH, Head = 28, Pitch = milk::Pitch, Names = 74, Col = (PW - Names - 3) / 8, Cell = (PH - Head - 5) / (float) kTargets, PickRow = 36;
    static constexpr float X0 = 28, X1 = 160, Mid = 28.5f, Amp = 21, Low = 53; static constexpr int Len = 96; // the curve, about three seconds
    enum List { Shapes, Targets, Times };
    UiContext& ctx; ZapProcessor& proc; State s; bool grid = false; int pick = -1; // pick: modulator * 3 + list
    float wave[kMods][Len] {}, trace[kMods][Len] {}; int pos = 0, drag = -1; float start = 0; bool moved = false;
    explicit Display (UiContext& c) : ctx (c), proc (c.proc), s (c.proc.currentState()) { setBounds (milk::ScreenX, milk::ScreenY, milk::ScreenW, milk::ScreenH); setMouseCursor (MouseCursor::PointingHandCursor); setOpaque (true); }

    void tick (const State& now)
    {
        s = now; pos = (pos + 1) % Len; const int k = (pos + Len - 1) % Len;
        for (int m = 0; m < kMods; ++m) { const float o = proc.modulation.mod.out[m].load (std::memory_order_relaxed); wave[m][k] = proc.modulation.mod.wave[m].load (std::memory_order_relaxed); trace[m][k] = s.modOn (m) ? jlimit (-1.0f, 1.0f, (s.mod (m, mDepth) < 0 ? -o : o) * (float) s.modRange (m)) : 0.0f; }
        repaint();
    }
    void paint (Graphics& g) override
    {
        g.fillAll (screenBg); if (pick >= 0) paintPick (g); else if (grid) paintGrid (g); else paintRows (g);
        g.setColour (Colours::black.withAlpha (0.3f)); for (float y = 0; y < PH; y += 3) g.fillRect (0.0f, y, PW, 1.0f);
    }
    static Rectangle<float> clearAt (int m) { return { 77, Head + (float) m * Pitch + Low + 3, 17, 18 }; } // X beside MAP: empties only this one
    int count() const { return pick % 3 == Targets ? kTargets : pick % 3 == Times ? milkshake::kNumNotes : (int) milkshake::kNumShapes; }
    void paintPick (Graphics& g)
    {
        const int kind = pick % 3, m = pick / 3; const int now = kind == Targets ? (int) s.mod (m, mTarget) : kind == Shapes ? (int) s.mod (m, mShape) : s.mod (m, mSync) > 0.5f ? milkshake::noteIndex (s.mod (m, mRate)) : -1;
        word (g, "MOD " + String (m + 1) + (kind == Targets ? " TARGET" : kind == Shapes ? " SHAPE" : " TIME"), 10, 16, 20, dot); word (g, "CLOSE", PW - 10, 16, 20, curve, 1);
        for (int i = 0; i < count(); ++i)
        {
            const float w = PW / 2, x = (float) (i % 2) * w, y = 36 + (float) (i / 2) * PickRow; if (i == now) { g.setColour (hot.withAlpha (0.55f)); g.fillRect (x + 5, y, w - 9, PickRow - 6); }
            word (g, kind == Targets ? targetName (i) : kind == Shapes ? milkshake::kShapeNames[i] : milkshake::kNoteNames[i], x + 11, y + 15, 20, i == now ? Colours::white : curve);
        }
    }
    void paintRows (Graphics& g)
    {
        const Colour dimText (0xff9a9ca6), dimBox (0xff34363e); word (g, "MODULATORS", 10, 15, 19, dot); g.setColour (bar); g.fillRect (PW - 58, 5.0f, 52.0f, 21.0f); word (g, "GRID", PW - 32, 15.5f, 19, curve, 0);
        for (int m = 0; m < kMods; ++m)
        {
            const float y = Head + (float) m * Pitch; const bool isOn = s.modOn (m); const float al = isOn ? 1.0f : 0.42f, depth = s.mod (m, mDepth); const int shape = (int) s.mod (m, mShape), target = (int) s.mod (m, mTarget), reach = s.modRange (m); const bool sync = s.mod (m, mSync) > 0.5f, dice = shape == milkshake::Dice;
            g.setColour (barDark.withAlpha (isOn ? 0.42f : 0.2f)); g.fillRect (4.0f, y + 2, PW - 8, Pitch - 4); g.setColour ((isOn ? zero : dimBox).withAlpha (0.9f)); g.fillRect (4.0f, y + 2, PW - 8, 1.5f); const bool picking = ctx.mapping == m;
            // dim: the whole shape, bright: what arrives of it
            const float mid = y + Mid, w = X1 - X0, sign = depth < 0 ? -1.0f : 1.0f; const bool up = milkshake::isUnipolar (shape); const float base = up ? mid + sign * Amp : mid, tall = up ? 2 * Amp : Amp;
            g.setColour (Colour (0xff0c0c0f).withAlpha (0.75f)); g.fillRect (X0 - 2, y + 5, w + 6, 2 * Amp + 6); g.setColour (zero.withAlpha (0.3f * al)); for (float x = X0; x < X1; x += 7) g.fillRect (x, base - (up ? sign : 0.5f), 3.0f, 1.0f);
            Path full, line, fill; float px = 0, py = 0; fill.startNewSubPath (X0, base);
            for (int k = 0; k < Len; ++k)
            {
                const int i = (pos + k) % Len; px = X0 + w * (float) k / (Len - 1); const float a = jlimit (mid - Amp, mid + Amp, base - sign * wave[m][i] * tall); py = jlimit (mid - Amp, mid + Amp, base - trace[m][i] * tall);
                if (k) { full.lineTo (px, a); line.lineTo (px, py); } else { full.startNewSubPath (px, a); line.startNewSubPath (px, py); } fill.lineTo (px, py);
            }
            fill.lineTo (X1, base); fill.closeSubPath(); g.setColour (zero.withAlpha (0.55f * al)); g.strokePath (full, PathStrokeType (1.2f));
            if (isOn) { g.setColour (hot.withAlpha (0.16f)); g.fillPath (fill); g.setColour (hot); g.strokePath (line, PathStrokeType (2.2f, PathStrokeType::curved)); g.setColour (curve.withAlpha (0.3f)); g.fillEllipse (px - 6, py - 6, 12, 12); g.setColour (curve); g.fillEllipse (px - 3.2f, py - 3.2f, 6.4f, 6.4f); }
            if (picking) { g.setColour (Colours::white); g.drawRect (4.0f, y + 1, PW - 8, Pitch - 1, 2.5f); } word (g, String (m + 1), 10, y + 13, 22, picking ? Colours::white : dot.withAlpha (al)); int more = 0; for (int t = 0; t < kTargets; ++t) more += t != target && std::abs (modAmount (s, m, t)) > 0.004f; if (more > 0) word (g, "+" + String (more), 7, y + 42, 17, name);
            const int pc = roundToInt (depth * 100) * reach; word (g, (pc > 0 ? "+" : "") + String (pc) + "%", PW - 9, y + 13, 19, name.withAlpha (al), 1);
            char t[32]; milkshake::rateText (s.mod (m, mRate), sync, shape, t, sizeof t); if (! dice) word (g, sync ? "SYNC" : "FREE", PW - 9, y + 29, 17, name.withAlpha (0.8f * al), 1); word (g, t, PW - 9, y + (dice ? 36.0f : 45.0f), 19, curve.withAlpha (al), 1);
            // one line: ON, MAP, target, shape
            const Rectangle<float> kOn (8, y + Low + 3, 28, 18), kMap (40, y + Low + 3, 34, 18); const float ty = kOn.getCentreY();
            if (isOn) { g.setColour (bar); g.fillRect (kOn); } else { g.setColour (dimBox); g.drawRect (kOn, 1.0f); } word (g, isOn ? "ON" : "OFF", kOn.getCentreX(), ty, 18, isOn ? Colours::white : dimText, 0);
            if (picking) { g.setColour (Colours::white.withAlpha (Time::getMillisecondCounter() / 300 % 2 ? 1.0f : 0.75f)); g.fillRect (kMap); } else { g.setColour (zero); g.drawRect (kMap, 1.0f); } word (g, "MAP", kMap.getCentreX(), ty, 18, picking ? screenBg : curve, 0);
            if (isActive (s, m)) { const auto c = clearAt (m); g.setColour (c.contains (getMouseXYRelative().toFloat()) ? Colours::white : name); g.drawRect (c, 1.0f); const float x = c.getCentreX(), y2 = c.getCentreY(); g.drawLine (x - 4, y2 - 4, x + 4, y2 + 4, 2); g.drawLine (x - 4, y2 + 4, x + 4, y2 - 4, 2); }
            const float room = PW - 9 - textWidth (screenFont (18), milkshake::kShapeNames[shape]) - 5 - 99, need = textWidth (screenFont (18), targetName (target));
            word (g, targetName (target), 99, ty, need > room ? 18 * room / need : 18, (isOn ? dot : curve).withAlpha (al)); word (g, milkshake::kShapeNames[shape], PW - 9, ty, 18, curve.withAlpha (al), 1);
        }
    }
    void paintGrid (Graphics& g) // columns: modulators, rows: targets
    {
        g.setColour (barDark.withAlpha (0.7f)); g.fillRect (0.0f, 0.0f, PW, Head - 1); g.setColour (bar); g.fillRect (5.0f, 5.0f, Names - 10, Head - 9); word (g, "BACK", Names / 2, 14.5f, 18, curve, 0);
        for (int m = 0; m < kMods; ++m) word (g, String (m + 1), Names + ((float) m + 0.5f) * Col, 14.5f, 19, s.modOn (m) ? dot : Colour (0xff70727c), 0);
        for (int t = 0; t < kTargets; ++t)
        {
            const float y = Head + (float) t * Cell, mid = y + Cell / 2, hh = Cell / 2 - 1.5f; word (g, targetName (t), 7, mid, 15, t < kOwnTargets ? curve : name);
            for (int m = 0; m < kMods; ++m)
            {
                const float a = modAmount (s, m, t), x = Names + (float) m * Col + 1, w = Col - 2; g.setColour (barDark.withAlpha (0.35f)); g.fillRect (x, y + 1.5f, w, 2 * hh); if (std::abs (a) < 0.004f) { g.setColour (Colour (0xff555862)); g.fillRect (x + w / 2 - 1.5f, mid - 1, 3.0f, 2.0f); continue; }
                g.setColour ((a > 0 ? hot : Colour (0xffb9bcc8)).withAlpha (s.modOn (m) ? 0.75f : 0.25f)); g.fillRect (x, a > 0 ? mid - a * hh : mid, w, std::abs (a) * hh); word (g, String (std::abs (roundToInt (a * 100) * s.modRange (m))), x + w / 2 + 0.5f, mid, 15, t == (int) s.mod (m, mTarget) ? Colour (0xffffe2a0) : Colours::white, 0);
            }
        }
    }

    int pickAt (Point<float> p) const { return p.y < 34 ? -1 : (int) ((p.y - 34) / PickRow) * 2 + (p.x > PW / 2 ? 1 : 0); }
    int fieldAt (Point<float> p) const // parameter of a table field, or -1
    {
        const int m = (int) std::floor ((p.x - Names) / Col), t = (int) std::floor ((p.y - Head) / Cell); if (p.y < Head || p.x < Names || m >= kMods || t >= kTargets) return -1;
        return modParam (m, (int) proc.param (modParam (m, mTarget)).value() == t ? (int) mDepth : mCell + t);
    }
    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position; drag = -1; s = proc.currentState();
        if (pick >= 0)
        {
            const int kind = pick % 3, m = pick / 3, i = pickAt (p); if (i < 0) { if (p.x > PW - 70) pick = -1; repaint(); return; } if (i >= count()) return;
            if (kind == Targets) proc.setTarget (m, i); else if (kind == Shapes) put (proc.param (modParam (m, mShape)), (float) i / (milkshake::kNumShapes - 1)); else { put (proc.param (modParam (m, mSync)), 1); put (proc.param (modParam (m, mRate)), (float) i / (milkshake::kNumNotes - 1)); }
            pick = -1; repaint(); return;
        }
        if (grid)
        {
            if (p.x < Names) { if (p.y < Head) grid = false; repaint(); return; }
            const int m = (int) ((p.x - Names) / Col), t = (int) ((p.y - Head) / Cell); if (m >= kMods) return; if (p.y < Head) { pick = m * 3 + Shapes; repaint(); return; }
            if (t < kTargets && ! isActive (s, m)) proc.setTarget (m, t); // the first field becomes the main target, more are extras
            drag = fieldAt (p); if (drag >= 0) { auto& q = proc.param (drag); start = q.getValue(); moved = false; q.beginChangeGesture(); } return;
        }
        if (p.y < Head) { if (p.x > PW - 62) grid = true; repaint(); return; }
        const int m = (int) ((p.y - Head) / Pitch); if (m >= kMods) return; const float y = p.y - Head - (float) m * Pitch; const bool dice = (int) s.mod (m, mShape) == milkshake::Dice;
        if (y < Low) { if (p.x < X1 + 6) pick = m * 3 + Shapes; else if (y < 21) grid = true; else if (dice) {} else if (y < 37) put (proc.param (modParam (m, mSync)), s.mod (m, mSync) > 0.5f ? 0.0f : 1.0f); else pick = m * 3 + Times; }
        else if (p.x < 39) { const bool idle = ! isActive (s, m); if (idle) put (proc.param (modParam (m, mDepth)), 0.7f); put (proc.param (modOnParam (m)), s.modOn (m) && ! idle ? 0.0f : 1.0f); } // an idle one starts moving
        else if (isActive (s, m) && clearAt (m).contains (p)) proc.clearMod (m);
        else if (p.x < 76) { if (ctx.onMap) ctx.onMap (m); } else pick = m * 3 + (p.x < 156 ? Targets : Shapes);
        repaint();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (drag < 0 || (! moved && std::abs (e.getDistanceFromDragStartY()) < 2)) return;
        moved = true; const float n = jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 180.0f)); proc.param (drag).setValueNotifyingHost (std::round (n * 200) / 200);
    }
    void mouseUp (const MouseEvent&) override { if (drag < 0) return; auto& q = proc.param (drag); if (! moved && std::abs (q.getValue() - 0.5f) < 0.002f) q.setValueNotifyingHost (0.7f); q.endChangeGesture(); drag = -1; } // a plain click on an empty field: +40 %
    void mouseDoubleClick (const MouseEvent& e) override { if (grid && pick < 0) if (const int i = fieldAt (e.position); i >= 0) put (proc.param (i), 0.5f); }
    String getTooltip() override
    {
        static const char* const shapes[] = { "Smooth wave up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "Jumps to a new random value every time.", "Wanders smoothly to random values.", "Follows the loudness: loud hits push it up.", "Jumps up on every hit and falls back.", "Rolls a new value on every hit." };
        const auto p = getMouseXYRelative().toFloat();
        if (pick >= 0)
        {
            const int i = pickAt (p); if (i < 0) return p.x > PW - 70 ? "Back without changing anything." : ""; if (i >= count()) return {};
            if (pick % 3 == Times) return "Runs at this speed, in time with the song. T means triplet."; if (pick % 3 == Shapes) return shapes[i];
            return i < kOwnTargets ? String ("Move this one.") : (i < kOwnTargets + kMods ? "Changes the speed of modulator " : "Changes the depth of modulator ") + String ((i - kOwnTargets) % kMods + 1) + ".";
        }
        if (grid) return p.y < Head ? (p.x < Names ? "Back to the eight modulators." : "Each column is one modulator. Click to pick another shape.") : p.x < Names ? "What can be moved." : "Drag up or down: how far this modulator moves it. Double-click clears it.";
        if (p.y < Head) return p.x > PW - 60 ? "Shows every modulator and every target in one table." : ""; const int m = (int) ((p.y - Head) / Pitch); if (m >= kMods) return {}; const float y = p.y - Head - (float) m * Pitch;
        if (y < Low) { if (p.x < X1 + 6) return String (shapes[(int) s.mod (m, mShape)]) + " The bright curve is what it does, the dim one its full shape."; if (y < 21) return "How far it moves the target. Click for the table with all targets."; if ((int) s.mod (m, mShape) == milkshake::Dice) return "Rolls on every hit, so it has no speed."; return y < 37 ? "SYNC follows the song, FREE does not. Click to switch." : "Its speed. Click for the list of all note values."; }
        if (isActive (s, m) && clearAt (m).contains (p)) return "Clears only this modulator. The others stay.";
        return p.x < 39 ? "This modulator on or off." : p.x < 76 ? "Click MAP, then the knob you want to move. Shift adds more, a click on a white one lets go, Esc cancels." : p.x < 156 ? "What it moves. Click to pick something else." : "Its shape. Click to pick another one.";
    }
};

// ---------------------------------------------------------------- drawer
Milkshake::Milkshake (UiContext& c) : ctx (c)
{
    setSize (milk::W, milk::H); setOpaque (false); display = std::make_unique<Display> (c); addAndMakeVisible (*display);
    for (int m = 0; m < kMods; ++m)
    {
        lamp[m] = std::make_unique<Lamp> (m); addAndMakeVisible (*lamp[m]); range[m] = std::make_unique<Range> (c, m); addAndMakeVisible (*range[m]);
        rate[m] = std::make_unique<Knob> (c, m, false); addAndMakeVisible (*rate[m]); depth[m] = std::make_unique<Knob> (c, m, true); addAndMakeVisible (*depth[m]);
    }
    random = std::make_unique<Button> ("MILK-SHAKE random", milk::RandomX, "Shake it: 2 to 5 modulators on different targets. The sound itself stays. UNDO takes it back."); random->onClick = [this] { ctx.proc.randomizeMods(); }; addAndMakeVisible (*random);
    clear = std::make_unique<Button> ("MILK-SHAKE clear", milk::ClearX, "Nothing moves any more. Shapes, speeds and targets stay."); clear->onClick = [this] { ctx.proc.clearMods(); }; addAndMakeVisible (*clear);
}
Milkshake::~Milkshake() = default;
void Milkshake::paint (Graphics& g)
{
    drawCasing (g, Assets::DrawerOff, fade, getLocalBounds().toFloat());
    if (auto* t = assets().milkTitle.get()) drawTitle (g, *t, { 26, 14, 240, 22 }, RectanglePlacement (RectanglePlacement::xLeft | RectanglePlacement::yTop), hot);
    handText (g, "SHAKES THE WHOLE COW", 26, 47, 17, ink, Justification::left); inkText (g, "RANDOM", milk::RandomX - 28, milk::ButtonY, 18, ink); inkText (g, "CLEAR", milk::ClearX - 28, milk::ButtonY, 18, ink);
    for (int m = 0; m < kMods; ++m) { const float y = milk::row (m); handText (g, String (m + 1), milk::NumberX, y + milk::LedY, 18, label); handText (g, "RATE", milk::RateX, y + milk::LabelY, 12.5f, label); handText (g, "DEPTH", milk::DepthX, y + milk::LabelY, 12.5f, label); g.setColour (label.withAlpha (0.28f)); g.fillRect (318.5f, y + 12, 1.0f, 54.0f); g.setColour (Colours::white.withAlpha (0.3f)); g.fillRect (319.5f, y + 12, 1.0f, 54.0f); } // the line: RATE here, DEPTH with its slider there
}
void Milkshake::setCasing (const Fade& f) { fade = f; random->look = clear->look = f.look(); for (auto& l : lamp) l->look = f.look(); repaint(); }
void Milkshake::showGrid (bool b) { display->grid = b; display->pick = -1; display->repaint(); }
void Milkshake::showPick (int m, int kind) { display->pick = m < 0 ? -1 : m * 3 + kind; display->repaint(); }
void Milkshake::tick (const State& s)
{
    display->tick (s); random->tick(); clear->tick(); const auto& mod = ctx.proc.modulation.mod;
    for (int m = 0; m < kMods; ++m) { lamp[m]->set (! s.modOn (m) || ! isActive (s, m) ? 0.0f : std::abs (mod.out[m].load (std::memory_order_relaxed)) * 1.6f); range[m]->tick(); rate[m]->push (mod.rateMod[m].load (std::memory_order_relaxed)); depth[m]->push (mod.depthMod[m].load (std::memory_order_relaxed) * 0.5f); }
}

// ---------------------------------------------------------------- arcs
ModArcs::ModArcs (UiContext& c) : ctx (c)
{
    setInterceptsMouseClicks (false, false); setBounds (0, 0, panel::W, panel::H);
    for (int t = 0; t < kOwnTargets; ++t) { const int i = targetIndex (t); for (auto& it : panel::items) if (String (it.id) == String (fullId (i))) item[t] = &it; }
}
Rectangle<int> ModArcs::area (int t) const { const float r = item[t]->r + 9; return Rectangle<float> (item[t]->x - r, item[t]->y - r, 2 * r, 2 * r).getSmallestIntegerContainer(); }
void ModArcs::tick (const State& s)
{
    for (int t = 0; t < kOwnTargets; ++t)
    {
        if (item[t] == nullptr) continue;
        const int i = targetIndex (t); bool act = false; for (int m = 0; m < kMods; ++m) act |= s.modOn (m) && std::abs (modAmount (s, m, t)) > 0.004f;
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
        const float x = cx + std::sin (b) * r, y = cy - std::cos (b) * r; g.setColour (curveGlow.withAlpha (0.25f)); g.fillEllipse (x - 6, y - 6, 12, 12); g.setColour (Colour (0xfffff6e0)); g.fillEllipse (x - 3, y - 3, 6, 6);
    }
}

// ---------------------------------------------------------------- MAP
MapLayer::MapLayer (UiContext& c) : ctx (c)
{
    setBounds (0, 0, panel::W + milk::Gap + milk::W, panel::H); setMouseCursor (MouseCursor::PointingHandCursor); setWantsKeyboardFocus (true); setTitle ("MAP");
    for (int t = 0; t < kOwnTargets; ++t) { const int i = targetIndex (t); for (auto& it : panel::items) if (String (it.id) == String (fullId (i))) item[t] = &it; }
}
void MapLayer::start() { state = ctx.proc.currentState(); over = -1; setVisible (true); toFront (false); if (isShowing()) grabKeyboardFocus(); repaint(); }
Point<float> MapLayer::centre (int t) const
{
    if (t < kOwnTargets) return { item[t]->x, item[t]->y };
    const int m = (t - kOwnTargets) % kMods; const bool rate = t < kOwnTargets + kMods; const float x = (float) (panel::W + milk::Gap); // RATE and DEPTH in the drawer
    return { x + (rate ? milk::RateX : milk::DepthX), milk::row (m) + (rate ? milk::RateY : milk::DepthY) };
}
float MapLayer::radius (int t) const { return t < kOwnTargets ? item[t]->r : t < kOwnTargets + kMods ? milk::RateR : milk::DepthR; }
int MapLayer::targetAt (Point<float> p) const
{
    int best = -1; float d = 1e9f;
    for (int t = 0; t < kTargets; ++t) { const float q = centre (t).getDistanceFrom (p) - radius (t); if (q <= (t < kOwnTargets ? 9.0f : 3.0f) && q < d) { d = q; best = t; } }
    return best;
}
bool MapLayer::hitTest (int x, int y) { return ctx.mapping >= 0 && (x < panel::W || targetAt ({ (float) x, (float) y }) >= 0); }
Rectangle<float> MapLayer::clearArea() const { return { (float) (panel::ScreenX[0] + panel::ScreenW) - 72, (float) (panel::ScreenY + panel::ScreenH) - 22, 62, 19 }; }
bool MapLayer::onClear (Point<float> p) const { return ctx.mapping >= 0 && clearArea().expanded (4).contains (p) && isActive (state, ctx.mapping); }
void MapLayer::mouseMove (const MouseEvent& e) { const bool c = onClear (e.position); const int t = c ? -1 : targetAt (e.position); if (t != over || c != overClear) { over = t; overClear = c; repaint(); } }
void MapLayer::mouseDown (const MouseEvent& e)
{
    const int m = ctx.mapping, t = targetAt (e.position); if (m < 0) return;
    if (onClear (e.position)) { ctx.proc.clearMod (m); state = ctx.proc.currentState(); overClear = false; repaint(); return; }
    if (t < 0) { ctx.onMap (-1); return; }
    const bool had = std::abs (modAmount (ctx.proc.currentState(), m, t)) > 0.004f; // white: a click lets go, and MAP stays on
    ctx.proc.assignTarget (m, t, e.mods.isShiftDown()); if (had || e.mods.isShiftDown()) { state = ctx.proc.currentState(); repaint(); } else ctx.onMap (-1);
}
bool MapLayer::keyPressed (const KeyPress& k) { if (k != KeyPress::escapeKey) return false; ctx.onMap (-1); return true; }
void MapLayer::paint (Graphics& g)
{
    const int m = ctx.mapping; if (m < 0) return;
    const Rectangle<float> scr (panel::ScreenX[0], panel::ScreenY, panel::ScreenW, panel::ScreenH), scr2 = scr.withX (panel::ScreenX[1]); Path dark; dark.setUsingNonZeroWinding (false); dark.addRectangle (0.0f, 0.0f, (float) panel::W, (float) panel::H); dark.addRectangle (scr); dark.addRectangle (scr2);
    for (int t = 0; t < kOwnTargets; ++t) { const auto c = centre (t); const float r = radius (t) + 6; dark.addEllipse (c.x - r, c.y - r, 2 * r, 2 * r); }
    g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (dark);
    for (int t = 0; t < kTargets; ++t)
    {
        const auto c = centre (t); const float r = radius (t) + (t < kOwnTargets ? 6.0f : 3.0f); const bool has = std::abs (modAmount (state, m, t)) > 0.004f; const auto col = has ? Colours::white : curveGlow; const Rectangle<float> e (c.x - r, c.y - r, 2 * r, 2 * r);
        if (has || t == over) { g.setColour (col.withAlpha (has ? 0.3f : 0.2f)); g.fillEllipse (e); } g.setColour (col.withAlpha (has ? 0.5f : 0.2f)); g.drawEllipse (e, has ? 9.0f : 6.0f); g.setColour (col.withAlpha (has || t == over ? 1.0f : 0.75f)); g.drawEllipse (e, has ? 4.0f : t == over ? 3.5f : 2.0f);
    }
    auto line = scr.withTop (scr.getBottom() - 25); g.setColour (barDark); g.fillRect (line); const float y = line.getCentreY();
    String has; int count = 0; for (int t = 0; t < kTargets; ++t) if (std::abs (modAmount (state, m, t)) > 0.004f && ++count <= 3) has << (has.isEmpty() ? "MOVES " : ", ") << targetName (t); if (count > 3) has << " +" << (count - 3);
    const bool mine = over >= 0 && std::abs (modAmount (state, m, over)) > 0.004f; float x = 52; x += word (g, "MOD " + String (m + 1), x, y, 20, Colours::white) + 14;
    word (g, over >= 0 ? String (targetName (over)) + (mine ? ", CLICK TO LET GO" : "") : count ? has : String ("CLICK WHAT IT SHOULD MOVE"), x, y, 20, mine || (over < 0 && count) ? Colours::white : curve);
    float right = scr.getRight() - 12; if (count) { const auto c = clearArea(); g.setColour (overClear ? Colours::white : name); g.fillRoundedRectangle (c, 4); word (g, "CLEAR", c.getCentreX(), c.getCentreY(), 18, screenBg, 0); right = c.getX() - 14; } word (g, "SHIFT ADDS   ESC CANCELS", right, y, 18, name, 1);
}
