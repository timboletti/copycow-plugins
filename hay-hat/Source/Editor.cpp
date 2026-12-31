#include "Editor.h"
using namespace cowui;
using namespace hay;
using HP = HayProcessor;

namespace
{
constexpr float pi = MathConstants<float>::pi;
const Colour ofHat[2] = { orange, yellow };
struct Lamp { Colour top, mid, low; }; const Lamp lamp[2] = { { Colour (0xffffc48f), Colour (0xffff8b38), Colour (0xfff2610f) }, { Colour (0xfffff5b8), Colour (0xffffdf45), Colour (0xfff2bd12) } };   // Licht je Hat
const Colour cap[2][2][2][2] = { { { { Colour (0xffd3dae0), Colour (0xffaeb9c3) }, { Colour (0xffffffff), Colour (0xffe2e9ef) } }, { { Colour (0xff7f9ab4), Colour (0xff5f7b96) }, { Colour (0xffa9c4de), Colour (0xff83a3c1) } } }, { { { Colour (0xffc4d0da), Colour (0xff9fb0bf) }, { Colour (0xfff4f9fd), Colour (0xffd3e0ea) } }, { { Colour (0xff5f7d9b), Colour (0xff44617f) }, { Colour (0xff88abcd), Colour (0xff628ab0) } } } };   // Tasten: Hat, Viertel, an, oben und unten
const char* const hatName[2] = { "OPEN", "CLOSED" };
const Colour lilac (0xff9db3c8), lineDark (0xff1e2c3a), lineLit (0xff41586f), glow (0xffd6e4f0), ghost (0xffb4c6d8), hoof (0xff7fa3c6), button (0xff1a2735);
constexpr float TX = 500, TS = 36; constexpr float lane[2] = { 70, 166 };
float ease (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }
float mix (float a, float b, float q) { return a + (b - a) * q; }
float stepX (int s) { return 6 + (float) s * 42 + (float) (s / 4) * 8; }   // Tasten, x in ihrer Reihe
void line (Graphics& g, const Path& p, float w) { g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
void straight (Graphics& g, float x0, float y0, float x1, float y1, float w) { g.drawLine (x0, y0, x1, y1, w); }
}

//==============================================================================
// Links schlaegt die Kuh mit dem Schwanz auf die Becken, rechts laeuft der Takt, je Hat ein eigenes Feld mit eigenem Run
struct HayEditor::Stage : Screen, SettableTooltipClient
{
    using P = Point<float>; enum { None, OpenType, ClosedType, OpenRun, ClosedRun, Layer1, Layer2 };
    Stage (HayEditor& e) : Screen (e.proc, 230), ed (e), proc (e.proc) { lastMs = Time::getMillisecondCounterHiRes(); refresh(); peaks(); }

    //==========================================================================
    static Rectangle<float> cowChip() { return { 4, 174, 54, 48 }; } static Rectangle<float> clear (int h) { return { 426, 68 + 96.0f * (float) h, 66, 28 }; } static Rectangle<float> style (int h) { return { 498, 98 + 96.0f * (float) h, 82, 30 }; } static Rectangle<float> busy (int h) { return { 635, 97 + 96.0f * (float) h, 126, 32 }; } static Rectangle<float> fresh (int h) { return { 774, 98 + 96.0f * (float) h, 88, 30 }; }
    static Rectangle<float> midiChip() { return { 666, 5, 100, 29 }; } static Rectangle<float> seqChip() { return { 772, 5, 56, 29 }; }
    bool runs() const { return menu == OpenRun || menu == ClosedRun; } bool layers() const { return menu >= Layer1; } int menuHat() const { return menu == ClosedType || menu == ClosedRun ? 1 : 0; } int menuSize() const { return runs() ? kRuns : layers() ? kTypes + 1 : kTypes; }
    void open (int m) { browser = false; menu = menu == m ? (int) None : m; }
    Rectangle<float> menuBox() const { return runs() ? Rectangle<float> (420, menu == ClosedRun ? 37.0f : 133.0f, 668, 90) : Rectangle<float> (496, 36, 592, 160); }
    Rectangle<float> menuItem (int i) const { const auto b = menuBox().reduced (8); const float w = (b.getWidth() - 24) / 5; return runs() ? Rectangle<float> (b.getX() + (float) i * (w + 6), b.getY(), w, 44) : Rectangle<float> (b.getX() + (float) (i % 5) * (w + 6), b.getY() + (float) (i / 5) * 56, w, 50); }
    Rectangle<float> menuDone() const { const auto b = menuBox().reduced (8); const float h = runs() ? 24.0f : 27.0f; return { b.getRight() - 110, b.getBottom() - h, 110, h }; }

    //==========================================================================
    void refresh() { set = proc.settings(); gr = proc.groove(); beat = proc.pattern(); d = 15 / proc.bpmNow.load(); rolling = proc.rolling.load(); seq = proc.on ("seq"); pos = rolling ? proc.songStep.load() : -1; bar = rolling ? (int64) std::floor (pos / 16) : 0; ph = rolling ? (float) (pos - (double) bar * 16) : -1; }
    // Rueckgaengig und wieder vor, fest ganz rechts oben, gespiegelt zu den Presets (Regel vom 30.12.2026)
    int over = -1; static Rectangle<float> turnBox (int i) { return { 1110 + 40 * (float) i, 7, 36, 24 }; } int turnAt (Point<float> p) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        const Colour key (0xff22364a); g.setColour (can ? (hover ? orange : key.brighter (.25f)) : key.withAlpha (.7f)); g.fillRect (r); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : orange) : pale.withAlpha (.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    void mouseMove (const MouseEvent& e) override { over = turnAt (e.position); } void mouseExit (const MouseEvent&) override { over = -1; }
    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, .1, (ms - lastMs) / 1000); lastMs = ms; time += dt; for (auto& a : age) a = jmin (a + dt, 9.0f); refresh();
        { int a, b, c, e; proc.fifo.prepareToRead (proc.fifo.getNumReady(), a, b, c, e); auto take = [&] (int from, int n) { for (int i = from; i < from + n; ++i) { const auto& x = proc.shows[(size_t) i]; age[x.h] = 0; hitVel[x.h] = x.v; if (x.step >= 0) { played[x.h][x.step] = ms; playedVel[x.h][x.step] = x.v; } } }; take (a, b); take (c, e); proc.fifo.finishedRead (b + e); }
        const float o = age[0], c = age[1], want = jmin (o, c) > 1.2f ? .35f : c <= o ? 1.0f : 0.0f; nearby += (want - nearby) * jmin (1.0f, dt * (want > .5f ? 38.0f : 24.0f)); if (ms - peakMs > 70) peaks();
        next = 9; if (rolling) for (int64 s = (int64) std::floor (pos); s < (int64) std::floor (pos) + 3; ++s) { Events e; events (beat, gr, s / 16, (int) (s % 16), e); for (auto& x : e) if (! x.echo) { const float w = (float) (((double) (s / 16) * 16 + x.p - pos) * d); if (w > 0) next = jmin (next, w); } }
        for (int i = 0; i < 2; ++i) { const float l = proc.peak[(size_t) i].exchange (0); level[i] += (l - level[i]) * (l > level[i] ? .8f : .18f); }
        const auto m = getMouseXYRelative().toFloat(); setTooltip (browser ? String() : tipAt (m)); setMouseCursor (menu == None && midiChip().contains (m) ? MouseCursor::DraggingHandCursor : MouseCursor::PointingHandCursor);
    }
    String tipAt (P p) const
    {
        if (menu != None && menuBox().contains (p)) return runs() ? "Writes this kind of run right away, so you can compare. The other hat stays" : "Pick a hat. You hear it right away";
        if (p.y < 34 && p.x < nameEnd + 10) return p.x < 32 ? "Previous preset" : p.x < 60 ? "Next preset" : "Opens the preset list. A star means you changed something";
        if (const int t = turnAt (p); t >= 0) return t ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too.";
        if (cowChip().contains (p)) return "Cow on or off. Off shows both hats as a wave. The sound stays the same"; if (midiChip().contains (p)) return "Drag the beat into your project as MIDI, groove and mood included. Switch SEQ off to play it back"; if (seqChip().contains (p)) return "The step sequencer. Off: only your MIDI notes play. C, F# and G# are the closed hat, D and A# the open one";
        for (int h = 0; h < 2; ++h) { const String n = h ? "closed" : "open"; if (clear (h).contains (p)) return "Clears all steps of the " + n + " hat"; if (style (h).contains (p)) return "Style of the " + n + " hat run. Click to see all of them"; if (busy (h).contains (p)) return "How busy the " + n + " hat run is. Drag right for more hits and rolls"; if (fresh (h).contains (p)) return "Writes a fresh run for the " + n + " hat only. The other hat stays"; if (Rectangle<float> (TX - 6, 40 + 96.0f * (float) h, 16 * TS + 12, 60).contains (p)) return "What the " + n + " hat really plays, bar by bar. Click to hear one hit"; }
        if (p.x < 404 && p.y > 34) return "Hit it"; return {};
    }
    // Klangbild: beide Hihats werden mit den aktuellen Reglern leise mitgerechnet, Spitzen links und rechts alle 2 ms. Darum sieht man jeden Regler
    void peaks()
    {
        Settings s = set; s.swirl = s.drunk = s.stoned = 0; s.out = .75; String k; for (double v : { s.ot, s.od, s.oc, s.ox, s.ow, s.ol, s.ct, s.cd, s.cc, s.cx, s.cw, s.cl, s.oq, s.cq, s.op, s.cp }) k << String (v, 3) << ","; for (auto& y : s.ly) k << y.id << "," << String (y.t, 3) << "," << String (y.d, 3) << "," << String (y.c, 3) << "," << String (y.pan, 3) << "," << String (y.l, 3) << "," << String (y.q, 3) << ","; k << s.om << "," << s.cm; peakMs = lastMs; if (k == peakKey) return; peakKey = k; const double sr = 22050; constexpr int n = 44100;
        std::vector<float> l ((size_t) n), r ((size_t) n); for (int h = 0; h < 2; ++h) { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); scout.p = s; scout.prepare (sr); Hit x; x.h = h; scout.trigger (x); const int end = h && proc.seconds (1) < .5 ? (int) (sr * .8) : n; for (int at = 0; at < end; at += 512) scout.process (l.data() + at, r.data() + at, jmin (512, end - at)); for (int c = 0; c < 2; ++c) for (int i = 0; i < 1000; ++i) { float q = 0; const int a = (int) (i * 44.1) + 23; for (int j = a; j < a + 44 && j < n; ++j) q = jmax (q, std::abs ((c ? r : l)[(size_t) j])); peak[h][c][i] = q; } }
    }
    static float at (const float* p, double t0, double t1) { float q = 0; const int e = jmin (999, jmax ((int) (t0 * 500), (int) (t1 * 500))); for (int i = jmax (0, (int) (t0 * 500)); i <= e; ++i) q = jmax (q, p[i]); return q; }
    struct Look { float tune, col, dirt, tak, wide, lev, cut; }; Look look (int h) const { return h ? Look { (float) set.ct, (float) set.cc, 0, (float) set.cx, (float) set.cw, (float) set.cl, (float) set.cq } : Look { (float) set.ot, (float) set.oc, (float) set.ox, 0, (float) set.ow, (float) set.ol, (float) set.oq }; }
    // Farbe ueber die Hoehe: DIRT laesst die Spitzen gluehen
    static ColourGradient hot (float y, float amp, Colour c, float dirt)
    {
        const double k = dirt * .42; ColourGradient g (dirt > .02f ? Colour (0xffff4a2a) : c, 0, y - amp, dirt > .02f ? Colour (0xffff4a2a) : c, 0, y + amp, false); if (dirt > .02f) { g.addColour (k * .45, Colour (0xffff8a4a)); g.addColour (1 - k * .45, Colour (0xffff8a4a)); } g.addColour (jmax (.002, k), c); g.addColour (jmin (.998, 1 - k), c); return g;
    }

    //==========================================================================
    void cymbals (Graphics& g, float x, float y, float width) const
    {
        const float o = age[0], c = age[1], T = time, V = (float) set.ot, dr = (float) set.drunk, st = (float) set.stoned; const float amp = o < 3 ? std::exp (-o / (.12f + .5f * (float) set.od)) * (nearby > .8f ? .15f : 1.0f) : 0, gap = 4 + (1 - nearby) * 20, k = width / 70 * (1.16f - .32f * V), a = std::sin (T * 48) * .06f * amp + std::sin (T * 1.7f) * .17f * dr;
        const Colour metal = Colour (0xffc3d2e0).interpolatedWith (ofHat[c <= o ? 1 : 0], jlimit (0.0f, 1.0f, 1.4f - jmin (o, c) / .5f));   // ein Beckenpaar: Farbe des letzten Schlags, in Ruhe Silber
        auto dome = [&] (float yy, bool up, float rot, float al, float fill, float ox = 0, Colour tone = Colour()) {
            const float q = up ? -1.0f : 1.0f; const auto m = AffineTransform::scale (k).rotated (rot).translated (x + ox, yy); Path p; p.startNewSubPath (-70, 0); p.cubicTo (-46, q * 7, -26, q * 8, -17, q * 9); p.cubicTo (-12, q * 20, 12, q * 20, 17, q * 9); p.cubicTo (26, q * 8, 46, q * 7, 70, 0); p.closeSubPath(); p.applyTransform (m); const bool plain = tone.isTransparent();
            if (fill > 0) { g.setColour (dark.withAlpha (al)); g.fillPath (p); g.setColour (metal.withAlpha (jmin (1.0f, al * fill))); g.fillPath (p); } const float w = 2.4f + (float) set.ol * 2.2f, noise = ((float) set.oc - .35f) / .65f; g.setColour ((plain ? metal : tone).withAlpha (al)); if (noise > 0) { const float dash[2] = { jmax (.5f, 16 - 17 * noise), 4 + noise * 4 }; Path s; PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded).createDashedStroke (s, p, dash, 2); g.fillPath (s); } else line (g, p, w);
            if (fill > 0 && plain) { g.setColour (Colour (0xfffff1cf).withAlpha (al)); Path s; for (int i = 0; i < roundToInt (set.ox * set.ox * 9); ++i) { const float e = (float) hash (i, up ? 1 : 2, 7, 1) * 104 - 52, l = 4 + 8 * (float) hash (i, 3, up ? 8 : 9, 1); s.startNewSubPath (e, q * 2); s.lineTo (e + l, q * (std::abs (e) < 16 ? 12.0f : 5.0f)); } s.applyTransform (m); line (g, s, 2.6f); } };
        const float sp = (float) gr.spaced; if (sp > .02f) for (int i = 1 + (int) std::ceil (sp * 3); i > 0; --i) dome (y - gap * k - (float) i * 13 * k + std::sin (T * 1.3f + (float) i) * 2, true, a + std::sin (T * .9f + (float) i) * .05f, .42f - (float) i * .1f, 0);
        const float lazy = std::sin (T * .9f) * 3 * st, ow = (float) set.ow; if (ow > .02f) for (int u = 0; u < 2; ++u) dome (u ? y - gap * k + lazy - 3 - ow * 5 : y + 5 + ow * 5, u == 1, u ? a * .7f : -a * .3f, .12f + .6f * ow, 0, 4 + ow * 13, ghost);
        const float shine = .4f + .6f * (float) set.oq; /* dumpf: das Becken verliert seinen Glanz */ dome (y + 3, false, -a * .4f, shine, .16f + .5f * amp); dome (y - gap * k + lazy, true, a, shine, .16f + .6f * amp + (c < .12f ? .5f * (1 - c / .12f) : 0));
        if (amp > .04f) for (int s = -1; s < 2; s += 2) for (int i = 0; i < 3; ++i) { const float q = std::fmod (o * 2.2f + (float) i / 3, 1.0f), r = width + 7 + q * 18, mid = s > 0 ? pi / 2 : pi * 1.5f; Path p; p.addCentredArc (x, y - gap * k / 2, r, r, 0, mid - .2f, mid + .2f, true); g.setColour (cream.withAlpha (amp * (1 - q))); line (g, p, 3.5f); }
        if (c < .11f) { const float q = c / .11f; g.setColour (cream.withAlpha (1 - q)); Path p; for (float s : { -1.0f, 1.0f }) for (float e : { -.5f, 0.0f, .5f }) { const float r0 = 7 + q * 7, r1 = r0 + 9; p.startNewSubPath (x + s * (width + std::cos (e) * r0), y + std::sin (e) * r0); p.lineTo (x + s * (width + std::cos (e) * r1), y + std::sin (e) * r1); } line (g, p, 3.5f); }
    }
    // Kuh von hinten seitlich, der Schwanz schlaegt auf die Becken. Er holt vor jedem Schlag aus und trifft genau auf den Ton
    void cow (Graphics& g) const
    {
        const float T = time, HX = 116, CY = 118, GY = 203, OX = 170, a = jmin (age[0], age[1]), nx = next, dr = (float) set.drunk, st = (float) set.stoned; Graphics::ScopedSaveState save (g); g.reduceClipRegion (50, 34, 352, 192);
        { Path p; p.startNewSubPath (58, GY + 3); p.lineTo (396, GY + 3); p.startNewSubPath (HX, 52); p.lineTo (HX, 196); p.startNewSubPath (HX, 164); p.lineTo (HX - 32, GY); p.startNewSubPath (HX, 164); p.lineTo (HX + 32, GY); g.setColour (lilac); line (g, p, 4); } cymbals (g, HX, CY, 58);
        const auto put = AffineTransform::translation (OX, 0); auto tint = [&g] (const Path& p, float al, Colour f = cream) { g.setColour (dark); g.fillPath (p); g.setColour (f.withAlpha (al)); g.fillPath (p); }; const float hit = a < .14f ? 1 - a / .14f : 0, by = hit * 2 + std::sin (T * 1.6f) * (1 - st) + std::sin (T * .9f) * 3 * st;
        auto back = [&] (Path& p) { p.startNewSubPath (64, 20 + by); p.cubicTo (48, 28 + by, 41, 48 + by, 43, 70 + by); }; auto belly = [&] (Path& p, bool join) { if (join) p.lineTo (88, 101 + by); else p.startNewSubPath (88, 101 + by); p.cubicTo (128, 112 + by, 158, 110 + by, 184, 100 + by); p.cubicTo (204, 94 + by, 222, 88 + by, 244, 84 + by); };
        { Path p; back (p); belly (p, true); p.lineTo (244, 14); p.closeSubPath(); g.setColour (cream.withAlpha (.13f)); g.fillPath (p, put); Path q; q.startNewSubPath (124, 24); q.cubicTo (116, 54, 124, 80, 142, 76); q.cubicTo (153, 73, 156, 88, 168, 79); q.cubicTo (180, 68, 178, 44, 172, 24); q.closeSubPath(); g.setColour (hoof.withAlpha (.75f)); g.fillPath (q, put); Path o; back (o); belly (o, false); o.applyTransform (put); g.setColour (cream); line (g, o, 4); }
        auto leg = [&] (std::vector<P> pt, const std::vector<float>& w)
        {
            const int n = (int) pt.size() - 1; pt.insert (pt.begin(), pt[0] * 2.0f - pt[1]); pt.push_back (pt[(size_t) n + 1] * 2.0f - pt[(size_t) n]); auto on = [&] (float u) { const int i = jmin (n - 1, (int) (u * (float) n)); const float k = u * (float) n - (float) i; const P A = pt[(size_t) i], B = pt[(size_t) i + 1], C = pt[(size_t) i + 2], D = pt[(size_t) i + 3]; return (B * 2.0f + (C - A) * k + (A * 2.0f - B * 5.0f + C * 4.0f - D) * (k * k) + (B * 3.0f - A - C * 3.0f + D) * (k * k * k)) * .5f; };
            P L[31], R[31]; for (int i = 0; i <= 30; ++i) { const float u = (float) i / 30; const P p = on (u) + P (OX, 0), v = on (jmin (1.0f, u + .01f)) - on (jmax (0.0f, u - .01f)); const float l = jmax (.001f, v.getDistanceFromOrigin()), q = u * (float) (w.size() - 1); const size_t k = jmin (w.size() - 2, (size_t) q); const float ww = mix (w[k], w[k + 1], ease (q - (float) k)); L[i] = p + P (-v.y, v.x) * (ww / l); R[i] = p + P (v.y, -v.x) * (ww / l); }
            Path f; f.startNewSubPath (L[4]); for (int i = 5; i <= 30; ++i) f.lineTo (L[i]); for (int i = 30; i >= 4; --i) f.lineTo (R[i]); f.closeSubPath(); tint (f, .13f); Path e; for (auto* z : { L, R }) { e.startNewSubPath (z[6]); for (int i = 7; i <= 30; ++i) e.lineTo (z[i]); } g.setColour (cream); line (g, e, 4);
        };
        auto shoe = [&] (float x, float y, float k) { auto claw = [&] (float o) { Path p; p.startNewSubPath (-10 + o, -1); p.cubicTo (-3 + o, 2, 4 + o, 1, 9 + o, -3); p.cubicTo (13 + o, 6, 18 + o, 14, 24 + o, 25); p.lineTo (-14 + o, 25); p.cubicTo (-15 + o, 16, -13 + o, 8, -10 + o, -1); p.closeSubPath(); p.applyTransform (AffineTransform::scale (k).translated (x + OX, y)); return p; }; const auto away = claw (8), front = claw (0); tint (away, .12f); g.setColour (cream); line (g, away, 4); tint (front, .55f, hoof); g.setColour (cream); line (g, front, 4); };
        leg ({ { 192, 62 + by }, { 194, 108 + by * .6f }, { 191, 146 + by * .3f }, { 193, 182 } }, { 22, 20, 11, 9.5f, 6.5f, 6.5f, 8.5f }); shoe (194, 179, .92f); leg ({ { 80, 60 + by }, { 61, 122 + by * .5f }, { 76, 178 } }, { 35, 30, 15, 10.5f, 7.5f, 7, 9.5f }); shoe (77, 178, .98f);
        // Schwanz: haengt, holt aus, trifft
        const float act = ease ((1.3f - jmin (a, nx < .3f ? 0.0f : 9.0f)) / .5f), s = jmax (ease (1 - a / .11f), ease (1 - nx / .06f)), sw = std::sin (T * (st > .3f ? .9f : 1.7f)) * (7 + 14 * dr), top = CY - 4 - (1 - nearby) * 20 * .83f - 12; const P R (OX + 43, 58 + by), E (mix (mix (OX + 14 - sw, OX + 34 + sw * .6f * dr, act), HX + 40, s), mix (mix (148, 78, act), top, s)), c1 (R.x - 24, R.y - mix (4, 13, act)), c2 (E.x + mix (mix (6, -10, act), 26, s), E.y - mix (mix (44, 10, act), 24, s));
        { Path p; p.startNewSubPath (R); p.cubicTo (c1, c2, E); g.setColour (cream); line (g, p, 9); g.setColour (Colour (0xff3a4654)); line (g, p, 3.5f); Path q; q.startNewSubPath (-4, -4); q.cubicTo (-14, 6, -11, 18, -3, 28); q.lineTo (0, 20); q.lineTo (5, 30); q.lineTo (6, 20); q.lineTo (12, 24); q.cubicTo (14, 12, 11, 4, 4, -4); q.closeSubPath(); q.applyTransform (AffineTransform::rotation (std::atan2 (E.y - c2.y, E.x - c2.x) - 1.57f).translated (E)); tint (q, 1, hoof); g.setColour (cream); line (g, q, 3); }
        g.setGradientFill (ColourGradient (dark, 396, 0, dark.withAlpha (0.0f), 366, 0, false)); g.fillRect (364, 32, 42, 196); g.setGradientFill (ColourGradient (dark, 0, 34, dark.withAlpha (0.0f), 0, 52, false)); g.fillRect (200, 30, 206, 24);
    }
    // Kuh aus: jede Hihat als klare Linie, oben links, unten rechts. Erscheint mit dem Schlag und verblasst mit dem DECAY. Zeitachse vorn gedehnt
    void wave (Graphics& g) const
    {
        const float X0 = 62, XW = 332, Y = 128, TT = 1.6f; g.setColour (lineLit); straight (g, X0, Y, X0 + XW, Y, 1.6f);
        for (int h = 0; h < 2; ++h)
        {
            const auto k = look (h); const float len = (float) proc.seconds (h), a = age[h]; const bool live = rolling || a < 2; const int N = roundToInt ((40 + k.tune * 88) * (.3f + .7f * k.cut)); float al = std::exp (-a / (h ? .05f + len * .6f : len * .45f)); if (h == 0 && gr.choke && gr.openType != kRide && hitVel[1] > .5f && age[1] < a) al *= std::exp (-age[1] / jmax (.04f, (float) releaseOf (0, gr.openType, set.od)));
            const float amp = 86 * (live ? .45f + .55f * hitVel[h] : 1.0f) * (live ? .55f + .45f * al : 1.0f); al = jmax (al, live ? 0.0f : .55f); if (al < .015f) continue;
            std::vector<P> pt; int end = 2; auto T = [&] (int i) { return TT * std::pow ((float) i / (float) N, 2.2f); }; for (int i = 0; i < N; ++i) { const int s = i % 2; const float q = jmin (1.05f, std::pow (at (peak[h][s], T (i), T (i + 1)) / .9f, .7f)) * (1 - k.col * .75f * (float) hash (i, h, 3, 1)) * jmin (1.0f, std::pow ((float) (N - i) / ((float) N * .35f), .8f)); pt.push_back ({ X0 + ((float) i + .5f) / (float) N * XW, Y + (s ? 1.0f : -1.0f) * q * amp }); if (q >= .03f) end = i + 1; }
            auto path = [&] (float dx) { Path p; p.startNewSubPath (X0, Y); P last (X0, Y); for (int i = 0; i < end; ++i) { const P b = pt[(size_t) i]; if (k.dirt > .6f) { p.lineTo (b.x + dx - 1, b.y); p.lineTo (b.x + dx + 1, b.y); } else { const float m = (last.x + b.x) / 2 + dx; p.cubicTo (m, last.y, m, b.y, b.x + dx, b.y); } last = b; } return p; };
            if (k.wide > .02f) { g.setColour (ghost.withAlpha (al * .7f)); line (g, path (3 + k.wide * 9), 1.6f); } const auto p = path (0); auto ink = hot (Y, 66, ofHat[h], k.dirt); ink.multiplyOpacity (al); auto soft = ink; soft.multiplyOpacity (.2f); g.setGradientFill (soft); line (g, p, 8); g.setGradientFill (ink); line (g, p, 2.4f);
            if (k.tak > .02f) { g.setColour (Colours::white.withAlpha (al)); straight (g, X0, Y - amp * k.tak, X0, Y + amp * k.tak, 2 + k.tak * 3); }
        }
    }

    //==========================================================================
    static void box (Graphics& g, const String& t, float x, float y, float w, bool lit = false) { const Rectangle<float> r (x, y, w, 21); if (lit) { g.setColour (orange); g.fillRoundedRectangle (r.expanded (1), 5); } else { g.setColour (Colour (0xff5d7891)); g.drawRoundedRectangle (r, 5, 2); } text (g, t, x + w / 2, y + 16, lit ? dark : cream, 18, 1); }
    // Was gespielt ist, zeigt schon den naechsten Takt: das Bild wandert mit, statt am Taktanfang zu springen
    int offset (double p) const { const double s = std::floor (ph); return ph < 0 ? 0 : p < s - 4 ? 1 : p > s + 11 && bar > 0 ? -1 : 0; }
    double curve (double p) const { return lfoAt (gr, (double) (bar + offset (std::floor (p))) * 16 + p); }
    void paintMain (Graphics& g) override
    {
        if (proc.cow) cow (g); else wave (g);
        text (g, "COW", 9, 193, proc.cow ? cream : lilac, 18); g.setColour (proc.cow ? orange : slate); g.fillRoundedRectangle (9, 200, 34, 15, 7.5f); g.setColour (proc.cow ? dark : lilac); g.fillEllipse (Rectangle<float> (10, 10).withCentre ({ proc.cow ? 35.0f : 17.0f, 207.5f }));
        const bool fill = filling (gr, bar, 8); const float dim = seq || rolling ? 1.0f : .4f;
        for (int h = 0; h < 2; ++h)
        {
            const float o = 96.0f * (float) h; const Rectangle<float> r (420, 37 + o, 668, 90); g.setColour (ofHat[h].withAlpha (.07f)); g.fillRoundedRectangle (r, 8); g.setColour (ofHat[h].withAlpha (.45f)); g.drawRoundedRectangle (r, 8, 1.5f);
            if (fill) { const float a = gr.held ? 0.0f : 8.0f; g.setColour (coral.withAlpha (.16f)); g.fillRect (TX + a * TS, 43 + o, (16 - a) * TS, 54.0f); text (g, "FILL " + String (kFills[gr.fill]), TX + 16 * TS - 2, 116 + o, rose, 18, 2); }
            for (int s = 0; s <= 16; ++s) { g.setColour (s % 4 ? lineDark : lineLit); const float w = s % 4 ? 1.0f : 1.6f; g.fillRect (TX + (float) s * TS - w / 2, 43 + o, w, 54.0f); } g.setColour (lineLit); g.fillRect (TX, lane[h] - .8f, 16 * TS, 1.6f);
        }
        { Graphics::ScopedSaveState save (g); RectangleList<int> clip; clip.add ({ (int) TX - 6, 40, (int) (16 * TS) + 12, 60 }); clip.add ({ (int) TX - 6, 136, (int) (16 * TS) + 12, 60 }); g.reduceClipRegion (clip); beats (g, dim); }
        const float move = jmax ((float) set.swirl, (float) gr.graze); if (move > .01f) text (g, "MOVE " + String (kShapes[gr.shape]) + " / " + kRates[gr.rate].name, 430, 27, glow, 21);
        if (ph >= 0) { g.setColour (coral); for (float y : { 41.0f, 137.0f }) g.fillRect (TX + ph * TS - 1.25f, y, 2.5f, 58.0f); }
        box (g, "DRAG MIDI", 669, 9, 94);
        box (g, "SEQ", 776, 9, 48, seq);
        for (int h = 0; h < 2; ++h)
        {
            const float o = 96.0f * (float) h; const Colour c = ofHat[h]; text (g, hatName[h], 430, 62 + o, c, 23); box (g, "CLEAR", 430, 71 + o, 58); text (g, "RUN", 430, 118 + o, c, 22); box (g, "", 500, 102 + o, 78); text (g, runOf (h, proc.style[(size_t) h]).name, 532, 118 + o, cream, 18, 1); { Path p; p.addTriangle (564, 110 + o, 573, 110 + o, 568.5f, 116 + o); g.setColour (c); g.fillPath (p); }
            text (g, "BUSY", 594, 118 + o, lilac, 19); for (int i = 0; i < 14; ++i) { const float t = 5 + (float) i * .9f; g.setColour (i < roundToInt (proc.busy[(size_t) h] * 14) ? c : Colour (0xff2c3e50)); g.fillRect (636 + (float) i * 9, 121 + o - t, 6.0f, t); } g.setColour (c); g.fillRoundedRectangle (776, 101 + o, 84, 22, 5); text (g, "NEW RUN", 818, 118 + o, dark, 20, 1);
        }
        for (int i = 0; i < 2; ++i) { const float n = jlimit (0.0f, 21.0f, (Decibels::gainToDecibels (level[i], -90.0f) + 42) / 2); for (int j = 0; j < 21; ++j) { g.setColour ((float) j < n ? (j > 18 ? coral : j > 14 ? orange : yellow) : button); g.fillRect (1114 + (float) i * 38, 188 - (float) j * 7, 32.0f, 5.0f); } }
        const float top = Decibels::gainToDecibels (jmax (level[0], level[1]), -90.0f); text (g, top < -60 ? String ("-INF DB") : String (top, 1) + " DB", 1149, 215, cream, 19, 1); header (g, turnBox (0).getX() - 18, proc.tell (HP::Swing), over < 0 ? String() : over ? "REDO" : "UNDO"); for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, i ? proc.canRedo() : proc.canUndo()); if (menu != None) paintMenu (g);
    }
    // Jeder Schlag dort, wo er wirklich kommt, so lang, wie er klingt
    void beats (Graphics& g, float dim) const
    {
        std::vector<Event> ev; for (int s = 0; s < kSteps; ++s) { Events e; events (beat, gr, bar + offset (s), s, e); ev.insert (ev.end(), e.begin(), e.end()); } std::stable_sort (ev.begin(), ev.end(), [] (const Event& a, const Event& b) { return a.echo && ! b.echo; });
        const Look L[2] = { look (0), look (1) }; const float ty[2] = { lane[0] - (L[0].tune - .5f) * 7, lane[1] - (L[1].tune - .5f) * 7 }; const float dr = (float) gr.drunk, st = (float) gr.stoned; const double px = TS / d;   // px: Bildpunkte je Sekunde
        for (auto& e : ev)
        {
            const double p = e.p >= 16 ? std::fmod (e.p, 16.0) : e.p; const int h = e.h; Look k = L[h]; k.col = jlimit (0.0f, 1.0f, k.col + e.mv * .3f); const float x = TX + (float) p * TS, y = ty[h] - e.tune * .9f, sw = (float) set.swirl * (float) swirlOf (set.swirlOn, h), len = (float) (proc.seconds (h) * e.dec * px * 1.5); float c0 = 1e9f, c1 = 1e9f;
            if (! e.echo && ! h) for (auto& q : ev) { if (q.echo) continue; if (q.h && gr.choke && gr.openType != kRide && q.v > .5f && q.p > e.p + .15) c0 = jmin (c0, (float) (q.p - e.p) * TS); if (! q.h && q.p > e.p + .02) c1 = jmin (c1, (float) (q.p - e.p) * TS); }
            const float t0 = (float) (releaseOf (0, gr.openType, set.od) * px), t1 = (float) (releaseOf (1, gr.openType, set.od) * px), cut = jmin (len, 16 * TS - (float) p * TS + 8, c0 + t0 * 4, c1 + t1 * 3), since = ph >= 0 ? (ph - (float) p) * (float) d : 9.0f, lit = since >= 0 && since < .25f ? 1 - since / .25f : 0;
            // Striche: eng = hoch gestimmt, unregelmaessig = Rauschen. Oben linker, unten rechter Kanal, bei WIDE rueckt die zweite Hat ab
            const float w = 5 - k.tune * 2.8f, vg = std::pow (e.v, 1.4f), gap = k.wide * 3, sh = k.wide * 5, lw = w * .52f; const double tm = 1 / px / e.dec; float top = 0; Path s; int i = 0;
            for (float u = 0; u <= cut; u += w, ++i)
            {
                float a = vg * (u > c0 ? std::exp (-(u - c0) / t0) : 1.0f) * (u > c1 ? std::exp (-(u - c1) / t1) : 1.0f); if (sw > .01f) a *= std::pow (1 - sw * .8f * (.5f + .5f * std::sin ((x + u) * .22f + (float) lfoAt (gr, (double) (bar + offset (std::floor (p))) * 16 + (x + u - TX) / TS) * 7)), 1.6f);
                const float up = std::pow (at (peak[h][0], u * tm, (u + w) * tm) * a / .5f, .6f) * (1 - k.col * .8f * (float) hash (i, h, 5, 1)) * 22, dn = std::pow (at (peak[h][1], u * tm, (u + w) * tm) * a / .5f, .6f) * (1 - k.col * .8f * (float) hash (i, h, 6, 1)) * 22, yy = y + dr * 3.5f * std::sin ((x + u) * .045f + time * 3.1f) + st * 2.5f * std::sin ((x + u) * .02f + time * 1.2f);
                if (i < 8) top = jmax (top, up); if (up > .5f) s.addRectangle (x + u - lw / 2, yy - gap - up, lw, up); if (dn > .5f) s.addRectangle (x + u + sh - lw / 2, yy + gap, lw, dn);
            }
            auto ink = hot (ty[h], 24, ofHat[h], k.dirt); ink.multiplyOpacity ((e.echo ? .3f : .72f + lit * .28f) * dim); g.setGradientFill (ink); g.fillPath (s); if (lit > .02f && ! e.echo) { g.setColour (Colours::white.withAlpha (lit * .7f)); g.fillPath (s); }
            if (e.echo) continue; const float hh = 24 * std::pow (vg * jmin (1.0f, std::pow (k.lev / .75f, 2.4f)), .6f); if (k.tak > .02f) { const float t = 1 + k.tak * 1.8f; g.setColour (Colours::white.withAlpha (dim)); g.fillRect (x - t / 2, y - hh * k.tak, t, 2 * hh * k.tak); } if (e.acc) { g.setColour (cream.withAlpha (dim)); g.fillEllipse (Rectangle<float> (5.2f, 5.2f).withCentre ({ x, y - gap - jmax (top, hh * k.tak) - 3 })); }
        }
        // SWIRL und GRAZE: der LFO als Linie ueber beiden Feldern, unten gespiegelt, weil die geschlossene Hat gegenlaeuft
        for (int h = 0; h < 2; ++h)
        {
            const int off = h ? 0 : 2; const float move = jmax (set.swirlOn == off ? 0.0f : (float) set.swirl, gr.grazeOn == off ? 0.0f : (float) gr.graze); if (move < .01f) continue;
            const float z = (8 + move * 14) * (h ? -1.0f : 1.0f); Path p; int last = 9; for (int i = 0; i <= 288; ++i) { const double q = jmin (15.999, i / 18.0); const int n = offset (std::floor (q)); const P a (TX + (float) i * 2, lane[h] - (float) curve (q) * z); if (n == last) p.lineTo (a); else p.startNewSubPath (a); last = n; }
            g.setColour (dark.withAlpha (.55f)); line (g, p, 5); g.setColour (glow); line (g, p, 2); if (ph >= 0) { g.setColour (Colours::white); g.fillEllipse (Rectangle<float> (9, 9).withCentre ({ TX + ph * TS, lane[h] - (float) curve (jmin (15.999f, ph)) * z })); }
        }
    }
    void paintMenu (Graphics& g) const
    {
        const auto b = menuBox(); const int h = menuHat(); const Colour c = ofHat[h]; g.setColour (Colour (0xff0e1722)); g.fillRoundedRectangle (b, 8); g.setColour (c); g.drawRoundedRectangle (b.reduced (1), 8, 2); const int n = menuSize(), y0 = menu - Layer1, now = runs() ? proc.style[(size_t) h] : layers() ? (proc.layerOn (y0) ? proc.pick (y0 ? HP::BType : HP::AType) : kTypes) : proc.pick (h ? HP::CType : HP::OType);
        for (int i = 0; i < n; ++i) { const auto r = menuItem (i); const bool on = i == now; g.setColour (on ? c : button); g.fillRoundedRectangle (r, 5); const bool none = ! runs() && i == kTypes; const String a = runs() ? runOf (h, i).name : none ? "OFF" : kType[i].name, t = runs() ? runOf (h, i).hint : none ? "NO LAYER" : kType[i].hint; const float y = r.getCentreY(); text (g, a, r.getCentreX(), y - 1, on ? dark : cream, runs() ? 23.0f : 25.0f, 1); text (g, t, r.getCentreX(), y + 15, on ? dark : ghost, 16, 1); }
        const auto r = menuDone(); text (g, layers() ? "LAYER " + String (y0 + 1) : String (hatName[h]) + (runs() ? " RUN" : " HAT"), b.getX() + 12, r.getBottom() - 6, c, 21); g.setColour (c); g.fillRoundedRectangle (r, 5); text (g, "DONE", r.getCentreX(), r.getBottom() - 7, dark, 21, 1);
    }

    //==========================================================================
    void say (int h, const String& t) { message (String (hatName[h]) + " RUN " + runOf (h, proc.style[(size_t) h]).name, t); }
    void setBusy (float x) { const float v = jlimit (0.0f, 1.0f, (x - busy (0).getX()) / busy (0).getWidth()); auto& q = proc.busy[(size_t) held]; if (std::abs (v - q) < .004f) return; q = v; proc.run (held, false); say (held, "BUSY " + String (roundToInt (v * 100)) + "%"); }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; held = -1; midi = false;
        if (menu != None)
        {
            const int h = menuHat(); if (menuDone().contains (p)) { menu = None; return; }
            for (int i = 0; i < menuSize(); ++i) if (menuItem (i).contains (p)) { if (runs()) { proc.style[(size_t) h] = i; proc.run (h, false); say (h, "BUSY " + String (roundToInt (proc.busy[(size_t) h] * 100)) + "%"); if (! proc.rolling.load()) proc.taste(); } else if (layers()) ed.setLayer (menu - Layer1, i < kTypes ? i : -1); else ed.setType (h, i); return; }
            if (menuBox().contains (p)) return; menu = None;
        }
        if (const int t = turnAt (p); t >= 0) { ed.undo (t == 1); return; } if (cowChip().contains (p)) { ed.showCow (proc.cow == 0); return; } if (midiChip().contains (p)) { midi = true; return; } if (seqChip().contains (p)) { const bool on = ! proc.on ("seq"); proc.setParam ("seq", on ? 1.0f : 0.0f); message ("SEQUENCER", on ? "ON" : "OFF, NOTES ONLY"); return; }
        for (int h = 0; h < 2; ++h)
        {
            if (clear (h).contains (p)) { proc.edit ([h] (Pattern& b) { b.c[(size_t) h] = {}; }); message (hatName[h], "CLEARED"); return; } if (style (h).contains (p)) { menu = h ? ClosedRun : OpenRun; return; } if (busy (h).contains (p)) { held = h; setBusy (p.x); return; }
            if (fresh (h).contains (p)) { proc.run (h, true); say (h, "FRESH"); proc.taste(); return; } if (Rectangle<float> (TX - 6, 40 + 96.0f * (float) h, 16 * TS + 12, 60).contains (p)) { proc.one (h, 1); return; }
        }
        if (p.x < 404 && p.y > 34) proc.one (p.x < 180 ? 0 : 1, 1);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (browser) return; if (held >= 0) setBusy (e.position.x);
        if (midi && e.getDistanceFromDragStart() > 6) { midi = false; const auto f = proc.writeMidi(); if (f.existsAsFile()) { message (proc.on ("seq") ? "MIDI" : "MIDI", proc.on ("seq") ? "NOW SWITCH SEQ OFF" : "READY"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } else message ("MIDI", "COULD NOT SAVE"); }
    }
    void mouseUp (const MouseEvent&) override { if (midi) message ("DRAG MIDI", "DRAG ME INTO A TRACK"); midi = false; held = -1; }

    HayEditor& ed; HayProcessor& proc; int menu = None, held = -1; bool midi = false, rolling = false, seq = true; Settings set; Groove gr; Pattern beat; Engine scout; float peak[2][2][1000] = {}; String peakKey; double lastMs = 0, peakMs = 0, pos = -1, d = .125; int64 bar = 0; float ph = -1, time = 0, nearby = .35f, next = 9, age[2] = { 9, 9 }, hitVel[2] = { 1, 1 }, level[2] = {}; double played[2][16] = {}; float playedVel[2][16] = {};
};

//==============================================================================
// Eine Reihe mit 16 Tasten. Tippen: an, aus. Hoch und runter ziehen: Lautstaerke. Seitlich: malen oder radieren. Rechtsklick, Shift oder lange halten: Roll
// Kleiner schwarzer Schieber mit drei Stellungen: welche Hat sich bewegt
struct HayEditor::Slide : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Slide (HayEditor& e, int i) : ed (e), k (i ? HP::GrazeOn : HP::SwirlOn), name (i ? "GRAZE" : "SWIRL") { setTitle (name + " on which hat"); setTooltip ("Which hat " + name + " moves. Left: 1, the open one. Middle: both. Right: 2, the closed one"); setMouseCursor (MouseCursor::LeftRightResizeCursor); at = (float) ed.proc.pick (k); }
    void arrow (int d, bool) override { ed.nudged(); set (ed.proc.pick (k) + d); }
    void set (int v) { v = jlimit (0, 2, v); if (v != ed.proc.pick (k)) ed.proc.setKnob (k, (float) v); ed.say (name, ed.proc.tell (k)); }
    void mouseDown (const MouseEvent& e) override { set ((int) (e.position.x / (float) getWidth() * 3)); }
    void mouseDrag (const MouseEvent& e) override { const int v = jlimit (0, 2, (int) std::floor (e.position.x / (float) getWidth() * 3)); if (v != ed.proc.pick (k)) set (v); }
    void tick() { const float to = (float) ed.proc.pick (k); if (std::abs (to - at) < .01f) { if (! approximatelyEqual (to, at)) { at = to; repaint(); } return; } at += (to - at) * .5f; repaint(); }
    void paint (Graphics& g) override
    {
        const Rectangle<float> slot (5, 4, 28, 12); g.setColour (Colours::white.withAlpha (.5f)); g.fillRoundedRectangle (slot.expanded (1).translated (0, 1.5f), 4); g.setColour (Colour (0xff0c0b0d)); g.fillRoundedRectangle (slot.expanded (1), 4); g.setGradientFill (ColourGradient (Colour (0xff020203), 0, 4, Colour (0xff1d1c20), 0, 16, false)); g.fillRoundedRectangle (slot, 3);
        const Rectangle<float> cap (6 + at * 7.5f, 2, 11, 16); g.setColour (Colours::black.withAlpha (.45f)); g.fillRoundedRectangle (cap.expanded (1).translated (1, 1.5f), 3.5f); g.setColour (Colour (0xff08070a)); g.fillRoundedRectangle (cap.expanded (1), 3.5f);
        ColourGradient c (Colour (0xff55535a), 0, 2, Colour (0xff0e0d10), 0, 18, false); c.addColour (.55, Colour (0xff1c1b1f)); g.setGradientFill (c); g.fillRoundedRectangle (cap, 2.5f);
        for (int i = 0; i < 3; ++i) { const float x = cap.getX() + 2 + (float) i * 3; g.setColour (Colours::black.withAlpha (.55f)); g.fillRect (x, cap.getY() + 2, 1.0f, 12.0f); g.setColour (Colours::white.withAlpha (.16f)); g.fillRect (x + 1, cap.getY() + 2, 1.0f, 12.0f); } g.setColour (Colours::white.withAlpha (.35f)); g.fillRect (cap.getX() + 2, cap.getY() + .5f, 7.0f, 1.0f);
        if (arrowOn) { Path l; l.addRoundedRectangle (cap.getCentreX() - 1, cap.getY() + 2, 2, 12, 1); copycow::ArrowKeys::glow (g, l, 2); }
    }
    HayEditor& ed; const int k; const String name; float at = 1;
};
struct HayEditor::Keys : Component, SettableTooltipClient, private Timer
{
    Keys (HayEditor& e, int hat) : ed (e), h (hat) { setMouseCursor (MouseCursor::PointingHandCursor); setTitle (String (hatName[hat]) + " steps"); setTooltip ("Click: on, off. Drag up or down: volume. Drag sideways: paint or erase. Right-click, Shift-click or hold: roll"); }
    static constexpr float top = 5; int stepAt (float x) const { for (int s = 0; s < 16; ++s) if (x >= stepX (s) - 3 && x < stepX (s) + 39) return s; return -1; }
    bool hitTest (int x, int y) override { return y < 112 && stepAt ((float) x) >= 0; }
    void tick()
    {
        beat = ed.proc.pattern(); const auto& st = *ed.stage; const double ms = st.lastMs; const int pos = st.rolling ? (int) st.ph : -1; bool moved = false;
        for (int s = 0; s < 16; ++s)
        {
            // Beim Schlag springt das Licht auf die Lautstaerke, die wirklich gespielt wird, danach zurueck auf die eingestellte
            const auto& c = beat.c[(size_t) h][(size_t) s]; const float a = (float) (ms - st.played[h][s]) / 1000; const bool real = st.rolling && a >= 0 && a < .3f; const float v = real ? st.playedVel[h][s] : c.v, l = v > .01f ? 4 + v * 44 : 0, g = s == pos ? jmax (.2f, real ? st.playedVel[h][s] * std::exp (-a * 9) : 0.0f) : 0;
            lit[s] += (l - lit[s]) * .6f; if (std::abs (l - lit[s]) < .3f) lit[s] = l; if (std::abs (lit[s] - seen[s]) > .2f || std::abs (g - flash[s]) > .02f || ! (c == drawn.c[(size_t) h][(size_t) s])) { moved = true; seen[s] = lit[s]; flash[s] = g; }
        }
        if (moved) { drawn = beat; repaint(); }
    }
    void paint (Graphics& g) override
    {
        for (int s = 0; s < 16; ++s)
        {
            const auto& c = drawn.c[(size_t) h][(size_t) s]; const bool on = c.v > 0, alt = s / 4 % 2; const float push = s == down ? 3.0f : 0; Rectangle<float> r (stepX (s), top + push, 36, 82);
            for (int i = 4; i > 0; --i) { g.setColour (Colours::black.withAlpha (.13f)); g.fillRoundedRectangle (r.translated (1, 4 - push).expanded ((float) i * 1.1f), 7); } g.setColour (Colour (0xff1a232e)); g.fillRoundedRectangle (r.expanded (2), 7.5f);
            const auto& face = cap[h][alt ? 1 : 0][on ? 1 : 0]; const Colour a = face[0], b = face[1]; g.setGradientFill (ColourGradient (a, 0, r.getY(), b, 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 6);
            { Graphics::ScopedSaveState save (g); Path k; k.addRoundedRectangle (r, 6); g.reduceClipRegion (k); g.setColour (Colours::white.withAlpha (.65f)); g.fillRect (r.withHeight (1.5f)); g.setColour (Colours::black.withAlpha (.2f)); g.fillRect (r.withTop (r.getBottom() - (push > 0 ? 1.0f : 4.0f))); }
            // Fenster mit dem Licht, bei Rolls geteilt
            const Rectangle<float> w (r.getX() + 5, r.getY() + 5, 26, 48); g.setColour (Colours::white.withAlpha (.5f)); g.fillRoundedRectangle (w.translated (0, 1), 4); g.setGradientFill (ColourGradient (Colour (0xff070b10), 0, w.getY(), Colour (0xff161f2a), 0, w.getBottom(), false)); g.fillRoundedRectangle (w, 4);
            if (lit[s] > .5f) { Graphics::ScopedSaveState save (g); Path k; k.addRoundedRectangle (w, 4); g.reduceClipRegion (k); const auto l = w.withTop (w.getBottom() - lit[s]); const auto& L = lamp[h]; g.setColour (L.low.withAlpha (.16f)); g.fillRect (w); if (c.n > 1) { const float z = 28.0f / (float) c.n; for (int i = 0; i < c.n; ++i) { g.setColour (L.mid); g.fillRect (l.getX() + (float) i * z, l.getY(), z - 2, l.getHeight()); } } else { ColourGradient q (c.v >= .995f ? Colours::white : L.top, 0, l.getY(), L.low, 0, l.getBottom(), false); if (c.v >= .995f) q.addColour (.22, L.top); g.setGradientFill (q); g.fillRect (l); } }
            handText (g, String (s + 1), r.getCentreX(), r.getBottom() - 15, 16, 1, Colour (0xff1a2836), .4f); if (flash[s] > .01f) { g.setColour (Colours::white.withAlpha (jmin (1.0f, flash[s] * .55f))); g.fillRoundedRectangle (r, 6); g.setColour (Colours::white.withAlpha (jmin (1.0f, flash[s]))); g.drawRoundedRectangle (r.expanded (1), 7, 2); }
            // Kleiner Schalter darunter: wie viele Schlaege der Step hat
            const Rectangle<float> chip (stepX (s), 92.0f + (s == pressed ? 1.0f : 0.0f), 36, 16); g.setColour (Colours::white.withAlpha (.4f)); g.fillRoundedRectangle (chip.expanded (1).withY (92.5f), 5); g.setColour (Colour (0xff08070a)); g.fillRoundedRectangle (chip.expanded (1), 5); ColourGradient q (Colour (0xff37353b), 0, chip.getY(), Colour (0xff0d0c0f), 0, chip.getBottom(), false); q.addColour (.6, Colour (0xff17161a)); g.setGradientFill (q); g.fillRoundedRectangle (chip, 4); g.setColour (Colours::white.withAlpha (.28f)); g.fillRect (chip.getX() + 3, chip.getY(), 30.0f, 1.0f);
            for (int i = 0; i < 4; ++i) { const Point<float> m (chip.getX() + 7.5f + (float) i * 7, chip.getCentreY()); const bool l = on && i < c.n; if (l) { g.setColour (lamp[h].mid.withAlpha (.33f)); g.fillEllipse (Rectangle<float> (9, 9).withCentre (m)); } g.setColour (l ? lamp[h].mid : Colour (0xff4a5563)); g.fillEllipse (Rectangle<float> (5, 5).withCentre (m)); }
        }
    }
    float vel (int s) const { return ed.proc.pattern().c[(size_t) h][(size_t) s].v; }
    template <typename F> void change (F&& f) { ed.proc.edit ([&] (Pattern& b) { f (b.c[(size_t) h]); }); beat = ed.proc.pattern(); }
    void toggle (int s) { const bool on = vel (s) > 0; change ([&] (auto& r) { r[(size_t) s] = on ? Cell {} : Cell { kNormal, 1, 1 }; }); if (! on) ed.proc.one (h, kNormal); }
    void roll (int s, int n) { change ([&] (auto& r) { auto& c = r[(size_t) s]; if (c.v <= 0) c.v = kNormal; c.n = n; }); ed.say ("ROLL", n > 1 ? String (n) + " HITS" : String ("1 HIT")); }
    int rollsOf (int s) const { return ed.proc.pattern().c[(size_t) h][(size_t) s].n; }
    void mouseDown (const MouseEvent& e) override
    {
        const int s = stepAt (e.position.x); if (s < 0) return; first = -1; if (e.position.y > 90) { const int n = rollsOf (s); pressed = s; roll (s, e.mods.isPopupMenu() ? (vel (s) > 0 ? (n + 2) % 4 + 1 : 4) : vel (s) > 0 ? n % 4 + 1 : 2); repaint(); return; } if (e.mods.isPopupMenu() || e.mods.isShiftDown()) { roll (s, vel (s) > 0 ? rollsOf (s) % 4 + 1 : 2); return; }
        first = down = s; was = vel (s); mode = 0; if (was <= 0) toggle (s); startTimer (420); repaint();
    }
    void timerCallback() override { stopTimer(); if (first >= 0 && mode == 0) { mode = 3; roll (first, rollsOf (first) % 4 + 1); } }
    void mouseDrag (const MouseEvent& e) override
    {
        if (first < 0) return; const float dx = (float) e.getDistanceFromDragStartX(), dy = (float) -e.getDistanceFromDragStartY(); if (mode == 0) { if (std::abs (dy) > 7 && std::abs (dy) > std::abs (dx)) mode = 2; else if (std::abs (dx) > 18) mode = 1; if (mode) stopTimer(); if (mode == 1 && was > 0) change ([&] (auto& r) { r[(size_t) first] = {}; }); }
        if (mode == 2) { const float x = jlimit (.15f, 1.0f, (was > 0 ? was : kNormal) + dy / 75), v = x > .94f ? 1 : x; change ([&] (auto& r) { r[(size_t) first].v = v; }); ed.say ("STEP " + String (first + 1), v >= 1 ? String ("ACCENT") : String (roundToInt (v * 100)) + "%"); }
        if (mode == 1) if (const int s = stepAt (e.position.x); s >= 0 && (vel (s) > 0) == (was > 0)) change ([&] (auto& r) { r[(size_t) s] = was > 0 ? Cell {} : Cell { kNormal, 1, 1 }; });
    }
    void mouseUp (const MouseEvent&) override { stopTimer(); if (first >= 0 && mode == 0 && was > 0) toggle (first); first = down = pressed = -1; repaint(); }
    String getTooltip() override { return getMouseXYRelative().y > 90 ? String ("Hits in this step. Click through 1, 2, 3 and 4. Right-click goes back. On an empty step it starts with 2") : SettableTooltipClient::getTooltip(); }
    HayEditor& ed; const int h; Pattern beat, drawn; float lit[16] = {}, seen[16] = {}, flash[16] = {}, was = 0; int first = -1, down = -1, pressed = -1, mode = 0;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
HayEditor::HayEditor (HayProcessor& p) : CowEditor (p, 996, "HAY-HAT", "TSS TSS MOO", { PIC (metall), PIC (holz), PIC (fell), PIC (an) })
{
    if (proc.cow < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.cow = a.getUserSettings()->getIntValue ("cow", 1) ? 1 : 0; }
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), 130); for (int h = 0; h < 2; ++h) { keys[(size_t) h] = std::make_unique<Keys> (*this, h); place (*keys[(size_t) h], { 535, 415 + 256 * h, 702, 112 }); }
    auto put = [this] (int k, const char* label, float kx, float ky, float r, float ly, const char* name, const char* tip, int snap = 0, float shift = 0) { const String id = HP::knobId (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, ky, r, ly, ky < 800 ? 16.5f : 18.0f, name, tip }); specs.back().snap = snap; specs.back().shift = shift; };
    for (int h = 0; h < 2; ++h)
    {
        const float o = 256.0f * (float) h; const bool c = h == 1; auto one = [&] (int k, const char* label, float kx, const char* name, const char* tip, bool low = false) { put (k + (c ? HP::CType : 0), label, kx, (low ? 491 : 422) + o, 22, (low ? 526 : 456) + o, name, tip); };
        one (HP::OTune, "TUNE", 188, c ? "CLOSED TUNE" : "OPEN TUNE", "Pitch of the hat. The middle is the original tuning"); one (HP::ODecay, "DECAY", 290, c ? "CLOSED DECAY" : "OPEN DECAY", c ? "Length of the closed hat. Far left is just a tick" : "How long the open hat rings out. Far right it swings out long. RIDE rings much longer"); put (c ? HP::CCut : HP::OCut, "CUT", 188, 491 + o, 22, 526 + o, c ? "CLOSED CUT" : "OPEN CUT", "High cut. Turn left for a darker, duller hat. Far right it is off"); one (HP::OColor, "COLOR", 392, c ? "CLOSED COLOR" : "OPEN COLOR", "Left: metal. Right: airy noise");
        one (HP::ODirt, c ? "TAK" : "DIRT", 494, c ? "TAK" : "DIRT", c ? "The stick on the hat. More is harder and woodier. 0 is off" : "Drives the open hat, from clean to filthy. The tail stays dense"); put (c ? HP::CPan : HP::OPan, "PAN", 392, 491 + o, 22, 526 + o, c ? "CLOSED PAN" : "OPEN PAN", c ? "Places the closed hat left or right. Double click for the centre" : "Places the open hat left or right. Double click for the centre"); one (HP::OWide, "WIDE", 290, c ? "CLOSED WIDE" : "OPEN WIDE", "Adds a second, slightly different hat, one left, one right. Safe in mono. 0 is mono", true); one (HP::OLevel, "LEVEL", 494, c ? "CLOSED LEVEL" : "OPEN LEVEL", c ? "How loud the closed hat is" : "How loud the open hat is", true);
        const String id = HP::knobId (c ? HP::CType : HP::OType); addKnob ({ [] { return String(); }, [id] { return id; }, 98, 466 + o, 30, 0, 18, c ? "CLOSED HAT" : "OPEN HAT", "Type of the hat, from 808 and 909 to RIDE. Drag to turn, click to see all of them" }); auto& s = specs.back(); s.strip = picture (BinaryData::nase_png, BinaryData::nase_pngSize); s.steps = kTypes; s.half = 32; s.next = [this, h] { stage->open (Stage::OpenType + h); };
        addPress ({ 58, 496 + 256 * h, 80, 25 }, String (hatName[h]) + " type", [this, h] { stage->open (Stage::OpenType + h); }, "Type of the hat. Click to see all of them");
    }
    // Zwei Layer auf dem Blech der offenen
    for (int i = 0; i < 2; ++i)
    {
        const float o = 616.0f * (float) i; const int k = i * 6; static const char* const n[2][6] = { { "LAYER 1", "LAYER 1 TUNE", "LAYER 1 DECAY", "LAYER 1 COLOR", "LAYER 1 PAN", "LAYER 1 LEVEL" }, { "LAYER 2", "LAYER 2 TUNE", "LAYER 2 DECAY", "LAYER 2 COLOR", "LAYER 2 PAN", "LAYER 2 LEVEL" } }; const char* const* m = n[i];
        put (HP::ATune + k, "TUNE", 296 + o, 586, 22, 623, m[1], "Pitch of this layer. The middle is the original tuning", 0, -3); put (HP::ADecay + k, "DECAY", 348 + o, 586, 22, 623, m[2], "How long this layer rings", 0, 2); put (HP::ACut + i, "CUT", 401 + o, 586, 22, 623, i ? "LAYER 2 CUT" : "LAYER 1 CUT", "High cut. Turn left for a darker, duller layer. Far right it is off"); put (HP::AColor + k, "COLOR", 453 + o, 586, 22, 623, m[3], "Left: metal. Right: airy noise"); put (HP::APan + k, "PAN", 506 + o, 586, 22, 623, m[4], "Places this layer left or right. Double click for the centre"); put (HP::ALevel + k, "LEVEL", 558 + o, 586, 22, 623, m[5], "How loud this layer is. Far left it is off");
        const String id = HP::knobId (HP::AType + k); addKnob ({ [] { return String(); }, [id] { return id; }, 98 + o, 595, 30, 0, 18, m[0], "Another hat on top of every open hit. Drag to turn, click to see all of them. It comes in as soon as you touch it" }); auto& s = specs.back(); s.strip = picture (BinaryData::nase_png, BinaryData::nase_pngSize); s.steps = kTypes; s.half = 32; s.next = [this, i] { stage->open (Stage::Layer1 + i); };
        addPress ({ 148 + 616 * i, 585, 116, 25 }, String (m[0]) + " type", [this, i] { stage->open (Stage::Layer1 + i); }, "Another hat on top of every open hit. Click to see all of them");
    }
    const float y = 869, l = 905; put (HP::Swing, "SWING", 62, y, 24, l, "SWING", "Pushes every second step back. 50% is straight, 66% is a shuffle"); put (HP::Human, "HUMAN", 122, y, 24, l, "HUMAN", "Small differences in timing and volume. 0 is a machine");
    put (HP::Swirl, "SWIRL", 293, y, 24, l, "SWIRL", "Phaser. A slow whoosh. The little switch below picks the hat. 0 is off"); put (HP::Graze, "GRAZE", 352, y, 24, l, "GRAZE", "Lets decay and brightness wander. With both hats, one gets longer while the other gets shorter. The little switch below picks the hat. 0 is off"); put (HP::RateK, "RATE", 411, y, 24, l, "RATE", "How long one round of SWIRL and GRAZE takes, from 3 steps to 8 bars. Always in time", 6); put (HP::ShapeK, "SHAPE", 470, y, 24, l, "SHAPE", "How SWIRL and GRAZE move: SINE, SAW UP, SAW DOWN, SQUARE, RANDOM jumps or a smooth DRIFT", 5);
    put (HP::Drunk, "DRUNK", 552, y, 24, l, "DRUNK", "Staggers around the beat without ever stopping. Volume and pitch wobble, even while a hat rings. 0 is sober"); put (HP::Stoned, "STONED", 613, y, 24, l, "STONED", "Drags behind, rings longer and lower, slowly swims in pitch, and forgets a hit now and then. 0 is off"); put (HP::Spaced, "SPACED OUT", 698, y, 24, l, "SPACED OUT", "Open hats and accents float off as echoes that slowly circle left and right. 0 is off");
    put (HP::FillK, "TYPE", 802, y, 24, l, "FILL TYPE", "Which fill you get: ROLL, TRIPLETS, OPEN UP, BREAK or STUTTER", 4); put (HP::Every, "EVERY", 858, y, 24, l, "FILL EVERY", "Plays the fill by itself at the end of every 8, 4, 2 or 1 bars. Left is off. Presets and RANDOM leave it alone", 4); put (HP::What, "WHAT", 1008, y, 24, l, "RANDOM WHAT", "What RANDOM may change: only the BEAT, BOTH, or only the SOUND", 2); put (HP::Level, "LEVEL", 1193, y, 28, l, "LEVEL", "How loud HAY-HAT is. Presets and RANDOM leave it alone. Double click for 0 dB");
    for (int i = 0; i < 2; ++i) { slides[(size_t) i] = std::make_unique<Slide> (*this, i); place (*slides[(size_t) i], { 274 + 59 * i, 914, 38, 20 }); }
    addPress ({ 150, 821, 76, 80 }, "CHOKE", [this] { const bool on = ! proc.on ("choke"); proc.setParam ("choke", on ? 1.0f : 0.0f); say ("CHOKE", on ? "ON" : "OFF"); }, "Off: both hats ring together. On: the closed hat damps the open one, like a real hi-hat");
    addPress (Rectangle<int> (62, 62).withCentre ({ 922, 869 }), "GO", [this] { proc.setParam ("go", 1); say ("FILL", kFills[proc.pick (HP::FillK)]); }, "Hold it down to play the fill right now", [this] { proc.setParam ("go", 0); });
    addPress (Rectangle<int> (62, 62).withCentre ({ 1074, 869 }), "RANDOM", [this] { proc.randomise(); flash = 7; screen->browser = false; proc.taste(); }, "Rolls the dice. WHAT decides if it changes the beat, the sound or both");
    finish(); attachLamp (updates, "hay-hat"); attachHood (hood); updates.useHood (hood); addMouseListener (this, true); proc.rest();
}
void HayEditor::undo (bool redo) { if (wheelAt != 0) proc.settle(); wheelAt = 0; const bool ok = proc.undo (redo); say (redo ? "REDO" : "UNDO", ok ? "DONE" : "NOTHING LEFT"); }
Component* HayEditor::keysAt (int h) const { return keys[(size_t) h].get(); }
Component* HayEditor::slides0() const { return slides[0].get(); }
int& HayEditor::menu() { return stage->menu; }
Point<float> HayEditor::menuItem (int i) const { return stage->menuItem (i).getCentre(); }
Point<float> HayEditor::menuDone() const { return stage->menuDone().getCentre(); }
HayEditor::~HayEditor() { if (proc.on ("go")) proc.setParam ("go", 0); }
void HayEditor::setType (int h, int i) { proc.setKnob (h ? HP::CType : HP::OType, (float) i); proc.dirty = true; say (kType[i].name, kType[i].hint); proc.one (h, 1); }
void HayEditor::setLayer (int y, int i) { if (i < 0) proc.setKnob (y ? HP::BLevel : HP::ALevel, 0); else { proc.setKnob (y ? HP::BType : HP::AType, (float) i); proc.wakeLayer (y); } proc.dirty = true; say ("LAYER " + String (y + 1), i < 0 ? "OFF" : kType[i].name); proc.one (0, 1); }
void HayEditor::touched (const String& id) { for (int i = 0; i < 2; ++i) for (int k = HP::AType; k < HP::ALevel; ++k) if (id == HP::knobId (k + i * 6) || id == HP::knobId (HP::ACut + i)) proc.wakeLayer (i); }
void HayEditor::showCow (bool on) { proc.cow = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cow", proc.cow); a.saveIfNeeded(); say ("COW", on ? "IS BACK" : "IS OUT"); }
String HayEditor::knobText (int i) const { const String id = specs[(size_t) i].id(); for (int k = 0; k < HP::kKnobs; ++k) if (id == HP::knobId (k)) return proc.tell (k); return {}; }
void HayEditor::tickPanel()
{
    // Zwischen zwei Bedienungen laeuft der gemerkte Stand mit. So landet Automation der DAW nicht im UNDO
    if (busy && ! ModifierKeys::currentModifiers.isAnyMouseButtonDown() && ! ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()) { busy = false; proc.settle(); } if (wheelAt != 0 && Time::getMillisecondCounter() - wheelAt > 400) { wheelAt = 0; proc.settle(); } if (! busy && wheelAt == 0) proc.rest();
    for (auto& q : slides) if (q) q->tick(); for (auto& k : keys) if (k) k->tick();
}
void HayEditor::paintPanel (Graphics& g)
{
    struct Sign { const char* text; float x; }; for (auto& t : { Sign { "GROOVE", 38 }, { "MOVE", 252 }, { "MOOD", 534 }, { "FILL", 778 }, { "LUCK", 984 }, { "OUTPUT", 1141 } }) handText (g, t.text, t.x, 824, 24, 0, ink, .8f);
    for (int h = 0; h < 2; ++h) { handText (g, hatName[h], 98, 408 + 256.0f * (float) h, 28, 1, ink, .9f); handText (g, "LAYER " + String (h + 1), 152 + 616.0f * (float) h, 568, 23, 0, ink, .8f); }
    g.setColour (Colour (0xff16283c).withAlpha (.55f)); g.fillRect (44.0f, 542.0f, 1192.0f, 1.5f); g.setColour (Colours::white.withAlpha (.35f)); g.fillRect (44.0f, 543.5f, 1192.0f, 1.0f);
    // Je Nase der Kranz, der Schatten und das kleine Fenster mit dem Typ
    struct Nose { int k; float x, y; Rectangle<float> win; Colour c; bool live; };
    for (auto& n : { Nose { HP::OType, 98, 466, { 60, 498, 76, 21 }, orange, true }, { HP::CType, 98, 722, { 60, 754, 76, 21 }, yellow, true }, { HP::AType, 98, 595, { 150, 587, 112, 21 }, orange, proc.layerOn (0) }, { HP::BType, 714, 595, { 766, 587, 112, 21 }, orange, proc.layerOn (1) } })
    {
        const auto& L = lamp[n.k == HP::CType ? 1 : 0]; const int now = proc.pick (n.k); for (int i = 0; i < kTypes; ++i) { const float a = degreesToRadians ((float) i * 22.5f - 90); const Point<float> c (n.x + std::sin (a) * 37, n.y - std::cos (a) * 37); if (i == now && n.live) { g.setGradientFill (ColourGradient (L.mid.withAlpha (.7f), c, L.mid.withAlpha (0.0f), c.translated (9, 0), true)); g.fillEllipse (Rectangle<float> (18, 18).withCentre (c)); } g.setColour (i == now ? (n.live ? L.mid : Colour (0xff5b5547)) : Colour (0xff3c4856)); g.fillEllipse (Rectangle<float> (5, 5).withCentre (c)); }
        { const Rectangle<float> s = Rectangle<float> (60, 60).withCentre ({ n.x + 3, n.y + 6 }); g.setGradientFill (ColourGradient (Colours::black.withAlpha (.5f), s.getCentre(), Colours::transparentBlack, s.getCentre().translated (33, 0), true)); g.fillEllipse (s.expanded (4)); }
        const auto w = n.win; g.setColour (Colours::white.withAlpha (.45f)); g.fillRoundedRectangle (w.expanded (3).translated (0, 1), 6); g.setColour (Colour (0xff1b191d)); g.fillRoundedRectangle (w.expanded (2.5f), 6); g.setColour (dark); g.fillRoundedRectangle (w, 4); text (g, n.live ? kType[now].name : "OFF", w.getCentreX(), w.getY() + 16.5f, n.live ? n.c : Colour (0xff5d7891), 21, 1); g.setColour (Colours::black.withAlpha (.3f)); for (float y = w.getY(); y < w.getBottom(); y += 3) g.fillRect (w.getX(), y, w.getWidth(), 1.0f);
    }
    if (proc.on ("choke")) light (g, { 150, 815, 76, 86 }, 1, false, 0); if (proc.on ("go")) light (g, Rectangle<float> (60, 60).withCentre ({ 922, 869 }), 1, true, 9); if (flash > 0) light (g, Rectangle<float> (60, 60).withCentre ({ 1074, 869 }), 1, true, 9);
    for (float x : { 293.0f, 352.0f }) { handText (g, "1", x - 21, 923, 15, 1, ink, .4f); handText (g, "2", x + 22, 923, 15, 1, ink, .4f); }
    handText (g, "CHOKE", 188, 905, 18, 1, ink, .45f); handText (g, "GO", 922, 905, 18, 1, ink, .45f); handText (g, "RANDOM", 1074, 905, 18, 1, ink, .45f);
}
