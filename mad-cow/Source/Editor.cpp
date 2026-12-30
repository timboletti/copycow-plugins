#include "Editor.h"
using namespace cowui; using mad::kSlots;
namespace { float slotX (int i) { return 24 + 153.6f * (float) i; } }

// Auswahl der fuenf Effekte, klappt unter dem Namen auf. Liegt ueber dem ganzen Geraet, ein Klick daneben schliesst
struct MadEditor::Menu : Component
{
    explicit Menu (MadEditor& e) : ed (e) { setTitle ("Effect"); setWantsKeyboardFocus (true); }
    static constexpr float wide = 214, row = 33;
    void open (int s, float x, float y) { slot = s; box = { jlimit (30.0f, 930 - wide, x), y, wide, row * mad::kTypes + 8 }; over = ed.madProc.typeOf (s); setVisible (true); toFront (false); grabKeyboardFocus(); repaint(); }
    int rowAt (Point<float> p) const { return box.contains (p) ? jlimit (0, mad::kTypes - 1, (int) ((p.y - box.getY() - 4) / row)) : -1; }
    void choose (int t) { auto& pr = ed.madProc; if (t != pr.typeOf (slot)) { pr.setParam (MadProcessor::slotId ("type", slot), (float) t); pr.dirty = true; } setVisible (false); ed.say ("SLOT " + String (slot + 1), mad::kTypeNames[t]); }
    void paint (Graphics& g) override
    {
        static const char* hints[] = { "ring mod", "phase smear", "bit crusher", "vowel filter", "tuned comb" };
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (box.expanded (3).translated (3, 5), 6); g.setColour (black); g.fillRoundedRectangle (box.expanded (4), 6); g.setColour (dark); g.fillRect (box); g.setColour (violet); g.drawRect (box, 1.5f);
        for (int t = 0; t < mad::kTypes; ++t)
        {
            const Rectangle<float> q (box.getX() + 4, box.getY() + 4 + (float) t * row, wide - 8, row - 2); const bool now = t == ed.madProc.typeOf (slot), hot = t == over; if (now || hot) { g.setColour (now ? pink : purple); g.fillRect (q); if (now && hot) { g.setColour (yellow); g.drawRect (q, 1.5f); } }
            text (g, mad::kTypeNames[t], q.getX() + 10, q.getY() + 23, now ? dark : mint, 25); text (g, hints[t], q.getRight() - 8, q.getY() + 22, now ? dark : hot ? Colours::white : pale, 19, 2);
        }
        g.setColour (Colours::black.withAlpha (0.18f)); for (float y = box.getY() + 2; y < box.getBottom() - 1; y += 3) g.fillRect (box.getX(), y, wide, 1.0f);
    }
    void mouseMove (const MouseEvent& e) override { const int t = rowAt (e.position); if (t != over) { over = t; repaint(); } setMouseCursor (t >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); }
    void mouseDown (const MouseEvent& e) override { const int t = rowAt (e.position); if (t >= 0) choose (t); else setVisible (false); }
    bool keyPressed (const KeyPress& k) override
    {
        if (k == KeyPress::escapeKey) { setVisible (false); return true; } if (k == KeyPress::returnKey && over >= 0) { choose (over); return true; }
        if (k == KeyPress::downKey || k == KeyPress::upKey) { over = (jmax (0, over) + (k == KeyPress::downKey ? 1 : mad::kTypes - 1)) % mad::kTypes; repaint(); return true; } return false;
    }
    MadEditor& ed; Rectangle<float> box; int slot = 0, over = -1;
};

struct MadEditor::Chain : Screen
{
    Chain (MadEditor& e) : Screen (e.madProc, 160), ed (e), proc (e.madProc) { demo.prepare (48000); }
    static float left (int i) { return 10 + 132.2f * (float) i; } static float right (int i) { return left (i) + 123; }
    static int slotAt (float x) { return jlimit (0, 5, (int) ((x - 5.4f) / 132.2f)); }

    void tick() override
    {
        time += 1.0f / 30; const int now = proc.engine.tapPos.load(); float top = 0; for (int i = 1; i < 2048; i += 5) top = jmax (top, std::abs (proc.engine.tap[0].get (now - i))); quiet = now == lastPos || top < 0.004f ? jmin (quiet + 1, 20) : 0; lastPos = now; live = quiet < 8; if (live) return;
        auto s = proc.liveSettings(); s.on = true;   // Stille: stummes Vorschausignal durch denselben Klangkern, nur fuers Bild
        for (int at = 0; at < 1600; at += 32) { float l[32], r[32]; for (int i = 0; i < 32; ++i) { phase += 110.0 / 48000; if (phase > 1) phase -= 1; const double p = phase * MathConstants<double>::twoPi; l[i] = r[i] = (float) (0.4 * std::sin (p) + 0.16 * std::sin (2 * p + 0.6) + 0.08 * std::sin (5 * p)); } demo.process (l, r, 32, s); }
    }
    void paintMain (Graphics& g) override
    {
        const auto s = proc.liveSettings(); paintHq (g); paintCows (g); header (g, 496, live ? "IN  > > >  OUT" : ""); const auto& e = live ? proc.engine : demo; const int window = 1100, reach = 1600, end = e.tapPos.load() - 8; int start = end - window; { float before = 0, smooth = 0, best = 0; int cand = start; for (int i = 0; i < reach; ++i) { const int at = end - window - reach + i; smooth += (e.tap[0].get (at) - smooth) * 0.1f; if (smooth > 0 && before <= 0) cand = at; if (smooth > best * 1.02f) { best = smooth; start = cand; } before = smooth; } }
        const float room = proc.cows ? 62.0f : 0.0f;   // Platz fuer die Kuh neben der Kurve
        const float loud = Decibels::decibelsToGain ((s.out - 0.5f) * 24);   // OUT macht die Kurven hoeher oder flacher
        for (int i = 0; i < kSlots; ++i)
        {
            const float x0 = left (i), x1 = right (i), w = x1 - x0; const auto& p = s.pedal[i]; const bool held = grab == i; g.setColour (held ? Colour (0xff2b1f5c) : Colour (0xff120e30)); g.fillRect (x0, 36.0f, w, 82.0f); g.setColour (Colour (0xff3b2f78)); g.drawLine (x0, 77.5f, x1 - room, 77.5f); if (held) { g.setColour (yellow); g.drawRect (x0, 36.0f, w, 82.0f, 2.0f); }
            const auto& t = e.tap[i + 1]; float peak = 0.05f; for (int k = 0; k < window; k += 2) peak = jmax (peak, std::abs (t.get (start + k))); zoom[i] += (0.9f / peak - zoom[i]) * (0.9f / peak < zoom[i] ? 0.6f : 0.25f);
            const float ww = w - room; Path q; const int n = (int) ww; for (int k = 0; k <= n; ++k) { const int a = start + k * window / n, b = start + (k + 1) * window / n; float v = 0; for (int z = a; z < b; ++z) if (std::abs (t.get (z)) > std::abs (v)) v = t.get (z); const float y = 77 - jlimit (-1.0f, 1.0f, v * zoom[i] * loud) * 38; if (k) q.lineTo (x0 + (float) k, y); else q.startNewSubPath (x0, y); }
            { Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (x0, 36, w, 82).toNearestInt()); if (p.on) { g.setColour (teal.withAlpha (0.2f)); g.strokePath (q, PathStrokeType (6, PathStrokeType::curved)); g.setColour (mint); g.strokePath (q, PathStrokeType (2, PathStrokeType::curved)); } else { const float d[] = { 4, 4 }; Path dashed; PathStrokeType (1.4f).createDashedStroke (dashed, q, d, 2); g.setColour (Colour (0xff6a58c4)); g.fillPath (dashed); } }
            if (proc.cows) { paintEarth (g, { x0, 36, w, 82 }, s.sub); { const float solid = p.on ? 0.2f + 0.8f * s.mix : 1; if (solid < 0.995f) g.beginTransparencyLayer (solid); petCow (g, { x0, 36, w, 82 }, p, mad::strength (p.amount, s.mad), time + (float) i * 1.7f); if (solid < 0.995f) g.endTransparencyLayer(); } paintMud (g, { x0, 36, w, 82 }, s.dirt, p.on, i); }
            g.setColour (p.on ? pink : plum); g.fillRect (x0, 122.0f, w - 31, 29.0f); { const Colour c = p.on ? dark : Colour (0xffd9d0ff); text (g, mad::kTypeNames[p.type], x0 + (w - 31) / 2 - 7, 144, c, 23, 1); const float ax = x0 + w - 45; Path arrow; arrow.addTriangle (ax - 5, 133, ax + 5, 133, ax, 140); g.setColour (c); g.fillPath (arrow); }
            const bool lk = proc.locked[i]; const float kx = x1 - 27; g.setColour (lk ? yellow : night); g.fillRect (kx, 122.0f, 27.0f, 29.0f); g.setColour (lk ? dark : pale); g.fillRect (kx + 7, 136.0f, 13.0f, 9.0f); Path bow; bow.startNewSubPath (kx + 9.5f, 137); bow.lineTo (kx + 9.5f, 134); bow.addCentredArc (kx + 13.5f, 134, 4, 4, 0, -MathConstants<float>::halfPi, lk ? MathConstants<float>::halfPi : 0.7f); if (lk) bow.lineTo (kx + 17.5f, 137); g.strokePath (bow, PathStrokeType (2));
        }
    }
    // SUB KEEP = Erde unter den Hufen, DIRT = Schlamm, der steigt und spritzt, MIX = wie durchsichtig die wachen Kuehe sind
    void paintEarth (Graphics& g, Rectangle<float> cell, float sub)
    {
        if (sub < 0.03f) return; const auto r = cell.removeFromBottom (1.5f + 5 * sub); g.setColour (purple.withAlpha (0.8f)); g.fillRect (r); g.setColour (teal.withAlpha (0.8f)); g.drawLine (r.getX(), r.getY(), r.getRight(), r.getY(), 1.2f);
    }
    void paintMud (Graphics& g, Rectangle<float> cell, float dirt, bool awake, int slot)
    {
        if (dirt < 0.02f) return; Graphics::ScopedSaveState save (g); g.reduceClipRegion (cell.toNearestInt()); const Colour mud (0xff94602c), wet (0xffd08a3e); const float from = cell.getRight() - 68, top = cell.getBottom() - 3 - 17 * dirt;
        Path p; p.startNewSubPath (from - 10, cell.getBottom()); p.quadraticTo (from, top + 1, from + 8, top); for (float x = from + 8; x <= cell.getRight() + 2; x += 3) p.lineTo (x, top + std::sin (x * 0.16f + time * (awake ? 2.2f : 0.7f) + (float) slot) * (0.6f + 1.3f * dirt)); p.lineTo (cell.getRight() + 2, cell.getBottom()); p.closeSubPath(); g.setColour (mud.withAlpha (0.9f)); g.fillPath (p); g.setColour (wet); g.strokePath (p, PathStrokeType (1.3f));
        const float cx = cell.getRight() - 35, cy = cell.getBottom() - 4 + (awake ? 0.0f : 1.0f); const float spots[][3] = { { -9, -16, 3.2f }, { 6, -21, 2.4f }, { -14, -23, 2.0f }, { 12, -13, 3.0f }, { 1, -13, 2.2f }, { 22, -25, 1.9f }, { -3, -24, 2.6f }, { 26, -34, 1.5f } };
        const int n = roundToInt (dirt * 8); g.setColour (mud.interpolatedWith (wet, 0.35f)); for (int k = 0; k < n; ++k) g.fillEllipse (cx + spots[k][0] - spots[k][2], cy + spots[k][1] - spots[k][2], 2 * spots[k][2], 1.7f * spots[k][2]);
    }
    // Jedes Pedal hat seine eigene kleine Kuh. a = wie stark der Effekt gerade wirkt, 0 = ganz entspannt. Pedal aus = sie schlaeft
    void drawCow (Graphics& g, int type, bool awake, float a, float t)
    {
        const Colour line = awake ? yellow : Colour (0xff6a58c4), fill = awake ? yellow : Colour (0xff3b2f78); const float wild = awake ? a : 0;
        auto L = [&] (std::initializer_list<Point<float>> p, Colour c, float s = 2) { Path q; bool first = true; for (auto& k : p) { if (first) q.startNewSubPath (k); else q.lineTo (k); first = false; } g.setColour (c); g.strokePath (q, PathStrokeType (s, PathStrokeType::curved, PathStrokeType::rounded)); };
        const float breath = std::sin (t * (awake ? 3.0f : 1.4f)) * 0.8f; const bool zap = type == mad::Zap && wild > 0.05f, moo = type == mad::Moo && wild > 0.05f;
        const float legs[] = { -12, -7, 7, 12 }; for (int i = 0; i < 4; ++i) L ({ { legs[i], -10 }, { legs[i] + (zap ? std::sin (t * 40 + (float) i) * 2 * wild : 0), 0 } }, line);
        if (zap) { Path tail; tail.startNewSubPath (-17, -21); tail.quadraticTo (-24, -23, -24 + std::sin (t * 20) * 1.5f, -33); g.setColour (line); g.strokePath (tail, PathStrokeType (2, PathStrokeType::curved, PathStrokeType::rounded)); }   // steht glatt nach oben, nie geknickt
        else L ({ { -17, -22 }, { -23, -17 }, { -22 + std::sin (t * (awake ? 4.0f : 1.0f)) * 2.5f, -11 } }, line);
        g.setColour (dark); g.fillRoundedRectangle (-17, -27 - breath, 34, 18 + breath, 8); g.setColour (line); g.drawRoundedRectangle (-17, -27 - breath, 34, 18 + breath, 8, 2); g.setColour (fill); g.fillEllipse (-11, -26, 10, 8); g.fillEllipse (1, -17.4f, 10, 6.8f);
        if (zap) for (int i = 0; i < 6; ++i) { const float x = -13 + (float) i * 5; L ({ { x, -29 }, { x + std::sin (t * 30 + (float) i * 2) * 2, -32 - 5 * wild } }, line, 1.4f); }   // Fell steht zu Berge
        const float hy = awake ? 0.0f : 7.0f; Graphics::ScopedSaveState head (g); g.addTransform (AffineTransform::rotation (moo ? -0.22f * wild * (0.6f + 0.4f * std::sin (t * 5)) : 0, 18, -26).translated (0, hy));
        L ({ { 17, -36 }, { 15, -42 } }, line); L ({ { 27, -36 }, { 30, -42 } }, line); g.setColour (dark); g.fillRoundedRectangle (14, -37, 17, 16, 5); g.setColour (line); g.drawRoundedRectangle (14, -37, 17, 16, 5, 2);
        if (type == mad::Ring) { const float sw = std::sin (t * (2 + 14 * wild)) * (1 + 4 * wild); g.setColour (awake ? pink : line); g.fillEllipse (13 + sw, -19, 8, 8); g.setColour (dark); g.fillEllipse (16 + sw, -14, 2.4f, 2.4f); }   // Glocke
        if (! awake) { L ({ { 17, -30 }, { 21, -30 } }, line, 1.6f); L ({ { 25, -30 }, { 29, -30 } }, line, 1.6f); return; }
        const float e = 2.3f + wild * 2.4f; for (int k = 0; k < 2; ++k)
        {
            const float cx = k ? 27.0f : 19.0f; g.setColour (Colours::white); g.fillEllipse (cx - e, -31 - e, 2 * e, 2 * e);
            if (wild < 0.25f) { g.setColour (dark); g.fillEllipse (cx - 0.6f, -32, 2.2f, 2.2f); }
            else { Path sp; for (int q = 0; q < 14; ++q) { const float n = (float) q * 0.75f + t * (k ? -8.0f : 8.0f), r = (float) q / 14 * e; const Point<float> z (cx + std::cos (n) * r, -31 + std::sin (n) * r); if (q) sp.lineTo (z); else sp.startNewSubPath (z); } g.setColour (pink); g.strokePath (sp, PathStrokeType (1.3f)); }
        }
        if (moo) { const float o = 2 + 3.5f * wild * (0.6f + 0.4f * std::sin (t * 5)); g.setColour (pink); g.fillEllipse (28 - o * 0.7f, -23 - o * 0.5f, 1.4f * o, 1.6f * o); g.setColour (line); g.drawEllipse (28 - o * 0.7f, -23 - o * 0.5f, 1.4f * o, 1.6f * o, 1.4f); }
        else if (wild > 0.6f) L ({ { 28, -23 }, { 31, -17 + std::sin (t * 11) * 2 } }, rose, 3);
    }
    void petCow (Graphics& g, Rectangle<float> cell, const mad::Pedal& p, float a, float t)
    {
        const float x = cell.getRight() - 35, ground = cell.getBottom() - 4; const bool awake = p.on; Graphics::ScopedSaveState save (g); g.reduceClipRegion (cell.toNearestInt());
        auto at = [&] (float dx, float alpha, float sx = 1, float sy = 1) { Graphics::ScopedSaveState k (g); g.addTransform (AffineTransform::scale (sx, sy).translated (x + dx, ground)); if (alpha < 1) g.beginTransparencyLayer (alpha); drawCow (g, p.type, awake, a, t); if (alpha < 1) g.endTransparencyLayer(); };
        if (! awake) { at (0, 1); for (int k = 0; k < 2; ++k) { const float age = std::fmod (t * 0.35f + (float) k * 0.5f, 1.0f); text (g, "z", x + 26 + age * 5, ground - 34 - age * 26, pale.withAlpha (1 - age), 15 + age * 5); } return; }
        switch (p.type)
        {
            case mad::Ring: { const float w = std::sin (t * (6 + 24 * a)) * 0.15f * a; at (0, 1, 1 + w, 1 - w); break; }
            case mad::Smear: for (int k = 5; k > 0; --k) at (-(float) k * 9 * a * (0.8f + 0.2f * std::sin (t * 3)), 0.17f); at (0, 1, 1 + 0.12f * a, 1); break;
            case mad::Crush: if (a < 0.04f) { at (0, 1); break; } { const float z = 1 + a * 4.2f; Image im (Image::ARGB, jmax (8, (int) (84 / z)), jmax (6, (int) (60 / z)), true); { Graphics q (im); q.addTransform (AffineTransform::translation (42, 56).scaled (1 / z)); drawCow (q, p.type, true, a, std::floor (t * 6) / 6); } g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.setOpacity (1); g.drawImage (im, Rectangle<float> (x - 42, ground - 56, 84, 60)); } break;
            case mad::Zap: for (int k = 2; k > 0; --k) if (a > 0.05f) at (-(float) k * (22 - 12 * p.character), 0.42f - (float) k * 0.13f); at (std::sin (t * 45) * 1.6f * a, 1);
                if (a > 0.05f)   // Funken als Sternchen und ein Bogen zwischen den Hoernern. Bewusst keine gezackten Blitze: zwei nebeneinander sehen aus wie Runen
                {
                    const float glow = 0.45f + 0.55f * a, wob = std::sin (t * 31) * 2.5f; Path arc; arc.startNewSubPath (x + 15, ground - 43); arc.quadraticTo (x + 22 + wob, ground - 53 - 4 * a + wob, x + 30, ground - 43); g.setColour (mint.withAlpha (0.25f * glow)); g.strokePath (arc, PathStrokeType (5)); g.setColour (mint.withAlpha (glow)); g.strokePath (arc, PathStrokeType (1.6f));
                    const Point<float> spots[] = { { -20, -40 }, { -6, -50 }, { 6, -42 }, { -28, -28 } };
                    for (int k = 0; k < 4; ++k) { const float age = std::fmod (t * 2.3f + (float) k * 0.29f, 1.0f), r = (2 + 4 * a) * std::sin (age * MathConstants<float>::pi); const auto q = spots[k].translated (x, ground - 3 * age); g.setColour (mint.withAlpha (glow)); g.drawLine (q.x - r, q.y, q.x + r, q.y, 1.4f); g.drawLine (q.x, q.y - r, q.x, q.y + r, 1.4f); g.fillEllipse (q.x - r * 0.35f, q.y - r * 0.35f, r * 0.7f, r * 0.7f); }
                } break;
            default: at (0, 1); break;
        }
        if (p.type == mad::Moo && a > 0.05f) { const String m = "M" + String::repeatedString ("O", 1 + roundToInt (a * 4)); const float w = widthOf (pixel (18), m) + 8, bx = cell.getRight() - w - 3; g.setColour (yellow); g.fillRect (bx, cell.getY() + 3, w, 16.0f); text (g, m, bx + 4, cell.getY() + 16, dark, 18); }
    }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; grab = -1; if (clickHq (p) || clickCows (p)) return; const int i = slotAt (p.x); if (p.x < left (i) || p.x > right (i)) return;
        if (p.y >= 120)
        {
            if (p.x > right (i) - 29) { proc.locked[i] = ! proc.locked[i]; proc.history.poke(); message (mad::kTypeNames[proc.typeOf (i)], proc.locked[i] ? "LOCKED" : "FREE"); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }
            else ed.menu->open (i, 40 + left (i), 130 + 153);
        }
        else if (p.y >= 34) { grab = i; setMouseCursor (MouseCursor::DraggingHandCursor); }
    }
    String hqHint() const override { return "WHOLE is the normal sound. CREAM is the finest and cleanest, and needs more CPU."; }
    String hintAt (Point<float> p) override
    {
        const int i = slotAt (p.x); if (p.y < 34 || p.x < left (i) || p.x > right (i)) return {}; if (p.y < 120) return "The sound after this pedal. Drag sideways to change the order.";
        return p.x > right (i) - 29 ? "Lock: RANDOM leaves this pedal alone." : typeHint (proc.typeOf (i)) + " Click to pick another effect.";
    }
    static String typeHint (int t) { static const char* const n[] = { "RING: metallic, bell-like tones.", "SMEAR: hits melt into a short, bubbling zap.", "CRUSH: grainy, broken digital sound.", "MOO: turns the sound into sung vowels.", "ZAP: a ringing, tuned echo, like a plucked wire." }; return n[jlimit (0, 4, t)]; }
    void mouseDrag (const MouseEvent& e) override { if (grab < 0 || browser) return; const int to = slotAt (e.position.x); if (to != grab) { proc.move (grab, to); grab = to; message (mad::kTypeNames[proc.typeOf (to)], "SLOT " + String (to + 1)); ed.redraw(); } }
    void mouseUp (const MouseEvent&) override { grab = -1; setMouseCursor (MouseCursor::PointingHandCursor); }
    MadEditor& ed; MadProcessor& proc; mad::Engine demo; double phase = 0; float time = 0, zoom[kSlots] { 1, 1, 1, 1, 1, 1 }; int quiet = 20, lastPos = 0, grab = -1; bool live = false;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
MadEditor::MadEditor (MadProcessor& p) : CowEditor (p, 868, "MAD-COW", "UDDER DESTRUCTION", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "MAD-COW"), madProc (p)
{
    setScreen (std::make_unique<Chain> (*this), 130);
    for (int i = 0; i < kSlots; ++i)
    {
        const float x = slotX (i); auto id = [i] (const char* w) { return [i, w] { return MadProcessor::slotId (w, i); }; }; const String n = "PEDAL " + String (i + 1) + " ";
        addKnob ({ [] { return String ("AMOUNT"); }, id ("amt"), x + 72, 408, 42, 470, 18, i, n + "AMOUNT", [] { return String ("How strong this effect is. MAD turns all six up together."); } });
        addKnob ({ [&p, i] { return String (mad::kCharNames[p.typeOf (i)]); }, id ("chr"), x + 46, 526, 29, 577, 20, 6 + i, n + "CHARACTER", [&p, i] { static const char* const t[] = { "Pitch of the ring: slow wobble to the left, bells to the right.", "Where it smears: low and boomy to the left, sharp to the right.", "How coarse: to the right fewer steps and more dirt.", "The vowel, from OO over AH to EE.", "The pitch it rings at, low to high." }; return String (t[jlimit (0, 4, p.typeOf (i))]); } });
        addPress (Rectangle<float> (x + 86, 510, 44, 44).toNearestInt(), "On", [this, i] { toggle (MadProcessor::slotId ("on", i), mad::kTypeNames[madProc.typeOf (i)]); }, "This pedal on or off.");
        addPress (Rectangle<float> (x + 6, 322, 100, 30).toNearestInt(), "Choose effect", [this, i, x] { menu->open (i, x - 2, 354); }, "Click to pick another effect.");   // auch das Schild auf der Platte klappt auf
    }
    auto add = [this] (const char* label, const char* id, float x, float r, float font, int target, const char* tip) { addKnob ({ [label] { return String (label); }, [id] { return String (id); }, x, 714, r, 776, font, target, label, [tip] { return String (tip); } }); };
    add ("MAD", "mad", 92, 40, 26, MadProcessor::kMad, "Turns all six pedals up or down together. All the way left they only tickle."); add ("DIRT", "dirt", 198, 32, 22, MadProcessor::kDirt, "Distortion after all the pedals. 0 is off.");
    add ("SUB KEEP", "sub", 496, 34, 22, MadProcessor::kSub, "Everything below this pitch stays clean, so the low end stays solid. All the way left is off."); add ("MIX", "mix", 616, 34, 22, MadProcessor::kMix, "Left only the clean sound, right only the destroyed one."); add ("OUT", "out", 736, 34, 22, MadProcessor::kOut, "How loud it comes out. In the middle nothing changes.");
    addPress ({ 306, 676, 76, 76 }, "Random", [this] { proc.randomise(); flash = 6; screen->browser = false; }, "Rolls new effects and settings. Locked pedals stay."); addPress ({ 826, 676, 76, 76 }, "On", [this] { toggle ("on", "MAD-COW"); }, "Effect on or off."); addPress ({ 122, 637, 104, 26 }, "Level", {}, "How much the sound is being changed right now."); finish();
    menu = std::make_unique<Menu> (*this); screen->getParentComponent()->addChildComponent (*menu); menu->setBounds (0, 0, W, H);
}
MadEditor::~MadEditor() = default;
int MadEditor::lights() const { int v = proc.value ("on") > 0.5f ? 1 : 0; for (int i = 0; i < kSlots; ++i) v = v * 10 + madProc.typeOf (i) * 2 + (proc.value (MadProcessor::slotId ("on", i)) > 0.5f ? 1 : 0); return v; }
String MadEditor::knobText (int i) const
{
    const auto s = madProc.settings(); auto pc = [] (float v) { return String (roundToInt (v * 100)) + "%"; }; auto hz = [] (double f) { return f < 1000 ? String (f, f < 20 ? 1 : 0) + " HZ" : String (f / 1000, 1) + " KHZ"; };
    if (i < 12) { const auto& p = s.pedal[i / 2]; if (i % 2 == 0) return pc (p.amount); switch (p.type) { case mad::Ring: return hz (mad::ringHz (p.character)); case mad::Smear: return hz (mad::smearHz (p.character)); case mad::Crush: return String (mad::crushBits (p.character), 1) + " BITS"; case mad::Moo: { const char* v[] = { "OO", "OH", "AH", "EH", "EE" }; return v[jlimit (0, 4, roundToInt (p.character * 4))]; } default: return hz (mad::zapHz (p.character)); } }
    switch (i - 12) { case 0: return pc (s.mad); case 1: return pc (s.dirt); case 2: return s.sub < 0.03f ? String ("OFF") : String (roundToInt (mad::subHz (s.sub))) + " HZ"; case 3: return pc (s.mix); default: return String ((s.out - 0.5f) * 24, 1) + " DB"; }
}
void MadEditor::paintPanel (Graphics& g)
{
    for (int i = 0; i < kSlots; ++i) { const float x = slotX (i); tag (g, mad::kTypeNames[madProc.typeOf (i)], x + 10, 325); if (proc.value (MadProcessor::slotId ("on", i)) > 0.5f) light (g, { x + 86, 510, 44, 44 }, 1, true, 9); handText (g, "ON", x + 108, 577, 20, 1, ink, 0.6f); light (g, { x + 99, 485, 18, 18 }, led[i], true, 8); }
    tag (g, "DRIVE", 34, 633); tag (g, "LUCK", 286, 633); tag (g, "OUTPUT", 426, 633);
    for (int i = 0; i < 4; ++i) light (g, { 125 + 26 * (float) i, 641, 18, 18 }, led[6 + i], true, 8); if (flash > 0) light (g, { 310, 680, 68, 68 }, 1, true, 12); if (proc.value ("on") > 0.5f) light (g, { 830, 680, 68, 68 }, 1, true, 12);
    handText (g, "RANDOM", 346, 776, 20, 1, ink); handText (g, "ON", 864, 776, 22, 1, ink);
}
void MadEditor::tickPanel()
{
    time += 1.0f / 30; const auto s = madProc.liveSettings(); const float l = madProc.engine.level.load(), want = s.on && l > 0.005f ? jlimit (0.0f, 1.0f, 0.15f + l * 1.3f) : 0; glow += (want - glow) * (want > glow ? 0.7f : 0.2f); bool a = false, b = false;
    for (int i = 0; i < 10; ++i) { const float v = i < 6 ? (s.on && s.pedal[i].on ? jlimit (0.0f, 1.0f, 0.3f + 0.35f * mad::strength (s.pedal[i].amount, s.mad) + 0.5f * glow) : 0) : jlimit (0.0f, 1.0f, glow * 4 - (float) (i - 6)); if (std::abs (v - led[i]) > 0.04f || (v == 0 && led[i] != 0)) { led[i] = v; (i < 6 ? a : b) = true; } }
    if (a) redraw ({ 24, 474, 912, 40 }); if (b) redraw ({ 110, 632, 130, 42 });
}
