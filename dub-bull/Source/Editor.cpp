#include "Editor.h"
using namespace cowui;
using namespace dub;

namespace
{
constexpr float pi = MathConstants<float>::pi; constexpr float laneX = 148, laneY = 700, laneW = 600, laneH = 106, stepW = laneW / kBar, padsY = 817, padsH = 34;
const Colour dim (0xff8f84c4), frame (0xff5a4f94), blue (0xff5b7dff), lilac (0xffff9cf0), thinPink (0xffff6bd6);
constexpr Point<float> hornsAt { 520, 480 };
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
        return p.y > 34 ? "Drag sideways for HORNS, up and down for TIME. Let go and TIME springs back to the beat." : "";
    }
    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, 0.1, (ms - lastMs) / 1000); lastMs = ms; time += dt; s = proc.settings(); moves = en.moves.load(); beat = en.beatNow.load(); push = en.push.load(); key = en.key.load(); auto to = [dt] (float& a, float b, float speed) { a += (b - a) * (1 - std::exp (-dt * speed)); };
        to (horn, ed.hornShown, 30); to (toss, (moves & 1) || (s.hits && push != 0) ? 1.0f : 0.0f, 18); to (cloth, moves & 2 ? 1.0f : 0.0f, 9); to (run, moves & 4 ? 1.0f : 0.0f, 12); to (inside, proc.bull != 0 ? 1.0f : 0.0f, 12); to (bend, jlimit (-1.6f, 1.4f, en.bend.load()), 25);
        const float drunk = s.v[Drunk], spaced = s.v[Spaced]; to (md[0], s.on ? drunk : 0.0f, 12); to (md[1], s.on ? jmax (s.v[Stoned], drunk * 0.5f) : 0.0f, 12); to (md[2], s.on ? spaced : 0.0f, 12); to (sway, s.on ? jmax (s.v[Tail], jmin (1.0f, spaced * 1.6f)) : 0.0f, 12);
    }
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
        const float a = (float) horns (s); header (g, 0, {}); for (int i = 0; i < 2; ++i) turnBack (g, turnX + 26 * (float) i, i == 1, i ? proc.history.canRedo() : proc.history.canUndo()); if (over >= 0) text (g, over ? "REDO" : "UNDO", turnX - 20, 28, (over ? proc.history.canRedo() : proc.history.canUndo()) ? mint : pale.withAlpha (0.45f), 24, 2);
        { const bool on = proc.bull != 0; g.setColour (on ? mint : frame); g.fillRect (12, h - 21, 28, 14); g.setColour (dark); g.fillRect (14, h - 19, 24, 10); g.setColour (on ? yellow : pale); g.fillRect (15 + 12 * inside, (float) h - 18, 10.0f, 8.0f); text (g, "BULL", 46, (float) h - 9, on ? mint : pale, 18); }
        text (g, ed.timeText(), w - 14, (float) h - 9, pale, 18, 2);
        // Unter dem Bullen: was man gerade dreht, sonst was gerade passiert, sonst wo HORNS steht
        const float base = (float) h - 9; if (Time::getMillisecondCounter() < msgUntil) { const auto f = pixel (22); const float a1 = widthOf (f, msgA), all = a1 + 10 + widthOf (f, msgB); text (g, msgA, cx - all / 2, base, rose, 22); text (g, msgB, cx - all / 2 + a1 + 10, base, mint, 22); }
        else if (const String m = moves & 4 ? "STAMPEDE X" + String (1 << en.stage.load()) : key < -0.02f || push < -0.05f ? "DARK" : key > 0.02f || push > 0.05f ? "THIN" : moves & 1 ? "THROW" : moves & 2 ? "OLE!" : ""; m.isNotEmpty()) text (g, m, cx, base, pink, 22, 1);
        else text (g, s.on ? "HORNS " + (a == 0 ? String ("NEUTRAL") : (a < 0 ? "DARK " : "THIN ") + String (roundToInt (std::abs (a) * 100))) : String ("BYPASS"), cx, base, pale, 20, 1);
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
    // Rueckgaengig und wieder vor, fest ganz rechts oben (Tim, 30.12.2026)
    static void turnBack (Graphics& g, float x, bool forward, bool lit)
    {
        const float d = forward ? 1.0f : -1.0f; Path p; p.startNewSubPath (x - d * 5, 27); p.cubicTo (x - d * 11, 19, x - d * 3, 14, x + d * 6, 17); Path tip; tip.addTriangle (x + d * 9, 18.5f, x + d * 2.5f, 21.5f, x + d * 4, 12);
        g.setColour ((lit ? mint : pale).withAlpha (lit ? 1.0f : 0.3f)); g.strokePath (p, PathStrokeType (2, PathStrokeType::curved, PathStrokeType::rounded)); g.fillPath (tip);
    }
    int turnAt (Point<float> p) const { return p.y < 36 && p.x >= turnX - 13 && p.x < turnX + 39 ? (p.x < turnX + 13 ? 0 : 1) : -1; }
    void mouseMove (const MouseEvent& e) override { const int now = browser ? -1 : turnAt (e.position); if (now != over) { over = now; repaint(); } } void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void clickMain (const MouseEvent& e) override
    {
        dragging = false; if (const int k = turnAt (e.position); k >= 0) { const auto what = k ? proc.history.redo() : proc.history.undo(); message (k ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); ed.redraw(); return; } if (chip().contains (e.position)) { ed.showBull (proc.bull == 0); return; } if (e.position.y < 36) return;
        dragging = true; a0 = proc.value ("horns"); b0 = proc.value ("time"); held[0] = proc.apvts.getParameter ("horns"); held[1] = proc.apvts.getParameter ("time"); for (auto* p : held) p->beginChangeGesture(); proc.grab.store (true);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging) return; const float dx = (float) e.getDistanceFromDragStartX(), dy = (float) e.getDistanceFromDragStartY(); float q = unit (a0 + dx / 600); if (std::abs (q - 0.5f) < 0.02f) q = 0.5f; auto set = [this] (RangedAudioParameter* p, float v) { if (! approximatelyEqual (p->getValue(), v)) { p->setValueNotifyingHost (v); proc.dirty = true; } }; set (held[0], q); set (held[1], unit (b0 - dy / 210));
        if (std::abs (dy) > std::abs (dx)) message ("TIME", ed.timeText()); else message ("HORNS", proc.apvts.getParameter ("horns")->getCurrentValueAsText().toUpperCase());
    }
    void mouseUp (const MouseEvent&) override { if (! dragging) return; dragging = false; for (auto* p : held) p->endChangeGesture(); proc.letGo(); }
    DubEditor& ed; DubProcessor& proc; Engine& en; Settings s; int moves = 0, over = -1; static constexpr float turnX = SW - 49; float horn = 0, toss = 0, run = 0, cloth = 0, inside = 1, bend = 0, sway = 0, push = 0, key = 0, md[3] {}, beat = 0, time = 0, a0 = 0, b0 = 0; double lastMs = Time::getMillisecondCounterHiRes(); bool dragging = false; RangedAudioParameter* held[2] {};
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
// DARK und THIN, zwei Druckknoepfe an den Enden der Lampen. Sie rasten nie ein. Der Ring zeigt, wie weit sie schon ziehen
struct DubEditor::Key : Component, SettableTooltipClient
{
    Key (DubEditor& e, int d) : ed (e), side (d) { setTitle (d < 0 ? "DARK" : "THIN"); setMouseCursor (MouseCursor::PointingHandCursor); setTooltip (d < 0 ? "Hold it: the echo sinks into the dark within a beat. Let go and it comes back. Works from wherever HORNS stands." : "Hold it: the echo thins out within a beat. Let go and it comes back. Works from wherever HORNS stands."); }
    bool hitTest (int x, int y) override { return Point<int> (x, y).getDistanceFrom (getLocalBounds().getCentre()) < 22; }
    void paint (Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre(); auto ring = [&] (float r) { return Rectangle<float> (2 * r, 2 * r).withCentre (c); }; if (down) { g.setColour (Colours::black.withAlpha (side < 0 ? 0.35f : 0.2f)); g.fillEllipse (ring (12.5f)); }
        if (pull > 0.02f) { const Colour red (0xffff3a22); g.setColour (red.withAlpha (0.16f * pull)); g.drawEllipse (ring (18.5f), 5); g.setColour (red.withAlpha (0.95f * pull)); g.drawEllipse (ring (17), 2.2f); }
    }
    void mouseDown (const MouseEvent&) override { down = true; ed.dub.hold (side); ed.say (getTitle(), "WHILE YOU HOLD"); repaint(); } void mouseUp (const MouseEvent&) override { down = false; ed.dub.hold (0); repaint(); }
    void tick() { const float v = jmax (0.0f, ed.dub.engine.key.load() * (float) side); if (std::abs (v - pull) > 0.01f || (v <= 0 && pull > 0)) { pull = v; repaint(); } }
    DubEditor& ed; int side; float pull = 0; bool down = false;
};
// Schalter unter HORNS: was geht ins Echo?
struct DubEditor::Source : Component, SettableTooltipClient
{
    explicit Source (DubEditor& e) : ed (e) { setTitle ("ALWAYS or HITS"); setMouseCursor (MouseCursor::PointingHandCursor); setTooltip ("ALWAYS: everything gets an echo. HITS: only what plays on a hit in the sequencer. Pulling TIME, DARK and THIN always open it."); for (int i = 0; i < 2; ++i) pic[i] = i ? picture (BinaryData::hebel_auf_png, BinaryData::hebel_auf_pngSize) : picture (BinaryData::hebel_ab_png, BinaryData::hebel_ab_pngSize); }
    void paint (Graphics& g) override
    {
        const bool on = ed.dub.value ("hits") > 0.5f; const auto& i = pic[on ? 1 : 0]; const float cx = (float) getWidth() * 0.5f, cy = (float) getHeight() * 0.5f, k = 34.0f / (float) i.getWidth(); for (int t = 0; t < 2; ++t) handText (g, t ? "HITS" : "ALWAYS", cx + (t ? 26.0f : -26.0f), cy, 17, t ? 0 : 2, ink.withAlpha ((t == 1) == on ? 1.0f : 0.45f), 0.5f);
        g.setImageResamplingQuality (Graphics::highResamplingQuality); g.setOpacity (1); g.drawImageTransformed (i, AffineTransform::translation (-0.5f * (float) i.getWidth(), -0.5f * (float) i.getHeight()).scaled (k).rotated (pi / 2).translated (cx, cy));
    }
    void mouseDown (const MouseEvent& e) override { const bool on = ed.dub.value ("hits") > 0.5f; const float d = e.position.x - (float) getWidth() * 0.5f; ed.setHits (std::abs (d) < 24 ? ! on : d > 0); }
    DubEditor& ed; Image pic[2];
};
// Der HORNS-Sequencer. Oben die Laenge zum Ziehen, darunter ein Takt der Spur: jeder Hit ein Tropfen, Hoehe ist die Staerke, der Schweif DECAY.
// Die helle Linie ist, was HORNS wirklich tut
struct DubEditor::Lane : Component, TooltipClient
{
    explicit Lane (DubEditor& e) : ed (e), proc (e.dub) { setTitle ("HORNS STEPS"); setMouseCursor (MouseCursor::PointingHandCursor); }
    static constexpr float top = 18; int from() const { return ed.page * kBar; } float endX() const { return (float) (proc.length() - from()) * stepW; }
    bool nearEnd (Point<float> p) const { return p.y < top + 2; }
    String getTooltip() override { return nearEnd (getMouseXYRelative().toFloat()) ? "Length: drag the end left or right, step by step, from 1 to 64. 16 steps are one bar. Odd numbers wander against the beat." : "Click a step, drag it up for thin, down for dark. Left flat it takes the colour of the big knob. Drag sideways to paint, click again to remove."; }
    void mouseMove (const MouseEvent& e) override { setMouseCursor (nearEnd (e.position) ? MouseCursor::LeftRightResizeCursor : MouseCursor::PointingHandCursor); }
    static Colour colour (float v) { return flat (v) ? cream : v < 0 ? blue : thinPink; }
    void paint (Graphics& g) override
    {
        const auto s = proc.settings(); const int len = lengthOf (s.v[Length]), first = from(); const float w = laneW, m = top + (laneH - top) / 2, k = (laneH - top) / 2 - 4, end = jlimit (0.0f, w, (float) (len - first) * stepW), al = s.on && s.seq ? 1.0f : 0.4f; g.setColour (dark); g.fillRect (0.0f, 0.0f, w, laneH);
        const int now = proc.engine.step.load(); for (int i = 0; i < kBar; ++i) { const float x = (float) i * stepW; if (i >> 2 & 1) { g.setColour (frame.withAlpha (0.16f)); g.fillRect (x, top, stepW, laneH - top); } if (first + i == now) { g.setColour (Colours::white.withAlpha (0.16f)); g.fillRect (x, top, stepW, laneH - top); } }
        g.setColour (Colour (0xff3b2f78)); for (int i = 1; i < kBar; ++i) g.fillRect ((float) i * stepW, top, 1.0f, laneH - top); g.setColour (violet); for (float x = 0; x < w; x += 9) g.fillRect (x, m - 0.5f, 4.0f, 1.0f);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (0, top, end, laneH - top).toNearestInt()); const float sl = (float) stepsOf (s.v[Decay]);
            int lit = -1; if (now >= 0) for (int a = 0; a < len; ++a) { const int i = wrap (now - a, len); if (s.lane[(size_t) i] != 0) { if (shape (a, sl) > 0.02) lit = i; break; } }
            for (int i = 0; i < len; ++i)
            {
                const float q = s.lane[(size_t) i]; if (q == 0) continue; int gap = 1; while (gap < len && s.lane[(size_t) wrap (i + gap, len)] == 0) ++gap; const bool f = flat (q), on = i == lit; const float fall = jmin ((float) gap, sl), ht = f ? 7 : std::abs (q) * k, up = q < 0 ? 1.0f : -1.0f;
                for (int o : { 0, -len })
                {
                    const float x0 = (float) (i + o - first) * stepW + 2.5f; if (x0 > w || x0 + fall * stepW < 0) continue; const float squeeze = fall >= (float) gap ? ((float) gap * stepW - 4) / ((float) gap * stepW) : 1; Path p; p.startNewSubPath (x0, m + (f ? 7.0f : 0.0f)); auto at = [&] (int n) { const float t = fall * (float) n / 24; return Point<float> (x0 + t * stepW * squeeze, ht * (float) shape (t, sl)); };
                    for (int n = 0; n <= 24; ++n) p.lineTo (at (n).x, m + (f ? -1.0f : up) * at (n).y); if (f) for (int n = 24; n >= 0; --n) p.lineTo (at (n).x, m + at (n).y); else p.lineTo (at (24).x, m); p.closeSubPath();
                    const bool idle = f && ! s.hits; g.setColour (colour (q).withAlpha (al * (idle ? 0.16f : on ? 0.95f : f ? 0.75f : 0.55f))); g.fillPath (p); g.setColour ((on ? Colours::white : colour (q)).withAlpha (al * (idle ? 0.3f : 1.0f))); g.fillRoundedRectangle (x0 - 1.5f, f ? m - 9 : jmin (m, m + up * ht), 4, f ? 18 : jmax (3.0f, ht), 2);
                }
            }
            // derselbe Verlauf wie im Klang, zwei Runden, damit der Anfang stimmt
            constexpr int N = 12; const double a = horns (s), g1 = 1 - std::exp (-15.0 / proc.tempo() / N / (glideMs (s.v[Glide]) / 1000)); double y = 0, hv = 0, ht = 99; Path l; for (int n = 0; n < 2 * N * len; ++n) { const int i = n / N % len; if (n % N == 0 && s.lane[(size_t) i] != 0) { hv = s.lane[(size_t) i]; ht = 0; } y += (((flat ((float) hv) ? a : hv) - a) * shape (ht, sl) - y) * g1; ht += 1.0 / N; if (n >= N * len) { const float x = ((float) (n - N * len) + 0.5f) / N * stepW - (float) first * stepW, v = m - (float) (a + y) * k; if (n == N * len) l.startNewSubPath (x, v); else l.lineTo (x, v); } }
            g.setColour (dark.withAlpha (0.9f * al)); line (g, l, 4.5f); g.setColour (cream.withAlpha (al)); line (g, l, 1.8f);
        }
        text (g, "THIN", 6, top + 12, dim, 15); text (g, "DARK", 6, laneH - 6, dim, 15);
        if (end < w) { g.setColour (dark.withAlpha (0.72f)); g.fillRect (end, top, w - end, laneH - top); Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (end, top, w - end, laneH - top).toNearestInt()); g.setColour (frame.withAlpha (0.5f)); for (float x = end + 6; x < w + 100; x += 9) g.drawLine (x, top, x - 40, laneH, 1); }
        // Laenge: heller Balken bis zum Ende, dort ein Griff. Geht es im naechsten Takt weiter, zeigt ein Pfeil hinaus
        const bool here = len - first <= kBar; g.setColour (plum.withAlpha (0.55f)); g.fillRect (0.0f, 0.0f, w, top - 2); g.setColour (purple.withAlpha (al)); g.fillRect (0.0f, 0.0f, end, top - 2); for (int b = 0; b < 4; ++b) if ((float) (b * 4) * stepW < end - 36) text (g, String (first + b * 4 + 1), (float) (b * 4) * stepW + 4, 13, pale, 15);
        const String t = ed.lengthText(); const float tw = widthOf (pixel (17), t);
        if (here) { const float x = jmin (end, w - 1); g.setColour (yellow); g.fillRect (x - 2, 0.0f, 2.0f, laneH); g.fillRoundedRectangle (x - 13, 0, 13, top - 2, 2); g.setColour (dark); for (float q : { 9.5f, 6.5f, 3.5f }) g.fillRect (x - q, 4.0f, 1.2f, top - 10); if (end + tw + 8 < w) text (g, t, x + 6, 13, yellow, 17); else text (g, t, x - 18, 13, yellow, 17, 2); }
        else text (g, t + " >", w - 6, 13, yellow, 17, 2);
        g.setColour (Colours::black.withAlpha (0.25f)); for (int y = 0; y < (int) laneH; y += 3) g.fillRect (0, y, (int) w, 1);
    }
    Point<float> spot (Point<float> p) const { return { p.x / stepW, jlimit (-1.0f, 1.0f, (1 - (p.y - top) / (laneH - top) * 2) * 1.12f) }; }
    void put (int i, float y) { i += from(); if (i < 0 || i >= proc.length()) return; proc.setLane (i, std::abs (y) < 0.2f ? 0.01f : std::round (y * 20) / 20); }
    void tell() { const int i = from() + jlimit (0, kBar - 1, last); const float q = proc.lane (i); ed.say ("STEP " + String (i + 1), i >= proc.length() ? String ("PAST THE END") : q == 0 ? String ("OFF") : flat (q) ? String (proc.value ("hits") > 0.5f ? "KNOB COLOUR" : "ONLY WITH HITS") : (q < 0 ? "DARK " : "THIN ") + String (roundToInt (std::abs (q) * 100))); repaint(); }
    void setLength (int n) { n = jlimit (1, kSteps, n); auto* p = proc.apvts.getParameter ("length"); p->setValueNotifyingHost (lengthKnob (n)); proc.dirty = true; ed.page = jmin (ed.page, (n - 1) / kBar); if (n > (ed.page + 1) * kBar) ed.page = (n - 1) / kBar; ed.say ("LENGTH", ed.lengthText()); ed.redraw ({ 24, 650, 736, 226 }); }
    void mouseDown (const MouseEvent& e) override
    {
        moved = false; sizing = nearEnd (e.position); if (sizing) { proc.apvts.getParameter ("length")->beginChangeGesture(); if (proc.length() - from() > kBar || std::abs (e.position.x - endX()) > 18) setLength (from() + jlimit (1, kBar, roundToInt (e.position.x / stepW))); start = proc.length(); return; }
        const auto p = spot (e.position); last = jlimit (0, kBar - 1, (int) p.x); lastY = p.y; had = proc.lane (from() + last) != 0; if (! had) put (last, p.y); if (from() + last < proc.length() && proc.value ("seq") < 0.5f) proc.setParam ("seq", 1); tell();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (sizing) { const int n = start + roundToInt ((float) e.getDistanceFromDragStartX() / stepW); if (n != proc.length()) setLength (n); return; }
        if (! moved && e.getDistanceFromDragStart() < 5) return; moved = true; const auto p = spot (e.position); const int j = jlimit (0, kBar - 1, (int) std::floor (p.x)), n = jmax (1, std::abs (j - last)); for (int a = 0; a <= n; ++a) put (last + (j - last) * a / n, lastY + (p.y - lastY) * (float) a / (float) n); last = j; lastY = p.y; tell();
    }
    void mouseUp (const MouseEvent&) override { if (sizing) { sizing = false; proc.apvts.getParameter ("length")->endChangeGesture(); return; } if (! moved && had && from() + last < proc.length()) { proc.setLane (from() + last, 0); tell(); } ed.changed(); }
    DubEditor& ed; DubProcessor& proc; int last = 0, start = 16; float lastY = 0; bool moved = false, had = false, sizing = false;
};
// STAMPEDE: anklicken und durchmalen. Die Streifen zeigen, wie schnell das Echo dort schon ist
struct DubEditor::Pads : Component, SettableTooltipClient
{
    explicit Pads (DubEditor& e) : ed (e), proc (e.dub) { setTitle ("STAMPEDE STEPS"); setMouseCursor (MouseCursor::PointingHandCursor); setTooltip ("STAMPEDE: paint a few steps in a row, best right before the one. The echo gets twice as fast on every beat, then jumps back. The stripes show the speed."); }
    int from() const { return ed.page * kBar; } static int column (float x) { return jlimit (0, kBar - 1, (int) (x / stepW)); }
    void paint (Graphics& g) override
    {
        const auto bits = proc.pattern (Stampede); const int len = proc.length(), now = proc.engine.step.load(); const bool seq = proc.value ("seq") > 0.5f; auto lit = [&] (int i) { return (bits >> wrap (i, len) & 1) != 0; }; g.setImageResamplingQuality (Graphics::highResamplingQuality);
        for (int k = 0; k < kBar; ++k)
        {
            const int i = from() + k; const Rectangle<float> r ((float) k * stepW + 1.5f, 0, 34.5f, padsH); Path c; c.addRoundedRectangle (r.reduced (0.5f), 4); if (i >= len) { g.setColour (Colour (0xffb5b4b2).withAlpha (0.6f)); g.fillPath (c); continue; }
            if (lit (i)) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (c); g.setOpacity (seq ? 1.0f : 0.55f); g.drawImage (ed.pics.lit, Rectangle<float> (-laneX, -padsY, (float) W, (float) ed.H)); int a = 0; while (a < len && lit (i - a - 1)) ++a; const int n = 1 << jmin (3, 1 + (a >= len ? 8 : a) / 4); g.setColour (Colour (0xffffebd2).withAlpha (seq ? 0.9f : 0.5f)); for (int j = 0; j < n; ++j) g.fillRect (r.getX() + 3 + (r.getWidth() - 6) * ((float) j + 0.5f) / (float) n - 1, 4.0f, 2.0f, padsH - 8); }
            if (i == now) { g.setColour (Colours::white.withAlpha (0.9f)); g.drawRoundedRectangle (r.reduced (1.5f), 4, 2.2f); }
        }
    }
    void put (int k) { const int i = from() + k; if (i >= proc.length()) return; const auto bit = uint64_t (1) << i, b = proc.pattern (Stampede); proc.setPattern (Stampede, on ? b | bit : b & ~bit); repaint(); }
    void mouseDown (const MouseEvent& e) override { last = column (e.position.x); on = (proc.pattern (Stampede) >> (from() + last) & 1) == 0; put (last); if (on && from() + last < proc.length() && proc.value ("seq") < 0.5f) proc.setParam ("seq", 1); ed.say ("STAMPEDE", from() + last < proc.length() ? "STEP " + String (from() + last + 1) : String ("PAST THE END")); }
    void mouseDrag (const MouseEvent& e) override { const int c = column (e.position.x); if (c == last) return; for (int i = jmin (c, last); i <= jmax (c, last); ++i) put (i); last = c; } void mouseUp (const MouseEvent&) override { ed.changed(); }
    DubEditor& ed; DubProcessor& proc; int last = 0; bool on = true;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
DubEditor::DubEditor (DubProcessor& p) : CowEditor (p, 925, "DUB-BULL", "CHARGE AND REPEAT", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "DUB-BULL"), dub (p)
{
    if (dub.bull < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); dub.bull = a.getUserSettings()->getIntValue ("bull", 1) ? 1 : 0; } hornShown = (float) horns (dub.settings());
    setScreen (std::make_unique<Stage> (*this), 130); digits = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); auto place = [this] (Component& c, Rectangle<int> r) { content().addAndMakeVisible (c); c.setBounds (r); }; auto at = [] (float x, float y, float wd, float ht) { return Rectangle<float> (wd, ht).withCentre ({ x, y }).toNearestInt(); };
    meter = std::make_unique<Meter> (dub.engine); place (*meter, { 880, 130, 40, 218 });
    auto knob = [this] (int k, float x, float y, float r, float labelY, float font, const char* tip) -> KnobSpec& { const String id = DubProcessor::knobId (k), l = DubProcessor::own()[k]; addKnob ({ [l] { return l; }, [id] { return id; }, x, y, r, labelY, font, k, l, tip }); return specs.back(); };
    { auto& t = knob (Swing, 130, 480, 72, 601, 22, "Grab it and swing: the echo pitches up and down like tape. Let go and it springs onto the next note value."); t.snap = 12; t.travel = 230; t.grab = [this] (bool on) { if (on) dub.grab.store (true); else dub.letGo(); }; }
    knob (Rep, 316, 480, 36, 601, 22, "How long every echo rings on, no matter if the knob, a key or a step sent it. Fully right it never stops.");
    { auto& h = knob (Horns, hornsAt.x, hornsAt.y, 72, 601, 22, "The colour of the echo. Left is dark and heavy, right is thin and hissy, the middle leaves it alone."); h.travel = 250; h.detent = 0.02f; }
    knob (Dirt, 724, 440, 28, 482, 22, "Every repeat comes back dirtier. 0 is clean."); knob (Moo, 864, 440, 28, 482, 22, "Sends the echoes through a cow throat. The mouth opens once per echo. 0 is off."); knob (Drunk, 724, 554, 28, 596, 22, "It staggers: the echo wobbles, sags and drags behind. 0 is sober."); knob (Spaced, 864, 554, 28, 596, 20, "The echo smears into a cloud and wanders left and right. 0 is off.");
    knob (Mix, 805, 801, 19, 835, 18, "Left: only your sound. Middle: both in full. Right: only the echo, the one for a return track. Presets leave it alone."); knob (Level, 859, 801, 19, 835, 18, "How loud the echo is. Your dry sound stays as it is. Presets leave it alone.");
    for (int i = 0; i < 2; ++i) { auto& s = knob (i ? Decay : Glide, 83, i ? 787.0f : 731.0f, 14, 0, 0, i ? "How long a hit stays turned before it falls back to the big knob. With HITS also how long the echo stays open." : "How HORNS gets to a hit. Left: chopped, it jumps. Right: round, like a slow hand. The line shows it."); s.label = nullptr; s.wide = 92; }
    for (int d : { -1, 1 }) { auto* k = keys.add (new Key (*this, d)); place (*k, at (hornsAt.x + 63 * (float) d, 564, 46, 46)); } source = std::make_unique<Source> (*this); place (*source, at (hornsAt.x, 625, 196, 28));
    lane = std::make_unique<Lane> (*this); place (*lane, { (int) laneX, (int) laneY, (int) laneW, (int) laneH }); pads = std::make_unique<Pads> (*this); place (*pads, { (int) laneX, (int) padsY, (int) laneW, (int) padsH });
    addPress (at (374, 673, 66, 26), "SEQ", [this] { toggle ("seq", "SEQ"); }, "Runs the steps while your song plays. DARK and THIN work without it too.");
    for (int i = 0; i < 4; ++i) addPress (at (488.0f + 30 * (float) i, 673, 28, 28), "BAR " + String (i + 1), [this, i] { showBar (i); }, i == 0 ? String ("Shows the first bar.") : "Shows bar " + String (i + 1) + ". Not there yet? Then it is added as a copy of the last one. Drag the end in the display to make it shorter.");
    addPress (at (676, 673, 90, 26), "CLEAR", [this] { dub.clearSteps(); changed(); say ("STEPS", "EMPTY"); lane->repaint(); pads->repaint(); }, "Empties the HORNS hits and the STAMPEDE steps. The length stays.");
    addPress (at (858, 698, 124, 46), "RANDOM", [this] { dub.randomise(); page = 0; flash = 7; screen->browser = false; }, "Rolls a new bull, steps included. MIX and LEVEL stay."); addPress (at (909, 806, 40, 56), "ON", [this] { toggle ("on", "DUB-BULL"); }, "Effect on or off.");
    finish(); updates.attach (content(), *badge, screen->getBoundsInParent().reduced (3), pixelFace(), "dub-bull", "DUB-BULL", JucePlugin_VersionString);
    hood.attach (content(), *badge, pixelFace(), "DUB-BULL", JucePlugin_VersionString, dub.hood, [this] (const String& a, const String& b) { say (a, b); dub.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
DubEditor::~DubEditor() { stopTimer(); dub.grab.store (false); for (auto* k : keys) if (k->down) dub.hold (0); }
void DubEditor::showBull (bool on) { dub.bull = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("bull", dub.bull); a.saveIfNeeded(); say ("BULL", on ? "IS BACK" : "OUT TO GRAZE"); }
void DubEditor::setHits (bool on) { dub.setHits (on); changed(); say ("ECHO IN", on ? "HITS" : "ALWAYS"); source->repaint(); lane->repaint(); }
void DubEditor::showBar (int b) { const bool fresh = b >= bars(); if (fresh) { dub.addBar (b); changed(); } page = b; say (fresh ? "NEW BAR" : "BAR", fresh ? lengthText() : String (b + 1) + " OF " + String (bars())); redraw(); }
String DubEditor::lengthText() const { const int n = dub.length(); return n % kBar == 0 ? String (n / kBar) + (n == kBar ? " BAR" : " BARS") : String (n) + (n == 1 ? " STEP" : " STEPS"); }
String DubEditor::timeText() const { const auto s = dub.settings(); const String ms = String (roundToInt (secondsOf (s, dub.tempo()) * 1000)) + " MS"; return (s.free || s.grab ? "~" : "") + String (kNotes[noteIndex (s)].name) + "  " + ms; }
float DubEditor::knobStep (int i) const { return specs[(size_t) i].target == Swing ? 1.0f / 12 : 0.01f; }
String DubEditor::knobText (int i) const
{
    const int k = specs[(size_t) i].target; const float v = dub.value (DubProcessor::knobId (k)); switch (k)
    {
        case Swing: return timeText(); case Horns: return dub.apvts.getParameter ("horns")->getCurrentValueAsText().toUpperCase(); case Rep: return v > 0.94f ? String ("ENDLESS") : String (roundToInt (v * 100)) + "%"; case Glide: return v < 0.03f ? String ("CHOPPED") : String (roundToInt (glideMs (v))) + " MS";
        case Decay: { const double n = stepsOf (v); return String (n, n < 1 ? 2 : n < 10 ? 1 : 0) + (std::abs (n - 1) < 0.05 ? " STEP" : " STEPS"); } case Mix: return v < 0.01f ? String ("DRY ONLY") : v > 0.99f ? String ("ECHO ONLY") : std::abs (v - 0.5f) < 0.01f ? String ("BOTH FULL") : String (roundToInt (v * 100)) + "%"; default: return v < 0.01f ? String ("OFF") : String (roundToInt (v * 100)) + "%";
    }
}
int DubEditor::lights() const
{
    const auto s = dub.settings(); int64 k = roundToInt (horns (s) * 7); auto add = [&k] (int v) { k = k * 1000003 + v; }; add (roundToInt (dub.value ("time") * 12)); add (dub.length()); add (page); add (s.seq * 4 + s.hits * 2 + s.on); return (int) ((k ^ (k >> 32)) & 0x3fffffff);
}
void DubEditor::paintPanel (Graphics& g)
{
    struct Sign { const char* text; float x, y; }; for (auto& t : { Sign { "ECHO", 34, 373 }, { "MOOD", 662, 373 }, { "HORNS SEQUENCER", 34, 655 }, { "LUCK", 778, 655 }, { "OUT", 778, 753 } }) tag (g, t.text, t.x, t.y); const auto s = dub.settings(); const int note = roundToInt (dub.value ("time") * 12);
    for (int i = 0; i < 13; ++i) { const float a = ((float) i / 6 - 1) * 2.36f; const Point<float> c (130 + 83 * std::sin (a), 480 - 83 * std::cos (a)); g.setColour (Colours::white.withAlpha (0.6f)); g.fillEllipse (Rectangle<float> (7, 7).withCentre (c.translated (0, 1))); if (i == note) { g.setColour (Colour (0x44ff3219)); g.fillEllipse (Rectangle<float> (14, 14).withCentre (c)); g.setColour (Colour (0xffe02a14)); } else g.setColour (Colour (0xff3a383d)); g.fillEllipse (Rectangle<float> (7, 7).withCentre (c)); }
    // Lampen um HORNS zeigen, wo er wirklich steht, auch wenn ein Hit, DARK oder THIN ihn dreht
    const float a = hornShown * 7, level = s.on ? (float) glow / 12 : 0; const bool mid = std::abs (hornShown) < 0.04f; for (int i = -7; i <= 7; ++i) { const bool on = i == 0 ? s.on : ! mid && (i > 0) == (a > 0) && std::abs ((float) i) <= std::abs (a) + 0.4f; if (on) light (g, Rectangle<float> (18, 18).withCentre (lamp (i)), i == 0 && mid ? 0.9f : level, true, 3); }
    handText (g, "DARK", hornsAt.x - 67, 603.4f, 16, 1, ink, 0.45f); handText (g, "THIN", hornsAt.x + 67, 603.4f, 16, 1, ink, 0.45f);
    auto mini = [&] (float x, float y, bool on) { if (on) light (g, Rectangle<float> (25, 25).withCentre ({ x, y }), 1, true, 4); }; mini (388, 673, s.seq); mini (488 + 30 * (float) page, 673, true); if (digits) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (474, 661, 118, 24); digits->draw (g, 1.0f); }   // Ziffern noch einmal ueber das Licht
    for (int i = bars(); i < 4; ++i) { g.setColour (Colour (0xff17161a).withAlpha (0.6f)); g.fillEllipse (Rectangle<float> (17, 17).withCentre ({ 488 + 30 * (float) i, 673 })); }   // diesen Takt gibt es noch nicht
    handText (g, "SEQ", 368, 673, 22, 2, ink); handText (g, "BARS", 468, 673, 22, 2, ink); handText (g, "CLEAR", 688, 673, 22, 2, ink); handText (g, "GLIDE", 38, 709, 20, 0, ink, 0.55f); handText (g, "DECAY", 38, 765, 20, 0, ink, 0.55f); handText (g, "STAMPEDE", 38, 834, 19, 0, ink, 0.55f);
    if (flash > 0) light (g, Rectangle<float> (34, 34).withCentre ({ 898, 698 }), 1, true, 7); if (s.on) light (g, Rectangle<float> (25, 25).withCentre ({ 909, 801 }), 1, true, 6); handText (g, "RANDOM", 864, 703, 20, 2, ink, 0.55f); handText (g, "ON", 909, 835, 18, 1, ink, 0.5f);
}
void DubEditor::tickPanel()
{
    if (lane == nullptr) return; auto& e = dub.engine; page = jlimit (0, (dub.length() - 1) / kBar, page); hornShown += (e.hornsNow.load() - hornShown) * 0.7f; if (std::abs (e.hornsNow.load() - hornShown) < 0.004f) hornShown = e.hornsNow.load();
    meter->tick(); lane->repaint(); pads->repaint(); source->repaint(); for (auto* k : keys) k->tick(); const int g = roundToInt (12 * jlimit (0.75f, 1.0f, 0.75f + (e.wetL.load() + e.wetR.load()) * 0.9f)), r = roundToInt (hornShown * 7) * 2 + (std::abs (hornShown) < 0.04f ? 1 : 0); if (g != glow || r != ring) { glow = g; ring = r; redraw ({ 410, 370, 220, 176 }); }
}
