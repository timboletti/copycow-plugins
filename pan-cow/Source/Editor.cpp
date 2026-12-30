#include "Editor.h"
using namespace cowui;
using namespace pan;

namespace
{
constexpr float pi = MathConstants<float>::pi; constexpr int plates[4] = { 24, 274, 524, 774 };
const Colour flyColour[kFlies] = { mint, rose, yellow, Colour (0xffa58bff) }, sleepy (0xff8a8378), dim (0xff8f84c4), faint (0xff3b2f78);
const char* const pathTip[kPaths] = { "SOFT", "LEFT TO RIGHT", "HARD LEFT, HARD RIGHT", "STEP BY STEP", "WIDER AND WIDER", "NEVER THE SAME", "YOUR OWN ROUTE" };
const char* const linkTip[kLinks] = { "EACH ON ITS OWN", "LIKE THE FIRST", "EVERY SECOND THE OTHER WAY", "ONE BEHIND THE OTHER", "EACH TWICE AS FAST" };
float eased (double dt, double q) { return 1 - (float) std::exp (-dt / q); }
}
const char* PanEditor::bandName (int flies, int i)
{
    static const char* const n[4][4] = { { "ALL", "", "", "" }, { "LOWS", "HIGHS", "", "" }, { "BASS", "MIDS", "HIGHS", "" }, { "BASS", "LOW MIDS", "HIGH MIDS", "HIGHS" } }; return i < flies ? n[flies - 1][i] : "ASLEEP";
}

//==============================================================================
// Je Fliege eine waagerechte Spur, Bass unten. Links ist links. Das Leuchten auf der Spur ist der wahre Ort des Klangs,
// die Fliege selbst fliegt bei schnellen Runden in Zeitlupe, sonst wird das Bild hektisch
struct PanEditor::Stage : Screen, SettableTooltipClient
{
    using P = Point<float>; static constexpr float CX = 490, RX = 336, BED = 1.072f; static constexpr int HN = 96;
    struct Voice { float x = 0, sx = 0, sy = 0; std::array<float, HN + 1> glow {}; };
    struct Star { float x, y, s; };
    Stage (PanEditor& e) : Screen (e.proc, 240), ed (e), proc (e.proc)
    {
        s = proc.settings(); for (int i = 0; i < 8; ++i) { auto& v = voice[(size_t) i]; v.sy = lane (i); v.sx = i % 4 < s.flies ? 0 : BED; } Random r (5); for (auto& q : stars) q = { r.nextFloat(), r.nextFloat(), r.nextFloat() }; there = proc.cow ? 1.0f : 0.0f;
    }
    static float px (float x) { return CX + x * RX; }
    float lane (int i) const { return 61 + 42.0f * (float) (3 - i % 4) + (s.split ? (i > 3 ? 10.5f : -10.5f) : 0.0f); }
    int voices() const { return s.split ? 8 : 4; } bool flying (int i) const { return i % 4 < s.flies && (i < 4 || s.split); }
    double slowFor (int i) const { static const double hard[kPaths] = { 1, 1, 1, 1, 5, 2, 1 }; const auto f = flightOf (s, i % 4, i > 3); return std::pow (2.0, jmax (0.0, std::ceil (std::log2 (2 * hard[f.path] / (f.beats * 60 / proc.tempo.load())) - 0.001))); }
    double beatNow() const { return proc.beat.load() + (Time::getMillisecondCounter() - proc.beatAt.load()) * proc.tempo.load() / 60000; }

    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(), dt = jlimit (0.0, 0.1, (ms - lastMs) / 1000); lastMs = ms; time += (float) dt; s = proc.settings(); const double b = beatNow(); const float calm = 1 - proc.swatted.load(), most = 2.6f * (float) dt;
        for (auto m : { std::pair<float*, float> { &drunk, s.drunk }, { &stoned, s.stoned }, { &spaced, s.spaced } }) *m.first += (m.second - *m.first) * eased (dt, 0.2); there += ((proc.cow ? 1.0f : 0.0f) - there) * eased (dt, 0.1);
        float mx = 0, my = 0; int n = 0;
        for (int i = 0; i < 8; ++i)
        {
            auto& v = voice[(size_t) i]; if (! flying (i)) { v.sx += jlimit (-most, most, (BED - v.sx) * eased (dt, 0.3)); v.sy += (61 + 42.0f * (float) (3 - i % 4) - v.sy) * eased (dt, 0.2); for (auto& h : v.glow) h *= (float) std::exp (-dt / 0.4); continue; }
            const float x = (float) whereIs (s, proc.drawing, i % 4, i > 3, b) * calm, was = v.x, want = (float) whereIs (s, proc.drawing, i % 4, i > 3, b, slowFor (i)) * calm; v.x = x; v.sx += jlimit (-most, most, (want - v.sx) * eased (dt, 0.16));
            const auto f = flightOf (s, i % 4, i > 3); v.sy += (lane (i) + (f.path == Draw ? Drawing::read (proc.drawing[(size_t) f.source].y, warp (b, s.stoned) / slowFor (i) / f.beats + f.start) * (s.split ? 6 : 12) : 0) - v.sy) * eased (dt, 0.2);
            auto at = [] (float q) { return roundToInt ((q + 1) / 2 * HN); }; const int to = at (x), from = std::abs (x - was) < 0.4f ? at (was) : to; const float up = eased (dt, 0.05), down = (float) std::exp (-dt / 0.7); for (int k = 0; k <= HN; ++k) { auto& h = v.glow[(size_t) k]; if (k >= jmin (from, to) - 1 && k <= jmax (from, to) + 1) h += (1 - h) * up; else h *= down; }
            mx += v.sx; my += v.sy; ++n;
        }
        if (n) { mx /= (float) n; my /= (float) n; } eye.x += (mx - eye.x) * eased (dt, 0.35); eye.y += ((my - 124) / 60 - eye.y) * eased (dt, 0.35); for (int k = 0; k < 2; ++k) ear[k] += (jlimit (0.0f, 1.0f, (k ? mx : -mx) * 1.2f - 0.2f) * 0.7f - ear[k]) * eased (dt, 0.5);
        const auto m = getMouseXYRelative().toFloat(); setTooltip (browser || grab >= 0 ? String() : tipAt (m)); over = ! browser && grab < 0 && isMouseOver() ? turnAt (m) : -1;
    }
    static int row (float y) { return 3 - jlimit (0, 3, (int) ((y - 40) / 42)); }
    static bool cowChip (P p) { return p.y > 208 && p.x < 84; }
    String tipAt (P p) const
    {
        if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back" : "Undo: takes back the last change you made, a preset or RANDOM too"; if (p.y < 40) return {}; if (cowChip (p)) return "Cow and flies, or just clean dots"; if (p.y > 208) return {}; const int i = row (p.y); if (p.x < 104 || p.x > 834) return i == 0 ? "The first fly never sleeps" : i < s.flies ? "Send this fly to bed" : "Wake this fly up"; return "Paint a route for this fly: drag left and right";
    }

    //==========================================================================
    static void stroke (Graphics& g, const Path& p, float w) { g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    static void dashed (Graphics& g, const Path& p, float w, float on, float off) { const float d[2] = { on, off }; Path q; PathStrokeType (w).createDashedStroke (q, p, d, 2); g.fillPath (q); }
    void bug (Graphics& g, P at, Colour c, int i, float size) const
    {
        const float w = 0.55f + 0.22f * std::sin (time * 3.2f + (float) i * 1.7f); const auto m = AffineTransform::scale (size).translated (at);
        for (float q : { -1.0f, 1.0f }) { Path p; p.addEllipse (-5.5f, -25, 11, 24); p.applyTransform (AffineTransform::rotation (q * (0.5f + w * 0.5f)).followedBy (m)); g.setColour (Colour (0x47c8beff)); g.fillPath (p); g.setColour (c); stroke (g, p, 2 * size); }
        auto dot = [&] (Colour k, float x, float y, float rx, float ry) { Path p; p.addEllipse (x - rx, y - ry, 2 * rx, 2 * ry); g.setColour (k); g.fillPath (p, m); }; dot (c, 0, 1, 6.5f, 9); g.setColour (dark); for (float y : { 1.0f, 5.0f }) { Path p; p.addRectangle (y > 2 ? -5.0f : -6.0f, y, y > 2 ? 10.0f : 12.0f, 2); g.fillPath (p, m); } dot (Colours::white, -3, -5, 2, 2); dot (Colours::white, 3, -5, 2, 2);
    }
    void sleeper (Graphics& g, int i) const
    {
        const auto& v = voice[(size_t) i]; const Colour c = flyColour[i]; const float x = px (v.sx), y = v.sy; g.setColour (c.withAlpha (0.2f)); g.drawLine (px (-1), y, px (1), y, 1.5f); const auto m = AffineTransform::rotation (1.2f).translated (x, y + 5); g.setColour (c.withAlpha (0.6f));
        for (float q : { -1.0f, 1.0f }) { Path p; p.addEllipse (-4, -10, 8, 20); p.applyTransform (AffineTransform::rotation (q * 0.12f).translated (q * 3, -8).followedBy (m)); g.setColour (Colour (0x20c8beff)); g.fillPath (p); g.setColour (c.withAlpha (0.6f)); stroke (g, p, 2); } Path b; b.addEllipse (-6, -7, 12, 16); g.fillPath (b, m); Path k; k.addRectangle (-6, 1, 12, 2); k.addRectangle (-5, 5, 10, 2); g.setColour (dark.withAlpha (0.8f)); g.fillPath (k, m);
        const float z = time * 0.22f + (float) i * 0.27f, q = z - std::floor (z); if (std::abs (v.sx - BED) < 0.05f) text (g, "Z", x + 9 + q * 5, y - 5 - q * 9, c.withAlpha (std::sin (q * pi) * 0.8f), 15);
    }
    // Kuhkopf von vorn, gedaempft hinter den Spuren. Augen und Ohren gehen langsam mit
    void head (Graphics& g) const
    {
        if (there < 0.01f) return; g.beginTransparencyLayer (0.55f * there); { Graphics::ScopedSaveState save (g); const auto M = AffineTransform::scale (0.96f).rotated (drunk * 0.16f * std::sin (time * 1.3f) + eye.x * 0.06f).translated (CX, 131 - spaced * 6 * (1 + std::sin (time))); g.addTransform (M); const Colour B (0xff0c1430);
        auto both = [&] (const Path& p, const AffineTransform& m, Colour line = mint) { g.setColour (B); g.fillPath (p, m); g.setColour (line); g.strokePath (p, PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded), m); };
        for (int k = 0; k < 2; ++k)
        {
            const float side = k ? 1.0f : -1.0f, e = ear[k]; const auto flip = AffineTransform::scale (side, 1); const auto m = AffineTransform::rotation (-0.45f * e + 0.12f).translated (30, -32).followedBy (flip); Path p; p.startNewSubPath (0, -8); p.quadraticTo (34, -26 - e * 8, 56, -4); p.quadraticTo (36, 18, 0, 11); p.closeSubPath(); both (p, m); Path q; q.startNewSubPath (12, 0); q.quadraticTo (30, -9, 42, -4); g.setColour (rose); g.strokePath (q, PathStrokeType (2, PathStrokeType::curved, PathStrokeType::rounded), m);
            Path h1; h1.startNewSubPath (13, -50); h1.quadraticTo (38, -54, 33, -80); h1.quadraticTo (52, -56, 28, -38); h1.closeSubPath(); both (h1, flip);
        }
        Path f; f.startNewSubPath (-31, -46); f.quadraticTo (0, -58, 31, -46); f.cubicTo (42, -12, 29, 12, 28, 34); f.lineTo (-28, 34); f.cubicTo (-29, 12, -42, -12, -31, -46); f.closeSubPath(); both (f, {}); { Graphics::ScopedSaveState s2 (g); g.reduceClipRegion (f); Path p; p.addEllipse (-24, -30, 48, 60); g.setColour (violet.withAlpha (0.34f)); g.fillPath (p, AffineTransform::rotation (0.3f).translated (20, -30)); }
        g.setColour (Colour (0xff3a1838)); g.fillEllipse (-38, 20, 76, 44); g.setColour (rose); g.drawEllipse (-38, 20, 76, 44, 3); for (float x : { -13.0f, 13.0f }) g.fillEllipse (x - 4, 32.5f, 8, 11); { Path p; p.startNewSubPath (-10, 53); p.quadraticTo (eye.x * 6, 57 + drunk * 4, 10, 53); stroke (g, p, 2); }
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 17.0f : -17.0f; if (std::fmod (time, 4.9f) < 0.13f) { g.setColour (yellow); g.fillRect (x - 9, -13.5f, 18.0f, 3.0f); continue; } g.setColour (yellow); g.fillEllipse (x - 10, -23, 20, 20); const float dz = drunk * (k ? 3 : -3); g.setColour (dark); g.fillEllipse (Rectangle<float> (7.6f, 7.6f).withCentre ({ x + jlimit (-6.0f, 6.0f, eye.x * 9) + std::sin (time * 3) * dz, -13 + jlimit (-5.0f, 5.0f, eye.y * 5) + std::cos (time * 3) * dz }));
            if (stoned > 0.04f) { Graphics::ScopedSaveState s2 (g); Path c; c.addEllipse (x - 10.6f, -23.6f, 21.2f, 21.2f); g.reduceClipRegion (c); g.setColour (B); g.fillRect (x - 12, -25.0f, 24.0f, stoned * 16); g.setColour (mint); g.fillRect (x - 12, -26 + stoned * 16, 24.0f, 2.5f); }
        } } g.endTransparencyLayer();
    }
    void icon (Graphics& g, const Flight& f, float x, float y, Colour c) const { Path p; for (int k = 0; k <= 96; ++k) { const double q = f.path == Buzz ? k / 60.0 : f.path == Draw ? k / 96.0 * 0.999 : k / 96.0 * (f.path == Lasso ? 0.999 : 1.499); const P a (x - 13 + (float) k / 96 * 26, y - 8 * (float) raw (f.path, q, proc.drawing[(size_t) f.source])); if (k) p.lineTo (a); else p.startNewSubPath (a); } g.setColour (c); stroke (g, p, 1.6f); }
    void track (Graphics& g, int i) const
    {
        const auto& v = voice[(size_t) i]; const Colour c = flyColour[i % 4]; const float y = lane (i), cell = RX * 2 / HN; const auto f = flightOf (s, i % 4, i > 3); Settings sober = s; sober.drunk = sober.stoned = 0; float lo = 1, hi = -1; Path own;
        for (int k = 0; k <= 96; ++k) { const double b = k / 96.0 * f.beats * (f.path == Buzz ? 6 : 1); const float x = (float) whereIs (sober, proc.drawing, i % 4, i > 3, b); lo = jmin (lo, x); hi = jmax (hi, x); if (f.path == Draw) { const P a (px (x), y + Drawing::read (proc.drawing[(size_t) f.source].y, b / f.beats + f.start) * (s.split ? 6 : 12)); if (k) own.lineTo (a); else own.startNewSubPath (a); } }
        g.setColour (c.withAlpha (0.16f)); g.drawLine (px (-1), y, px (1), y, 1.5f); g.setColour (c.withAlpha (0.6f)); for (float x : { lo, hi }) g.drawLine (px (x), y - 8, px (x), y + 8, 2); if (f.path == Draw) stroke (g, own, 2); else g.drawLine (px (lo), y, px (hi), y, 2);
        for (int k = 0; k <= HN; ++k) { const float a = jmax (v.glow[(size_t) k], spaced * v.glow[(size_t) (HN - k)] * 0.45f); if (a < 0.03f) continue; const float t = s.split ? 5.0f : 7.0f; g.setColour (c.withAlpha (a * 0.36f)); g.fillRect (px ((float) k / HN * 2 - 1) - cell / 2, y - t, cell + 0.3f, 2 * t); }
    }
    void paintMain (Graphics& g) override
    {
        if (spaced > 0.01f) for (size_t i = 0; i < stars.size(); ++i) { const auto& q = stars[i]; const float w = i % 7 ? 1.6f : 3.0f; g.setColour (Colour (0xffd9d0ff).withAlpha (jmin (1.0f, spaced * 1.6f) * (0.25f + 0.4f * q.s))); g.fillRect (8 + q.x * 864, 40 + q.y * 180, w, w); }
        head (g); { Path p; p.startNewSubPath (CX, 42); p.lineTo (CX, 210); g.setColour (faint); dashed (g, p, 1, 4, 6); }
        const bool live = grab >= 0 && line.size() > 1; if (! live) for (int i = 0; i < voices(); ++i) if (flying (i)) track (g, i);
        if (! live) for (int i = 0; i < voices(); ++i) if (flying (i)) { const auto& v = voice[(size_t) i]; const P at (px (v.sx), v.sy); if (there > 0.5f) bug (g, at, flyColour[i % 4], i, s.split ? 0.85f : 1.1f); else { const float r = s.split ? 7.0f : 9.0f; g.setColour (flyColour[i % 4]); g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (at)); } if (s.split) text (g, i > 3 ? "R" : "L", at.x + 17, at.y + 6, Colours::white, 19); }
        if (s.link != Free && s.flies > 1 && ! live) { g.setColour (Colour (0x8cd9d0ff)); for (int o = 0; o < voices(); o += 4) { Path p; for (int i = 0; i < s.flies; ++i) { const auto& v = voice[(size_t) (i + o)]; if (i) p.lineTo (px (v.sx), v.sy); else p.startNewSubPath (px (v.sx), v.sy); } dashed (g, p, 1.5f, 2, 5); } }
        for (int i = s.flies; i < kFlies; ++i) sleeper (g, i);
        text (g, "LEFT", px (-1), 229, pale, 21); text (g, "MIDDLE", CX, 229, violet, 19, 1); text (g, "RIGHT", px (1), 229, pale, 21, 2);
        if (live) { Path p; const float y0 = 61 + 42.0f * (float) (3 - grab); for (size_t k = 0; k < line.size(); ++k) { const P a (px (line[k].x), y0 + line[k].y * 21); if (k) p.lineTo (a); else p.startNewSubPath (a); } g.setColour (flyColour[grab]); stroke (g, p, 3.5f); }
        // Links je Band Name und Route, antippen weckt
        for (int i = 0; i < kFlies; ++i)
        {
            const bool on = i < s.flies; const float y = 41 + 42.0f * (float) (3 - i), a = on ? 1.0f : 0.55f; const Colour c = flyColour[i]; g.setColour (on ? Colour (0xff1f1848) : Colour (0xff0e0a28)); g.fillRect (8.0f, y, 90.0f, 40.0f); text (g, on ? String (bandName (s.flies, i)) : "FLY " + String (i + 1), 14, y + 17, c.withAlpha (a), 19);
            if (on) { const bool follows = s.link != Free && i > 0; const auto f = flightOf (s, i, false); icon (g, f, 27, y + 29, c); text (g, follows ? kLinkNames[s.link] : kPathNames[f.path], 46, y + 34, follows ? Colours::white : pale, 17); } else text (g, "ASLEEP", 14, y + 34, pale.withAlpha (a), 17); g.setColour (on ? c : Colour (0xff2b2260)); g.drawRect (8.0f, y, 90.0f, 40.0f, 1.4f);
        }
        { const bool q = proc.cow != 0; const Rectangle<float> r (12, 217, 28, 13); g.setColour (Colour (q ? 0xff14504f : 0xff120e30)); g.fillRoundedRectangle (r, 6.5f); g.setColour (mint); g.drawRoundedRectangle (r, 6.5f, 1.4f); g.setColour (q ? yellow : pale); g.fillEllipse (Rectangle<float> (8.6f, 8.6f).withCentre ({ q ? 33.0f : 19.0f, 223.5f })); text (g, "COW", 47, 229, q ? mint : pale, 19); }
        StringArray mood; if (s.drunk > 0.01f) mood.add ("DRUNK"); if (s.stoned > 0.01f) mood.add ("STONED"); if (s.spaced > 0.01f) mood.add ("SPACED OUT"); if (s.link != Free && s.flies > 1) mood.add (String ("LINK ") + kLinkNames[s.link]); header (g, turnBox (0).getX() - 18, over >= 0 ? String (over ? "REDO" : "UNDO") : ! s.on ? String ("BYPASS") : mood.isEmpty() ? String ("SOBER") : mood.joinIntoString (" + "), over >= 0 ? mint : pale); turns (g, over);
    }

    //==========================================================================
    void add (P p) { line.push_back ({ jlimit (-1.0f, 1.0f, (p.x - CX) / RX), jlimit (-1.0f, 1.0f, (p.y - 61 - 42.0f * (float) (3 - grab)) / 21) }); }
    void clickMain (const MouseEvent& e) override { const auto p = e.position; if (const int k = turnAt (p); k >= 0) { turn (k); return; } if (cowChip (p)) { ed.showCow (proc.cow == 0); return; } if (p.y < 40 || p.y > 208) return; if (p.x < 104 || p.x > 834) { ed.wake (row (p.y)); return; } grab = row (p.y); line.clear(); add (p); }
    void mouseDown (const MouseEvent& e) override { grab = -1; Screen::mouseDown (e); }
    void mouseDrag (const MouseEvent& e) override { if (browser || grab < 0) return; add (e.position); repaint(); }
    void mouseUp (const MouseEvent&) override { if (grab >= 0 && line.size() >= 6) { if (proc.setDrawing (grab, line)) message ("FLY " + String (grab + 1), "HAS ITS OWN ROUTE NOW"); } grab = -1; line.clear(); }

    PanEditor& ed; PanProcessor& proc; Settings s; std::array<Voice, 8> voice; std::array<Star, 60> stars; double lastMs = 0; float time = 0, drunk = 0, stoned = 0, spaced = 0, there = 1, ear[2] {}; P eye; int grab = -1, over = -1; std::vector<P> line;
};

// Pegel links und rechts im eigenen Fenster, die Spitze bleibt kurz stehen
struct PanEditor::Meter : Component
{
    Meter() { setInterceptsMouseClicks (false, false); setTitle ("Level left and right"); } static constexpr int count = 29;
    void tick (float l, float r) { const float in[2] = { l, r }; bool changed = false; for (int k = 0; k < 2; ++k) { const float want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (in[k], -60.0f) + 42) / 42); level[k] += (want - level[k]) * (want > level[k] ? 0.8f : 0.16f); peak[k] = jmax (level[k], peak[k] - 0.006f); const int a = roundToInt (level[k] * count), b = roundToInt (peak[k] * count); changed |= a != shown[k] || b != top[k]; shown[k] = a; top[k] = b; } if (changed) repaint(); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4); for (int k = 0; k < 2; ++k) { const float x = 7 + 17.0f * (float) k; for (int i = 0; i < count; ++i) { const bool lit = i < shown[k] || (i == top[k] - 1 && top[k] > 1); g.setColour ((i > 25 ? pink : i > 20 ? yellow : mint).withAlpha (lit ? 1.0f : 0.15f)); g.fillRect (x, 206 - (float) i * 6.9f, 13.0f, 4.6f); } text (g, k ? "R" : "L", x + 6.5f, 231, pale, 18, 1); }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    float level[2] {}, peak[2] {}; int shown[2] {}, top[2] {};
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
PanEditor::PanEditor (PanProcessor& p) : CowEditor (p, 779, "PAN-COW", "TIME FLIES LEFT AND RIGHT", { PIC (metall), PIC (holz), PIC (fell), PIC (an) })
{
    if (proc.cow < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.cow = a.getUserSettings()->getIntValue ("cow", 1) ? 1 : 0; }
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), 130); meter = std::make_unique<Meter>(); place (*meter, { 956, 130, 44, 240 });
    auto put = [this] (std::function<String()> id, const char* label, int kx, int ky, float r, float font, float shift, const String& name, const char* tip) { addKnob ({ [label] { return String (label); }, std::move (id), (float) kx, (float) ky, r, ky < 500 ? 522.0f : 694.0f, font, name, tip }); specs.back().shift = shift; };
    for (int i = 0; i < kFlies; ++i)
    {
        const int l = plates[i]; const String n = "FLY " + String (i + 1) + " "; put ([this, i] { return PanProcessor::flyId ("path", leader (i)); }, "PATH", l + 44, 468, 34, 22, 11, n + "PATH", "Which way this fly goes"); specs.back().snap = kPaths - 1;
        put ([this, i] { return PanProcessor::flyId ("time", leader (i)); }, "TIME", l + 121, 468, 34, 22, 0, n + "TIME", "How long one lap takes, always in time with the song"); specs.back().snap = kTimes - 1; put ([i] { return PanProcessor::flyId ("width", i); }, "WIDTH", l + 198, 468, 34, 22, 0, n + "WIDTH", "How far it flies. 0 leaves this part of the sound where it is");
    }
    auto one = [&] (const char* id, const char* label, int kx, float r, float font, float shift, const char* tip) { put ([id] { return String (id); }, label, kx, 640, r, font, shift, label, tip); };
    one ("flies", "FLIES", 68, 34, 22, 11, "How many flies share the sound, 1 to 4"); specs.back().snap = 3; one ("link", "LINK", 145, 34, 22, 0, "How the flies depend on the first one. Left is free"); specs.back().snap = kLinks - 1;
    one ("drunk", "DRUNK", 318, 34, 18, 11, "The flies stagger off their routes. 0 is sober"); one ("stoned", "STONED", 395, 34, 18, 0, "They get stuck and have to hurry afterwards. 0 is sober"); one ("spaced", "SPACED", 472, 34, 18, 0, "SPACED OUT: echoes fly off to the other side. 0 is off");
    one ("sub", "SUB", 818, 28, 24, 11, "Mono sub: everything below stays in the middle. 0 is off"); one ("mix", "MIX", 895, 34, 24, 0, "0 leaves the sound where it was, right moves it all the way");
    auto tap = [this] (int cx, int r, const char* n, std::function<void()> f, const char* tip, std::function<void()> up = {}) { addPress (Rectangle<int> (2 * r, 2 * r).withCentre ({ cx, 640 }), n, std::move (f), tip, std::move (up)); };
    tap (222, 28, "L R", [this] { toggle ("split", "L R", "EACH ON ITS OWN", "TOGETHER"); }, "Left and right channel together, or each on its own");
    tap (596, 34, "RANDOM", [this] { proc.randomise(); flash = 7; screen->browser = false; }, "A new flight");
    tap (694, 34, "SWAT", [this] { proc.setParam ("swat", 1); say ("SWAT", "ALL TO THE MIDDLE"); }, "Hold it: everything to the middle", [this] { proc.setParam ("swat", 0); say ("SWAT", "MISSED IT"); });
    tap (972, 28, "ON", [this] { const bool now = ! on ("on"); proc.setParam ("on", now ? 1.0f : 0.0f); say ("PAN-COW", now ? "ON" : "OFF"); }, "Switches PAN-COW on and off");
    finish(); attachLamp (updates, "pan-cow");
    hood.attach (*badge->getParentComponent(), *badge, pixelFace(), "PAN-COW", JucePlugin_VersionString, proc.hood, [this] (const String& a, const String& b) { say (a, b); proc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
PanEditor::~PanEditor() {}
void PanEditor::showCow (bool q) { proc.cow = q ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cow", proc.cow); a.saveIfNeeded(); say ("COW", q ? "IS BACK" : "IS OUT"); }
void PanEditor::wake (int i) { if (i == 0) { say ("OH NO", "SOMEBODY HAS TO FLY"); return; } const bool up = i >= proc.settings().flies; proc.wake (i); say ("FLY " + String (i + 1), up ? "GOOD MORNING" : "BACK TO SLEEP"); }
void PanEditor::toggle (const String& id, const String& name, const String& yes, const String& no) { const bool now = proc.value (id) < 0.5f; proc.setParam (id, now ? 1.0f : 0.0f); proc.dirty = true; say (name, now ? yes : no); }
String PanEditor::knobText (int i) const
{
    const String id = specs[(size_t) i].id(); const float v = proc.value (id); const int n = roundToInt (v); if (id.startsWith ("path")) return String (kPathNames[n]) + ": " + pathTip[n]; if (id.startsWith ("time")) return kTimeNames[n]; if (id == "flies") return String (n + 1); if (id == "link") return String (kLinkNames[n]) + ": " + linkTip[n]; if (id == "sub") return subHz (v) > 0 ? String (roundToInt (subHz (v))) + " HZ" : String ("OFF");
    return v < 0.005f ? (id.startsWith ("width") ? String ("STAYS PUT") : String ("OFF")) : String (roundToInt (v * 100)) + "%";
}
void PanEditor::paintPanel (Graphics& g)
{
    const auto s = proc.settings(); for (int i = 0; i < kFlies; ++i) { const float l = (float) plates[i]; if (i >= s.flies) { g.setColour (Colour (0xff14110f).withAlpha (0.42f)); g.fillRoundedRectangle (l, 394, 242, 164, 9); } tag (g, bandName (s.flies, i), l + 10, 399, i < s.flies ? flyColour[i] : sleepy); }
    int k = 0; for (auto* t : { "SWARM", "MOOD", "PLAY", "OUTPUT" }) tag (g, t, (float) plates[k++] + 10, 571); auto lamp = [&] (float x, float r, bool lit) { if (lit) light (g, Rectangle<float> (r * 1.55f, r * 1.55f).withCentre ({ x, 640 }), 1, true, 9); };
    lamp (222, 28, s.split); lamp (596, 34, flash > 0); lamp (694, 34, s.swat); lamp (972, 28, s.on); handText (g, "L R", 222, 694, 24, 1, ink); handText (g, "RANDOM", 596, 694, 20, 1, ink); handText (g, "SWAT", 694, 694, 20, 1, ink); handText (g, "ON", 972, 694, 24, 1, ink);
}
void PanEditor::tickPanel() { if (meter) meter->tick (proc.peakL.exchange (0), proc.peakR.exchange (0)); }
