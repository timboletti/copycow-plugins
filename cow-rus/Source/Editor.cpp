#include "Editor.h"
using namespace cowui;

//==============================================================================
// Die Kuh ist so lang, wie der Klang breit ist. DEPTH laeuft als Welle durch sie, TWINS stellt zwei verschobene Kuehe dazu
struct RusEditor::Stage : Screen
{
    explicit Stage (RusEditor& e) : Screen (e.rusProc, 250), ed (e), proc (e.rusProc) { Random r (7); for (auto& m : moths) for (auto& v : m) v = r.nextFloat(); }
    using Wave = std::function<float (float)>;
    static constexpr float z = 0.72f, ground = 222;
    static Rectangle<float> safeBox() { return { 718, 11, 52, 23 }; }
    static Rectangle<float> boingBox() { return { 312, 225, 86, 21 }; }

    void tick() override
    {
        const float dt = 1.0f / 30; time += dt; const auto s = proc.liveSettings(); auto& e = proc.engine; const auto R = std::memory_order_relaxed; const bool both = s.one && s.two;
        const int now = e.tapPos.load (R); float top = 0; for (int i = 1; i < 2048; i += 7) top = jmax (top, std::abs (e.outL.get (now - i)), std::abs (e.outR.get (now - i))); running = now != last; quiet = ! running || top < 0.002f ? jmin (quiet + 1, 30) : 0; last = now; live = quiet < 10;
        phase += dt * 6.2832f * (float) ((both ? 2.4 : s.two ? 0.863 : 0.513) * rus::rateOf (s.rate)); if (running && ! both) phase = e.wave.load (R);   // beide zusammen waere als Bild zu hektisch
        auto go = [] (float& v, float w, float k) { v += (w - v) * k; }; const float hit = running ? e.hitNow.load (R) : 0, brake = running ? e.brake.load (R) : 1; if (running) bounce = e.spring.load (R); else go (bounce, s.boing ? 0.0f : 1.0f, 0.3f); go (tuck, hit, hit > tuck ? 0.8f : 0.3f);
        go (length, s.mono ? 0 : jmin (1.15f, s.width * brake * jmax (0.0f, bounce)), s.boing || std::abs (bounce - 1) > 0.01f ? 0.85f : 0.28f); go (front, s.mono ? 1 : 0, 0.3f); go (amp, s.one || s.two ? (both ? 7.0f : 34.0f) * s.sway * jmin (1.0f, s.mix * 1.7f) : 0, 0.2f); go (waves, both ? 0.045f : s.two ? 0.0205f : 0.0112f, 0.2f);
        go (twin, s.twins ? jlimit (0.0f, 0.95f, 0.25f + s.mix * 1.1f) : 0, 0.25f); go (apart, 12 + s.delay * 62, 0.25f); go (lift, 5 + s.detune * 44, 0.25f); go (tipsy, s.drunk, 0.2f); go (dust, s.dust, 0.3f); go (tilt, s.drunk * (running ? e.tipsyL.load (R) * 0.3f + std::sin (time * 0.8f) * 0.13f : std::sin (time * 0.8f) * 0.2f), 0.2f);
    }
    static Path sample (float h, const Wave& y)   // Rumpf
    {
        const float r = jmin (h, 62.0f); const int n = 48; Path p; auto pt = [&] (int i, float s) { const float x = -h + 2 * h * (0.5f - 0.5f * std::cos (MathConstants<float>::pi * (float) i / n)), d = h - std::abs (x), f = d < r ? std::sqrt (jmax (0.0f, 1 - square (1 - d / r))) : 1; return Point<float> (x, 146 + s * 66 * f + y (x)); };
        p.startNewSubPath (pt (0, -1)); for (int i = 1; i <= n; ++i) p.lineTo (pt (i, -1)); for (int i = n; i >= 0; --i) p.lineTo (pt (i, 1)); p.closeSubPath(); return p;
    }
    static void shape (Graphics& g, const Path& p, Colour fill, Colour line, float w) { g.setColour (fill); g.fillPath (p); g.setColour (line); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    static void dot (Graphics& g, float x, float y, float a, float b, Colour c) { g.setColour (c); g.fillEllipse (x - a, y - b, 2 * a, 2 * b); }

    void paintHead (Graphics& g, Colour fill, Colour line, float w, bool face, bool blink)
    {
        { Path p; p.startNewSubPath (262, 141); p.quadraticTo (236, 152, 201, 153); p.quadraticTo (204, 164, 236, 166); p.quadraticTo (272, 164, 284, 140); p.closeSubPath(); shape (g, p, fill, line, w); }
        { Path p; p.startNewSubPath (286, 78); p.cubicTo (264, 66, 240, 72, 228, 88); p.lineTo (192, 116); p.cubicTo (176, 128, 178, 150, 196, 153); p.lineTo (242, 151); p.cubicTo (272, 150, 292, 132, 296, 110); p.closeSubPath(); shape (g, p, fill, line, w); }
        { Path p; p.startNewSubPath (258, 72); p.quadraticTo (246, 56, 252, 44); p.quadraticTo (262, 58, 272, 71); shape (g, p, fill, line, w); }
        { Path p; p.startNewSubPath (280, 80); p.quadraticTo (306, 62, 322, 72); p.quadraticTo (312, 92, 287, 92); shape (g, p, fill, line, w); }
        if (! face) return;
        if (blink) { g.setColour (yellow); g.fillRect (240.0f, 101.0f, 15.0f, 2.5f); } else { dot (g, 247, 102, 8, 8, yellow); const float a = tipsy > 0.03f ? 0.35f + tipsy * 0.65f : 0; dot (g, 247 + std::cos (time * 1.6f) * 4 * a - 2 * (1 - a), 102 + std::sin (time * 1.6f) * 4 * a, 2.8f, 2.8f, dark); }
        dot (g, 190, 131, 3, 4.5f, rose);
    }
    void paintCow (Graphics& g, float h, const Wave& y, Colour line, bool main, bool blink, float w)
    {
        const Colour fill = main ? Colour (0xff0c1430) : Colours::transparentBlack; const float legs[] = { h > 80 ? -h + 46 : -h * 0.55f, h > 80 ? -h + 84 : -h * 0.15f, h > 80 ? h - 84 : h * 0.2f, h > 80 ? h - 44 : h * 0.6f }, sw = std::sin (time * 1.1f) * 7, ty = y (h);
        { Path p; p.startNewSubPath (h - 8, 108 + ty); p.cubicTo (h + 24, 102 + ty, h + 22 + sw * 0.4f, 146, h + 18 + sw, 190); g.setColour (line); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); Path t; t.startNewSubPath (-3, -3); t.quadraticTo (-10, 14, 0, 26); t.quadraticTo (10, 14, 3, -3); t.closeSubPath(); t.applyTransform (AffineTransform::rotation (-sw * 0.03f).translated (h + 18 + sw, 190)); shape (g, t, fill, line, w); }
        for (float x : legs) { const float q = 196 + y (x); Path p; p.startNewSubPath (x - 11, q); p.lineTo (x - 7, 262); p.lineTo (x + 9, 262); p.lineTo (x + 13, q); shape (g, p, fill, line, w); if (main) { g.setColour (proc.value ("sub") < 0.02f ? line : yellow); g.fillRect (x - 6, 254.0f, 14.0f, 7.0f); } }
        if (main && h > 110) { const float x = h - 130, u = y (x); Path p; p.startNewSubPath (x - 26, 204 + u); p.quadraticTo (x - 26, 238 + u, x, 238 + u); p.quadraticTo (x + 26, 238 + u, x + 26, 204 + u); shape (g, p, Colour (0xff3a1838), rose, w); for (float o : { -9.0f, 9.0f }) g.drawLine (x + o, 236 + u, x + o, 244 + u, w); }
        const float hy = y (-h); { Path p; p.startNewSubPath (276, 78); p.quadraticTo (304, 88, 350, 92); p.lineTo (334, 172); p.quadraticTo (296, 166, 268, 146); p.applyTransform (AffineTransform::translation (-h - 318, hy)); shape (g, p, fill, line, w); }
        const Path b = sample (h, y); g.setColour (fill); g.fillPath (b);
        if (main) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (b); const float m[5][4] = { { -0.72f, -34, 34, 26 }, { -0.3f, 22, 48, 28 }, { 0.12f, -30, 58, 30 }, { 0.5f, 26, 44, 26 }, { 0.86f, -18, 36, 40 } }, k = jlimit (0.35f, 1.7f, h / 190); for (auto& q : m) dot (g, q[0] * h, 146 + q[1] + y (q[0] * h), q[2] * k, q[3], violet.withAlpha (0.28f)); }
        g.setColour (line); g.strokePath (b, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (tilt, 290, 116).translated (-h - 318, hy)); paintHead (g, fill, line, w, main, blink);
    }
    void paintFront (Graphics& g, bool blink)
    {
        const Colour fill (0xff0c1430); const float w = 3.4f; for (float x : { -30.0f, 16.0f }) { Path p; p.startNewSubPath (x - 4, 190); p.lineTo (x, 262); p.lineTo (x + 16, 262); p.lineTo (x + 19, 190); shape (g, p, fill, mint, w); g.fillRect (x + 1, 254.0f, 14.0f, 7.0f); }
        { Path p; p.addEllipse (-50, 86, 100, 128); shape (g, p, fill, mint, w); }
        for (float s : { -1.0f, 1.0f }) { Path e; e.startNewSubPath (s * 26, 62); e.quadraticTo (s * 66, 44, s * 78, 66); e.quadraticTo (s * 58, 88, s * 28, 80); shape (g, e, fill, mint, w); Path h; h.startNewSubPath (s * 12, 50); h.quadraticTo (s * 34, 38, s * 30, 18); h.quadraticTo (s * 44, 40, s * 27, 60); shape (g, h, fill, mint, w); }
        { Path p; p.startNewSubPath (-28, 54); p.quadraticTo (0, 42, 28, 54); p.cubicTo (36, 84, 26, 104, 25, 124); p.lineTo (-25, 124); p.cubicTo (-26, 104, -36, 84, -28, 54); p.closeSubPath(); shape (g, p, fill, mint, w); }
        { Path p; p.addEllipse (-34, 110, 68, 40); shape (g, p, Colour (0xff3a1838), rose, w); } for (float x : { -12.0f, 12.0f }) dot (g, x, 126, 4, 5.5f, rose);
        for (float x : { -15.0f, 15.0f }) if (blink) { g.setColour (yellow); g.fillRect (x - 7, 82.0f, 14.0f, 2.5f); } else { dot (g, x, 83, 7.5f, 7.5f, yellow); dot (g, x, 84, 2.8f, 2.8f, dark); }
    }
    void paintMain (Graphics& g) override
    {
        const auto s = proc.liveSettings(); g.setColour (Colour (0xff3b2f78).withAlpha (0.45f)); for (int x = 35; x < 700; x += 40) g.fillRect ((float) x, 38.0f, 1.0f, 184.0f); for (int y = 62; y < 222; y += 40) g.fillRect (10.0f, (float) y, 690.0f, 1.0f);
        const bool blink = std::fmod (time, 4.7f) < 0.13f; const float dash[] = { 6, 5 }; const float h = jmap (length, 46.0f, 250.0f) / z, cx = 355 + 37 * jmin (1.0f, length * 2);
        {
            Graphics::ScopedSaveState clip (g); g.reduceClipRegion (3, 3, 701, 244); g.setColour (violet); g.drawDashedLine ({ 10, ground, 700, ground }, dash, 2, 1.5f); text (g, "L", 14, 215, violet, 30); text (g, "R", 696, 215, violet, 30, 2);
            const Wave y = [this] (float x) { return amp * (1 - tuck) * std::sin (phase - x * waves); };
            Graphics::ScopedSaveState place (g); g.addTransform (AffineTransform::scale (z).translated (cx, ground - 262 * z));
            if (front < 0.8f)
            {
                if (twin > 0.02f) for (int k = 0; k < 2; ++k)   // PUNCH holt die Zwillinge beim Anschlag kurz heran
                {
                    const float d = (k ? 1.25f : -1.0f) * apart * (1 - tuck) + (running ? (k ? proc.engine.tipsyR : proc.engine.tipsyL).load() * 14 : 0); Graphics::ScopedSaveState one (g); g.reduceClipRegion (-900, -400, 1800, 662); g.addTransform (AffineTransform::translation (d, (k ? 1.0f : -1.0f) * lift * (1 - tuck))); paintCow (g, h, y, (k ? Colour (0xff5a9bff) : rose).withAlpha (twin * (1 - front)), false, false, 2.6f);
                }
                paintCow (g, h, y, mint, true, blink, 3.4f);
            }
            else paintFront (g, blink);
        }
        if (s.mono) { const String t ("MONO? NO WAY!"); const float w = widthOf (pixel (28), t) + 22; Path p; p.addRectangle (440.0f, 66.0f, w, 34.0f); p.addTriangle (446, 96, 424, 116, 464, 98); g.setColour (yellow); g.fillPath (p); text (g, t, 451, 91, dark, 28); }
        for (int i = 0, n = roundToInt (dust * 26); i < n; ++i) { auto& m = moths[(size_t) i]; const float q = std::fmod (m[2] + time * (0.03f + m[1] * 0.04f), 1.0f), w = 2.0f + (float) (i % 3); g.setColour (Colour (0xffd9d0ff).withAlpha (std::sin (q * 3.14f) * 0.9f * (1 - front))); g.fillRect (cx + (m[0] - 0.5f) * 2 * h * z + std::sin (time + (float) i) * 7, jmap (q, 86.0f, 40.0f) + m[1] * 14, w, w); }

        // Stereobild
        g.setColour (Colour (0xff120e30)); g.fillRect (710, 3, 167, 244); const float X = 793, Y = 98, R = 62; Path frame; frame.addPolygon ({ X, Y }, 4, R, 0); frame.startNewSubPath (X, Y - R); frame.lineTo (X, Y + R); frame.startNewSubPath (X - R, Y); frame.lineTo (X + R, Y); g.setColour (Colour (0xff3b2f78)); g.strokePath (frame, PathStrokeType (1.2f)); text (g, "L", X - R + 6, Y - R * 0.55f, pale, 18, 1); text (g, "R", X + R - 6, Y - R * 0.55f, pale, 18, 1);
        auto& e = proc.engine; if (live) { const int now = e.tapPos.load() - 4; Path pts; for (int i = 0; i < 320; ++i) { const float a = e.outL.get (now - i * 4), b = e.outR.get (now - i * 4); float x = (b - a) * R * 1.1f, y = (a + b) * R * 0.7f; const float q = std::abs (x) + std::abs (y); if (q > R) { x *= R / q; y *= R / q; } pts.addRectangle (X + x - 0.9f, Y - y - 0.9f, 1.8f, 1.8f); } g.setColour (mint.withAlpha (0.75f)); g.fillPath (pts); } else { g.setColour (mint); g.fillRect (X - 1.5f, Y - 1.5f, 3.0f, 3.0f); }
        const float k = e.together.load(); const Colour c = ! live ? pale : k > 0.5f ? mint : k > 0 ? yellow : pink; text (g, "IN MONO", 720, 192, rose, 20); text (g, ! live ? "---" : k > 0.5f ? "SOLID" : k > 0 ? "FINE" : "THIN", 866, 192, c, 20, 2);
        g.setColour (Colour (0xff1f1848)); g.fillRect (720, 201, 146, 12); g.setColour (Colour (0xff3b2f78)); g.fillRect (792.0f, 198.0f, 1.5f, 18.0f); if (live) { g.setColour (c); g.fillRect (jlimit (722.0f, 864.0f, 793 + k * 73) - 3, 198.0f, 6.0f, 18.0f); } text (g, "-1", 720, 235, pale, 18); text (g, "0", 793, 235, pale, 18, 1); text (g, "+1", 866, 235, pale, 18, 2);
        const bool braking = s.safe && running && e.brake.load() < 0.93f; g.setColour (s.safe ? (braking ? yellow : pink) : night); g.fillRect (safeBox()); g.setColour (s.safe ? (braking ? yellow : pink) : violet); g.drawRect (safeBox(), 1.0f); text (g, "SAFE", safeBox().getCentreX(), 29, s.safe ? dark : mint, 21, 1); paintHq (g);

        { const auto b = boingBox(); g.setColour (s.boing ? pink : night); g.fillRect (b); g.setColour (s.boing ? pink : violet); g.drawRect (b, 1.0f); text (g, s.boing ? "LET GO" : "BOING", b.getCentreX(), 242, s.boing ? dark : mint, 21, 1); }
        header (g, 700, {}); const double f = rus::subHz (s.sub); text (g, f > 0 ? "MONO BELOW " + String (roundToInt (f)) + " HZ" : String ("MONO SUB OFF"), 14, 242, yellow, 19);
        StringArray m; if (s.one) m.add ("I"); if (s.two) m.add ("II"); if (s.twins) m.add ("TWINS"); text (g, ! s.on ? String ("BYPASS") : m.isEmpty() ? String ("PRESS I, II OR TWINS") : m.joinIntoString (" + "), 700, 242, pale, 19, 2);
    }
    void clickMain (const MouseEvent& e) override
    {
        held = false; if (boingBox().expanded (4).contains (e.position)) { boing = true; proc.setParam ("boing", 1); message ("BOING", "HOLD IT"); return; } if (clickHq (e.position)) return; if (safeBox().expanded (6).contains (e.position)) { ed.toggle ("safe", "SAFE"); return; }
        if (e.position.x < 706 && e.position.y > 36) { held = true; side = e.position.x < 355 ? -1.0f : 1.0f; auto* p = proc.apvts.getParameter ("width"); start = p->getValue(); p->beginChangeGesture(); }
    }
    void mouseDrag (const MouseEvent& e) override { if (! held || browser) return; auto* p = proc.apvts.getParameter ("width"); p->setValueNotifyingHost (jlimit (0.0f, 1.0f, start + (float) e.getDistanceFromDragStartX() * side / 260)); proc.dirty = true; message ("WIDTH", String (roundToInt (p->getValue() * 200)) + "%"); }
    void mouseUp (const MouseEvent&) override { if (boing) { boing = false; proc.setParam ("boing", 0); message ("BOING", "BOING BOING"); } if (held) proc.apvts.getParameter ("width")->endChangeGesture(); held = false; }
    RusEditor& ed; RusProcessor& proc; float moths[26][3] {}; float time = 0, phase = 0, length = 0.5f, front = 0, amp = 0, waves = 0.0112f, twin = 0, apart = 30, lift = 20, tipsy = 0, tilt = 0, dust = 0, tuck = 0, start = 0, side = 1; int last = 0, quiet = 30; bool live = false, running = false, held = false, boing = false; float bounce = 1;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
RusEditor::RusEditor (RusProcessor& p) : CowEditor (p, 730, "COW-RUS", "SAY NO TO MONO", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "COW-RUS"), rusProc (p)
{
    setScreen (std::make_unique<Stage> (*this), 130);
    auto add = [this] (int i, float x, float y, float r, float ly, float font) { const String id (RusProcessor::ids[i]), label = RusProcessor::own()[i]; addKnob ({ [label] { return label; }, [id] { return id; }, x, y, r, ly, font, i, label }); };
    for (int i = 0; i < 4; ++i) add (i, 112 + 134 * (float) i, 488, 54, 561, 28); for (int i = 0; i < 6; ++i) add (4 + i, 90 + 96 * (float) i, 606, 29, 652, 21);
    addPress ({ 604, 460, 72, 72 }, "I, slow chorus", [this] { mode ("one", "I", "SLOW WAVE"); }); addPress ({ 709, 460, 72, 72 }, "II, faster chorus", [this] { mode ("two", "II", "QUICK WAVE"); }); addPress ({ 814, 460, 72, 72 }, "Twins, one up and one down", [this] { mode ("twins", "TWINS", "ONE UP ONE DOWN"); });
    addPress ({ 612, 578, 56, 56 }, "Listen in mono", [this] { const bool on = proc.value ("mono") > 0.5f; proc.setParam ("mono", on ? 0.0f : 1.0f); say ("MONO CHECK", on ? "OFF" : "ON"); }); addPress ({ 717, 578, 56, 56 }, "Random", [this] { proc.randomise(); flash = 6; screen->browser = false; }); addPress ({ 822, 578, 56, 56 }, "On", [this] { toggle ("on", "COW-RUS"); });
    finish();
    updates.attach (content(), *badge, screen->getBounds().reduced (3), pixelFace(), "cow-rus", "COW-RUS", JucePlugin_VersionString);
}
void RusEditor::mode (const char* id, const char* name, const char* what) { const bool on = proc.value (id) < 0.5f; proc.setParam (id, on ? 1.0f : 0.0f); proc.dirty = true; say (name, ! on ? "OFF" : String (id) != "twins" && proc.value ("one") > 0.5f && proc.value ("two") > 0.5f ? "FAST SHIVER" : what); }
int RusEditor::lights() const { int v = 0, k = 0; for (auto* id : { "one", "two", "twins", "mono", "on" }) v |= (proc.value (id) > 0.5f ? 1 : 0) << k++; return v; }
String RusEditor::knobText (int i) const
{
    const float v = proc.value (RusProcessor::ids[i]); const String pc = String (roundToInt (v * 100)) + "%";
    // Ohne passenden roten Knopf tut der Regler nichts, dann das sagen statt eines Werts
    if ((i == RusProcessor::Detune || i == RusProcessor::Delay) && proc.value ("twins") < 0.5f) return "NEEDS TWINS";
    if ((i == RusProcessor::Sway || i == RusProcessor::Rate) && proc.value ("one") < 0.5f && proc.value ("two") < 0.5f) return "NEEDS I OR II";
    switch (i)
    {
        case RusProcessor::Width: return String (roundToInt (v * 200)) + "%"; case RusProcessor::Detune: return "+-" + String (rus::centsOf (v), 1) + " CENT"; case RusProcessor::Rate: return "X" + String (rus::rateOf (v), 2); case RusProcessor::Delay: return String (rus::delayMs (v), 1) + " MS";
        case RusProcessor::Sub: return v < 0.02f ? String ("OFF") : String (roundToInt (rus::subHz (v))) + " HZ"; case RusProcessor::Drunk: case RusProcessor::Dust: case RusProcessor::Punch: return v < 0.005f ? String ("OFF") : pc; default: return pc;
    }
}
void RusEditor::paintPanel (Graphics& g)
{
    for (int i = 0; i < 8; ++i) light (g, { 630 + 30 * (float) i, 427, 20, 20 }, led[i], true, 7);
    const char* big[] = { "one", "two", "twins" }, *names[] = { "I", "II", "TWINS" }; for (int i = 0; i < 3; ++i) { const float x = 640 + 105 * (float) i; if (proc.value (big[i]) > 0.5f) light (g, { x - 34, 462, 68, 68 }, 1, true, 12); handText (g, names[i], x, 561, 28, 1, ink); }
    if (proc.value ("mono") > 0.5f) light (g, { 616, 582, 48, 48 }, 1, true, 10); if (flash > 0) light (g, { 721, 582, 48, 48 }, 1, true, 10); if (proc.value ("on") > 0.5f) light (g, { 826, 582, 48, 48 }, 1, true, 10);
    handText (g, "MONO", 640, 652, 21, 1, ink); handText (g, "RANDOM", 745, 652, 21, 1, ink); handText (g, "ON", 850, 652, 21, 1, ink);
}
void RusEditor::tickPanel()
{
    const bool on = proc.value ("on") > 0.5f && proc.value ("mono") < 0.5f; const float want = on ? jlimit (0.0f, 1.0f, rusProc.engine.spread.load() * 1.25f) : 0; glow += (want - glow) * 0.25f;
    bool changed = false; for (int i = 0; i < 8; ++i) { const float v = jlimit (0.0f, 1.0f, glow * 8 - (float) i); if (std::abs (v - led[i]) > 0.03f || (v == 0 && led[i] != 0)) { led[i] = v; changed = true; } } if (changed) redraw ({ 615, 415, 250, 44 });
}
