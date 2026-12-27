#include "Editor.h"
using namespace cowui; using mad::kSlots;
namespace { float slotX (int i) { return 24 + 153.6f * (float) i; } }

struct MadEditor::Chain : Screen
{
    Chain (MadEditor& e) : Screen (e.madProc, 160), ed (e), proc (e.madProc) { demo.prepare (48000); }
    static float left (int i) { return jmax (10.0f, slotX (i) + 32 - 68); } static float right (int i) { return jmin (870.0f, slotX (i) + 32 + 68); }
    static int slotAt (float x) { return jlimit (0, 5, (int) ((x + 16) / 153.6f)); }

    void tick() override
    {
        time += 1.0f / 30; const int now = proc.engine.tapPos.load(); float top = 0; for (int i = 1; i < 2048; i += 5) top = jmax (top, std::abs (proc.engine.tap[0].get (now - i))); quiet = now == lastPos || top < 0.004f ? jmin (quiet + 1, 20) : 0; lastPos = now; live = quiet < 8; if (live) return;
        auto s = proc.liveSettings(); s.on = true;   // Stille: Testton durch denselben Klangkern
        for (int at = 0; at < 1600; at += 32) { float l[32], r[32]; for (int i = 0; i < 32; ++i) { phase += 110.0 / 48000; if (phase > 1) phase -= 1; const double p = phase * MathConstants<double>::twoPi; l[i] = r[i] = (float) (0.4 * std::sin (p) + 0.16 * std::sin (2 * p + 0.6) + 0.08 * std::sin (5 * p)); } demo.process (l, r, 32, s); }
    }
    void paintMain (Graphics& g) override
    {
        const auto s = proc.liveSettings(); header (g, 862, live ? "IN  > > >  OUT" : "TEST TONE  > > >"); const auto& e = live ? proc.engine : demo; const int window = 1100, reach = 1600, end = e.tapPos.load() - 8; int start = end - window; { float before = 0, smooth = 0, best = 0; int cand = start; for (int i = 0; i < reach; ++i) { const int at = end - window - reach + i; smooth += (e.tap[0].get (at) - smooth) * 0.1f; if (smooth > 0 && before <= 0) cand = at; if (smooth > best * 1.02f) { best = smooth; start = cand; } before = smooth; } }
        for (int i = 0; i < kSlots; ++i)
        {
            const float x0 = left (i), x1 = right (i), w = x1 - x0; const auto& p = s.pedal[i]; const bool held = grab == i; g.setColour (held ? Colour (0xff2b1f5c) : Colour (0xff120e30)); g.fillRect (x0, 36.0f, w, 82.0f); g.setColour (Colour (0xff3b2f78)); g.drawLine (x0, 77.5f, x1, 77.5f); if (held) { g.setColour (yellow); g.drawRect (x0, 36.0f, w, 82.0f, 2.0f); }
            const auto& t = e.tap[i + 1]; float peak = 0.05f; for (int k = 0; k < window; k += 2) peak = jmax (peak, std::abs (t.get (start + k))); zoom[i] += (0.9f / peak - zoom[i]) * (0.9f / peak < zoom[i] ? 0.6f : 0.25f);
            Path q; const int n = (int) w; for (int k = 0; k <= n; ++k) { const int a = start + k * window / n, b = start + (k + 1) * window / n; float v = 0; for (int z = a; z < b; ++z) if (std::abs (t.get (z)) > std::abs (v)) v = t.get (z); const float y = 77 - jlimit (-1.0f, 1.0f, v * zoom[i]) * 38; if (k) q.lineTo (x0 + (float) k, y); else q.startNewSubPath (x0, y); }
            { Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (x0, 36, w, 82).toNearestInt()); if (p.on) { g.setColour (teal.withAlpha (0.2f)); g.strokePath (q, PathStrokeType (6, PathStrokeType::curved)); g.setColour (mint); g.strokePath (q, PathStrokeType (2, PathStrokeType::curved)); } else { const float d[] = { 4, 4 }; Path dashed; PathStrokeType (1.4f).createDashedStroke (dashed, q, d, 2); g.setColour (Colour (0xff6a58c4)); g.fillPath (dashed); } }
            g.setColour (p.on ? pink : plum); g.fillRect (x0, 122.0f, w - 31, 29.0f); text (g, mad::kTypeNames[p.type], x0 + (w - 31) / 2, 144, p.on ? dark : Colour (0xffd9d0ff), 23, 1);
            const bool lk = proc.locked[i]; const float kx = x1 - 27; g.setColour (lk ? yellow : night); g.fillRect (kx, 122.0f, 27.0f, 29.0f); g.setColour (lk ? dark : pale); g.fillRect (kx + 7, 136.0f, 13.0f, 9.0f); Path bow; bow.startNewSubPath (kx + 9.5f, 137); bow.lineTo (kx + 9.5f, 134); bow.addCentredArc (kx + 13.5f, 134, 4, 4, 0, -MathConstants<float>::halfPi, lk ? MathConstants<float>::halfPi : 0.7f); if (lk) bow.lineTo (kx + 17.5f, 137); g.strokePath (bow, PathStrokeType (2));
        }
        cow (g, s);
    }
    // Die Kuh laeuft durch die Kette und wird von jedem Pedal verformt
    void drawCow (Graphics& g, float w, float t)
    {
        auto L = [&] (std::initializer_list<Point<float>> p, Colour c = yellow, float s = 2) { Path q; bool first = true; for (auto& a : p) { if (first) q.startNewSubPath (a); else q.lineTo (a); first = false; } g.setColour (c); g.strokePath (q, PathStrokeType (s, PathStrokeType::curved, PathStrokeType::rounded)); };
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (std::sin (t * 13) * 0.1f * w).translated (0, -std::abs (std::sin (t * 9)) * 2));
        int i = 0; for (float k : { -12.0f, -7.0f, 7.0f, 12.0f }) L ({ { k, -10 }, { k + std::sin (t * 9 + (float) i++ * 1.6f) * 4, 0 } }); L ({ { -17, -22 }, { -23, -17 }, { -22 + std::sin (t * 8) * 3, -11 } });
        g.setColour (dark); g.fillRoundedRectangle (-17, -27, 34, 18, 8); g.setColour (yellow); g.drawRoundedRectangle (-17, -27, 34, 18, 8, 2); g.fillEllipse (-11, -26, 10, 8); g.fillEllipse (1, -17.4f, 10, 6.8f); L ({ { 17, -36 }, { 15, -42 } }); L ({ { 27, -36 }, { 30, -42 } }); g.setColour (dark); g.fillRoundedRectangle (14, -37, 17, 16, 5); g.setColour (yellow); g.drawRoundedRectangle (14, -37, 17, 16, 5, 2);
        const float e = 2.6f + w * 2.4f; for (int k = 0; k < 2; ++k) { const float cx = k ? 27.0f : 19.0f; g.setColour (Colours::white); g.fillEllipse (cx - e, -31 - e, 2 * e, 2 * e); Path sp; for (int q = 0; q < 14; ++q) { const float a = (float) q * 0.75f + t * (k ? -8.0f : 8.0f), r = (float) q / 14 * e; const Point<float> z (cx + std::cos (a) * r, -31 + std::sin (a) * r); if (q) sp.lineTo (z); else sp.startNewSubPath (z); } g.setColour (pink); g.strokePath (sp, PathStrokeType (1.3f)); }
        if (w > 0.45f) L ({ { 28, -23 }, { 31, -17 + std::sin (t * 11) * 2 } }, rose, 3);
    }
    void cow (Graphics& g, const mad::Settings& s)
    {
        const float x = std::fmod (time * 62, 960.0f) - 40; const auto& p = s.pedal[slotAt (x)]; const float a = p.on ? mad::strength (p.amount, s.mad) : 0, w = jlimit (0.0f, 1.0f, s.mad * 0.6f + a * 0.6f);
        Graphics::ScopedSaveState save (g); g.reduceClipRegion (6, 34, 868, 84);
        auto at = [&] (float dx, float alpha, float sx = 1, float sy = 1) { Graphics::ScopedSaveState k (g); g.addTransform (AffineTransform::scale (sx, sy).translated (x + dx, 116)); if (alpha < 1) g.beginTransparencyLayer (alpha); drawCow (g, w, time); if (alpha < 1) g.endTransparencyLayer(); };
        if (p.on && p.type == mad::Smear) for (int k = 4; k > 0; --k) at (-(float) k * 8 * a, 0.18f); if (p.on && p.type == mad::Zap) for (int k = 3; k > 0; --k) at (-(float) k * 24 * (1.1f - p.character), 0.4f - (float) k * 0.09f);
        if (p.on && p.type == mad::Crush && a > 0.02f) { const float z = 1 + a * 4; Image im (Image::ARGB, jmax (8, (int) (84 / z)), jmax (6, (int) (54 / z)), true); { Graphics q (im); q.addTransform (AffineTransform::translation (42, 50).scaled (1 / z)); drawCow (q, w, time); } g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.drawImage (im, Rectangle<float> (x - 42, 66, 84, 54)); }
        else if (p.on && p.type == mad::Ring) at (0, 1, 1 + std::sin (time * 24) * 0.3f * a, 1 - std::sin (time * 24) * 0.3f * a); else at (0, 1);
        if (p.on && p.type == mad::Moo) { const String t = "M" + String::repeatedString ("O", 2 + roundToInt (a * 5)); const float tw = widthOf (pixel (22), t), bx = x > 730 ? x - 34 - tw : x + 38; g.setColour (yellow); g.fillRect (bx, 74.0f, tw + 10, 20.0f); text (g, t, bx + 5, 90, dark, 22); }
    }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; const int i = slotAt (p.x); grab = -1; if (p.x < left (i) || p.x > right (i)) return;
        if (p.y >= 120)
        {
            if (p.x > right (i) - 29) { proc.locked[i] = ! proc.locked[i]; message (mad::kTypeNames[proc.typeOf (i)], proc.locked[i] ? "LOCKED" : "FREE"); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }
            else { const int t = (proc.typeOf (i) + (e.mods.isShiftDown() ? 4 : 1)) % 5; proc.setParam (MadProcessor::slotId ("type", i), (float) t); proc.dirty = true; message ("SLOT " + String (i + 1), mad::kTypeNames[t]); }
        }
        else if (p.y >= 34) { grab = i; setMouseCursor (MouseCursor::DraggingHandCursor); }
    }
    void mouseDrag (const MouseEvent& e) override { if (grab < 0 || browser) return; const int to = slotAt (e.position.x); if (to != grab) { proc.move (grab, to); grab = to; message (mad::kTypeNames[proc.typeOf (to)], "SLOT " + String (to + 1)); ed.redraw(); } }
    void mouseUp (const MouseEvent&) override { grab = -1; setMouseCursor (MouseCursor::PointingHandCursor); }
    MadEditor& ed; MadProcessor& proc; mad::Engine demo; double phase = 0; float time = 0, zoom[kSlots] { 1, 1, 1, 1, 1, 1 }; int quiet = 20, lastPos = 0, grab = -1; bool live = false;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
MadEditor::MadEditor (MadProcessor& p) : CowEditor (p, 772, "MAD-COW", "UDDER DESTRUCTION", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "MAD-COW"), madProc (p)
{
    setScreen (std::make_unique<Chain> (*this), 130);
    for (int i = 0; i < kSlots; ++i)
    {
        const float x = slotX (i); auto id = [i] (const char* w) { return [i, w] { return MadProcessor::slotId (w, i); }; }; const String n = "PEDAL " + String (i + 1) + " ";
        addKnob ({ [] { return String ("AMOUNT"); }, id ("amt"), x + 72, 398, 42, 453, 18, i, n + "AMOUNT" }); addKnob ({ [&p, i] { return String (mad::kCharNames[p.typeOf (i)]); }, id ("chr"), x + 44, 505, 29, 550, 20, 6 + i, n + "CHARACTER" });
        addPress (Rectangle<float> (x + 86, 490, 44, 44).toNearestInt(), "On", [this, i] { toggle (MadProcessor::slotId ("on", i), mad::kTypeNames[madProc.typeOf (i)]); });
    }
    auto add = [this] (const char* label, const char* id, float x, float r, float font, int target) { addKnob ({ [label] { return String (label); }, [id] { return String (id); }, x, 630, r, 682, font, target, label }); };
    add ("MAD", "mad", 112, 36, 28, MadProcessor::kMad); add ("DIRT", "dirt", 226, 29, 20, MadProcessor::kDirt); add ("SUB KEEP", "sub", 332, 29, 20, -1); add ("MIX", "mix", 438, 29, 20, MadProcessor::kMix); add ("OUT", "out", 544, 29, 20, MadProcessor::kOut);
    addPress ({ 728, 598, 68, 68 }, "Random", [this] { proc.randomise(); flash = 6; screen->browser = false; }); addPress ({ 834, 598, 68, 68 }, "On", [this] { toggle ("on", "MAD-COW"); }); finish();
}
int MadEditor::lights() const { int v = proc.value ("on") > 0.5f ? 1 : 0; for (int i = 0; i < kSlots; ++i) v = v * 10 + madProc.typeOf (i) * 2 + (proc.value (MadProcessor::slotId ("on", i)) > 0.5f ? 1 : 0); return v; }
String MadEditor::knobText (int i) const
{
    const auto s = madProc.settings(); auto pc = [] (float v) { return String (roundToInt (v * 100)) + "%"; }; auto hz = [] (double f) { return f < 1000 ? String (f, f < 20 ? 1 : 0) + " HZ" : String (f / 1000, 1) + " KHZ"; };
    if (i < 12) { const auto& p = s.pedal[i / 2]; if (i % 2 == 0) return pc (p.amount); switch (p.type) { case mad::Ring: return hz (mad::ringHz (p.character)); case mad::Smear: return hz (mad::smearHz (p.character)); case mad::Crush: return String (mad::crushBits (p.character), 1) + " BITS"; case mad::Moo: { const char* v[] = { "OO", "OH", "AH", "EH", "EE" }; return v[jlimit (0, 4, roundToInt (p.character * 4))]; } default: return hz (mad::zapHz (p.character)); } }
    switch (i - 12) { case 0: return pc (s.mad); case 1: return pc (s.dirt); case 2: return s.sub < 0.03f ? String ("OFF") : String (roundToInt (mad::subHz (s.sub))) + " HZ"; case 3: return pc (s.mix); default: return String ((s.out - 0.5f) * 24, 1) + " DB"; }
}
void MadEditor::paintPanel (Graphics& g)
{
    for (int i = 0; i < kSlots; ++i) { const float x = slotX (i); handText (g, mad::kTypeNames[madProc.typeOf (i)], x + 72, 338, 24, 1, ink, 0.7f); if (proc.value (MadProcessor::slotId ("on", i)) > 0.5f) light (g, { x + 86, 490, 44, 44 }, 1, true, 9); handText (g, "ON", x + 108, 550, 20, 1, ink, 0.6f); light (g, { x + 99, 465, 18, 18 }, led[i], true, 8); }
    for (int i = 0; i < 4; ++i) light (g, { 615 + 24 * (float) i, 623, 18, 18 }, led[6 + i], true, 8); if (flash > 0) light (g, { 732, 602, 60, 60 }, 1, true, 12); if (proc.value ("on") > 0.5f) light (g, { 838, 602, 60, 60 }, 1, true, 12);
    handText (g, "RANDOM", 762, 684, 22, 1, ink); handText (g, "ON", 868, 684, 22, 1, ink);
}
void MadEditor::tickPanel()
{
    time += 1.0f / 30; const auto s = madProc.liveSettings(); const float l = madProc.engine.level.load(), want = s.on && l > 0.005f ? jlimit (0.0f, 1.0f, 0.15f + l * 1.3f) : 0; glow += (want - glow) * (want > glow ? 0.7f : 0.2f); bool a = false, b = false;
    for (int i = 0; i < 10; ++i) { const float v = i < 6 ? (s.on && s.pedal[i].on ? jlimit (0.0f, 1.0f, 0.3f + 0.35f * mad::strength (s.pedal[i].amount, s.mad) + 0.5f * glow) : 0) : jlimit (0.0f, 1.0f, glow * 4 - (float) (i - 6)); if (std::abs (v - led[i]) > 0.04f || (v == 0 && led[i] != 0)) { led[i] = v; (i < 6 ? a : b) = true; } }
    if (a) redraw ({ 24, 454, 912, 40 }); if (b) redraw ({ 600, 610, 120, 44 });
}
