#include "Editor.h"
using namespace cowui;
using namespace dub;

namespace
{
constexpr float pi = MathConstants<float>::pi; constexpr float laneX = 148, laneY = 682, laneW = 600, laneH = 56, stepW = laneW / kBar, hitsY = 747, hitsH = 95, rowH = 44, rowGap = 51;   // zwei Reihen: THIN, DARK
const Colour dim (0xff8f84c4), frame (0xff5a4f94), blue (0xff5b7dff), lilac (0xffff9cf0), thinPink (0xffff6bd6);
constexpr Point<float> hornsAt { 334, 498 };
Point<float> lamp (int i) { const float a = (float) i / 7 * 2.08f; return hornsAt + Point<float> (94 * std::sin (a), -94 * std::cos (a)); }
float unit (float v) { return jlimit (0.0f, 1.0f, v); }
void line (Graphics& g, const Path& p, float w, const AffineTransform& m = {}) { g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded), m); }
}

//==============================================================================
// Ein Klang verlaesst den Bullen und laeuft nach aussen, ein Umriss je Echo. Quer ziehen dreht HORNS, hoch und runter TIME
struct DubEditor::Stage : Screen
{
    Stage (DubEditor& e) : Screen (e.dub, 218), ed (e), proc (e.dub), en (e.dub.engine) { s = proc.settings(); horn = (float) horns (s); inside = proc.bull != 0 ? 1.0f : 0.0f; }
    Rectangle<float> chip() const { return { 6, (float) h - 31, 92, 27 }; }
    String tipMain (Point<float> p) override
    {
        if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (chip().contains (p)) return "Sends the bull away for a clean view: one bar per echo.";
        return p.y > 34 ? "Drag sideways to open HORNS, up and down for TIME. Let go and TIME springs back to the beat." : "";
    }
    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, 0.1, (ms - lastMs) / 1000); lastMs = ms; time += dt; s = proc.settings(); moves = en.moves.load(); beat = en.beatNow.load(); push = en.push.load(); key = en.key.load(); auto to = [dt] (float& a, float b, float speed) { a += (b - a) * (1 - std::exp (-dt * speed)); };
        to (horn, ed.hornShown, 30); to (toss, (moves & 1) || (s.hits && a0now() == 0 && push != 0) ? 1.0f : 0.0f, 18); to (cloth, moves & 2 ? 1.0f : 0.0f, 9); to (run, moves & 4 ? 1.0f : 0.0f, 12); to (inside, proc.bull != 0 ? 1.0f : 0.0f, 12); to (bend, jlimit (-1.6f, 1.4f, en.bend.load()), 25);
        const float drunk = s.v[Drunk], spaced = s.v[Spaced]; to (md[0], s.on ? drunk : 0.0f, 12); to (md[1], s.on ? jmax (s.v[Stoned], drunk * 0.5f) : 0.0f, 12); to (md[2], s.on ? spaced : 0.0f, 12); to (sway, s.on ? jmax (s.v[Tail], jmin (1.0f, spaced * 1.6f)) : 0.0f, 12);
    }
    float a0now() const { return (float) horns (s); }
    float past (double sec) const { const int n = (int) std::lround (sec * 100); return n >= Engine::histSize ? 0.0f : en.history[(size_t) ((en.histAt.load() - n) & (Engine::histSize - 1))].load (std::memory_order_relaxed); }
    // h: -1 die Hoerner haengen schwer herunter, 1 sie stehen duenn auf. Runder Kopf, Backen, grosse weiche Schnauze
    static void head (Path& p, float h, float jaw)
    {
        const float y1 = -52 - h * 8, ty = -62 - h * 42, tx = 112 - jmax (0.0f, h) * 34, dn = jmin (0.0f, h);
        for (float d : { -1.0f, 1.0f }) { p.startNewSubPath (d * 30, -42); p.cubicTo (d * 70, y1 + 18, d * (tx + 10), y1 + 26 - dn * 14, d * tx, ty); p.cubicTo (d * (tx - 6), y1 + 4 - dn * 10, d * 66, y1 - 8, d * 26, -60); }
        p.startNewSubPath (-28, -60); p.quadraticTo (0, -72, 28, -60); p.cubicTo (42, -50, 43, -22, 36, 2); p.cubicTo (50, 10, 52, 34 + jaw * 0.6f, 42, 48 + jaw); p.cubicTo (33, 62 + jaw, 16, 65 + jaw, 0, 65 + jaw); p.cubicTo (-16, 65 + jaw, -33, 62 + jaw, -42, 48 + jaw); p.cubicTo (-52, 34 + jaw * 0.6f, -50, 10, -36, 2); p.cubicTo (-43, -22, -42, -50, -28, -60); p.closeSubPath();
        for (float d : { -1.0f, 1.0f }) { p.startNewSubPath (d * 39, -36); p.cubicTo (d * 58, -52, d * 82, -42, d * 84, -22); p.cubicTo (d * 68, -10, d * 50, -14, d * 40, -22); }
    }
    void paintMain (Graphics& g) override
    {
        const float w = SW, cx = w / 2, cy = (float) h / 2 + 20, D = en.delay.load() / (float) (1 << en.stage.load()), fb = jlimit (0.2f, 0.97f, en.feedback.load()), in = en.inLevel.load(), tail = sway * std::sin (pi * beat);
        g.setColour (Colour (0x663b2f78)); for (float x = std::fmod (cx, 40.0f); x < w; x += 40) g.fillRect (x, 34.0f, 1.0f, (float) h - 64); for (float y = 50; y < (float) h - 30; y += 40) g.fillRect (3.0f, y, w - 6, 1.0f);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (3, 34, SW - 6, h - 62);
            if (md[2] > 0.02f) for (int i = 0; i < 50; ++i) { const int z = 1 + i % 3; g.setColour ((i % 6 ? Colour (0xffd9d0ff) : yellow).withAlpha (unit (md[2] * (0.35f + 0.4f * std::sin (time * 1.4f + (float) i))))); g.fillRect (std::fmod ((float) i * 97.3f + time * (float) z * 5, w), 36 + std::fmod ((float) i * 53.7f, (float) h - 70), (float) z, (float) z); }
            if (inside > 0.02f) bull (g, cx, cy, D, fb, in, tail); if (inside < 0.98f) bars (g, D, fb, in, tail);
        }
        header (g, 0, {}); for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, i ? proc.history.canRedo() : proc.history.canUndo()); if (over >= 0) text (g, over ? "REDO" : "UNDO", turnBox (0).getX() - 18, 28, (over ? proc.history.canRedo() : proc.history.canUndo()) ? mint : pale.withAlpha (0.45f), 24, 2);
        { const bool on = proc.bull != 0; g.setColour (on ? mint : frame); g.fillRect (12, h - 21, 28, 14); g.setColour (dark); g.fillRect (14, h - 19, 24, 10); g.setColour (on ? yellow : pale); g.fillRect (15 + 12 * inside, (float) h - 18, 10.0f, 8.0f); text (g, "BULL", 46, (float) h - 9, on ? mint : pale, 18); }
        text (g, ed.timeText(), w - 14, (float) h - 9, pale, 18, 2);
        // Unter dem Bullen: was man gerade dreht, sonst was gerade passiert, sonst wo HORNS steht
        const float base = (float) h - 9; if (Time::getMillisecondCounter() < msgUntil) { const auto f = pixel (22); const float a1 = widthOf (f, msgA), all = a1 + 10 + widthOf (f, msgB); text (g, msgA, cx - all / 2, base, rose, 22); text (g, msgB, cx - all / 2 + a1 + 10, base, mint, 22); }
        else if (const String m = moves & 4 ? "STAMPEDE X" + String (1 << en.stage.load()) : key < -0.02f || push < -0.05f ? "DARK" : key > 0.02f || push > 0.05f ? "THIN" : moves & 1 ? "THROW" : moves & 2 ? "OLE!" : ""; m.isNotEmpty()) text (g, m, cx, base, pink, 22, 1);
        else text (g, s.on ? "HORNS " + ed.hornText() : String ("BYPASS"), cx, base, pale, 20, 1);
    }
    void bull (Graphics& g, float cx, float cy, float D, float fb, float in, float tail) const
    {
        const float z0 = (float) h / 250 * 0.86f, gap = 0.3f * jlimit (0.22f, 2.0f, std::pow (D / 0.375f, 0.55f)), jaw = (s.on ? s.v[Moo] : 0) * en.mouth.load() * 18;
        for (int i = 9; i > 0; --i)
        {
            const float l = past (i * D) * std::pow (fb, (float) i - 1), a = unit ((std::abs (horn) > 0.04f ? 0.1f * std::pow (0.8f, (float) i) : 0.04f) + l * 2.0f) * inside; if (a < 0.02f) continue; const float z = z0 * (1 + (float) i * gap), dr = md[0] * std::sin (time * 2.1f + (float) i * 0.8f), n = (float) i;
            Path p; head (p, horn, jaw * 0.5f); g.setColour ((i % 2 ? mint : horn < 0 ? blue : lilac).withAlpha (a)); line (g, p, 1.3f + l * 4, AffineTransform::rotation (dr * 0.09f * jmin (n, 4.0f)).scaled (z).translated (cx + tail * n * 22 + dr * n * 5, cy + md[1] * n * n * 1.1f - n * 2));
        }
        const auto m = AffineTransform::rotation (toss * -0.3f + md[0] * 0.16f * std::sin (time * 1.7f)).scaled (z0 * (1 + bend * 0.28f), z0 * (1 - bend * 0.24f)).translated (cx + run * std::sin (time * 46) * 3 - cloth * 26, cy - toss * 14 + in * 3); const float al = inside * (1 - cloth * 0.65f), st = md[1], hap = toss > 0.3f || run > 0.3f ? 1.0f : 0.0f;
        Path p; head (p, horn, jaw); g.setColour (dark.withAlpha (inside)); g.fillPath (p, m); g.setColour (cream.withAlpha (al)); line (g, p, jlimit (2.4f, 5.4f, 4 - horn * 1.4f) * z0, m); auto ink = [&] (const Path& q, float t = 2.6f) { line (g, q, t * z0, m); }; auto oval = [&] (float x, float y, float rx, float ry, Colour c) { Path q; q.addEllipse (x - rx, y - ry, 2 * rx, 2 * ry); g.setColour (c); g.fillPath (q, m); };
        // Gesicht: Brauen hoch, grosse Augen mit Glanz, rosa Backen
        Path f; for (float d : { -1.0f, 1.0f }) { const float ex = d * 17, ey = -16 + md[0] * d * 3; f.startNewSubPath (d * 25, ey - 13 + st * 3); f.quadraticTo (ex, ey - 19 - hap * 3 + st * 5, d * 10, ey - 14 + st * 3); if (md[2] > 0.5f) { f.addEllipse (ex - 8.5f, ey - 8.5f, 17, 17); f.addEllipse (ex - 3.5f, ey - 3.5f, 7, 7); } f.addEllipse (d * 14 - 3.6f, 24.4f, 7.2f, 5.2f); }
        if (jaw > 5) f.addEllipse (-11, 44 + jaw * 0.05f, 22, jaw * 0.9f); else { f.startNewSubPath (-20, 42); f.quadraticTo (0, 57 + hap * 4, 20, 42); f.startNewSubPath (-24, 40); f.lineTo (-19, 43); f.startNewSubPath (24, 40); f.lineTo (19, 43); }
        f.startNewSubPath (-15, -64); f.quadraticTo (-17, -48, -8, -46); f.quadraticTo (-3, -50, -7, -54); f.startNewSubPath (-3, -67); f.quadraticTo (-3, -46, 6, -44); f.quadraticTo (11, -48, 7, -52); f.startNewSubPath (9, -66); f.quadraticTo (11, -55, 17, -54); ink (f);
        for (float d : { -1.0f, 1.0f }) { const float ex = d * 17, ey = -16 + md[0] * d * 3; if (md[2] <= 0.5f) { oval (ex, ey + st * 2, 7, 8.5f * (1 - st * 0.55f), cream.withAlpha (al)); oval (ex + sway * std::sin (pi * beat) * 2.5f, ey + 1 + st * 2.5f, 3.8f, 4.8f * (1 - st * 0.5f), dark.withAlpha (al)); oval (ex + 1.8f, ey - 2 + st * 3, 1.5f, 1.5f, Colours::white.withAlpha (al)); } oval (d * 30, 9, 7, 4.2f, rose.withAlpha (al * (0.45f + 0.35f * md[0]))); }
        if (const float sm = unit (in * (0.3f + (s.on ? s.v[Dirt] : 0) + toss)); sm > 0.08f) { Path d2; for (float d : { -1.0f, 1.0f }) for (int j = 0; j < 2; ++j) { const float k = (float) j; d2.startNewSubPath (d * (20 + k * 3), 36 + k * 7); d2.quadraticTo (d * (38 + k * 4), 34 + k * 9, d * (44 + sm * 22), 42 + k * 11); } g.setColour (pale.withAlpha (al * sm)); ink (d2, 2.4f); }
    }
    // Ohne Bullen: links der Eingang, dann ein Balken je Echo. Hoehe ist Pegel, seitlicher Versatz das Wandern
    void bars (Graphics& g, float D, float fb, float in, float tail) const
    {
        const float x0 = 50, st = ((float) SW - 100) / 10, mid = (float) h / 2 + 2, show = 1 - inside; g.setColour (violet.withAlpha (show)); for (float x = 20; x < SW - 20; x += 10) g.fillRect (x, mid - 0.7f, 4.0f, 1.5f);
        Path e; for (float d : { -1.0f, 1.0f }) for (int i = 0; i <= 40; ++i) { const float q = (float) i / 4, y = mid + d * 72 * std::pow (fb, q); if (i) e.lineTo (x0 + q * st, y); else e.startNewSubPath (x0, y); } g.setColour (frame.withAlpha (0.4f * show)); g.strokePath (e, PathStrokeType (1.5f));
        for (int i = 0; i <= 10; ++i) { const float l = s.on || i == 0 ? (i ? past (i * D) * std::pow (fb, (float) i - 1) : in * (1 - cloth)) : 0, ht = 4 + unit (l) * 66, wd = jlimit (4.0f, 14.0f, 9 - horn * 5), x = x0 + (float) i * st + md[0] * std::sin (time * 2.1f + (float) i) * 7, y = mid + tail * (float) i * 4; g.setColour ((i == 0 ? cream : i % 2 ? mint : horn < 0 ? blue : lilac).withAlpha (show * (i ? 0.35f + 0.65f * jmin (1.0f, l * 3) : 1.0f))); g.fillRoundedRectangle (x - wd / 2, y - ht - wd / 2, wd, 2 * ht + wd, wd / 2); }
    }
    // Rueckgaengig und wieder vor, fest ganz rechts oben, jeder Pfeil im eigenen Kaestchen (Tim, 30.12.2026)
    static Rectangle<float> turnBox (int i) { return { SW - 84 + 40 * (float) i, 7, 36, 24 }; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? pale : frame) : frame.withAlpha (0.35f)); g.fillRect (r); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : pale.withAlpha (0.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    int turnAt (Point<float> p) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    void mouseMove (const MouseEvent& e) override { const int now = turnAt (e.position); if (now != over) { over = now; repaint(); } } void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void clickMain (const MouseEvent& e) override
    {
        dragging = false; if (const int k = turnAt (e.position); k >= 0) { const auto what = k ? proc.history.redo() : proc.history.undo(); message (k ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); ed.redraw(); return; } if (chip().contains (e.position)) { ed.showBull (proc.bull == 0); return; } if (e.position.y < 36) return;
        dragging = true; a0 = proc.value ("horns"); b0 = proc.value ("time"); held[0] = proc.apvts.getParameter ("horns"); held[1] = proc.apvts.getParameter ("time"); for (auto* p : held) p->beginChangeGesture(); ed.hornHand (true); proc.grab.store (true);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging) return; const float dx = (float) e.getDistanceFromDragStartX(), dy = (float) e.getDistanceFromDragStartY(); float q = unit (a0 + dx / 600); if (std::abs (q - 0.5f) < 0.02f) q = 0.5f; auto set = [this] (RangedAudioParameter* p, float v) { if (! approximatelyEqual (p->getValue(), v)) { p->setValueNotifyingHost (v); proc.dirty = true; } }; set (held[0], q); set (held[1], unit (b0 - dy / 210));
        if (std::abs (dy) > std::abs (dx)) message ("TIME", ed.timeText()); else message ("HORNS", ed.hornText());
    }
    void mouseUp (const MouseEvent&) override { if (! dragging) return; dragging = false; for (auto* p : held) p->endChangeGesture(); proc.letGo(); }
    DubEditor& ed; DubProcessor& proc; Engine& en; Settings s; int moves = 0, over = -1; float horn = 0, toss = 0, run = 0, cloth = 0, inside = 1, bend = 0, sway = 0, push = 0, key = 0, md[3] {}, beat = 0, time = 0, a0 = 0, b0 = 0; double lastMs = Time::getMillisecondCounterHiRes(); bool dragging = false; RangedAudioParameter* held[2] {};
};

// Pegel des Echos neben dem Display, die Spitze bleibt kurz stehen
struct DubEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (Engine& e) : en (e) { setTooltip ("How loud the echo is, left and right."); }
    static constexpr int count = 21;
    void paint (Graphics& g) override
    {
        const float h = (float) getHeight(); g.setColour (dark); g.fillRect (3.0f, 3.0f, 34.0f, h - 6); for (int k = 0; k < 2; ++k) { const float x = k ? 22.0f : 6.0f; const int q = roundToInt (level[k] * count), top = roundToInt (peak[k]) - 1; for (int i = 0; i < count; ++i) { g.setColour ((i > count * 0.86f ? pink : i > count * 0.68f ? yellow : mint).withAlpha (i < q || i == top ? 1.0f : 0.16f)); g.fillRect (x, h - 36 - (float) i * 8, 12.0f, 5.5f); } text (g, k ? "R" : "L", x + 6, h - 11, pale, 16, 1); }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (3, y, 34, 1);
    }
    void tick() { for (int k = 0; k < 2; ++k) { level[k] = unit (std::pow ((k ? en.wetR : en.wetL).load(), 0.6f)); peak[k] = jmax (level[k] * count, peak[k] - 0.3f); } repaint(); }
    Engine& en; float level[2] {}, peak[2] {};
};
// Oben im Sequencer: die Laenge zum Ziehen und das Bild der Impulse, genau wie HORNS sich bewegt. Rosa duenn, blau dunkel
struct DubEditor::Lane : Component, SettableTooltipClient
{
    explicit Lane (DubEditor& e) : ed (e), proc (e.dub) { setTitle ("LENGTH"); setMouseCursor (MouseCursor::LeftRightResizeCursor); setTooltip ("What your hits do to HORNS. Drag the yellow end to make the loop shorter or longer, from 1 to 64 steps. 16 steps are one bar, odd numbers wander against the beat."); }
    static constexpr float top = 18; int from() const { return ed.page * kBar; } float endX() const { return (float) (proc.length() - from()) * stepW; }
    void paint (Graphics& g) override
    {
        const auto s = proc.settings(); const int len = lengthOf (s.v[Length]), first = from(), now = proc.engine.step.load(); const float w = laneW, m = top + (laneH - top) / 2, k = (laneH - top) / 2 - 3, end = jlimit (0.0f, w, (float) (len - first) * stepW), al = s.on && s.seq ? 1.0f : 0.4f; g.setColour (dark); g.fillRect (0.0f, 0.0f, w, laneH);
        for (int i = 1; i < kBar; ++i) { g.setColour (i % 4 ? Colour (0xff3b2f78).withAlpha (0.6f) : Colour (0xff6a58c8)); g.fillRect ((float) i * stepW, top, 1.0f, laneH - top); } g.setColour (Colour (0xff4a3d86)); g.fillRect (0.0f, m - 0.5f, w, 1.0f);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (0, top, end, laneH - top).toNearestInt()); bool any = false; for (int i = 0; i < len; ++i) any |= s.lane[(size_t) i] != 0;
            if (any)
            {
                // zwei Runden rechnen, damit der Anfang stimmt
                constexpr int N = 10; const double a = horns (s), sl = stepsOf (s.v[Decay]); double ht = 999, hv = 0; Path l, up, down; float last = 0;
                for (int n = 0; n < 2 * N * len; ++n)
                {
                    const int i = n / N % len; if (n % N == 0 && s.lane[(size_t) i] != 0) { hv = s.lane[(size_t) i]; ht = 0; } else ht += 1.0 / N; const double y = a + ((flat ((float) hv) ? a : hv) - a) * shape (ht, sl); if (n < N * len) continue;
                    const float x = (float) (n - N * len) / N * stepW - (float) first * stepW, v = (float) y * k; if (n == N * len) { l.startNewSubPath (x, m - v); up.startNewSubPath (x, m); down.startNewSubPath (x, m); } l.lineTo (x, m - v); up.lineTo (x, m - jmax (0.0f, v)); down.lineTo (x, m - jmin (0.0f, v)); last = x;
                }
                up.lineTo (last, m); down.lineTo (last, m); g.setColour (thinPink.withAlpha (0.55f * al)); g.fillPath (up); g.setColour (blue.withAlpha (0.6f * al)); g.fillPath (down); g.setColour (cream.withAlpha (al)); line (g, l, 1.8f);
            }
            else text (g, "HACK IN SOME HITS BELOW", end / 2, m + 5, pale.withAlpha (0.8f), 17, 1);
            if (now >= first && now < first + kBar) { g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect ((float) (now - first) * stepW, top, stepW, laneH - top); }
        }
        if (end < w) { g.setColour (dark.withAlpha (0.72f)); g.fillRect (end, top, w - end, laneH - top); Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (end, top, w - end, laneH - top).toNearestInt()); g.setColour (frame.withAlpha (0.5f)); for (float x = end + 6; x < w + 100; x += 9) g.drawLine (x, top, x - 20, laneH, 1); }
        // Laenge: heller Balken bis zum Ende, dort ein Griff. Geht es im naechsten Takt weiter, zeigt ein Pfeil hinaus
        const bool here = len - first <= kBar; g.setColour (plum.withAlpha (0.55f)); g.fillRect (0.0f, 0.0f, w, top - 2); g.setColour (purple.withAlpha (al)); g.fillRect (0.0f, 0.0f, end, top - 2); for (int b = 0; b < 4; ++b) if ((float) (b * 4) * stepW < end - 60) text (g, (len > kBar ? String (ed.page + 1) + "." : String()) + String (b + 1), (float) (b * 4) * stepW + 5, 13, pale, 15);
        const String t = ed.lengthText(); const float tw = widthOf (pixel (17), t);
        if (here) { const float x = jmin (end, w - 1); g.setColour (yellow); g.fillRect (x - 2, 0.0f, 2.0f, laneH); g.fillRoundedRectangle (x - 13, 0, 13, top - 2, 2); g.setColour (dark); for (float q : { 9.5f, 6.5f, 3.5f }) g.fillRect (x - q, 4.0f, 1.2f, top - 10); if (end + tw + 8 < w) text (g, t, x + 6, 13, yellow, 17); else text (g, t, x - 18, 13, yellow, 17, 2); }
        else text (g, t + " >", w - 6, 13, yellow, 17, 2);
        g.setColour (Colours::black.withAlpha (0.25f)); for (int y = 0; y < (int) laneH; y += 3) g.fillRect (0, y, (int) w, 1);
    }
    void setLength (int n) { n = jlimit (1, kSteps, n); auto* p = proc.apvts.getParameter ("length"); p->setValueNotifyingHost (lengthKnob (n)); proc.dirty = true; ed.page = jmin (ed.page, (n - 1) / kBar); if (n > (ed.page + 1) * kBar) ed.page = (n - 1) / kBar; ed.say ("LENGTH", ed.lengthText()); ed.redraw ({ 24, 634, 736, 242 }); }
    void mouseDown (const MouseEvent& e) override { proc.apvts.getParameter ("length")->beginChangeGesture(); if (proc.length() - from() > kBar || std::abs (e.position.x - endX()) > stepW) setLength (from() + jlimit (1, kBar, roundToInt (e.position.x / stepW))); start = proc.length(); }
    void mouseDrag (const MouseEvent& e) override { const int n = start + roundToInt ((float) e.getDistanceFromDragStartX() / stepW); if (n != proc.length()) setLength (n); }
    void mouseUp (const MouseEvent&) override { proc.apvts.getParameter ("length")->endChangeGesture(); ed.changed(); }
    DubEditor& ed; DubProcessor& proc; int start = 16;
};
// Die zwei Reihen zum Einhacken, THIN und DARK. Klick setzt und loescht, hoch und runter ist die Staerke, quer setzt oder loescht mehrere.
// Ein Schritt ist duenn oder dunkel, nie beides
struct DubEditor::Hits : Component, TooltipClient
{
    explicit Hits (DubEditor& e) : ed (e), proc (e.dub) { setTitle ("THIN and DARK hits"); setMouseCursor (MouseCursor::PointingHandCursor); }
    int from() const { return ed.page * kBar; } static int column (float x) { return jlimit (0, kBar - 1, (int) (x / stepW)); } static int rowAt (float y) { return y < (hitsH) / 2 ? 0 : 1; }
    String getTooltip() override { return String (rowAt ((float) getMouseXYRelative().y) ? "DARK: kicks HORNS to the dark side." : "THIN: kicks HORNS to the thin side.") + " Click for a hit, click again to remove it. Drag up or down for how hard, sideways for several. HORNS shut: a hit throws the sound into the echo. HORNS open: it tears at everything that rings."; }
    float get (int i, int r) const { const float v = proc.lane (i); return v == 0 || (v < 0) != (r == 1) ? 0.0f : std::abs (v); }
    void put (int i, int r, float v) { if (i >= proc.length()) return; if (v > 0) proc.setLane (i, r ? -v : v); else if (get (i, r) > 0) proc.setLane (i, 0); }
    void paint (Graphics& g) override
    {
        const int len = proc.length(), now = proc.engine.step.load(); const bool seq = proc.value ("seq") > 0.5f; g.setImageResamplingQuality (Graphics::highResamplingQuality);
        for (int r = 0; r < 2; ++r) for (int k = 0; k < kBar; ++k)
        {
            const int i = from() + k; const Rectangle<float> b ((float) k * stepW + 1.5f, (float) r * rowGap, 34.5f, rowH); Path c; c.addRoundedRectangle (b.reduced (0.5f), 4); if (i >= len) { g.setColour (Colour (0xffb5b4b2).withAlpha (0.6f)); g.fillPath (c); continue; }
            if (const float v = get (i, r); v > 0)
            {
                Graphics::ScopedSaveState save (g); g.reduceClipRegion (c); g.setColour (Colour (0xff5e1c14).withAlpha (seq ? 1.0f : 0.6f)); g.fillRect (b); const float y = b.getBottom() - b.getHeight() * jlimit (0.1f, 1.0f, v);
                { Graphics::ScopedSaveState low (g); g.reduceClipRegion (Rectangle<float> (b.getX(), y, b.getWidth(), b.getBottom() - y).getSmallestIntegerContainer()); g.setOpacity (seq ? 1.0f : 0.55f); g.drawImage (ed.pics.lit, Rectangle<float> (-laneX, -hitsY, (float) W, (float) ed.H)); } g.setColour (Colour (0xffffe9d2).withAlpha (seq ? 0.95f : 0.6f)); g.fillRect (b.getX(), y, b.getWidth(), 2.0f);
            }
            if (i == now) { g.setColour (Colours::white.withAlpha (0.9f)); g.drawRoundedRectangle (b.reduced (1.5f), 4, 2.2f); }
        }
    }
    void tell (int i) { const float v = get (i, row); ed.say ((row ? "DARK " : "THIN ") + String (i % kBar + 1), i >= proc.length() ? String ("PAST THE END") : v > 0 ? String (roundToInt (v * 100)) + "%" : String ("OFF")); repaint(); }
    void mouseDown (const MouseEvent& e) override { row = rowAt (e.position.y); last = first = from() + column (e.position.x); mode = Still; was = get (first, row); if (was <= 0) put (first, row, 0.8f); if (was <= 0 && first < proc.length() && proc.value ("seq") < 0.5f) proc.setParam ("seq", 1); tell (first); }
    void mouseDrag (const MouseEvent& e) override
    {
        const int i = from() + column (e.position.x); const float up = -(float) e.getDistanceFromDragStartY(); if (first >= proc.length()) return; if (mode == Still) { if (i != first) mode = Across; else if (std::abs (up) > 4) mode = Hard; else return; }
        if (mode == Hard) { put (first, row, jlimit (0.1f, 1.0f, std::round (((was > 0 ? was : 0.8f) + up / 90) * 20) / 20)); tell (first); return; }
        if (was > 0) put (first, row, 0); for (int a = jmin (i, last); a <= jmax (i, last); ++a) put (a, row, was > 0 ? 0.0f : 0.8f); last = i; tell (i);
    }
    void mouseUp (const MouseEvent&) override { if (mode == Still && was > 0) { put (first, row, 0); tell (first); } ed.changed(); }
    enum Mode { Still, Hard, Across }; DubEditor& ed; DubProcessor& proc; int row = 0, first = 0, last = 0; Mode mode = Still; float was = 0;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
DubEditor::DubEditor (DubProcessor& p) : CowEditor (p, 925, "DUB-BULL", "CHARGE A-A-AND REPEAT", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "DUB-BULL"), dub (p)
{
    if (dub.bull < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); dub.bull = a.getUserSettings()->getIntValue ("bull", 1) ? 1 : 0; } hornShown = (float) horns (dub.settings());
    setScreen (std::make_unique<Stage> (*this), 130); digits = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); auto place = [this] (Component& c, Rectangle<int> r) { content().addAndMakeVisible (c); c.setBounds (r); }; auto at = [] (float x, float y, float wd, float ht) { return Rectangle<float> (wd, ht).withCentre ({ x, y }).toNearestInt(); };
    meter = std::make_unique<Meter> (dub.engine); place (*meter, { 880, 130, 40, 218 });
    auto knob = [this] (int k, float x, float y, float r, float labelY, float font, const char* tip) -> KnobSpec& { const String id = DubProcessor::knobId (k), l = DubProcessor::own()[k]; addKnob ({ [l] { return l; }, [id] { return id; }, x, y, r, labelY, font, k, l, tip }); return specs.back(); };
    { auto& t = knob (Swing, 130, 506, 64, 592, 22, "Grab it and swing: the echo pitches up and down like tape. Let go and it springs onto the next note value."); t.snap = 12; t.travel = 230; t.grab = [this] (bool on) { if (on) dub.grab.store (true); else dub.letGo(); }; }
    knob (Rep, 538, 506, 64, 592, 22, "How long every echo rings on, no matter if HORNS or a hit sent it. Fully right it never stops.");
    { auto& h = knob (Horns, hornsAt.x, hornsAt.y, 72, 592, 22, "In the middle the echo is shut and only your hits get through. Left opens it dark and heavy, right thin and hissy. What you just played comes along. Double-click shuts it again."); h.travel = 250; h.detent = 0.02f; h.grab = [this] (bool on) { hornHand (on); }; }
    knob (Dirt, 724, 436, 28, 477, 22, "Every repeat comes back dirtier. 0 is clean."); knob (Moo, 864, 436, 28, 477, 22, "Sends the echoes through a cow throat. The mouth opens once per echo. 0 is off."); knob (Drunk, 724, 542, 28, 583, 22, "It staggers: the echo wobbles, sags and drags behind. 0 is sober."); knob (Spaced, 864, 542, 28, 583, 20, "The echo smears into a cloud and wanders left and right. 0 is off.");
    knob (Mix, 805, 796, 19, 830, 18, "Left: only your sound. Middle: both in full. Right: only the echo, the one for a return track. Presets leave it alone."); knob (Level, 859, 796, 19, 830, 18, "How loud the echo is. Your dry sound stays as it is. Presets leave it alone.");
    { auto& d = knob (Decay, 83, 722, 14, 0, 0, "How long a hit takes to fall back. Left: a short stab. Right: a long, slow sweep."); d.label = nullptr; d.wide = 92; }
    lane = std::make_unique<Lane> (*this); place (*lane, { (int) laneX, (int) laneY, (int) laneW, (int) laneH }); hits = std::make_unique<Hits> (*this); place (*hits, { (int) laneX, (int) hitsY, (int) laneW, (int) hitsH });
    addPress (at (374, 657, 66, 26), "SEQ", [this] { toggle ("seq", "SEQ"); }, "Runs the hits while your song plays.");
    for (int i = 0; i < 4; ++i) addPress (at (488.0f + 30 * (float) i, 657, 28, 28), "BAR " + String (i + 1), [this, i] { showBar (i); }, i == 0 ? String ("Shows the first bar.") : "Shows bar " + String (i + 1) + ". Not there yet? Then it is added as a copy of the last one. Drag the yellow end to make it shorter.");
    addPress (at (676, 657, 90, 26), "CLEAR", [this] { dub.clearSteps(); changed(); say ("HITS", "ALL GONE"); lane->repaint(); hits->repaint(); }, "Takes out all hits. The length stays.");
    addPress (at (858, 682, 124, 46), "RANDOM", [this] { dub.randomise(); page = 0; flash = 7; screen->browser = false; }, "Rolls a new bull, hits included. MIX and LEVEL stay."); addPress (at (909, 801, 40, 56), "ON", [this] { toggle ("on", "DUB-BULL"); }, "Effect on or off.");
    finish(); updates.attach (content(), *badge, screen->getBoundsInParent().reduced (3), pixelFace(), "dub-bull", "DUB-BULL", JucePlugin_VersionString);
    hood.attach (content(), *badge, pixelFace(), "DUB-BULL", JucePlugin_VersionString, dub.hood, [this] (const String& a, const String& b) { say (a, b); dub.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
DubEditor::~DubEditor() { stopTimer(); dub.grab.store (false); dub.hand.store (false); }
void DubEditor::showBull (bool on) { dub.bull = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("bull", dub.bull); a.saveIfNeeded(); say ("BULL", on ? "IS BACK" : "OUT TO GRAZE"); }
// Die Hand an HORNS geht den Hits vor. In Projekten bis 1.1 war das Echo auch in der Mitte offen, wer HORNS anfasst, bekommt das neue Verhalten
void DubEditor::hornHand (bool on) { dub.hand.store (on); if (on && dub.value ("hits") < 0.5f) dub.setParam ("hits", 1); }
String DubEditor::hornText() const { return dub.value ("hits") < 0.5f && horns (dub.settings()) == 0 ? String ("NEUTRAL") : dub.apvts.getParameter ("horns")->getCurrentValueAsText().toUpperCase(); }
void DubEditor::showBar (int b) { const bool fresh = b >= bars(); if (fresh) { dub.addBar (b); changed(); } page = b; say (fresh ? "NEW BAR" : "BAR", fresh ? lengthText() : String (b + 1) + " OF " + String (bars())); redraw(); }
String DubEditor::lengthText() const { const int n = dub.length(); return n % kBar == 0 ? String (n / kBar) + (n == kBar ? " BAR" : " BARS") : String (n) + (n == 1 ? " STEP" : " STEPS"); }
String DubEditor::timeText() const { const auto s = dub.settings(); const String ms = String (roundToInt (secondsOf (s, dub.tempo()) * 1000)) + " MS"; return (s.free || s.grab ? "~" : "") + String (kNotes[noteIndex (s)].name) + "  " + ms; }
float DubEditor::knobStep (int i) const { return specs[(size_t) i].target == Swing ? 1.0f / 12 : 0.01f; }
String DubEditor::knobText (int i) const
{
    const int k = specs[(size_t) i].target; const float v = dub.value (DubProcessor::knobId (k)); switch (k)
    {
        case Swing: return timeText(); case Horns: return hornText(); case Rep: return v > 0.94f ? String ("ENDLESS") : String (roundToInt (v * 100)) + "%";
        case Decay: { const double n = stepsOf (v); return String (n, n < 10 ? 1 : 0) + (std::abs (n - 1) < 0.05 ? " STEP" : " STEPS"); } case Mix: return v < 0.01f ? String ("DRY ONLY") : v > 0.99f ? String ("ECHO ONLY") : std::abs (v - 0.5f) < 0.01f ? String ("BOTH FULL") : String (roundToInt (v * 100)) + "%"; default: return v < 0.01f ? String ("OFF") : String (roundToInt (v * 100)) + "%";
    }
}
int DubEditor::lights() const
{
    const auto s = dub.settings(); int64 k = roundToInt (horns (s) * 7); auto add = [&k] (int v) { k = k * 1000003 + v; }; add (roundToInt (dub.value ("time") * 12)); add (roundToInt (dub.value ("rep") * 12)); add (dub.length()); add (page); add (s.seq * 4 + s.hits * 2 + s.on); return (int) ((k ^ (k >> 32)) & 0x3fffffff);
}
void DubEditor::paintPanel (Graphics& g)
{
    struct Sign { const char* text; float x, y; }; for (auto& t : { Sign { "ECHO", 34, 373 }, { "MOOD", 662, 373 }, { "HORNS SEQUENCER", 34, 639 }, { "LUCK", 778, 639 }, { "OUT", 778, 737 } }) tag (g, t.text, t.x, t.y); const auto s = dub.settings(); const int note = roundToInt (dub.value ("time") * 12), rep = roundToInt (dub.value ("rep") * 12);
    for (int which : { note, rep + 100 }) for (int i = 0; i < 13; ++i) { const bool right = which >= 100; const float a = ((float) i / 6 - 1) * 2.36f; const Point<float> c ((right ? 538.0f : 130.0f) + 75 * std::sin (a), 506 - 75 * std::cos (a)); g.setColour (Colours::white.withAlpha (0.6f)); g.fillEllipse (Rectangle<float> (7, 7).withCentre (c.translated (0, 1))); if (i == which % 100) { g.setColour (Colour (0x44ff3219)); g.fillEllipse (Rectangle<float> (14, 14).withCentre (c)); g.setColour (Colour (0xffe02a14)); } else g.setColour (Colour (0xff3a383d)); g.fillEllipse (Rectangle<float> (7, 7).withCentre (c)); }
    // Lampen um HORNS zeigen, wo er wirklich steht, auch wenn ein Hit ihn anstoesst
    const float a = hornShown * 7, level = s.on ? (float) glow / 12 : 0; const bool mid = std::abs (hornShown) < 0.04f; for (int i = -7; i <= 7; ++i) { const bool on = i == 0 ? s.on : ! mid && (i > 0) == (a > 0) && std::abs ((float) i) <= std::abs (a) + 0.4f; if (on) light (g, Rectangle<float> (18, 18).withCentre (lamp (i)), i == 0 && mid ? 0.9f : level, true, 3); }
    handText (g, "DARK", hornsAt.x - 80, 590, 17, 1, ink, 0.5f); handText (g, "THIN", hornsAt.x + 80, 590, 17, 1, ink, 0.5f);
    auto mini = [&] (float x, float y, bool on) { if (on) light (g, Rectangle<float> (25, 25).withCentre ({ x, y }), 1, true, 4); }; mini (388, 657, s.seq); mini (488 + 30 * (float) page, 657, true); if (digits) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (474, 645, 118, 24); digits->draw (g, 1.0f); }   // Ziffern noch einmal ueber das Licht
    for (int i = bars(); i < 4; ++i) { g.setColour (Colour (0xff17161a).withAlpha (0.6f)); g.fillEllipse (Rectangle<float> (17, 17).withCentre ({ 488 + 30 * (float) i, 657 })); }   // diesen Takt gibt es noch nicht
    handText (g, "SEQ", 368, 657, 22, 2, ink); handText (g, "BARS", 468, 657, 22, 2, ink); handText (g, "CLEAR", 688, 657, 22, 2, ink); handText (g, "DECAY", 38, 697, 20, 0, ink, 0.55f); handText (g, "THIN", 38, 769, 20, 0, ink, 0.55f); handText (g, "DARK", 38, 820, 20, 0, ink, 0.55f);
    if (flash > 0) light (g, Rectangle<float> (34, 34).withCentre ({ 898, 682 }), 1, true, 7); if (s.on) light (g, Rectangle<float> (25, 25).withCentre ({ 909, 796 }), 1, true, 6); handText (g, "RANDOM", 864, 687, 20, 2, ink, 0.55f); handText (g, "ON", 909, 830, 18, 1, ink, 0.5f);
}
void DubEditor::tickPanel()
{
    if (lane == nullptr) return; auto& e = dub.engine; page = jlimit (0, (dub.length() - 1) / kBar, page); hornShown += (e.hornsNow.load() - hornShown) * 0.7f; if (std::abs (e.hornsNow.load() - hornShown) < 0.004f) hornShown = e.hornsNow.load();
    meter->tick(); lane->repaint(); hits->repaint(); const int g = roundToInt (12 * jlimit (0.75f, 1.0f, 0.75f + (e.wetL.load() + e.wetR.load()) * 0.9f)), r = roundToInt (hornShown * 7) * 2 + (std::abs (hornShown) < 0.04f ? 1 : 0); if (g != glow || r != ring) { glow = g; ring = r; redraw ({ 224, 388, 220, 176 }); }
}
