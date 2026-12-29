#include "Editor.h"
using namespace cowui;
using namespace cowa;

namespace
{
constexpr float pi = MathConstants<float>::pi;
const Colour canColour[kCans] = { Colour (0xffff6ba6), Colour (0xffffb35c), Colour (0xffffe45c), Colour (0xff7dffe6), Colour (0xffa98bff) };
const Colour milkColour[kFills] = { Colour (0xfff6ecd0), Colour (0xffffd9a0), Colour (0xffffe45c), Colour (0xffffb35c), Colour (0xff9fe9ff) };
const char* const fillTip[kFills] = { "MILK: round and wet, the classic bongo.", "CREAM: thick, dark and long.", "BUTTER: short and fat, a muted thud.", "CHEESE: woody and full of holes, like a log drum.", "ICE: glassy and bright, rings like a bottle." };
const Colour bg (0xff08061a), box (0xff1d1645), grey (0xffa79ce0), edge (0xff6f62b0), amber (0xffffb35c);
constexpr float canX[kCans] = { 74, 234, 394, 554, 714 }, small = .8f; constexpr float SX (int i) { return 394 + (canX[i] - 394) * small; } constexpr float GX (int s) { return 128 + (float) s * 39 + (float) (s >> 2) * 7; } constexpr float GY (int i) { return 240 + (float) i * 25; }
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
    Stage (CowaEditor& e) : Screen (e.cowa, 372, 880), ed (e), proc (e.cowa) { setOpaque (true); setTitle ("Display"); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; until = clockNow() + 1.7; }

    // Farbe und Fuellstand
    float level (int i) const { return proc.liveSound (i, Milk); }
    Colour milk (int i) const { return milkColour[proc.fill (i)].interpolatedWith (Colour (150, 200, 60), k.sour * .6f); }
    bool cowOn() const { return proc.cows != 0; }
    float surface (int i) const { const float l = level (i); return cowOn() ? (275 - l * 74) * small - 4 : mix (202 - l * 142, 216, tip); }
    String noteName (int i) const { return MidiMessage::getMidiNoteName (proc.note (i), true, true, 3); }
    bool noted() const { return clockNow() < until; }

    // 30-mal pro Sekunde
    void tick() override
    {
        const double t = clockNow(); const float dt = (float) jlimit (.0, .1, t - last); last = t; time += dt; tip = proc.spilled.load(); k = { proc.live (TSour), proc.live (TDrunk), proc.live (TStoned), proc.live (TSpaced) };
        int a, b, c, d; proc.fifo.prepareToRead (proc.fifo.getNumReady(), a, b, c, d); for (int i = a; i < a + b; ++i) seen (proc.shows[(size_t) i], t); for (int i = c; i < c + d; ++i) seen (proc.shows[(size_t) i], t); proc.fifo.finishedRead (b + d);
        for (size_t i = 0; i < 2; ++i) { const float p = proc.engine.peak[i].exchange (0); peak[i] += (p - peak[i]) * (p > peak[i] ? .9f : .16f); }
        for (auto& q : drops) { q.vy += 520 * dt; q.x += q.vx * dt; q.y += q.vy * dt; } drops.erase (std::remove_if (drops.begin(), drops.end(), [] (const Drop& q) { return q.y > 284; }), drops.end()); if (! cowOn()) drops.clear();
        eye += ((float) (watching - 2) * .5f - eye) * jmin (1.0f, dt * 9); const auto m = getMouseXYRelative().toFloat(); setMouseCursor (chipAt (m) == 4 ? MouseCursor::DraggingHandCursor : MouseCursor::PointingHandCursor);
    }
    void seen (const Note& n, double t)
    {
        auto& a = shot[n.can]; Random& r = dice; if (! n.drip) { a = { t, n.vel }; if (cowOn()) for (int j = 0; j < 2 + (int) (n.vel * 4) && drops.size() < 90; ++j) drops.push_back ({ canX[n.can] + (r.nextFloat() - .5f) * 26, 172, (r.nextFloat() - .5f) * 90, -90 - r.nextFloat() * 130 * n.vel, 2 + r.nextFloat() * 2.5f, milk (n.can) }); } else if (cowOn() && drops.size() < 90) drops.push_back ({ canX[n.can] + 43, 252, 34, -12, 3.4f, milk (n.can) });
        if (n.drip || n.ghost) return; const int s = n.can < 2 ? 0 : n.can > 2 ? 1 : (side ^= 1); if (n.can == 2 && arm[1 - s].can == 2) arm[1 - s].can = s ? 1 : 3; arm[s].can = n.can; arm[s].at = t; watching = n.can; touched = true;
    }

    //==============================================================================
    void paintMain (Graphics& g) override
    {
        const double t = clockNow(); if (cowOn()) paintBarn (g, t); else paintClean (g, t);
        if (tip < .12f) pills (g, t); side_ (g); grid (g, t); meter (g); top (g, t); if (choosing) scales (g);
    }
    void paintBarn (Graphics& g, double t)
    {
        for (int i = 0; i < 26; ++i) { const float r = 1 + hash (i, 3, 1); g.setColour ((i % 3 ? cream : violet).withMultipliedAlpha ((.12f + k.spaced * .8f) * (.5f + .5f * std::sin (time * 1.4f + (float) i * 2.3f)))); g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre ({ hash (i, 1, 1) * 740 + 14, 40 + hash (i, 2, 1) * 90 })); }
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::translation (-394, 0).scaled (small).translated (394, -4)); g.setColour (Colour (0xff54479a)); g.fillRect (0, 283, 790, 2); cow (g, t);
        if (proc.calf > 0) { Graphics::ScopedSaveState s (g); g.addTransform (AffineTransform::translation (-394, -284 - std::abs (std::sin (time * 5)) * 5).scaled (.55f).translated (634, 284)); cow (g, t); }
        for (int i = 0; i < kCans; ++i) can (g, i, t); arms (g, t);
        if (tip > .02f) { Path p; p.startNewSubPath (0, 285); for (float x = 0; x <= 790; x += 10) p.lineTo (x, 285 - 11 * tip * jmin (1.0f, x / 60, (790 - x) / 60) - std::sin (x * .05f + time * 5) * 2 * tip); p.lineTo (790, 285); p.closeSubPath(); g.setColour (milk (2).withMultipliedAlpha (.92f)); g.fillPath (p); }
        for (auto& d : drops) { g.setColour (d.c); g.fillEllipse (Rectangle<float> (2 * d.r, 2 * d.r).withCentre ({ d.x, d.y })); }
    }
    void can (Graphics& g, int i, double t)
    {
        const float hit = (float) std::exp (-(t - shot[i].at) * 9) * shot[i].v, froth = proc.liveSound (i, Froth), way = i < 3 ? 1.0f : -1.0f, turn = tip * 1.12f * way + std::sin (time * 1.7f + (float) i * 1.3f) * k.drunk * .1f * (1 - tip), lift = k.spaced * (9 + 6 * std::sin (time * 1.1f + (float) i * 1.7f)) * (1 - tip), full = level (i); const int fill = proc.fill (i), sel = proc.selected(); const bool mine = sel == i, dim = sel >= 0 && ! mine, off = proc.muted (i); const Colour col = off ? canColour[i].withMultipliedAlpha (.45f) : canColour[i], in = milk (i);
        if (lift > 1) { g.setColour (purple.withAlpha (.35f)); g.fillPath (oval (canX[i], 283, 34 - lift, 3)); }
        if (mine && tip < .1f) { ColourGradient q (col.withAlpha (.5f), canX[i], 230, col.withAlpha (0.0f), canX[i] + 84, 230, true); g.setGradientFill (q); g.fillRect (canX[i] - 84, 146.0f, 168.0f, 138.0f); }
        const float foot_ = way * 40 * jmin (1.0f, tip * 3); Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (1 + hit * .07f, 1 - hit * .08f).translated (-foot_, 0).rotated (turn).translated (foot_ + canX[i] - way * 22 * tip, 281 - lift)); const auto& c = canShape(); tint (g, c, .1f, col);
        {   // die Milch bleibt waagerecht, auch wenn die Kanne kippt
            Graphics::ScopedSaveState s (g); g.reduceClipRegion (c); g.addTransform (AffineTransform::rotation (-turn)); const float y = mix (-6 - full * 74, 4, tip), amp = 1.4f + hit * 8 + k.stoned * 2.5f, pace = k.stoned > .3f ? 1.5f : 4.0f; Path p; p.startNewSubPath (-150, 90); for (float x = -150; x <= 150; x += 5) p.lineTo (x, y + std::sin (x * .09f + time * pace + (float) i) * amp); p.lineTo (150, 90); p.closeSubPath(); g.setColour (in.withMultipliedAlpha (off ? .4f : 1.0f)); g.fillPath (p);
            if (fill == 3) { g.setColour (Colour (0xffc9772a)); for (auto& q : { std::array<float, 3> { -22, 22, 6 }, { 10, 34, 8 }, { 24, 14, 4 }, { -8, 52, 5 } }) g.fillPath (oval (q[0], y + q[1], q[2], q[2])); }
            if (fill == 4) { g.setColour (Colours::white); for (auto& q : { Point<float> (-20, 16), { 12, 30 }, { -6, 50 } }) g.drawRect (q.x, y + q.y, 15.0f, 13.0f, 2.0f); } if (fill == 2) { g.setColour (Colour (0xfffff6c0)); g.fillRect (-60.0f, y + 9, 120.0f, 4.0f); }
            if (froth > .03f && tip < .3f) for (int j = 0; j < 5 + roundToInt (froth * 16); ++j) { const float r = 3 + hash (j, i, 5) * 4.5f * (.6f + froth) + hit * 2; const auto b = Rectangle<float> (2 * r, 2 * r).withCentre ({ -38 + hash (j, i, 3) * 76, y - hash (j, i, 4) * froth * 18 * (1 + hit * .7f) + std::sin (time * 1.5f + (float) j) * .8f }); g.setColour (Colours::white); g.fillEllipse (b); g.setColour (Colour (0xffc9c0ea)); g.drawEllipse (b, 1.2f); }
        }
        const Colour rim = (hit > .25f || mine ? Colours::white : col).withMultipliedAlpha (dim && hit < .1f ? .6f : 1.0f); g.setColour (rim); line (g, c, mine ? 4.4f : 3.4f); const Path lid = roundBox (-30, -113, 60, 9, 4); g.setColour (bg); g.fillPath (lid); g.setColour (rim); line (g, lid, mine ? 4.4f : 3.4f);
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
            auto& a = arm[s]; const float q = s ? 1.0f : -1.0f; if (step >= 0 && t - a.at > .09) { for (int i : { s ? 4 : 0, s ? 3 : 1 }) if (beat.c[i][(step + 1) & 15].v && ! proc.muted (i)) a.can = i; } const float hit = ease (1 - (float) (t - a.at) / .15f), tx = canX[a.can] - q * 40, ty = tip > .1f ? 96 : 122 + hit * 20 + std::sin (time * 1.6f + (float) s) * 2; a.x += (tx - a.x) * .55f; a.y += (ty - a.y) * .85f;
            const float sx = 394 + q * 58, sy = 158; Path p; p.startNewSubPath (sx, sy); p.quadraticTo ((sx + a.x) / 2, jmax (sy, a.y) + 12 - std::abs (sx - a.x) * .12f, a.x, a.y); g.setColour (cream); line (g, p, 17); g.setColour (Colour (0xff2a2636)); line (g, p, 9.5f);
            { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (tip > .1f ? -1.2f : mix (-.75f, .42f, hit)).scaled (q, 1).translated (a.x, a.y)); Path w; w.startNewSubPath (-8, 0); w.lineTo (38, 0); g.setColour (amber); line (g, w, 4.5f); g.setColour (rose); g.fillPath (oval (42, 0, 7, 7)); }
            const Path hoof = roundBox (a.x - 11, a.y - 10, 22, 20, 7); g.setColour (Colour (0xff4b4854)); g.fillPath (hoof); g.setColour (cream); line (g, hoof, 3);
        }
    }
    // Ohne Kuh: fuenf Saeulen. Hoehe ist die Tonhoehe, jeder Schlag laeuft als Welle ueber die Oberflaeche, Schaum macht sie zackig
    void paintClean (Graphics& g, double t)
    {
        for (int i = 0; i < kCans; ++i)
        {
            const float froth = proc.liveSound (i, Froth), len = .12f + .045f * std::pow (28.0f, proc.liveSound (i, Decay)), hit = (float) std::exp (-(t - shot[i].at) / len) * shot[i].v, x = SX (i) - 48 + std::sin (time * 1.7f + (float) i) * k.drunk * 5, y = surface (i), f = .14f + level (i) * .4f; const int noise = (int) (t * 24) & 1023; const Colour c = proc.muted (i) ? canColour[i].withMultipliedAlpha (.35f) : canColour[i];
            auto at = [&] (int q) { return y + std::sin ((float) q * f + time * (k.stoned > .3f ? 9.0f : 22.0f)) * 13 * hit * (1 - froth * .7f) * std::sin ((float) q / 96 * pi) + (hash (q, noise, i) - .5f) * froth * (5 + 24 * hit); };
            const Path b = roundBox (x, 46, 96, 172, 10); g.setColour (Colour (0xff120d30)); g.fillPath (b); { Graphics::ScopedSaveState save (g); g.reduceClipRegion (b); Path top_, fill_; for (int q = 0; q <= 96; q += 2) q ? top_.lineTo (x + (float) q, at (q)) : top_.startNewSubPath (x, at (0)); fill_ = top_; fill_.lineTo (x + 96, 220); fill_.lineTo (x, 220); fill_.closeSubPath(); g.setColour (c.withMultipliedAlpha (.28f + hit * .5f)); g.fillPath (fill_); g.setColour (c); line (g, top_, 3); for (int j = 1; j < 4 && k.spaced > .05f; ++j) { g.setColour (c.withMultipliedAlpha (jlimit (0.0f, 1.0f, k.spaced * hit * (1 - (float) j * .25f)))); g.fillRect (x + 8, y - (float) j * 11, 80.0f, 1.5f); } }
            if (proc.selected() == i) { g.setColour (Colours::white); line (g, b, 3); }
        }
    }
    void pills (Graphics& g, double t)   // Notenschild auf der Oberflaeche, die Pfeile sagen: hier ziehen
    {
        for (int i = 0; i < kCans; ++i)
        {
            const float x = SX (i), y = jlimit (58.0f, 206.0f, surface (i)); const bool hot = t - shot[i].at < .12; const Path p = roundBox (x - 23, y - 10, 46, 20, 10); g.setColour (hot ? Colours::white : bg); g.fillPath (p); g.setColour (canColour[i]); line (g, p, 2); text (g, noteName (i), x, y + 6, hot ? bg : Colours::white, 20, 1);
            for (float d : { -1.0f, 1.0f }) { Path a; a.addTriangle (x - 6, y + d * 14, x + 6, y + d * 14, x, y + d * 20); g.setColour (bg); line (g, a, 3); g.setColour (canColour[i]); g.fillPath (a); }
        }
    }
    void side_ (Graphics& g)   // A bis D und der COW-Schalter
    {
        const bool on = std::fmod (clockNow(), .5) < .25; const int a = proc.chainStart(), n = proc.chainLength(), now = proc.shownBeat.load();
        for (int i = 0; i < kPatterns; ++i) { const float y = 45 + (float) i * 33; const bool in = i >= a && i < a + n, here = i == now; const Path p = roundBox (9, y, 34, 27, 5); g.setColour (here ? cream : in && (n > 1 || on) ? purple : box); g.fillPath (p); if (in) { g.setColour (canColour[4]); line (g, p, 2); } text (g, String::charToString ((juce_wchar) ('A' + i)), 26, y + 20, here ? bg : cream, 22, 1); }
        const bool c = cowOn(); text (g, "COW", 9, 193, c ? cream : grey, 18); g.setColour (c ? amber : plum); g.fillRoundedRectangle (9, 200, 34, 15, 7.5f); g.setColour (c ? bg : grey); g.fillPath (oval (c ? 35.0f : 17.0f, 207.5f, 5, 5));
    }
    void grid (Graphics& g, double t)
    {
        const int now = proc.shownStep.load(); const auto beat = proc.beat (proc.shownBeat.load()); if (now >= 0) { g.setColour (Colours::white.withAlpha (.9f)); g.fillRoundedRectangle (GX (now) - 2, 236, 39, 129, 5); }
        for (int i = 0; i < kCans; ++i)
        {
            const float y = GY (i); const bool off = proc.muted (i); const Colour c = canColour[i].withMultipliedAlpha (off ? .3f : 1.0f); g.setColour (canColour[i]); if (off) g.drawEllipse (15, y + 4.5f, 12, 12, 2); else g.fillEllipse (14, y + 3.5f, 14, 14);
            g.setColour (c); g.fillRoundedRectangle (38, y, 78, 21, 5); if (t - shot[i].at < .12) { g.setColour (Colours::white.withAlpha (.6f)); g.fillRoundedRectangle (38, y, 78, 21, 5); } text (g, kDrum[proc.drum (i)].name, 77, y + 16, bg, 20, 1); if (proc.selected() == i) { g.setColour (Colours::white); g.drawRoundedRectangle (37, y - 1, 80, 23, 6, 2.5f); }
            for (int s = 0; s < kSteps; ++s)
            {
                const float x = GX (s); g.setColour (s == now ? Colour (0xff7d76ad) : (s >> 2) % 2 ? box : Colour (0xff2a2160)); g.fillRoundedRectangle (x, y, 35, 21, 4); const auto q = beat.c[i][s]; if (! q.v) continue; const float w_ = (35 - (float) (q.n - 1) * 2) / (float) q.n, h_ = q.v > 1 ? 21.0f : 13.0f;
                for (int j = 0; j < q.n; ++j) { const float u = x + (float) j * (w_ + 2); g.setColour (c); g.fillRoundedRectangle (u, y + 21 - h_, w_, h_, q.n > 1 ? 2.0f : 4.0f); if (q.v > 1) { g.setColour (Colours::white.withAlpha (off ? .3f : .8f)); g.fillRect (u + 2, y + 2, w_ - 4, 3.0f); } }
            }
        }
        const String names[5] = { "SWING " + String (roundToInt (proc.value ("swing") * 100)), String (kKeyNames[roundToInt (proc.value ("key"))]) + " " + kScale[proc.scale()].name, "NEW BEAT", "CLEAR", "DRAG WAV" }; for (int i = 0; i < 5; ++i) { if (i == 1 && choosing) { g.setColour (purple); g.fillRoundedRectangle (782, GY (i), 86, 21, 5); } g.setColour (edge); g.drawRoundedRectangle (782, GY (i), 86, 21, 5, 2); text (g, names[i], 825, GY (i) + 15.5f, cream, 18, 1); }
        const bool all = proc.selected() < 0; const Path p = roundBox (716, 186, 48, 26, 13); g.setColour (all ? cream : box); g.fillPath (p); g.setColour (all ? cream : edge); line (g, p, 2); text (g, "ALL", 740, 205, all ? bg : cream, 21, 1);
    }
    Rectangle<float> keyBox (int i) const { return { 176 + (float) i * 49, 257, 45, 32 }; } Rectangle<float> scaleBox (int i) const { return { 176 + (float) i * 98, 311, 94, 32 }; }
    void scales (Graphics& g)
    {
        g.setColour (bg); g.fillRect (124, 234, 652, 134); g.setColour (edge); g.drawRoundedRectangle (126, 236, 648, 129, 6, 2); text (g, "KEY", 137, 279, amber, 21); text (g, "SCALE", 130, 333, amber, 19);
        for (int i = 0; i < 12; ++i) { const auto b = keyBox (i); const bool on = i == roundToInt (proc.value ("key")); g.setColour (on ? pink : box); g.fillRoundedRectangle (b, 5); text (g, kKeyNames[i], b.getCentreX(), b.getCentreY() + 7, on ? bg : cream, 22, 1); } for (int i = 0; i < kScales; ++i) { const auto b = scaleBox (i); const bool on = i == proc.scale(); g.setColour (on ? pink : box); g.fillRoundedRectangle (b, 5); text (g, kScale[i].name, b.getCentreX(), b.getCentreY() + 7, on ? bg : cream, 22, 1); }
    }
    void meter (Graphics& g)
    {
        for (int i = 0; i < 2; ++i) { const float q = jlimit (0.0f, 20.0f, (decibels (peak[i]) + 42) / 42 * 20); for (int j = 0; j < 20; ++j) { g.setColour ((float) j < q ? j > 17 ? pink : j > 13 ? yellow : mint : box); g.fillRect (797 + (float) i * 30, 195 - (float) j * 7.4f, 25.0f, 5.2f); } } const float d = decibels (jmax (peak[0], peak[1])); text (g, d < -60 ? String ("-INF DB") : String (d, 1) + " DB", 825, 221, cream, 19, 1);
    }
    bool picking() const { return ! proc.calf && proc.selected() >= 0 && ! noted(); }
    void top (Graphics& g, double)
    {
        header (g);
        if (proc.calf) { text (g, "CALF " + String (proc.calf), 726, 27, yellow, 24, 2); for (int i = 0; i < 2; ++i) { g.setColour (i ? rose : mint); g.fillRoundedRectangle (i ? 812.0f : 742.0f, 7, 56, 25, 5); text (g, i ? "BACK" : "KEEP", i ? 840.0f : 770.0f, 26, bg, 21, 1); } return; }
        if (picking()) { const int s = proc.selected(); text (g, "<", 722, 27, mint, 26, 1); text (g, ">", 858, 27, mint, 26, 1); text (g, kDrum[proc.drum (s)].name, 790, 27, canColour[s], 26, 1); return; }
        const bool m = noted(); const String a = m ? msgA : touched ? "KNOBS" : "CLICK = PLAY", b = m ? msgB : touched ? "ALL SOUNDS" : "DRAG = PITCH"; text (g, b, 868, 27, mint, 24, 2); text (g, a, 854 - widthOf (pixel (24), b), 27, grey, 24, 2);
    }

    //==============================================================================
    int canAt (Point<float> p) const { if (p.y < 38 || p.y > 226) return -1; for (int i = 0; i < kCans; ++i) if (std::abs (p.x - SX (i)) < 54) return i; return -1; }
    int rowAt (Point<float> p) const { const int i = (int) std::floor ((p.y - 238) / 25); return p.y >= 238 && i < kCans ? i : -1; }
    int stepAt (float x) const { for (int s = 0; s < kSteps; ++s) if (x >= GX (s) - 2 && x < GX (s) + 37) return s; return -1; }
    int chipAt (Point<float> p) const { return p.x > 780 && p.x < 870 ? rowAt (p) : -1; }
    static bool in (Point<float> p, float x, float y, float w_, float h_) { return Rectangle<float> (x, y, w_, h_).contains (p); }
    bool onAll (Point<float> p) const { return in (p, 712, 182, 56, 34); }
    String tipMain (Point<float> p) override
    {
        if (proc.calf && p.y < 36 && p.x > 740) return p.x < 805 ? "Keeps the calf as your new beat." : "Sends the calf away and brings your own beat back."; if (picking() && p.y < 36 && p.x > 705) return "Next or previous drum for this can. 24 of them, each with its own filling and knobs."; if (p.y < 36) return {};
        if (choosing && in (p, 126, 236, 648, 129)) return p.y < 295 ? "The key everything is tuned to." : "Every can snaps to this scale, so all five always fit together. FREE lets any pitch through.";
        if (p.x < 46) { if (p.y > 40 && p.y < 176) return "Four beats. Click for another one, it starts with the next bar. Drag over several to play them in a row."; if (p.y > 178 && p.y < 220) return "Sends the cow and her cans away. You get a clean view of pitch, hits and noise."; if (rowAt (p) >= 0) return "Mutes this can."; }
        if (onAll (p)) return "The knobs turn all five cans together, their differences stay."; if (canAt (p) >= 0) return "Click to play it and pick it for the knobs. Drag up or down for the pitch."; if (p.x > 790 && p.y < 226) return "Output level.";
        if (const int c = chipAt (p); c >= 0) return StringArray { "Drag up or down: every second step comes later.", "Key and scale for all five cans.", "Rolls a new beat. The sounds stay.", "Empties this beat.", "Drag it onto a track: your beat as a seamless WAV loop in song tempo, sounds, drips and echoes included." }[c];
        if (rowAt (p) >= 0) return p.x < 120 ? "Click to play it and pick it for the knobs. Drag up or down for the pitch." : "Click: hit, loud hit, off. Drag sideways to paint, drag up for a roll. Loud hits also sound harder and longer."; return {};
    }
    enum Drag { Nothing, Pitch, Cell_, Chain, Swinging, Wav };
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; from = p; drag = Nothing; moved = false; const int row = rowAt (p);
        if (choosing) { for (int i = 0; i < 12; ++i) if (keyBox (i).contains (p)) { proc.setParam ("key", (float) i); proc.dirty = true; proc.audition (0); return; } for (int i = 0; i < kScales; ++i) if (scaleBox (i).contains (p)) { proc.setParam ("scale", (float) i); proc.dirty = true; proc.audition (1); return; } choosing = false; if (in (p, 126, 236, 648, 129) || chipAt (p) == 1) return; }
        if (proc.calf && p.y < 36 && p.x > 740) { const bool keep = p.x < 805; proc.wean (keep); message ("CALF", keep ? "KEPT" : "GONE"); return; } if (picking() && p.y < 36 && p.x > 705) { proc.nextDrum (p.x < 790 ? -1 : 1); return; } if (p.y < 36) return;
        if (p.x < 46 && p.y > 40 && p.y < 176) { drag = Chain; pattern = jlimit (0, 3, (int) ((p.y - 42) / 33)); proc.setChain (pattern, 1); if (proc.calf) proc.wean (true); return; }
        if (in (p, 4, 178, 44, 42)) { ed.setCows (! cowOn()); return; } if (onAll (p)) { proc.select (-1); until = 0; touched = true; return; }
        if (row >= 0 && p.x < 34) { const String id = "mute" + String (row + 1); const bool on = proc.muted (row); proc.setParam (id, on ? 0.0f : 1.0f); proc.dirty = true; message (kDrum[proc.drum (row)].name, on ? "BACK" : "MUTED"); return; }
        if (const int c = canAt (p) >= 0 ? canAt (p) : row >= 0 && p.x < 120 ? row : -1; c >= 0) { drag = Pitch; index = c; inRow = row >= 0; proc.select (c); until = 0; touched = true; level0 = proc.side (c, Milk, proc.sour()); note0 = proc.note (c); proc.knock (c, inRow ? .8f : jlimit (.5f, 1.0f, .55f + std::abs (p.x - SX (c)) / 45 * .65f)); return; }
        if (const int s = stepAt (p.x); row >= 0 && s >= 0 && p.x < 780)
        {
            drag = Cell_; beat = proc.shownBeat.load(); index = row; stepIndex = s; mode = 0; touched = true; was = proc.beat (beat).c[row][s]; proc.edit (beat, [&] (Beat& b) { auto& q = b.c[row][s]; q.v = (uint8_t) ((q.v + 1) % 3); if (! q.v) q.n = 1; put = q.v; }); if (put) proc.audition (row, put > 1 ? 1.0f : .6f); return;
        }
        switch (chipAt (p))
        {
            case 0: drag = Swinging; level0 = proc.value ("swing"); proc.apvts.getParameter ("swing")->beginChangeGesture(); break; case 1: choosing = true; break; case 2: proc.newBeat(); message ("NEW BEAT", "FRESH FROM THE COW"); break; case 3: proc.calf = 0; proc.edit (proc.shownBeat.load(), [] (Beat& b) { b = Beat(); }); message ("BEAT", "EMPTY"); break; case 4: drag = Wav; message ("DRAG WAV", "TO A TRACK"); break; default: break;
        }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (browser || drag == Nothing) return; const float dx = e.position.x - from.x, up = from.y - e.position.y;
        if (drag == Pitch) { if (! moved) { if (std::abs (up) < 4) return; moved = true; proc.grabCan (index, Milk); } proc.turn (Milk, level0 + up / (cowOn() || inRow ? 60.0f : 146.0f)); if (const int n = proc.note (index); n != note0) { note0 = n; proc.audition (index, .45f); } message ("PITCH", noteName (index)); }
        else if (drag == Swinging) { const float v = jlimit (0.0f, 1.0f, level0 + up / (e.mods.isShiftDown() ? 900.0f : 180.0f)); proc.apvts.getParameter ("swing")->setValueNotifyingHost (v); proc.dirty = true; message ("SWING", String (roundToInt (v * 100)) + "%"); }
        else if (drag == Chain) { const int to = jlimit (0, 3, (int) ((e.position.y - 42) / 33)), a = jmin (pattern, to), n = std::abs (to - pattern) + 1; if (a != proc.chainStart() || n != proc.chainLength()) { proc.setChain (a, n); String s; for (int i = a; i < a + n; ++i) s << (i > a ? " > " : "") << String::charToString ((juce_wchar) ('A' + i)); message ("BEAT", s); } }
        else if (drag == Wav) { if (std::abs (dx) + std::abs (up) < 7) return; drag = Nothing; const auto f = proc.writeWav(); if (f.existsAsFile()) { message ("WAV", "IN YOUR MUSIC FOLDER"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } else message ("WAV", "COULD NOT BE SAVED"); }
        else if (drag == Cell_)
        {
            if (! mode) { if (std::abs (up) > 9 && std::abs (up) > std::abs (dx)) { mode = 2; proc.edit (beat, [&] (Beat& b) { b.c[index][stepIndex].v = jmax ((uint8_t) 1, was.v); }); } else if (std::abs (dx) > 22) mode = 1; }
            const auto now = proc.beat (beat); if (mode == 2) { const int n = jlimit (1, kMaxRoll, was.n + roundToInt (up / 16)); if (n != now.c[index][stepIndex].n) proc.edit (beat, [&] (Beat& b) { b.c[index][stepIndex].n = (uint8_t) n; }); message ("ROLL", n > 1 ? String (n) + " HITS" : String ("OFF")); }
            else if (mode == 1) if (const int s = stepAt (e.position.x); s >= 0 && now.c[index][s].v != put) proc.edit (beat, [&] (Beat& b) { b.c[index][s] = { put, 1 }; });
        }
    }
    void mouseUp (const MouseEvent&) override { if (drag == Pitch && moved) proc.release(); if (drag == Swinging) proc.apvts.getParameter ("swing")->endChangeGesture(); drag = Nothing; }
    void mouseDoubleClick (const MouseEvent& e) override { if (! browser && chipAt (e.position) == 0) { proc.setParam ("swing", 0); message ("SWING", "0%"); } }

    CowaEditor& ed; CowaProcessor& proc; struct { float sour, drunk, stoned, spaced; } k {}; struct Hit_ { double at = -9; float v = 0; } shot[kCans]; struct Arm { float x, y; int can; double at = -9; } arm[2] { { 200, 128, 1 }, { 588, 128, 3 } }; struct Drop { float x, y, vx, vy, r; Colour c; }; std::vector<Drop> drops; Random dice { 7 };
    float time = 1.2f, tip = 0, peak[2] {}, eye = 0, level0 = 0; double last = clockNow(), until = 0; int side = 0, watching = 2, drag = Nothing, index = 0, stepIndex = 0, beat = 0, mode = 0, pattern = 0, note0 = 0; bool moved = false, inRow = false, choosing = false, touched = false; uint8_t put = 0; Cell was; Point<float> from; String msgA, msgB;
};
void CowaEditor::say (const String& a, const String& b) { if (stage == nullptr) return; bool own = a == "FILLING"; for (int t = 0; t < 5; ++t) own = own || a == kTargetNames[t]; stage->message (own ? who() + " " + a : a, b); }
String CowaEditor::who() const { const int s = cowa.selected(); return s < 0 ? String ("ALL") : String (kDrum[cowa.drum (s)].name); }
int CowaEditor::screenTarget (Point<float> p) const { return stage->chipAt (p) == 0 ? (int) TSwing : p.y > 36 && p.y < 230 && p.x > 46 && p.x < 780 ? (int) TMilk : -1; }

//==============================================================================
// FILLING: Knopf mit Kuhnase, die Namen drumherum sind auch anklickbar
struct CowaEditor::Nose : Component, SettableTooltipClient
{
    explicit Nose (CowaEditor& e) : ed (e) { setMouseCursor (MouseCursor::DraggingHandCursor); setTooltip ("What is in the can. It changes what the drum is made of. Click for the next filling, or drag."); strip = picture (BinaryData::nase_png, BinaryData::nase_pngSize); drawn = want(); setTitle ("FILLING"); }
    int value() const { return ed.cowa.fill (jmax (0, ed.cowa.selected())); } float want() const { return (float) value() / 4; }
    void paint (Graphics& g) override
    {
        const auto b = Rectangle<float> (size, size).withCentre (getLocalBounds().toFloat().getCentre()); for (int i = 4; i > 0; --i) { g.setColour (Colours::black.withAlpha (.09f)); g.fillEllipse (b.reduced (size * .1f - (float) i * 1.6f).translated (4, 6)); }
        const int f = roundToInt (jlimit (0.0f, 1.0f, drawn) * 48), z = strip.getWidth() / 7; g.setImageResamplingQuality (Graphics::highResamplingQuality); g.setOpacity (1); g.drawImage (strip, roundToInt (b.getX()), roundToInt (b.getY()), roundToInt (size), roundToInt (size), f % 7 * z, f / 7 * z, z, z);
    }
    void tick() { const float w = want(); if (std::abs (w - drawn) < .004f) { if (! approximatelyEqual (w, drawn)) { drawn = w; repaint(); } return; } drawn += (w - drawn) * .45f; repaint(); }
    void mouseDown (const MouseEvent&) override { start = value(); moved = false; }
    void mouseDrag (const MouseEvent& e) override { const int d = e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY(); if (std::abs (d) > 6) moved = true; if (moved) pick (jlimit (0, kFills - 1, roundToInt ((float) start + (float) d / 34))); }
    void mouseUp (const MouseEvent&) override { if (! moved) pick ((value() + 1) % kFills); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < .02f || now - wheelAt < 250) return; wheelAt = now; pick (jlimit (0, kFills - 1, value() + (d.deltaY > 0 ? 1 : -1))); }
    void pick (int v) { bool same = v == value(); if (ed.cowa.selected() < 0) for (int c = 0; c < kCans; ++c) same = same && ed.cowa.fill (c) == v; if (same) return; ed.cowa.setFill (v); ed.say ("FILLING", kFillNames[v]); ed.cowa.audition (jmax (0, ed.cowa.selected())); }
    CowaEditor& ed; Image strip; float drawn = 0; int start = 0; bool moved = false; uint32 wheelAt = 0; static constexpr float size = 96;
};
static Point<float> lamp (int i) { const float w = pi * (float) i / 4; return { 176 - 56 * std::cos (w), 626 - 56 * std::sin (w) }; }

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
void CowaEditor::knob (const char* name, int target, float x, float y, float r, float ly, float font, const char* tip, float shift) { addKnob ({ [name] { return String (name); }, [target] { return String (kGlobalIds[target]); }, x, y, r, ly, font, target, kTargetNames[target], tip, shift }); }
void CowaEditor::soundKnob (int k, float x, const char* tip)
{
    addKnob ({ [k] { return String (kTargetNames[k]); }, [k] { return CowaProcessor::soundId (false, 0, k); }, x, 606, 36, 668, 23, k, kTargetNames[k], tip }); auto& s = specs.back(); s.get = [this, k] { return cowa.shown (k); }; s.put = [this, k] (float v) { cowa.turn (k, v); }; s.hold = [this, k] (bool on) { if (on) cowa.grab (k); else cowa.release(); }; s.reset = [this, k] { cowa.resetSound (k); };
}
CowaEditor::CowaEditor (CowaProcessor& p) : CowEditor (p, 885, "COWA-BONGO", "BANG THE HERD", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "COWA-BONGO"), cowa (p)
{
    auto s = std::make_unique<Stage> (*this); stage = s.get(); setScreen (std::move (s), 130);
    soundKnob (Tune, 364, "Higher or lower, up to an octave each way. It stays in the scale, so nothing goes sour by accident."); soundKnob (Hard, 460, "Left is soft and round. Right is hard, bright and buzzy."); soundKnob (Bend, 556, "Left: the pitch falls like on a bongo. Right: it rises like a water drop. The middle is off."); soundKnob (Decay, 652, "How long it rings. Far left is just a dry tock."); soundKnob (Froth, 748, "Foam: mixes in noise. Left is pure tone, the middle is a snare, far right only hiss for shakers and hats.");
    knob ("", TSour, 866, 602, 42, 668, 17, "Glides between two complete sets of sounds and pitches, the beat stays. Turn a SOUND knob while this is on the right and you shape the sour set.");
    knob ("DRIPS", TDrips, 72, 764, 28, 812, 19, "Every hit repeats after itself, higher and faster and faster, like a dripping tap. 0 is off.", 7); knob ("DRUNK", TDrunk, 160, 764, 28, 812, 19, "Timing and pitch stagger. 0 is sober."); knob ("STONED", TStoned, 248, 764, 28, 812, 19, "Lags behind, sounds lower and rings longer. 0 is off."); knob ("SPACED OUT", TSpaced, 340, 764, 28, 812, 17, "Hits float off as echoes, left and right. Past the middle every echo climbs higher. 0 is off.");
    knob ("PUNCH", TPunch, 722, 764, 28, 812, 19, "More snap and weight for everything. 0 is clean, far right is squashed and dirty.", 11); knob ("ROOM", TRoom, 804, 764, 28, 812, 19, "Puts the whole herd in a big wooden barn. 0 is dry."); knob ("LEVEL", TLevel, 888, 764, 28, 812, 19, "Final volume. Presets and RANDOM leave it alone.");
    nose = std::make_unique<Nose> (*this); place (*nose, { 121, 571, 110, 110 }); for (int i = 0; i < kFills; ++i) { const auto l = lamp (i); addPress (i < 2 ? Rectangle<int> ((int) l.x - 74, (int) l.y - 13, 82, 26) : i == 2 ? Rectangle<int> ((int) l.x - 36, (int) l.y - 32, 72, 38) : Rectangle<int> ((int) l.x - 8, (int) l.y - 13, 82, 26), kFillNames[i], [this, i] { nose->pick (i); }, fillTip[i]); }
    auto round = [] (int x) { return Rectangle<int> (68, 68).withCentre ({ x, 763 }); };
    addPress (round (458), "SPILL", [this] { cowa.setParam ("spill", 1); say ("SPILL", "OOPS"); }, "Hold it: the cans tip over, the pitch pours away and the beat stops. Let go and they fill up again.", [this] { cowa.setParam ("spill", 0); });
    addPress (round (537), "BREED", [this] { cowa.breed(); pressed[0] = 6; stage->browser = false; }, "Your beat gets a calf: almost the same, a few hits different. Press again for another one, then KEEP it or go BACK."); addPress (round (616), "RANDOM", [this] { cowa.randomise(); pressed[1] = 6; stage->browser = false; }, "With ALL: new sounds, notes and beat. With one can picked: only that can. LEVEL and MILK-SHAKE stay.");
    finish(); attachLamp (updates, "cowa-bongo");
}
CowaEditor::~CowaEditor() { stopTimer(); cowa.release(); if (cowa.value ("spill") > .5f) cowa.setParam ("spill", 0); }

int CowaEditor::lights() const
{
    int l = cowa.selected() + 1; for (int c = 0; c < kCans; ++c) l = l * 5 + cowa.fill (c); return l * 8 + (pressed[0] > 0 ? 1 : 0) + (pressed[1] > 0 ? 2 : 0) + (cowa.value ("spill") > .5f ? 4 : 0);
}
String CowaEditor::knobText (int i) const
{
    const int t = specs[(size_t) i].target; const float x = t < 5 ? cowa.shown (t) : cowa.value (kGlobalIds[t]); const int per = roundToInt (x * 100);
    switch (t)
    {
        case TTune: { const int q = roundToInt ((x - .5f) * 24); return (q > 0 ? "+" : "") + String (q) + " SEMI"; } case TBend: { const int q = roundToInt ((x - .5f) * 200); return std::abs (q) < 3 ? String ("OFF") : q < 0 ? "FALLS " + String (-q) + "%" : "RISES " + String (q) + "%"; } case TDecay: return cowa.selected() < 0 ? String (per) + "%" : String (roundToInt (45 * std::pow (28.0f, x) * kFill[cowa.fill (cowa.selected())].length)) + " MS";
        case TDrips: { const int n = roundToInt (x * 8); return n ? String (n) + (n > 1 ? " DRIPS" : " DRIP") : String ("OFF"); } case TLevel: return x < .01f ? String ("SILENT") : String (40 * std::log10 (x / .75f), 1) + " DB"; case TSour: return x < .02f ? String ("FRESH") : x > .98f ? String ("ALL SOUR") : String (per) + "% SOUR"; default: return x < .01f ? String ("OFF") : String (per) + "%";
    }
}
void CowaEditor::paintPanel (Graphics& g)
{
    struct Sign { float x, y; const char* t; }; for (auto& s : { Sign { 34, 533, "FILLING" }, { 312, 533, "SOUND" }, { 34, 701, "FUN" }, { 422, 701, "PUSH ME" }, { 682, 701, "OUTPUT" } })
    {
        GlyphArrangement a; a.addLineOfText (tim (15).withExtraKerningFactor (.083f), s.t, 0, 0); Path p; a.createPath (p); const auto b = p.getBounds(); const Rectangle<float> r (s.x, s.y, b.getWidth() + 20, 19); g.setColour (Colours::black.withAlpha (.35f)); g.fillRoundedRectangle (r.translated (1.5f, 2), 2); g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, s.y, Colour (0xff131116), 0, s.y + 19, false)); g.fillRoundedRectangle (r, 2); g.setColour (Colours::white.withAlpha (.18f)); g.fillRect (s.x + 1, s.y, r.getWidth() - 2, 1.0f);
        p.applyTransform (AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY())); g.setColour (cream); g.fillPath (p); g.strokePath (p, PathStrokeType (.45f));
    }
    const int s = cowa.selected(); for (int i = 0; i < kFills; ++i) { const auto l = lamp (i); bool on = false; for (int c = 0; c < kCans; ++c) on = on || ((s < 0 || s == c) && cowa.fill (c) == i); if (on) light (g, Rectangle<float> (13, 13).withCentre (l), 1, true, 7); handText (g, kFillNames[i], i < 2 ? l.x - 13 : i == 2 ? l.x : l.x + 13, i == 2 ? l.y - 20 : l.y, 16, i < 2 ? 2 : i == 2 ? 1 : 0, ink, .45f); }
    // Ringe zeigen, wem die Regler gerade gehoeren
    const Colour own = s < 0 ? Colour (0xfff4f1e6) : canColour[s]; auto ring = [&] (float x, float y, float r) { g.setColour (Colour (0xff1d1e20)); g.drawEllipse (Rectangle<float> (2 * r, 2 * r).withCentre ({ x, y }), 5); g.setColour (own); g.drawEllipse (Rectangle<float> (2 * r + 2, 2 * r + 2).withCentre ({ x, y }), 3); }; for (float x : { 364.0f, 460.0f, 556.0f, 652.0f, 748.0f }) ring (x, 606, 38.5f);
    handText (g, "FRESH", 834, 668, 17, 1, ink, .45f); handText (g, "SOUR", 900, 668, 17, 1, ink, .45f); const char* names[3] = { "SPILL", "BREED", "RANDOM" }; const float x[3] = { 458, 537, 616 }; const bool lit[3] = { cowa.value ("spill") > .5f, pressed[0] > 0, pressed[1] > 0 }; for (int i = 0; i < 3; ++i) { handText (g, names[i], x[i] + (i ? 0.0f : 9.0f), 812, 19, 1, ink, .45f); if (lit[i]) light (g, Rectangle<float> (64, 64).withCentre ({ x[i], 763 }), 1, true, 12); }
}
void CowaEditor::tickPanel() { nose->tick(); for (auto& x : pressed) if (x > 0) --x; }
