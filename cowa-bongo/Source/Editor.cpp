#include "Editor.h"
using namespace cowui;
using namespace cowa;

namespace
{
constexpr float pi = MathConstants<float>::pi;
const Colour canColour[kCans] = { Colour (0xffff6ba6), Colour (0xffffb35c), Colour (0xffffe45c), Colour (0xff7dffe6), Colour (0xffa98bff) };
const Colour milkColour[kFills] = { Colour (0xfff6ecd0), Colour (0xffffd9a0), Colour (0xffffe45c), Colour (0xffffb35c), Colour (0xffa9c6d6) };
const Colour bg (0xff08061a), box (0xff1d1645), grey (0xffa79ce0), edge (0xff6f62b0), amber (0xffffb35c);
const Colour onPlate[kCans] = { Colour (0xffff8dbb), Colour (0xffffc07a), Colour (0xffffec85), Colour (0xffa0ffec), Colour (0xffe0d4ff) };   // dieselben Farben etwas heller, fuer die Schrift in den Fenstern und die Zeiger
constexpr float floorY = 229; constexpr float CX (int i) { return 72 + 184 * (float) i; } constexpr float GX (int s) { return 106 + (float) s * 41 + (float) (s >> 2) * 7; } constexpr float GY (int i) { return 244 + (float) i * 25; }   // Kannen und Raster im Display
constexpr float plateX (int i) { return 24 + 184 * (float) i; }   // die fuenf Platten auf dem Geraet
float hash (int a, int b, int c) { uint32 h = ((uint32) (a + 11) * 374761393u) ^ ((uint32) (b + 7) * 668265263u) ^ ((uint32) (c + 3) * 2246822519u); h = (h ^ (h >> 15)) * 2246822519u; h = (h ^ (h >> 13)) * 3266489917u; return (float) (h ^ (h >> 16)) / 4294967296.0f; }
float ease (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }
Path roundBox (float x, float y, float w, float h, float r) { Path p; p.addRoundedRectangle (x, y, w, h, r); return p; }
Path oval (float x, float y, float a, float b, float turn = 0) { Path p; p.addEllipse (-a, -b, 2 * a, 2 * b); p.applyTransform (AffineTransform::rotation (turn).translated (x, y)); return p; }
void line (Graphics& g, const Path& p, float w) { g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
void tint (Graphics& g, const Path& p, float a, Colour c = cream) { g.setColour (bg); g.fillPath (p); g.setColour (c.withMultipliedAlpha (a)); g.fillPath (p); }
const Path& canShape() { static const Path p = [] { Path c; c.startNewSubPath (-23, -106); c.lineTo (-23, -90); c.cubicTo (-24, -78, -42, -78, -42, -60); c.lineTo (-42, -8); c.quadraticTo (-42, 0, -34, 0); c.lineTo (34, 0); c.quadraticTo (42, 0, 42, -8); c.lineTo (42, -60); c.cubicTo (42, -78, 24, -78, 23, -90); c.lineTo (23, -106); c.closeSubPath(); return c; }(); return p; }
double clockNow() { return Time::getMillisecondCounterHiRes() * .001; }
float decibels (float v) { return 20 * std::log10 (v + 1.0e-5f); }
}

//==============================================================================
struct CowaEditor::Stage : Screen
{
    Stage (CowaEditor& e) : Screen (e.cowa, 372, 880), ed (e), proc (e.cowa) { setOpaque (true); setTitle ("Display"); grip.setInterceptsMouseClicks (false, false); addAndMakeVisible (grip); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; until = clockNow() + 1.7; }

    // Farbe und Fuellstand
    float level (int i) const { return proc.liveSound (i, Milk); }
    Colour milk (int i) const { return milkColour[proc.fill (i)].interpolatedWith (Colour (150, 200, 60), k.sour * .6f); }
    bool cowOn() const { return proc.cows != 0; }
    float surface (int i) const { return floorY + (cowOn() ? mix (-6 - level (i) * 74, 4, tip) : mix (-6 - level (i) * 148, -2, tip)); }
    String noteName (int i) const { return MidiMessage::getMidiNoteName (proc.note (i), true, true, 3); }
    bool noted() const { return clockNow() < until; }

    // 30-mal pro Sekunde
    void tick() override
    {
        const double t = clockNow(); const float dt = (float) jlimit (.0, .1, t - last); last = t; time += dt; tip = proc.spilled.load(); k = { proc.live (TSour), proc.live (TDrunk), proc.live (TStoned), proc.live (TSpaced) };
        int a, b, c, d; proc.fifo.prepareToRead (proc.fifo.getNumReady(), a, b, c, d); for (int i = a; i < a + b; ++i) seen (proc.shows[(size_t) i], t); for (int i = c; i < c + d; ++i) seen (proc.shows[(size_t) i], t); proc.fifo.finishedRead (b + d);
        for (size_t i = 0; i < 2; ++i) { const float p = proc.engine.peak[i].exchange (0); peak[i] += (p - peak[i]) * (p > peak[i] ? .9f : .16f); }
        for (auto& q : drops) { q.vy += 520 * dt; q.x += q.vx * dt; q.y += q.vy * dt; } drops.erase (std::remove_if (drops.begin(), drops.end(), [] (const Drop& q) { return q.y > floorY; }), drops.end()); if (! cowOn()) drops.clear();
        eye += ((float) (watching - 2) * .5f - eye) * jmin (1.0f, dt * 9); const auto m = getMouseXYRelative().toFloat(); turn = browser || ! isMouseOver() ? -1 : turnAt (m); over = browser || ! isMouseOver() ? -1 : canAt (m); setMouseCursor ((chipAt (m) == 2 || chipAt (m) == 3) && choosing != 2 ? MouseCursor::DraggingHandCursor : over >= 0 && lidAt (m) < 0 ? MouseCursor::UpDownResizeCursor : MouseCursor::PointingHandCursor);
        if (browser) proc.watch(); ed.screen->browsing(); if (proc.presetIndex != preset) { preset = proc.presetIndex; bool any = false; for (int i = 0; i < kCans; ++i) any |= proc.muted (i); if (any && ! proc.dirty) message ("MUTES", "STAY"); }
    }
    void seen (const Note& n, double t)
    {
        auto& a = shot[n.can]; Random& r = dice; if (! n.drip) { a = { t, n.vel }; if (cowOn()) for (int j = 0; j < 2 + (int) (n.vel * 4) && drops.size() < 90; ++j) drops.push_back ({ CX (n.can) + (r.nextFloat() - .5f) * 26, 122, (r.nextFloat() - .5f) * 90, -90 - r.nextFloat() * 130 * n.vel, 2 + r.nextFloat() * 2.5f, milk (n.can) }); } else if (cowOn() && drops.size() < 90) drops.push_back ({ CX (n.can) + 43, 200, 34, -12, 3.4f, milk (n.can) });
        if (n.drip || n.ghost) return; const int s = n.can < 2 ? 0 : n.can > 2 ? 1 : (side ^= 1); if (n.can == 2 && arm[1 - s].can == 2) arm[1 - s].can = s ? 1 : 3; arm[s].can = n.can; arm[s].at = t; watching = n.can;
    }

    //==============================================================================
    void paintMain (Graphics& g) override
    {
        const double t = clockNow(); g.setColour (Colour (0xff54479a)); g.fillRect (10.0f, floorY + 1, 860.0f, 2.0f); if (cowOn()) paintBarn (g, t); else paintClean (g, t);
        if (tip < .12f) pills (g, t); side_ (g); grid (g, t); meter (g); top (g, t); if (choosing == 1) scales (g); if (choosing == 2) drums (g);
    }
    void paintBarn (Graphics& g, double t)
    {
        for (int i = 0; i < 26; ++i) { const float r = 1 + hash (i, 3, 1); g.setColour ((i % 3 ? cream : violet).withMultipliedAlpha ((.12f + k.spaced * .8f) * (.5f + .5f * std::sin (time * 1.4f + (float) i * 2.3f)))); g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre ({ hash (i, 1, 1) * 830 + 14, 42 + hash (i, 2, 1) * 90 })); }
        { Graphics::ScopedSaveState s (g); g.addTransform (AffineTransform::translation (-394, -284).scaled (.86f).translated (440, floorY + 1)); cow (g, t); }
        if (proc.calf > 0) { Graphics::ScopedSaveState s (g); g.addTransform (AffineTransform::translation (-394, -284 - std::abs (std::sin (time * 5)) * 5).scaled (.42f).translated (716, floorY + 1)); cow (g, t); }
        for (int i = 0; i < kCans; ++i) can (g, i, t); arms (g, t);
        if (tip > .02f) { Path p; p.startNewSubPath (10, floorY + 2); for (float x = 10; x <= 870; x += 10) p.lineTo (x, floorY + 2 - 11 * tip * jmin (1.0f, (x - 10) / 60, (870 - x) / 60) - std::sin (x * .05f + time * 5) * 2 * tip); p.lineTo (870, floorY + 2); p.closeSubPath(); g.setColour (milk (2).withMultipliedAlpha (.92f)); g.fillPath (p); }
        for (auto& d : drops) { g.setColour (d.c); g.fillEllipse (Rectangle<float> (2 * d.r, 2 * d.r).withCentre ({ d.x, d.y })); }
    }
    void can (Graphics& g, int i, double t)
    {
        const float hit = (float) std::exp (-(t - shot[i].at) * 9) * shot[i].v, froth = proc.liveSound (i, Froth), way = i < 3 ? 1.0f : -1.0f, turn = tip * 1.12f * way + std::sin (time * 1.7f + (float) i * 1.3f) * k.drunk * .1f * (1 - tip), lift = k.spaced * (9 + 6 * std::sin (time * 1.1f + (float) i * 1.7f)) * (1 - tip), full = level (i); const int fill = proc.fill (i); const bool mine = held (i), off = proc.muted (i); const Colour col = off ? canColour[i].withMultipliedAlpha (.45f) : canColour[i], in = milk (i);
        if (lift > 1) { g.setColour (purple.withAlpha (.35f)); g.fillPath (oval (CX (i), floorY + 1, 34 - lift, 3)); }
        const float foot_ = way * 40 * jmin (1.0f, tip * 3); Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (1 + hit * .07f, 1 - hit * .08f).translated (-foot_, 0).rotated (turn).translated (foot_ + CX (i) - way * 22 * tip, floorY - lift)); const auto& c = canShape(); tint (g, c, .1f, col);
        {   // die Milch bleibt waagerecht, auch wenn die Kanne kippt
            Graphics::ScopedSaveState s (g); g.reduceClipRegion (c); g.addTransform (AffineTransform::rotation (-turn)); const float y = mix (-6 - full * 74, 4, tip), amp = 1.4f + hit * 8 + k.stoned * 2.5f, pace = k.stoned > .3f ? 1.5f : 4.0f; Path p; p.startNewSubPath (-150, 90); for (float x = -150; x <= 150; x += 5) p.lineTo (x, y + std::sin (x * .09f + time * pace + (float) i) * amp); p.lineTo (150, 90); p.closeSubPath(); g.setColour (in.withMultipliedAlpha (off ? .4f : 1.0f)); g.fillPath (p);
            if (fill == 3) { g.setColour (Colour (0xffc9772a)); for (auto& q : { std::array<float, 3> { -22, 22, 6 }, { 10, 34, 8 }, { 24, 14, 4 }, { -8, 52, 5 } }) g.fillPath (oval (q[0], y + q[1], q[2], q[2])); }
            if (fill == 4) { g.setColour (Colours::white); for (auto& q : { Point<float> (-20, 16), { 12, 30 }, { -6, 50 } }) g.drawRect (q.x, y + q.y, 15.0f, 13.0f, 2.0f); } if (fill == 2) { g.setColour (Colour (0xfffff6c0)); g.fillRect (-60.0f, y + 9, 120.0f, 4.0f); }
            if (froth > .03f && tip < .3f) for (int j = 0; j < 5 + roundToInt (froth * 16); ++j) { const float r = 3 + hash (j, i, 5) * 4.5f * (.6f + froth) + hit * 2; const auto b = Rectangle<float> (2 * r, 2 * r).withCentre ({ -38 + hash (j, i, 3) * 76, y - hash (j, i, 4) * froth * 18 * (1 + hit * .7f) + std::sin (time * 1.5f + (float) j) * .8f }); g.setColour (Colours::white); g.fillEllipse (b); g.setColour (Colour (0xffc9c0ea)); g.drawEllipse (b, 1.2f); }
        }
        const Colour rim = hit > .25f || mine ? Colours::white : col; g.setColour (rim); line (g, c, mine ? 4.4f : 3.4f);
        {   // der Deckel: zu heisst stumm, offen lehnt er am Hals
            Graphics::ScopedSaveState s (g); if (! off) g.addTransform (AffineTransform::translation (-26, 0).rotated (.5f + hit * .12f).translated (26, -112)); const float y = off ? -114.0f : -8.0f; const Path lid = roundBox (-28, y, 56, 8, 4); g.setColour (bg); g.fillPath (lid); g.setColour (rim); line (g, lid, 3); g.fillPath (oval (0, y - 5, 4, 4));
        }
        for (float s : { -1.0f, 1.0f }) { Path h; h.startNewSubPath (s * 25, -92); h.cubicTo (s * 45, -96, s * 48, -76, s * 38, -70); line (g, h, 2.6f); } g.setColour (rim.withMultipliedAlpha (.45f)); g.fillRect (-42.0f, -17.3f, 84.0f, 2.6f); g.fillRect (-42.0f, -58.3f, 84.0f, 2.6f);
        if (proc.live (TDrips) > .06f) { g.setColour (in); g.fillPath (oval (41, -30, 3.6f, 3.6f)); }
    }
    void cow (Graphics& g, double t)
    {
        double newest = -9; for (auto& a : arm) newest = jmax (newest, a.at); const bool spilled = tip > .15f; const float nod = (float) std::exp (-(t - newest) * 10) * 4, x = 394 + eye * 16 + std::sin (time * 1.3f) * k.drunk * 8, y = 92 + nod + std::sin (time * 1.5f) * 1.5f;
        Path body; body.startNewSubPath (316, 284); body.cubicTo (306, 190, 326, 132, 394, 130); body.cubicTo (462, 132, 482, 190, 472, 284); tint (g, body, .13f); g.setColour (cream); line (g, body, 4); Path patch; patch.startNewSubPath (440, 145); patch.cubicTo (424, 160, 428, 190, 452, 192); patch.cubicTo (466, 190, 468, 176, 464, 166); g.setColour (amber.withAlpha (.6f)); g.fillPath (patch);
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (eye * .06f + std::sin (time * 1.1f) * k.drunk * .16f).translated (x, y));
        for (float s : { -1.0f, 1.0f })
        {
            Graphics::ScopedSaveState one (g); g.addTransform (AffineTransform::scale (s, 1)); Path horn; horn.startNewSubPath (24, -36); horn.cubicTo (30, -44, 44, -44, 42, -60); horn.cubicTo (54, -44, 46, -28, 33, -27); horn.closeSubPath(); tint (g, horn, .5f, amber); g.setColour (cream); line (g, horn, 4);
            g.addTransform (AffineTransform::rotation (std::sin (time * 2 + s) * .05f + nod * .04f + k.stoned * .35f - (spilled ? .4f : 0)).translated (36, -18)); Path ear; ear.startNewSubPath (0, -5); ear.cubicTo (16, -18, 38, -14, 42, -2); ear.cubicTo (34, 12, 14, 12, 0, 7); tint (g, ear, .13f); g.setColour (cream); line (g, ear, 4);
        }
        Path head; head.startNewSubPath (-37, -22); head.cubicTo (-34, -46, 34, -46, 37, -22); head.cubicTo (39, 2, 30, 14, 30, 28); head.cubicTo (30, 50, -30, 50, -30, 28); head.cubicTo (-30, 14, -39, 2, -37, -22); head.closeSubPath(); tint (g, head, .13f); { Graphics::ScopedSaveState s (g); g.reduceClipRegion (head); g.setColour (amber.withAlpha (.75f)); g.fillPath (oval (24, -18, 22, 26, .2f)); } g.setColour (cream); line (g, head, 4);
        const Path nose = oval (0, 28, 34, 19); tint (g, nose, .4f, k.sour > .55f ? Colour (0xff9fd24a) : Colour (0xffff8fb8)); g.setColour (cream); line (g, nose, 4); for (float s : { -1.0f, 1.0f }) g.fillPath (oval (s * 14, 23, 3.4f, 4.6f, s * .3f));
        // Augen und Maul sagen, was los ist
        const bool blink = std::fmod (time, 4.3f) < .12f; for (float s : { -1.0f, 1.0f })
        {
            const float ex = s * 17, ey = -13, R = spilled ? 11.0f : 9.0f, lx = spilled ? 0 : eye * 4 + (k.drunk > .3f ? -s * 4 : 0), ly = spilled ? 0 : 3; g.setColour (cream); g.fillPath (oval (ex, ey, R, R)); const float p = k.spaced > .4f ? 6.0f : 4.0f; g.setColour (bg); g.fillPath (oval (ex + lx, ey + ly + (k.drunk > .3f ? s * 2 : 0), p, p)); if (k.spaced > .4f) { g.setColour (mint); g.fillPath (oval (ex + lx, ey + ly, 2.2f, 2.2f)); }
            if (const float shut = blink ? 1 : spilled ? 0 : jlimit (0.0f, .62f, k.stoned * .62f); shut > 0) { Graphics::ScopedSaveState c (g); g.reduceClipRegion (oval (ex, ey, R + 1, R + 1)); g.setColour (s > 0 ? Colour (0xffb98244) : Colour (0xff4b4854)); g.fillRect (ex - 13, ey - 13, 26.0f, 2 + 24 * shut); }
        }
        Path m; if (spilled) { m = oval (0, 38, 6, 7); g.setColour (bg); g.fillPath (m); } else if (k.sour > .55f) { m.startNewSubPath (-13, 40); m.quadraticTo (-8, 32, -3, 38); m.quadraticTo (2, 43, 6, 36); m.quadraticTo (9, 33, 13, 39); } else { m.startNewSubPath (-11, 35); m.quadraticTo (k.drunk * 5, 42 + k.stoned * 3 - k.sour * 10, 12, 34 - k.drunk * 4); } g.setColour (cream); line (g, m, 3);
        if (k.stoned > .3f) { Path straw; straw.startNewSubPath (12, 34); straw.quadraticTo (26, 36, 34, 28 + std::sin (time * 2) * 3); g.setColour (Colour (0xff7ddc8a)); line (g, straw, 3); }
        if (k.spaced > .3f) for (float s : { -1.0f, 1.0f }) { Path f; f.startNewSubPath (s * 7, -39); f.quadraticTo (s * 8, -50, s * 14, -54); g.setColour (mint); line (g, f, 2.4f); g.setColour (std::sin (time * 5 + s) > 0 ? pink : mint); g.fillPath (oval (s * 14, -55, 3.4f, 3.4f)); }
    }
    // Zwei Arme mit Schlegeln: einer fuer links, einer fuer rechts. Laeuft der Beat, steht der Arm schon ueber der naechsten Kanne
    void arms (Graphics& g, double t)
    {
        const int step = proc.shownStep.load(); const auto beat = proc.beat (proc.shownBeat.load());
        for (int s = 0; s < 2; ++s)
        {
            auto& a = arm[s]; const float q = s ? 1.0f : -1.0f; if (step >= 0 && t - a.at > .09) { for (int i : { s ? 4 : 0, s ? 3 : 1 }) if (beat.c[i][(step + 1) & 15].v && ! proc.muted (i)) a.can = i; } const float hit = ease (1 - (float) (t - a.at) / .15f), tx = CX (a.can) - q * 40, ty = tip > .1f ? 74 : 92 + hit * 17 + std::sin (time * 1.6f + (float) s) * 2; a.x += (tx - a.x) * .55f; a.y += (ty - a.y) * .85f;
            const float sx = 440 + q * 50, sy = 124; Path p; p.startNewSubPath (sx, sy); p.quadraticTo ((sx + a.x) / 2, jmax (sy, a.y) + 12 - std::abs (sx - a.x) * .1f, a.x, a.y); g.setColour (cream); line (g, p, 16); g.setColour (Colour (0xff2a2636)); line (g, p, 9);
            { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (tip > .1f ? -1.2f : mix (-.75f, .34f, hit)).scaled (q, 1).translated (a.x, a.y)); Path w; w.startNewSubPath (-8, 0); w.lineTo (36, 0); g.setColour (amber); line (g, w, 4.5f); g.setColour (rose); g.fillPath (oval (40, 0, 6.5f, 6.5f)); }
            const Path hoof = roundBox (a.x - 10, a.y - 9, 20, 18, 6.5f); g.setColour (Colour (0xff4b4854)); g.fillPath (hoof); g.setColour (cream); line (g, hoof, 3);
        }
    }
    // Ohne Kuh: fuenf Saeulen. Hoehe ist die Tonhoehe, jeder Schlag laeuft als Welle ueber die Oberflaeche, Schaum macht sie zackig
    void paintClean (Graphics& g, double t)
    {
        for (int i = 0; i < kCans; ++i)
        {
            const float froth = proc.liveSound (i, Froth), len = .12f + .045f * std::pow (28.0f, proc.liveSound (i, Decay)), hit = (float) std::exp (-(t - shot[i].at) / len) * shot[i].v, x = CX (i) - 46 + std::sin (time * 1.7f + (float) i) * k.drunk * 5, y = surface (i), f = .14f + level (i) * .4f; const int noise = (int) (t * 24) & 1023; const Colour c = proc.muted (i) ? canColour[i].withMultipliedAlpha (.35f) : canColour[i];
            auto at = [&] (int q) { return y + std::sin ((float) q * f + time * (k.stoned > .3f ? 9.0f : 22.0f)) * 13 * hit * (1 - froth * .7f) * std::sin ((float) q / 92 * pi) + (hash (q, noise, i) - .5f) * froth * (5 + 24 * hit); };
            const Path b = roundBox (x, floorY - 164, 92, 164, 9); g.setColour (Colour (0xff120d30)); g.fillPath (b); { Graphics::ScopedSaveState save (g); g.reduceClipRegion (b); Path top_, fill_; for (int q = 0; q <= 92; q += 2) q ? top_.lineTo (x + (float) q, at (q)) : top_.startNewSubPath (x, at (0)); fill_ = top_; fill_.lineTo (x + 92, floorY + 2); fill_.lineTo (x, floorY + 2); fill_.closeSubPath(); g.setColour (c.withMultipliedAlpha (.28f + hit * .5f)); g.fillPath (fill_); g.setColour (c); line (g, top_, 3); for (int j = 1; j < 4 && k.spaced > .05f; ++j) { g.setColour (c.withMultipliedAlpha (jlimit (0.0f, 1.0f, k.spaced * hit * (1 - (float) j * .25f)))); g.fillRect (x + 8, y - (float) j * 11, 76.0f, 1.5f); } }
            g.setColour (held (i) ? Colours::white : c.withMultipliedAlpha (.8f)); line (g, b, held (i) ? 3.0f : 2.0f);
        }
    }
    bool held (int i) const { return drag == Pitch && (all || index == i); }
    void pills (Graphics& g, double t)   // Notenschild auf dem Bauch. Unter der Maus zeigt die Milch, dass man sie ziehen kann
    {
        for (int i = 0; i < kCans; ++i)
        {
            const float x = CX (i), y = jlimit (floorY - 157, floorY - 8, surface (i)); const bool hot = t - shot[i].at < .12, off = proc.muted (i); if (over == i || held (i) || chosen (Pitch, i)) { Path bar = roundBox (x - 17, y - 2.5f, 34, 5, 2.5f); if (chosen (Pitch, i)) copycow::ArrowKeys::glow (g, bar, 3); else { g.setColour (Colours::white); g.fillPath (bar); } for (float d : { -1.0f, 1.0f }) { Path a; a.addTriangle (x - 5.5f, y + d * 6, x + 5.5f, y + d * 6, x, y + d * 11.5f); g.setColour (bg); line (g, a, 2); g.setColour (Colours::white); g.fillPath (a); } }
            const Path p = roundBox (x - 28, floorY - 31, 56, 21, 10.5f); g.setColour (hot && ! off ? Colours::white : bg); g.fillPath (p); g.setColour (held (i) ? Colours::white : canColour[i].withMultipliedAlpha (off ? .5f : 1.0f)); line (g, p, 1.9f); text (g, off ? String ("MUTED") : noteName (i), x, floorY - 14.5f, off ? grey : hot ? bg : Colours::white, 19, 1);
        }
    }
    static Rectangle<float> beatBox (int i) { return { 246 + 36 * (float) i, 7, 31, 24 }; }
    void side_ (Graphics& g)   // A bis D neben dem Namen und der COW-Schalter
    {
        const bool on = std::fmod (clockNow(), .5) < .25; const int a = proc.chainStart(), n = proc.chainLength(), now = proc.shownBeat.load();
        for (int i = 0; i < kPatterns; ++i) { const auto b = beatBox (i); const bool in = i >= a && i < a + n, here = i == now; const Path p = roundBox (b.getX(), b.getY(), b.getWidth(), b.getHeight(), 5); g.setColour (here ? cream : in && (n > 1 || on) ? purple : box); g.fillPath (p); if (in && n > 1) { g.setColour (canColour[4]); line (g, p, 2); } text (g, String::charToString ((juce_wchar) ('A' + i)), b.getCentreX(), 25.5f, here ? bg : in ? cream : grey, 21, 1); }
        const bool c = cowOn(); text (g, "COW", 14, 55, c ? cream : grey, 17); g.setColour (c ? amber : plum); g.fillRoundedRectangle (41, 43.5f, 28, 13, 6.5f); g.setColour (c ? bg : grey); g.fillPath (oval (c ? 62.0f : 48.0f, 50, 4.6f, 4.6f));
    }
    String reading (int i, int k) const   // kurz, es steht auch klein unter dem Regler
    {
        if (k == Fill) return kFillNames[proc.fill (i)]; if (k == Milk) return noteName (i); const float x = proc.side (i, k, proc.sour()); const int per = roundToInt (x * 100); if (k == Bend) { const int q = roundToInt ((x - .5f) * 200); return std::abs (q) < 3 ? String ("OFF") : (q > 0 ? "+" : "") + String (q) + "%"; } if (k == Pan) { const int q = roundToInt ((x - .5f) * 200); return q == 0 ? String ("MIDDLE") : (q < 0 ? "L " : "R ") + String (std::abs (q)); } if (k == Loud) return x < .01f ? String ("SILENT") : String (40 * std::log10 (x / .75f), 1) + " DB"; if (k == Decay) return String (roundToInt (45 * std::pow (28.0f, x) * kFill[proc.fill (i)].length)) + " MS"; return x < .01f && k == Froth ? String ("OFF") : String (per) + "%";
    }
    static constexpr int Fill = CowaEditor::Fill;
    //==============================================================================
    // Die Liste der Drums liegt ueber dem Raster: 19 eingebaute, darunter die eigenen mit SAVE und DELETE
    static Rectangle<float> listBox (int i) { return { 102 + (float) (i % 7) * 98, GY (i / 7), 94, 21 }; } static constexpr int ownAt[10] = { 21, 22, 23, 24, 25, 28, 29, 30, 31, 32 }; enum { SaveBox = 26, DeleteBox = 27, MoreBox = 33, CloseBox = 34 };
    int ownPages() const { return jmax (1, (proc.numDrums() - kPercs + 9) / 10); }
    int listAt (Point<float> p) const { for (int i = 0; i < 35; ++i) if (listBox (i).expanded (2).contains (p)) return i; return -1; }
    int placeAt (int box_) const { if (box_ < 0) return -1; if (box_ < kPercs) return box_; for (int j = 0; j < 10; ++j) if (ownAt[j] == box_) { const int k = kPercs + ownPage * 10 + j; return k < proc.numDrums() ? k : -1; } return -1; }
    void openList (int can) { if (name) named (listCan, true); if (choosing == 2 && listCan == can) { choosing = 0; return; } browser = false; choosing = 2; listCan = can; proc.select (can); proc.placeOf (0); const int n = proc.drumIndex (proc.drumName (can)); ownPage = n >= kDrums ? (n - kDrums) / 10 : 0; }
    void drums (Graphics& g)
    {
        const Colour c = canColour[listCan]; g.setColour (bg); g.fillRect (99, 239, 690, 131); const String now = proc.drumName (listCan); auto cell = [&] (int i, const String& s, bool on, Colour ink_, Colour line_) { const auto b = listBox (i); if (on) { g.setColour (c); g.fillRoundedRectangle (b, 5); } else { g.setColour (box); g.fillRoundedRectangle (b, 5); if (! line_.isTransparent()) { g.setColour (line_); g.drawRoundedRectangle (b, 5, 1.8f); } } text (g, s, b.getCentreX(), b.getY() + 16, on ? bg : ink_, 20, 1); };
        for (int i = 0; i < kPercs; ++i) cell (i, kPerc[i], now == kPerc[i], cream, {}); for (int b : ownAt) if (const int k = placeAt (b); k >= 0) cell (b, proc.listed (k), now == proc.listed (k), mint, {}); if (proc.numDrums() == kPercs) text (g, "SAVE A SOUND AND IT SHOWS UP HERE", listBox (21).getX() + 6, GY (3) + 16, grey, 19);
        text (g, "CAN " + String (listCan + 1), listBox (20).getCentreX(), GY (2) + 16, c, 20, 1); cell (SaveBox, "SAVE", false, mint, mint); if (proc.ownDrum (listCan)) cell (DeleteBox, "DELETE", false, rose, rose); if (ownPages() > 1) cell (MoreBox, "MORE " + String (ownPage + 1) + "/" + String (ownPages()), false, cream, edge); cell (CloseBox, "CLOSE", false, cream, edge);
    }
    bool clickList (Point<float> p)
    {
        const int b = listAt (p); const int s = listCan; if (b < 0) return false;
        if (const int k = placeAt (b); k >= 0) { proc.pickDrum (s, k); message ("DRUM", proc.drumName (s)); }
        else if (b == SaveBox) { const auto n = proc.saveDrum (s); if (n.isEmpty()) message ("DRUM", "COULD NOT BE SAVED"); else { message ("SAVED", n); ownPage = (proc.numDrums() - kPercs - 1) / 10; naming (s); } }
        else if (b == DeleteBox && proc.ownDrum (s)) { const auto n = proc.drumName (s); if (proc.deleteDrum (s)) message (n, "DELETED"); ownPage = jmin (ownPage, ownPages() - 1); }
        else if (b == MoreBox) ownPage = (ownPage + 1) % ownPages(); else if (b == CloseBox) choosing = 0; return true;
    }
    // Der neue Name laesst sich gleich ueberschreiben. Enter oder ein Klick daneben behaelt ihn
    void naming (int can)
    {
        name = std::make_unique<TextEditor>(); auto& n = *name; n.setFont (pixel (21)); n.setInputRestrictions (8); n.setColour (TextEditor::backgroundColourId, box); n.setColour (TextEditor::textColourId, canColour[can]); n.setColour (TextEditor::highlightColourId, purple); n.setColour (TextEditor::outlineColourId, mint); n.setColour (TextEditor::focusedOutlineColourId, mint); n.applyFontToAllText (pixel (21)); n.setText (proc.drumName (can), false); { const int own = proc.drumIndex (proc.drumName (can)) - kDrums; n.setBounds (listBox (ownAt[jlimit (0, 9, own % 10)]).expanded (3, 3).toNearestInt()); } addAndMakeVisible (n); n.selectAll(); n.grabKeyboardFocus();
        n.onReturnKey = [this, can] { named (can, true); }; n.onEscapeKey = [this, can] { named (can, false); }; n.onFocusLost = [this, can] { named (can, true); };
    }
    void named (int can, bool keep) { if (name == nullptr) return; const auto t = name->getText(); auto* old = name.release(); old->onFocusLost = nullptr; old->setVisible (false); MessageManager::callAsync ([old] { delete old; }); if (keep && t != proc.drumName (can) && ! proc.renameDrum (can, t)) message ("NAME", "ALREADY TAKEN"); repaint(); }
    void grid (Graphics& g, double t)
    {
        const int now = proc.shownStep.load(); const auto beat = proc.beat (proc.shownBeat.load()); if (now >= 0) { g.setColour (Colours::white.withAlpha (.9f)); g.fillRoundedRectangle (GX (now) - 2.5f, 241, 42, 127, 5); }
        for (int i = 0; i < kCans; ++i)
        {
            const float y = GY (i); const bool off = proc.muted (i); const Colour c = canColour[i].withMultipliedAlpha (off ? .35f : 1.0f);
            g.setColour (c); g.fillRoundedRectangle (10, y, 86, 21, 5); if (t - shot[i].at < .12) { g.setColour (Colours::white.withAlpha (.6f)); g.fillRoundedRectangle (10, y, 86, 21, 5); } text (g, proc.drumName (i), 53, y + 16, bg, 20, 1);
            for (int s = 0; s < kSteps; ++s)
            {
                const float x = GX (s); g.setColour (s == now ? Colour (0xff7d76ad) : (s >> 2) % 2 ? box : Colour (0xff2a2160)); g.fillRoundedRectangle (x, y, 37, 21, 4); const auto q = beat.c[i][s]; if (! q.v) continue; const float w_ = (37 - (float) (q.n - 1) * 2) / (float) q.n, h_ = q.v > 1 ? 21.0f : 13.0f;
                for (int j = 0; j < q.n; ++j) { const float u = x + (float) j * (w_ + 2); g.setColour (c); g.fillRoundedRectangle (u, y + 21 - h_, w_, h_, q.n > 1 ? 2.0f : 4.0f); if (q.v > 1) { g.setColour (Colours::white.withAlpha (off ? .3f : .8f)); g.fillRect (u + 2, y + 2, w_ - 4, 3.0f); } }
            }
        }
        const String names[5] = { "SWING " + String (roundToInt (proc.value ("swing") * 100)), String (kKeyNames[roundToInt (proc.value ("key"))]) + " " + kScale[proc.scale()].name, "DRAG WAV", "DRAG MIDI", "CLEAR" };
        for (int i = 0; i < 5; ++i) { const Rectangle<float> b (791, GY (i), 80, 21); if (i == 1 && choosing == 1) { g.setColour (purple); g.fillRoundedRectangle (b, 5); } const bool lit = i == 0 && chosen (Swinging, 0); if (lit) { g.setColour (Colour (copycow::ArrowKeys::shine).withAlpha (.35f)); g.drawRoundedRectangle (b, 5, 6); } g.setColour (lit ? Colour (copycow::ArrowKeys::core) : edge); g.drawRoundedRectangle (b, 5, 1.8f); text (g, names[i], b.getCentreX(), GY (i) + 16, cream, 18, 1); }
    }
    Rectangle<float> keyBox (int i) const { return { 180 + (float) i * 50, 259, 46, 34 }; } Rectangle<float> scaleBox (int i) const { return { 180 + (float) i * 100, 315, 96, 34 }; }
    void scales (Graphics& g)
    {
        g.setColour (bg); g.fillRect (99, 239, 690, 131); g.setColour (edge); g.drawRoundedRectangle (103, 242, 682, 125, 6, 2); text (g, "KEY", 118, 283, amber, 22); text (g, "SCALE", 118, 339, amber, 22);
        for (int i = 0; i < 12; ++i) { const auto b = keyBox (i); const bool on = i == roundToInt (proc.value ("key")); g.setColour (on ? pink : box); g.fillRoundedRectangle (b, 5); text (g, kKeyNames[i], b.getCentreX(), b.getCentreY() + 7, on ? bg : cream, 22, 1); } for (int i = 0; i < kScales; ++i) { const auto b = scaleBox (i); const bool on = i == proc.scale(); g.setColour (on ? pink : box); g.fillRoundedRectangle (b, 5); text (g, kScale[i].name, b.getCentreX(), b.getCentreY() + 7, on ? bg : cream, 22, 1); }
    }
    void meter (Graphics& g)
    {
        for (int i = 0; i < 2; ++i) { const float q = jlimit (0.0f, 30.0f, (decibels (peak[i]) + 42) / 42 * 30); for (int j = 0; j < 30; ++j) { g.setColour ((float) j < q ? j > 27 ? pink : j > 21 ? yellow : mint : box); g.fillRect (862 + (float) i * 5, 222 - (float) j * 5.8f, 4.0f, 4.4f); } }
    }
    void top (Graphics& g, double)
    {
        header (g); const bool can[2] = { proc.canUndo(), proc.canRedo() }; for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, turn == i, can[i]);
        if (proc.calf) { text (g, "CALF " + String (proc.calf), 640, 27, yellow, 24, 2); for (int i = 0; i < 2; ++i) { g.setColour (i ? rose : mint); g.fillRoundedRectangle (i ? 720.0f : 656.0f, 7, 56, 25, 5); text (g, i ? "BACK" : "KEEP", i ? 748.0f : 684.0f, 26, bg, 21, 1); } return; }
        const bool m = noted(); if (! m && turn >= 0) { text (g, turn ? "REDO" : "UNDO", endX, 27, can[turn] ? mint : grey, 24, 2); return; } const String a = m ? msgA : String ("VIBE"), b = m ? msgB : String (kVibe[proc.vibe].name); text (g, b, endX, 27, mint, 24, 2); text (g, a, endX - 14 - widthOf (pixel (24), b), 27, grey, 24, 2);
    }

    // UNDO und REDO am rechten Rand, gespiegelt zu den Preset-Pfeilen. Links daneben die Meldungen
    static constexpr float endX = 776; static Rectangle<float> turnBox (int i) { return { 794 + 40 * (float) i, 7, 36, 24 }; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? mint : purple.withAlpha (.75f)) : box); g.fillRoundedRectangle (r, 5); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip_; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip_.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f); g.setColour (can ? (hover ? bg : mint) : grey.withAlpha (.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip_, t);
    }
    static int turnAt (Point<float> p) { for (int i = 0; i < 2; ++i) if (turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }

    //==============================================================================
    // Pfeiltasten im Display: sie bewegen, was man zuletzt angefasst hat. Mit SHIFT angefasst sind es alle fuenf
    struct Grip : Component, copycow::ArrowTarget { explicit Grip (Stage& s) : stage (s) {} void arrow (int d, bool fine) override { stage.step (d, fine); } Stage& stage; };
    bool chosen (int kind, int can) const { return grip.arrowOn && pick == kind && (kind == Swinging || pickAll || pickCan == can); }
    void choose() { pick = drag; pickCan = index; pickAll = all; MessageManager::callAsync ([me = SafePointer<Stage> (this)] { if (me != nullptr) me->ed.arrows.select (&me->grip); }); }
    void step (int d, bool fine)
    {
        proc.nudge (&grip); ed.all = pickAll;
        if (pick == Swinging) { proc.setParam ("swing", jlimit (0.0f, 1.0f, (std::round (proc.value ("swing") * (fine ? 1000.0f : 100.0f)) + (float) d) / (fine ? 1000.0f : 100.0f))); proc.dirty = true; message ("SWING", String (proc.value ("swing") * 100, fine ? 1 : 0) + "%"); return; }
        ed.stepCan (pickCan, Milk, d, fine);
    }

    int canAt (Point<float> p) const { if (p.y < (cowOn() ? 102 : 40) || p.y > 237) return -1; for (int i = 0; i < kCans; ++i) if (std::abs (p.x - CX (i)) < 50) return i; return -1; }
    int lidAt (Point<float> p) const { const int i = canAt (p); return i >= 0 && cowOn() && p.y < 127 ? i : -1; }
    int rowAt (Point<float> p) const { const int i = (int) std::floor ((p.y - 242) / 25); return p.y >= 242 && i < kCans ? i : -1; }
    int stepAt (float x) const { for (int s = 0; s < kSteps; ++s) if (x >= GX (s) - 2 && x < GX (s) + 39) return s; return -1; }
    int chipAt (Point<float> p) const { return p.x > 789 && p.x < 873 ? rowAt (p) : -1; } int beatAt (Point<float> p) const { for (int i = 0; i < kPatterns; ++i) if (beatBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    static bool in (Point<float> p, float x, float y, float w_, float h_) { return Rectangle<float> (x, y, w_, h_).contains (p); }
    String tipMain (Point<float> p) override
    {
        if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (beatAt (p) >= 0) return "Four beats. Click for another one, it starts with the next bar. Drag over several to play them in a row."; if (proc.calf && p.y < 36 && p.x > 650) return p.x < 716 ? "Keeps the calf as your new beat." : "Sends the calf away and brings your own beat back."; if (p.y < 36) return p.x > 610 ? "The mood RANDOM rolls in. Turn VIBE on the RANDOM plate to change it." : "";
        if (choosing == 1 && in (p, 103, 242, 682, 125)) return p.y < 304 ? "The key everything is tuned to." : "Every can snaps to this scale, so all five always fit together. FREE lets any pitch through.";
        if (choosing == 2 && in (p, 99, 239, 690, 131)) { const int b = listAt (p); return b == SaveBox ? "Saves this sound for all your songs. You can type a name right away." : b == DeleteBox && proc.ownDrum (listCan) ? "Takes this drum off your list. The sound stays in this song." : b == MoreBox && ownPages() > 1 ? "More of your own drums." : b == CloseBox ? "Back to the beat." : placeAt (b) >= 0 ? "Click to load it into this can." : ""; }
        if (in (p, 8, 38, 66, 24)) return "Sends the cow and her cans away. You get a clean view of pitch, hits and noise.";
        if (lidAt (p) >= 0) return "The lid. Closed means muted, and it stays that way when you change the preset or roll RANDOM."; if (canAt (p) >= 0) return "Click to play it. Drag the milk up or down for the pitch. With SHIFT all five move together."; if (p.x > 858 && p.y < 230) return "Output level.";
        if (const int c = chipAt (p); c >= 0) return StringArray { "Drag up or down: every second step comes later.", "Key and scale for all five cans.", "Drag it onto a track: your beat as a seamless WAV loop in song tempo, drips and echoes included.", "Drag it onto a track: your beat as a MIDI clip, C1 to E1. Mute or CLEAR the beat here, or it plays twice.", "Empties this beat." }[c];
        if (rowAt (p) >= 0) return p.x < 100 ? "Click to play it. Drag up or down for the pitch." : "Click: hit, loud hit, off. Drag sideways to paint, drag up for a roll. Loud hits also sound harder and longer."; return {};
    }
    enum Drag { Nothing, Pitch, Cell_, Chain, Swinging, Wav, Midi };
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; from = p; drag = Nothing; moved = false; all = e.mods.isShiftDown(); const int row = rowAt (p); if (name) named (listCan, true); if (choosing == 2) { if (clickList (p)) return; if (p.y > 239) choosing = 0; if (in (p, 99, 239, 690, 131)) return; }
        if (choosing == 1) { for (int i = 0; i < 12; ++i) if (keyBox (i).contains (p)) { proc.mark (false); proc.setParam ("key", (float) i); proc.dirty = true; proc.audition (0); return; } for (int i = 0; i < kScales; ++i) if (scaleBox (i).contains (p)) { proc.mark (false); proc.setParam ("scale", (float) i); proc.dirty = true; proc.audition (1); return; } choosing = 0; if (in (p, 103, 242, 682, 125) || chipAt (p) == 1) return; }
        if (const int t = turnAt (p); t >= 0) { message (t ? "REDO" : "UNDO", proc.undo (t == 1) ? "DONE" : "NOTHING LEFT"); ed.redraw(); return; }
        if (const int b = beatAt (p); b >= 0) { drag = Chain; pattern = b; proc.setChain (b, 1); if (proc.calf) proc.wean (true); return; }
        if (proc.calf && p.y < 36 && p.x > 650) { const bool keep = p.x < 716; proc.wean (keep); message ("CALF", keep ? "KEPT" : "GONE"); return; } if (p.y < 36) return;
        if (in (p, 8, 38, 66, 24)) { ed.setCows (! cowOn()); return; } if (const int i = lidAt (p); i >= 0) { ed.mute (i); return; }
        if (const int c = canAt (p) >= 0 ? canAt (p) : row >= 0 && p.x < 100 ? row : -1; c >= 0) { drag = Pitch; index = c; inRow = row >= 0; proc.select (c); choose(); proc.mark (true); note0 = proc.note (c); proc.knock (c, inRow ? .8f : jlimit (.5f, 1.0f, .55f + std::abs (p.x - CX (c)) / 45 * .65f)); return; }
        if (const int s = stepAt (p.x); row >= 0 && s >= 0 && p.x < 787)
        {
            drag = Cell_; beat = proc.shownBeat.load(); index = row; stepIndex = s; mode = 0; proc.mark (true); was = proc.beat (beat).c[row][s]; proc.edit (beat, [&] (Beat& b) { auto& q = b.c[row][s]; q.v = (uint8_t) ((q.v + 1) % 3); if (! q.v) q.n = 1; put = q.v; }); if (put) proc.audition (row, put > 1 ? 1.0f : .6f); return;
        }
        switch (chipAt (p))
        {
            case 0: drag = Swinging; choose(); proc.mark (true); level0 = proc.value ("swing"); proc.apvts.getParameter ("swing")->beginChangeGesture(); break; case 1: choosing = 1; break; case 4: proc.mark (false); proc.calf = 0; proc.edit (proc.shownBeat.load(), [] (Beat& b) { b = Beat(); }); message ("BEAT", "EMPTY"); break; case 2: case 3: drag = chipAt (p) == 2 ? Wav : Midi; message (drag == Wav ? "DRAG WAV" : "DRAG MIDI", "TO A TRACK"); break; default: break;
        }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (browser || drag == Nothing) return; const float dx = e.position.x - from.x, up = from.y - e.position.y;
        if (drag == Pitch) { if (! moved) { if (std::abs (up) < 4) return; moved = true; proc.grab (all ? -1 : index, { Milk }); } proc.turnBy (Milk, up / (cowOn() || inRow ? 76.0f : 148.0f)); if (const int n = proc.note (index); n != note0) { note0 = n; proc.audition (index, .45f); } message ("PITCH", noteName (index)); }
        else if (drag == Swinging) { const float v = jlimit (0.0f, 1.0f, level0 + up / (e.mods.isShiftDown() ? 900.0f : 180.0f)); proc.apvts.getParameter ("swing")->setValueNotifyingHost (v); proc.dirty = true; message ("SWING", String (roundToInt (v * 100)) + "%"); }
        else if (drag == Chain) { const int to = jlimit (0, 3, (int) ((e.position.x - 244) / 36)), a = jmin (pattern, to), n = std::abs (to - pattern) + 1; if (a != proc.chainStart() || n != proc.chainLength()) { proc.setChain (a, n); String s; for (int i = a; i < a + n; ++i) s << (i > a ? " > " : "") << String::charToString ((juce_wchar) ('A' + i)); message ("BEAT", s); } }
        else if (drag == Wav || drag == Midi) { if (std::abs (dx) + std::abs (up) < 7) return; const bool w_ = drag == Wav; drag = Nothing; const auto f = w_ ? proc.writeWav() : proc.writeMidi(); if (f.existsAsFile()) { message (w_ ? "WAV" : "MIDI", "IN YOUR MUSIC FOLDER"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } else message (w_ ? "WAV" : "MIDI", "COULD NOT BE SAVED"); }
        else if (drag == Cell_)
        {
            if (! mode) { if (std::abs (up) > 9 && std::abs (up) > std::abs (dx)) { mode = 2; proc.edit (beat, [&] (Beat& b) { b.c[index][stepIndex].v = jmax ((uint8_t) 1, was.v); }); } else if (std::abs (dx) > 22) mode = 1; }
            const auto now = proc.beat (beat); if (mode == 2) { const int n = jlimit (1, kMaxRoll, was.n + roundToInt (up / 16)); if (n != now.c[index][stepIndex].n) proc.edit (beat, [&] (Beat& b) { b.c[index][stepIndex].n = (uint8_t) n; }); message ("ROLL", n > 1 ? String (n) + " HITS" : String ("OFF")); }
            else if (mode == 1) if (const int s = stepAt (e.position.x); s >= 0 && now.c[index][s].v != put) proc.edit (beat, [&] (Beat& b) { b.c[index][s] = { put, 1 }; });
        }
    }
    void listen (int can) { index = can; const double t = clockNow(); if (t - heard < .14) return; heard = t; proc.audition (index, .7f); }
    void mouseUp (const MouseEvent&) override { if (drag == Pitch) proc.release(); if (drag == Swinging) proc.apvts.getParameter ("swing")->endChangeGesture(); if (drag != Nothing) proc.settle(); drag = Nothing; }
    void mouseDoubleClick (const MouseEvent& e) override
    {
        if (browser || choosing == 2) return; const auto p = e.position; if (const int i = canAt (p); i >= 0 && lidAt (p) < 0) { proc.release(); proc.mark (false); proc.resetSound (e.mods.isShiftDown() ? -1 : i, Milk); drag = Nothing; message ("PITCH", noteName (i)); return; }
        if (chipAt (p) == 0) { proc.mark (false); proc.setParam ("swing", 0); message ("SWING", "0%"); }
    }

    CowaEditor& ed; CowaProcessor& proc; struct { float sour, drunk, stoned, spaced; } k {}; struct Hit_ { double at = -9; float v = 0; } shot[kCans]; struct Arm { float x, y; int can; double at = -9; } arm[2] { { 216, 92, 1 }, { 664, 92, 3 } }; struct Drop { float x, y, vx, vy, r; Colour c; }; std::vector<Drop> drops; Random dice { 7 };
    float time = 1.2f, tip = 0, peak[2] {}, eye = 0, level0 = 0; double last = clockNow(), until = 0; int side = 0, watching = 2, drag = Nothing, index = 0, stepIndex = 0, beat = 0, mode = 0, pattern = 0, note0 = 0; bool moved = false, inRow = false, all = false; double heard = 0; int choosing = 0, listCan = 0, ownPage = 0, over = -1, preset = -1;   // choosing: 1 Tonart, 2 Liste der Drums
    std::unique_ptr<TextEditor> name; uint8_t put = 0; Grip grip { *this }; int turn = -1, pick = Nothing, pickCan = 0; bool pickAll = false; Cell was; Point<float> from; String msgA, msgB;
};
void CowaEditor::say (const String& a, const String& b) { if (stage != nullptr) stage->message (a, b); }
int CowaEditor::screenTarget (Point<float> p) const
{
    return stage->chipAt (p) == 0 ? (int) TSwing : stage->canAt (p) >= 0 ? (int) TMilk : -1;
}
std::vector<Rectangle<float>> CowaEditor::screenAreas (int t) const
{
    std::vector<Rectangle<float>> r; if (t == TSwing) r.push_back ({ 791, GY (0), 80, 21 }); if (t == TMilk) for (int i = 0; i < kCans; ++i) r.push_back (proc.cows != 0 ? Rectangle<float> (CX (i) - 48, 112, 96, 120) : Rectangle<float> (CX (i) - 49, 62, 98, 170)); return r;
}

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
namespace
{
const char* const canTip[kAll] = { "", "Soft hand or hard stick.", "Left: the pitch falls like on a bongo. Right: it rises like a water drop. The middle is off.", "How long it rings.", "Foam: mixes in noise. Left is pure tone, the middle is a rattle, far right only hiss.", "The pitch, the same as dragging the milk. It snaps to the scale.", "How loud this drum is. Presets and RANDOM never touch it.", "Left or right. Presets and RANDOM never touch it, double-click puts the drum back where its can stands." };
const char* const canName[kAll] = { "TUNE", "HARD", "BEND", "DECAY", "FROTH", "PITCH", "VOLUME", "PAN" };
Rectangle<float> windowOf (int i) { return { plateX (i) + 30, 539, 116, 20 }; }
constexpr int lampX[6] = { 342, 402, 591, 643, 695, 747 };
}
void CowaEditor::knob (const char* name, int target, float x, float r, const char* tip) { addKnob ({ [name] { return String (name); }, [target] { return String (kGlobalIds[target]); }, x, 785, r, 828, 13.4f, target, kTargetNames[target], tip }); roles.push_back ({ -1, target }); }
// Ein Regler auf der Platte einer Drum. Mit SHIFT angefasst drehen alle fuenf mit, die Unterschiede bleiben
void CowaEditor::canKnob (int i, int k, float x, float y, float r, float labelY, float font)
{
    const char* label = k == Fill ? "FILL" : canName[k]; const int targets_[kAll] = { TTune, THard, TBend, TDecay, TFroth, TMilk, -1, TPan };
    KnobSpec s { [label] { return String (label); }, [] { return String(); }, plateX (i) + x, y, r, labelY, font, k == Fill ? -1 : targets_[k], "CAN " + String (i + 1) + " " + label, String (k == Fill ? "What is in the can: MILK is round, CREAM long and dark, BUTTER short, CHEESE woody, ICE rings like glass." : canTip[k]) + " SHIFT turns all five." };
    s.who = [this, i, label] { return (all ? String ("ALL FIVE") : cowa.drumName (i)) + " " + label; }; s.step = [this, i, k] (int d, bool fine) { stepCan (i, k, d, fine); };
    if (k == Fill)
    {
        s.steps = kFills; s.tint = [this, i] { return milkColour[cowa.fill (i)]; }; s.get = [this, i] { return (float) cowa.fill (i) / (kFills - 1); }; s.hold = [this, i] (bool on) { if (on) { all = ModifierKeys::getCurrentModifiers().isShiftDown(); cowa.select (i); } };
        s.put = [this, i] (float v) { if (const int f = roundToInt (v * (kFills - 1)); f != cowa.fill (i)) { cowa.setFill (all ? -1 : i, f); cowa.audition (i, .8f); } }; s.reset = [this, i] { cowa.setFill (all ? -1 : i, cowa.homeFill (i)); };
    }
    else
    {
        s.get = [this, i, k] { return cowa.side (i, k, cowa.sour()); }; s.reset = [this, i, k] { cowa.resetSound (all ? -1 : i, k); };
        s.hold = [this, i, k] (bool on) { if (! on) { cowa.release(); return; } all = ModifierKeys::getCurrentModifiers().isShiftDown(); cowa.select (i); cowa.grab (all ? -1 : i, { k }); from = cowa.side (i, k, cowa.sour()); noteWas = cowa.note (i); };
        s.put = [this, i, k] (float v) { if ((k == Bend || k == Pan) && std::abs (v - .5f) < .025f) v = .5f; cowa.turnBy (k, v - from); if (k != Milk) stage->listen (i); else if (const int n = cowa.note (i); n != noteWas) { noteWas = n; cowa.audition (i, .7f); } };
    }
    if (k != Fill) s.tint = [i] { return onPlate[i]; };   // der Zeiger traegt die Farbe der Drum, FILL die Farbe der Fuellung
    if (r < 16) s.labelX = x < 100 ? -2.5f : x > 140 ? 2.5f : 0.0f; addKnob (std::move (s)); roles.push_back ({ i, k });
}
// Pfeiltasten: ein Druck ist 1 %, an der Tonhoehe ein Ton der Leiter
void CowaEditor::stepCan (int i, int k, int d, bool fine)
{
    if (k == Fill) { cowa.setFill (all ? -1 : i, jlimit (0, kFills - 1, cowa.fill (i) + d)); cowa.audition (i, .8f); return; }
    const int old = cowa.note (i); cowa.grab (all ? -1 : i, { k }); if (k == Milk && cowa.scale() != kFree) { for (int j = 1; j <= 100 && cowa.note (i) == old; ++j) cowa.turnBy (k, (float) (d * j) * .01f); } else cowa.turnBy (k, (float) d * (fine ? .001f : .01f));
    cowa.release(); cowa.dirty = true; if (k == Milk) say ("PITCH", stage->noteName (i)); stage->listen (i);
}
void CowaEditor::mute (int i) { const bool on = cowa.muted (i); cowa.mark (false); cowa.setParam ("mute" + String (i + 1), on ? 0.0f : 1.0f); cowa.dirty = true; say (cowa.drumName (i), on ? "BACK" : "MUTED"); }
void CowaEditor::rollThe (int parts, int lamp, const char* what)
{
    const bool one = ModifierKeys::getCurrentModifiers().isShiftDown(); cowa.randomise (parts, one ? cowa.selected() : -1); say (one ? cowa.drumName (cowa.selected()) : String (kVibe[cowa.vibe].name), what); pressed[lamp] = 6; stage->browser = false; if (stage->choosing == 1) stage->choosing = 0;
}
CowaEditor::CowaEditor (CowaProcessor& p) : CowEditor (p, 903, "COWA-BONGO", "BANG THE HERD", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "COWA-BONGO"), cowa (p)
{
    auto s = std::make_unique<Stage> (*this); stage = s.get(); setScreen (std::move (s), 130);
    const float smallX[3] = { 88, 121, 154 }; const int small_[6] = { Pan, Hard, Bend, Decay, Froth, Fill };
    for (int i = 0; i < kCans; ++i)
    {
        canKnob (i, Loud, 42, 604, 27, 642, 15.2f); for (int j = 0; j < 6; ++j) canKnob (i, small_[j], smallX[j % 3], j < 3 ? 598.0f : 654.0f, 13.5f, j < 3 ? 620.5f : 676.5f, 10.2f);
        const auto w = windowOf (i).toNearestInt().expanded (2); addPress (w.withWidth (30), "Can " + String (i + 1) + " Previous Drum", [this, i] { cowa.select (i); cowa.nextDrum (i, -1); say ("DRUM", cowa.drumName (i)); }, "Previous drum."); addPress (w.withTrimmedLeft (w.getWidth() - 30), "Can " + String (i + 1) + " Next Drum", [this, i] { cowa.select (i); cowa.nextDrum (i, 1); say ("DRUM", cowa.drumName (i)); }, "Next drum. 19 of them, then your own.");
        addPress (w.reduced (30, 0), "Can " + String (i + 1) + " Drums", [this, i] { stage->openList (i); }, "Shows all drums in the display. You can save your own there, too."); addPress (Rectangle<int> (44, 40).withCentre ({ (int) plateX (i) + 42, 680 }), "Can " + String (i + 1) + " Mute", [this, i] { mute (i); }, "Mutes this drum. It stays muted when you change the preset or roll RANDOM.");
    }
    knob ("DRIPS", TDrips, 59, 22, "Every hit repeats after itself, higher and faster and faster, like a dripping tap. 0 is off."); knob ("DRUNK", TDrunk, 111, 22, "Timing and pitch stagger. 0 is sober."); knob ("STONED", TStoned, 163, 22, "Lags behind, sounds lower and rings longer. 0 is off."); knob ("SPACED", TSpaced, 215, 22, "Hits float off as echoes, left and right. Past the middle every echo climbs higher. 0 is off.");
    knob ("SOUR", TSour, 267, 22, "Glides all five drums to a second set of sounds and pitches, the beat stays. Shape a drum while this is on the right and you change the sour set.");
    {   // VIBE und WILD sind keine Parameter: sie bestimmen nur, wie RANDOM wuerfelt
        KnobSpec v { [] { return String ("VIBE"); }, [] { return String(); }, 475, 785, 22, 828, 13.4f, -1, "VIBE", "The mood RANDOM rolls in. Drag it, or click for the next one. A preset brings its own vibe along." }; v.steps = kVibes; v.get = [this] { return (float) cowa.vibe / (kVibes - 1); }; v.put = [this] (float x) { cowa.vibe = jlimit (0, kVibes - 1, roundToInt (x * (kVibes - 1))); }; v.tap = [this] { cowa.vibe = (cowa.vibe + 1) % kVibes; }; v.step = [this] (int d, bool) { cowa.vibe = jlimit (0, kVibes - 1, cowa.vibe + d); }; addKnob (std::move (v)); roles.push_back ({ -1, Vibe });
        KnobSpec w { [] { return String ("WILD"); }, [] { return String(); }, 527, 785, 22, 828, 13.4f, -1, "WILD", "How far RANDOM strays from the vibe. 0 stays in style, far right anything can happen." }; w.get = [this] { return cowa.wild; }; w.put = [this] (float x) { cowa.wild = x; }; w.step = [this] (int d, bool fine) { cowa.wild = jlimit (0.0f, 1.0f, cowa.wild + (float) d * (fine ? .001f : .01f)); }; w.reset = [this] { cowa.wild = .3f; }; addKnob (std::move (w)); roles.push_back ({ -1, Wild });
    }
    knob ("PUNCH", TPunch, 818, 19.5f, "More snap and weight for everything. 0 is clean, far right is squashed and dirty."); knob ("ROOM", TRoom, 863, 19.5f, "Puts the whole herd in a big wooden barn. 0 is dry."); knob ("LEVEL", TLevel, 908, 19.5f, "Final volume. Presets and RANDOM leave it alone.");
    auto round = [] (int i) { return Rectangle<int> (i < 2 ? 60 : 50, i < 2 ? 60 : 50).withCentre ({ lampX[i], 785 }); };
    addPress (round (0), "SPILL", [this] { cowa.setParam ("spill", 1); say ("SPILL", "OOPS"); }, "Hold it: the cans tip over, the pitch pours away and the beat stops. Let go and they fill up again.", [this] { cowa.setParam ("spill", 0); });
    addPress (round (1), "BREED", [this] { cowa.breed(); pressed[1] = 6; stage->browser = false; }, "Your beat gets a calf: almost the same, a few hits different. Press again for another one, then KEEP it or go BACK.");
    addPress (round (2), "SEQ", [this] { rollThe (CowaProcessor::Seq, 2, "NEW SEQ"); }, "Rolls a new beat in this vibe. Sounds and notes stay. With SHIFT only the drum you touched last.");
    addPress (round (3), "SOUND", [this] { rollThe (CowaProcessor::Sounds, 3, "NEW SOUND"); }, "Rolls new drums in this vibe. The beat and the notes stay. With SHIFT only the drum you touched last.");
    addPress (round (4), "MELODY", [this] { rollThe (CowaProcessor::Melody, 4, "NEW MELODY"); }, "Rolls new notes for the five cans. The beat and the sounds stay. With SHIFT only the drum you touched last.");
    addPress (round (5), "ALL", [this] { rollThe (CowaProcessor::All, 5, "ALL NEW"); }, "Everything new: beat, sounds and notes. Volumes, mutes, LEVEL and MILK-SHAKE stay. UNDO brings it all back.");
    finish(); attachLamp (updates, "cowa-bongo");
    hood.attach (*badge->getParentComponent(), *badge, pixelFace(), "COWA-BONGO", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a, b); cowa.hoodMoved(); }); updates.useHood (hood);
}
CowaEditor::~CowaEditor() { stopTimer(); cowa.release(); if (cowa.value ("spill") > .5f) cowa.setParam ("spill", 0); }

int CowaEditor::lights() const { int n = cowa.value ("spill") > .5f ? 1 : 0; for (int i = 1; i < 6; ++i) if (pressed[i] > 0) n |= 1 << i; return n; }
String CowaEditor::knobText (int i) const
{
    const auto r = roles[(size_t) i]; if (r.can >= 0) return stage->reading (r.can, r.k); if (r.k == Vibe) return kVibe[cowa.vibe].name; if (r.k == Wild) return String (roundToInt (cowa.wild * 100)) + "%";
    const int t = r.k; const float x = cowa.value (kGlobalIds[t]); const int per = roundToInt (x * 100);
    switch (t)
    {
        case TDrips: { const int n = roundToInt (x * 8); return n ? String (n) + (n > 1 ? " DRIPS" : " DRIP") : String ("OFF"); } case TLevel: return x < .01f ? String ("SILENT") : String (40 * std::log10 (x / .75f), 1) + " DB"; case TSour: return x < .02f ? String ("FRESH") : x > .98f ? String ("ALL SOUR") : String (per) + "% SOUR"; default: return x < .01f ? String ("OFF") : String (per) + "%";
    }
}
void CowaEditor::paintPanel (Graphics& g)
{
    const auto clip = g.getClipBounds().toFloat();
    for (int i = 0; i < kCans; ++i)   // je Drum: Fenster mit dem Namen, darunter eine Linie, die mit jedem Schlag leuchtet, und MUTE
    {
        const float x = plateX (i); const auto w = windowOf (i); const auto& s = plates[(size_t) i]; if (! clip.intersects (Rectangle<float> { x, 534, 176, 172 })) continue;
        g.setColour (Colours::black.withAlpha (.35f)); g.drawRoundedRectangle (w.translated (.6f, 1), 4, 2); g.setColour (bg); g.fillRoundedRectangle (w, 4); g.setColour (Colour (0xff24173a)); g.drawRoundedRectangle (w, 4, 1.4f); text (g, "<", x + 39, 555, cream, 19, 1); text (g, ">", x + 137, 555, cream, 19, 1); text (g, s.name, x + 88, 555, onPlate[i], 20, 1); if (s.open) { g.setColour (canColour[i]); g.drawRoundedRectangle (w.reduced (1), 3.5f, 1.8f); }
        g.setColour (canColour[i].withAlpha (.3f + .175f * (float) s.hit)); g.fillRoundedRectangle (x + 30, 562, 116, 2.6f, 1.3f); handText (g, "MUTE", x + 42, 692, 13.4f, 1, ink, .45f); if (s.muted) light (g, Rectangle<float> (23, 23).withCentre ({ x + 42, 673 }), 1, true, 8);
    }
    const Colour sign = ink.withAlpha (.8f); handText (g, "FUN", 163, 736, 16, 1, sign, .4f); handText (g, "PUSH ME", 372, 736, 16, 1, sign, .4f); handText (g, "RANDOM", 612, 736, 16, 1, sign, .4f); handText (g, "OUTPUT", 863, 736, 16, 1, sign, .4f);
    const char* names[6] = { "SPILL", "BREED", "SEQ", "SOUND", "MELODY", "ALL" }; const int on = lights(); for (int i = 0; i < 6; ++i) { handText (g, names[i], (float) lampX[i], 828, 13.4f, 1, ink, .45f); if (on >> i & 1) light (g, Rectangle<float> (i < 2 ? 54.0f : 46.0f, i < 2 ? 54.0f : 46.0f).withCentre ({ (float) lampX[i], 785 }), 1, true, 11); }
}
void CowaEditor::tickPanel()
{
    for (auto& x : pressed) if (x > 0) --x; const double t = clockNow();
    for (int i = 0; i < kCans; ++i) { const Seen s { cowa.drumName (i), cowa.muted (i), stage->choosing == 2 && stage->listCan == i, jlimit (0, 4, roundToInt (std::exp (-(t - stage->shot[i].at) * 9) * stage->shot[i].v * 4)) }; auto& o = plates[(size_t) i]; if (s == o) continue; const int x = (int) plateX (i); if (s.muted != o.muted) redraw ({ x + 16, 646, 52, 54 }); o = s; redraw ({ x + 26, 536, 124, 32 }); }
}
