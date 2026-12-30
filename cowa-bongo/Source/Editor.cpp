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
constexpr float canX[kCans] = { 74, 234, 394, 554, 714 }, small = .8f; constexpr float SX (int i) { return 394 + (canX[i] - 394) * small; } constexpr float GX (int s) { return 128 + (float) s * 39 + (float) (s >> 2) * 7; } constexpr float GY (int i) { return 402 + (float) i * 25; } constexpr float padW = 112, padY = 236, padH = 70, slideY[3] = { 322, 340, 358 }, fillY = 370; constexpr int slideOf[3] = { Bend, Froth, Loud };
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
    Stage (CowaEditor& e) : Screen (e.cowa, 532, 880), ed (e), proc (e.cowa) { setOpaque (true); setTitle ("Display"); grip.setInterceptsMouseClicks (false, false); addAndMakeVisible (grip); }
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
        eye += ((float) (watching - 2) * .5f - eye) * jmin (1.0f, dt * 9); const auto m = getMouseXYRelative().toFloat(); turn = browser || ! isMouseOver() ? -1 : turnAt (m); setMouseCursor (chipAt (m) == 4 ? MouseCursor::DraggingHandCursor : MouseCursor::PointingHandCursor);
    }
    void seen (const Note& n, double t)
    {
        auto& a = shot[n.can]; Random& r = dice; if (! n.drip) { a = { t, n.vel }; if (cowOn()) for (int j = 0; j < 2 + (int) (n.vel * 4) && drops.size() < 90; ++j) drops.push_back ({ canX[n.can] + (r.nextFloat() - .5f) * 26, 172, (r.nextFloat() - .5f) * 90, -90 - r.nextFloat() * 130 * n.vel, 2 + r.nextFloat() * 2.5f, milk (n.can) }); } else if (cowOn() && drops.size() < 90) drops.push_back ({ canX[n.can] + 43, 252, 34, -12, 3.4f, milk (n.can) });
        if (n.drip || n.ghost) return; const int s = n.can < 2 ? 0 : n.can > 2 ? 1 : (side ^= 1); if (n.can == 2 && arm[1 - s].can == 2) arm[1 - s].can = s ? 1 : 3; arm[s].can = n.can; arm[s].at = t; watching = n.can;
    }

    //==============================================================================
    void paintMain (Graphics& g) override
    {
        const double t = clockNow(); if (cowOn()) paintBarn (g, t); else paintClean (g, t);
        if (tip < .12f) pills (g, t); side_ (g); units (g, t); grid (g, t); meter (g); top (g, t); if (choosing) scales (g);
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
        const float hit = (float) std::exp (-(t - shot[i].at) * 9) * shot[i].v, froth = proc.liveSound (i, Froth), way = i < 3 ? 1.0f : -1.0f, turn = tip * 1.12f * way + std::sin (time * 1.7f + (float) i * 1.3f) * k.drunk * .1f * (1 - tip), lift = k.spaced * (9 + 6 * std::sin (time * 1.1f + (float) i * 1.7f)) * (1 - tip), full = level (i); const int fill = proc.fill (i), sel = -1; const bool mine = sel == i, dim = false, off = proc.muted (i); const Colour col = off ? canColour[i].withMultipliedAlpha (.45f) : canColour[i], in = milk (i);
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
        }
    }
    void pills (Graphics& g, double t)   // Notenschild auf der Oberflaeche, die Pfeile sagen: hier ziehen
    {
        for (int i = 0; i < kCans; ++i)
        {
            const float x = SX (i), y = jlimit (58.0f, 206.0f, surface (i)); const bool hot = t - shot[i].at < .12; const Path p = roundBox (x - 23, y - 10, 46, 20, 10); g.setColour (hot ? Colours::white : bg); g.fillPath (p); g.setColour (canColour[i]); line (g, p, 2); text (g, noteName (i), x, y + 6, hot ? bg : Colours::white, 20, 1);
            for (float d : { -1.0f, 1.0f }) { Path a; a.addTriangle (x - 6, y + d * 14, x + 6, y + d * 14, x, y + d * 20); g.setColour (bg); line (g, a, 3); if (chosen (Pitch, i)) copycow::ArrowKeys::glow (g, a, 3); else { g.setColour (canColour[i]); g.fillPath (a); } }
        }
    }
    void side_ (Graphics& g)   // A bis D und der COW-Schalter
    {
        const bool on = std::fmod (clockNow(), .5) < .25; const int a = proc.chainStart(), n = proc.chainLength(), now = proc.shownBeat.load();
        for (int i = 0; i < kPatterns; ++i) { const float y = 45 + (float) i * 33; const bool in = i >= a && i < a + n, here = i == now; const Path p = roundBox (9, y, 34, 27, 5); g.setColour (here ? cream : in && (n > 1 || on) ? purple : box); g.fillPath (p); if (in) { g.setColour (canColour[4]); line (g, p, 2); } text (g, String::charToString ((juce_wchar) ('A' + i)), 26, y + 20, here ? bg : cream, 22, 1); }
        const bool c = cowOn(); text (g, "COW", 9, 193, c ? cream : grey, 18); g.setColour (c ? amber : plum); g.fillRoundedRectangle (9, 200, 34, 15, 7.5f); g.setColour (c ? bg : grey); g.fillPath (oval (c ? 35.0f : 17.0f, 207.5f, 5, 5));
    }
    // Unter jeder Kanne ihr Klang: das Bild zeigt den Schlag, der weisse Punkt formt ihn (rechts laenger, oben haerter)
    const Path& wave (int i, const std::array<float, 6>& v, int noise)
    {
        auto& w = waves[i]; if (w.v == v && w.noise == noise) return w.p; w.v = v; w.noise = noise; w.p.clear(); const float hard = v[0], bend = (v[1] - .5f) * 2, len = .05f + v[2] * .62f, froth = v[3], gain = (.35f + v[4] * .75f) * (padH * .5f - 5), pitch = std::array<float, 5> { 1, .7f, .85f, 1.25f, 1.7f }[(size_t) v[5]]; float ph = 0;
        for (int q = 0; q <= (int) padW * 2; ++q) { const float u = (float) q / (padW * 2), env = std::exp (-u / len) * jmin (1.0f, u * 60), f = (bend < 0 ? 1 - 3.2f * bend * std::exp (-u * 9) : 1 + 2.4f * bend * (1 - std::exp (-u * 7))) * pitch; ph += f * .21f; float s = std::sin (ph); s = s * (1 - hard * .75f) + std::tanh (s * (1 + hard * 7)) * hard * .75f + std::sin (ph * 3) * hard * .16f; s = s * std::cos (froth * 1.57f) + (hash (q, noise, i) * 2 - 1) * std::sin (froth * 1.57f); const float y = padH * .5f - s * gain * env; q ? w.p.lineTo ((float) q * .5f, y) : w.p.startNewSubPath (0, y); } return w.p;
    }
    Point<float> handle (int i, float dec, float hard) const { return { SX (i) - padW / 2 + 8 + dec * (padW - 16), padY + padH - 8 - hard * (padH - 16) }; }
    void units (Graphics& g, double t)
    {
        const float w = proc.sour(); const bool busy = drag == Pad || drag == Slide; for (int i = 0; i < kCans; ++i)
        {
            const float x = SX (i) - padW / 2, hit = (float) std::exp (-(t - shot[i].at) * 8) * shot[i].v; const Colour c = canColour[i].withMultipliedAlpha (proc.muted (i) ? .35f : 1.0f); const bool act = drag == Pad && moved && (all || index == i); g.setColour (Colour (0xff120d30).interpolatedWith (canColour[i], hit * .16f)); g.fillRoundedRectangle (x, padY, padW, padH, 8);
            { Graphics::ScopedSaveState s (g); g.reduceClipRegion (Rectangle<float> (x, padY, padW, padH).toNearestInt()); g.addTransform (AffineTransform::translation (x, padY)); g.setColour (c.interpolatedWith (Colours::white, hit * .7f)); g.strokePath (wave (i, { proc.liveSound (i, Hard), proc.liveSound (i, Bend), proc.liveSound (i, Decay), proc.liveSound (i, Froth), proc.side (i, Loud, 0), (float) proc.fill (i) }, hit > .1f ? (int) (t * 24) & 255 : 0), PathStrokeType (1.7f)); }
            const auto h = handle (i, proc.side (i, Decay, w), proc.side (i, Hard, w)), live = handle (i, proc.liveSound (i, Decay), proc.liveSound (i, Hard)); if (act) { g.setColour (Colours::white.withAlpha (.25f)); g.fillRect (h.x - .5f, padY, 1.0f, padH); g.fillRect (x, h.y - .5f, padW, 1.0f); }
            if (live.getDistanceFrom (h) > 1.5f) { g.setColour (mint); g.fillPath (oval (live.x, live.y, 3, 3)); } g.setColour (bg); g.fillPath (oval (h.x, h.y, 6.5f, 6.5f)); if (chosen (Pad, i)) copycow::ArrowKeys::glow (g, oval (h.x, h.y, 4.3f, 4.3f), 4); else { g.setColour (Colours::white); g.fillPath (oval (h.x, h.y, 4.3f, 4.3f)); }
            for (int k = 0; k < 3; ++k) { const float y = slideY[k], v = proc.side (i, slideOf[k], w), l = proc.liveSound (i, slideOf[k]), z = k ? x : x + padW / 2, q = x + v * padW; g.setColour (Colour (0xff2a2160)); g.fillRoundedRectangle (x, y - 2, padW, 4, 2); g.setColour (c); g.fillRoundedRectangle (jmin (q, z), y - 2, std::abs (q - z), 4, 2); if (! k) { g.setColour (edge); g.fillRect (z - .7f, y - 5, 1.4f, 10.0f); } if (std::abs (l - v) > .01f) { g.setColour (mint); g.fillPath (oval (x + l * padW, y, 3, 3)); } if (chosen (Slide, i, k)) copycow::ArrowKeys::glow (g, roundBox (x + v * (padW - 5), y - 6, 5, 12, 2), 4); else { g.setColour (Colours::white); g.fillRoundedRectangle (x + v * (padW - 5), y - 6, 5, 12, 2); } }
            const Colour m = milkColour[proc.fill (i)]; const String n = kFillNames[proc.fill (i)]; const Path b = roundBox (x, fillY, padW, 20, 5); g.setColour (box); g.fillPath (b); g.setColour (edge); line (g, b, 1.6f); text (g, "<", x + 9, fillY + 15, grey, 18, 1); text (g, ">", x + padW - 9, fillY + 15, grey, 18, 1); text (g, n, SX (i) + 6, fillY + 15.5f, m, 19, 1);
            const float px = SX (i) - widthOf (pixel (19), n) / 2 - 5, y = fillY; Path d; d.startNewSubPath (px, y + 4); d.cubicTo (px + 1.5f, y + 7.5f, px + 4.5f, y + 9, px + 4.5f, y + 12); d.addCentredArc (px, y + 12, 4.5f, 4.5f, 0, pi * .5f, pi * 1.5f); d.cubicTo (px - 4.5f, y + 9, px - 1.5f, y + 7.5f, px, y + 4); d.closeSubPath(); g.setColour (m); g.fillPath (d);
        }
        text (g, "SOUND", 66, padY + padH / 2 + 6, grey, 18, 2); const char* names[3] = { "BEND", "FROTH", "LEVEL" }; for (int k = 0; k < 3; ++k) text (g, names[k], 66, slideY[k] + 5.5f, grey, 18, 2); text (g, "FILLING", 66, fillY + 15.5f, grey, 18, 2);
        // rechts: die Drum, die man zuletzt angefasst hat, und was sich gerade aendert
        const int s = proc.selected(); const bool five = busy && all; if (name == nullptr) text (g, five ? String ("ALL FIVE") : proc.drumName (s), 722, 256, five ? Colours::white : canColour[s], 24); if (busy) for (int j = 0; j < (drag == Pad ? 2 : 1); ++j) { const int k = drag == Pad ? j ? Decay : Hard : slideOf[slide]; text (g, k == Loud ? "LEVEL" : kTargetNames[k], 722, 280 + (float) j * 40, grey, 18); text (g, reading (index, k), 722, 297 + (float) j * 40, mint, 24); }
        g.setColour (mint); g.drawRoundedRectangle (722, fillY, 56, 20, 5, 1.6f); text (g, "SAVE", 750, fillY + 15.5f, mint, 19, 1); if (proc.ownDrum (s)) { g.setColour (edge); g.drawRoundedRectangle (786, fillY, 66, 20, 5, 1.6f); text (g, "DELETE", 819, fillY + 15.5f, grey, 19, 1); }
    }
    String reading (int i, int k) const
    {
        const float x = proc.side (i, k, proc.sour()); const int per = roundToInt (x * 100); if (k == Bend) { const int q = roundToInt ((x - .5f) * 200); return std::abs (q) < 3 ? String ("OFF") : (q < 0 ? "DOWN " : "UP ") + String (std::abs (q)) + "%"; } if (k == Loud) return x < .01f ? String ("SILENT") : String (40 * std::log10 (x / .75f), 1) + " DB"; if (k == Decay) return String (roundToInt (45 * std::pow (28.0f, x) * kFill[proc.fill (i)].length)) + " MS"; return x < .01f && k == Froth ? String ("OFF") : String (per) + "%";
    }
    int unitAt (float x) const { for (int i = 0; i < kCans; ++i) if (std::abs (x - SX (i)) < padW / 2 + 5) return i; return -1; }
    int slideAt (float y) const { return y >= 313 && y < 367 ? (int) ((y - 313) / 18) : -1; }
    // Der neue Name laesst sich gleich ueberschreiben. Enter oder ein Klick daneben behaelt ihn
    void naming (int can)
    {
        name = std::make_unique<TextEditor>(); auto& n = *name; n.setFont (pixel (24)); n.setInputRestrictions (8); n.setColour (TextEditor::backgroundColourId, box); n.setColour (TextEditor::textColourId, canColour[can]); n.setColour (TextEditor::highlightColourId, purple); n.setColour (TextEditor::outlineColourId, mint); n.setColour (TextEditor::focusedOutlineColourId, mint); n.applyFontToAllText (pixel (24)); n.setText (proc.drumName (can), false); n.setBounds (718, 236, 130, 28); addAndMakeVisible (n); n.selectAll(); n.grabKeyboardFocus();
        n.onReturnKey = [this, can] { named (can, true); }; n.onEscapeKey = [this, can] { named (can, false); }; n.onFocusLost = [this, can] { named (can, true); };
    }
    void named (int can, bool keep) { if (name == nullptr) return; const auto t = name->getText(); auto* old = name.release(); old->onFocusLost = nullptr; old->setVisible (false); MessageManager::callAsync ([old] { delete old; }); if (keep && t != proc.drumName (can) && ! proc.renameDrum (can, t)) message ("NAME", "ALREADY TAKEN"); repaint(); }
    void grid (Graphics& g, double t)
    {
        const int now = proc.shownStep.load(); const auto beat = proc.beat (proc.shownBeat.load()); if (now >= 0) { g.setColour (Colours::white.withAlpha (.9f)); g.fillRoundedRectangle (GX (now) - 2, 398, 39, 129, 5); }
        for (int i = 0; i < kCans; ++i)
        {
            const float y = GY (i); const bool off = proc.muted (i); const Colour c = canColour[i].withMultipliedAlpha (off ? .3f : 1.0f); g.setColour (canColour[i]); if (off) g.drawEllipse (15, y + 4.5f, 12, 12, 2); else g.fillEllipse (14, y + 3.5f, 14, 14);
            g.setColour (c); g.fillRoundedRectangle (38, y, 78, 21, 5); if (t - shot[i].at < .12) { g.setColour (Colours::white.withAlpha (.6f)); g.fillRoundedRectangle (38, y, 78, 21, 5); } text (g, proc.drumName (i), 77, y + 16, bg, 20, 1); g.setColour (bg.withAlpha (.55f)); for (float d : { -1.0f, 1.0f }) { Path a; a.addTriangle (77 + d * 37, y + 10.5f, 77 + d * 33.5f, y + 7, 77 + d * 33.5f, y + 14); g.fillPath (a); }
            for (int s = 0; s < kSteps; ++s)
            {
                const float x = GX (s); g.setColour (s == now ? Colour (0xff7d76ad) : (s >> 2) % 2 ? box : Colour (0xff2a2160)); g.fillRoundedRectangle (x, y, 35, 21, 4); const auto q = beat.c[i][s]; if (! q.v) continue; const float w_ = (35 - (float) (q.n - 1) * 2) / (float) q.n, h_ = q.v > 1 ? 21.0f : 13.0f;
                for (int j = 0; j < q.n; ++j) { const float u = x + (float) j * (w_ + 2); g.setColour (c); g.fillRoundedRectangle (u, y + 21 - h_, w_, h_, q.n > 1 ? 2.0f : 4.0f); if (q.v > 1) { g.setColour (Colours::white.withAlpha (off ? .3f : .8f)); g.fillRect (u + 2, y + 2, w_ - 4, 3.0f); } }
            }
        }
        const String names[5] = { "SWING " + String (roundToInt (proc.value ("swing") * 100)), String (kKeyNames[roundToInt (proc.value ("key"))]) + " " + kScale[proc.scale()].name, "NEW BEAT", "CLEAR", "" }; for (int i = 0; i < 2; ++i) { g.setColour (edge); g.drawRoundedRectangle (782 + (float) i * 45, GY (4), 41, 21, 5, 2); text (g, i ? "MIDI" : "WAV", 802.5f + (float) i * 45, GY (4) + 15.5f, cream, 18, 1); } for (int i = 0; i < 4; ++i) { if (i == 1 && choosing) { g.setColour (purple); g.fillRoundedRectangle (782, GY (i), 86, 21, 5); } const bool lit = i == 0 && chosen (Swinging, 0); if (lit) { g.setColour (Colour (copycow::ArrowKeys::shine).withAlpha (.35f)); g.drawRoundedRectangle (782, GY (i), 86, 21, 5, 6); } g.setColour (lit ? Colour (copycow::ArrowKeys::core) : edge); g.drawRoundedRectangle (782, GY (i), 86, 21, 5, 2); text (g, names[i], 825, GY (i) + 15.5f, cream, 18, 1); }
    }
    Rectangle<float> keyBox (int i) const { return { 176 + (float) i * 49, 419, 45, 32 }; } Rectangle<float> scaleBox (int i) const { return { 176 + (float) i * 98, 473, 94, 32 }; }
    void scales (Graphics& g)
    {
        g.setColour (bg); g.fillRect (124, 396, 652, 134); g.setColour (edge); g.drawRoundedRectangle (126, 398, 648, 129, 6, 2); text (g, "KEY", 137, 441, amber, 21); text (g, "SCALE", 130, 495, amber, 19);
        for (int i = 0; i < 12; ++i) { const auto b = keyBox (i); const bool on = i == roundToInt (proc.value ("key")); g.setColour (on ? pink : box); g.fillRoundedRectangle (b, 5); text (g, kKeyNames[i], b.getCentreX(), b.getCentreY() + 7, on ? bg : cream, 22, 1); } for (int i = 0; i < kScales; ++i) { const auto b = scaleBox (i); const bool on = i == proc.scale(); g.setColour (on ? pink : box); g.fillRoundedRectangle (b, 5); text (g, kScale[i].name, b.getCentreX(), b.getCentreY() + 7, on ? bg : cream, 22, 1); }
    }
    void meter (Graphics& g)
    {
        for (int i = 0; i < 2; ++i) { const float q = jlimit (0.0f, 20.0f, (decibels (peak[i]) + 42) / 42 * 20); for (int j = 0; j < 20; ++j) { g.setColour ((float) j < q ? j > 17 ? pink : j > 13 ? yellow : mint : box); g.fillRect (797 + (float) i * 30, 195 - (float) j * 7.4f, 25.0f, 5.2f); } } const float d = decibels (jmax (peak[0], peak[1])); text (g, d < -60 ? String ("-INF DB") : String (d, 1) + " DB", 825, 221, cream, 19, 1);
    }
    void top (Graphics& g, double)
    {
        header (g); const bool can[2] = { proc.canUndo(), proc.canRedo() }; for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, turn == i, can[i]);
        if (proc.calf) { text (g, "CALF " + String (proc.calf), 640, 27, yellow, 24, 2); for (int i = 0; i < 2; ++i) { g.setColour (i ? rose : mint); g.fillRoundedRectangle (i ? 720.0f : 656.0f, 7, 56, 25, 5); text (g, i ? "BACK" : "KEEP", i ? 748.0f : 684.0f, 26, bg, 21, 1); } return; }
        const bool m = noted(); if (! m && turn >= 0) { text (g, turn ? "REDO" : "UNDO", endX, 27, can[turn] ? mint : grey, 24, 2); return; } const String a = m ? msgA : "SHIFT", b = m ? msgB : "ALL FIVE"; text (g, b, endX, 27, mint, 24, 2); text (g, a, endX - 14 - widthOf (pixel (24), b), 27, grey, 24, 2);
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
    bool chosen (int kind, int can, int k = -1) const { return grip.arrowOn && pick == kind && (kind == Swinging || pickAll || pickCan == can) && (k < 0 || pickSlide == k); }
    void choose() { pick = drag; pickCan = index; pickSlide = slide; pickAll = all; MessageManager::callAsync ([me = SafePointer<Stage> (this)] { if (me != nullptr) me->ed.arrows.select (&me->grip); }); }
    void step (int d, bool fine)
    {
        const float by = (float) d * (fine ? .001f : .01f); proc.nudge (&grip);
        if (pick == Swinging) { proc.setParam ("swing", jlimit (0.0f, 1.0f, (std::round (proc.value ("swing") * (fine ? 1000.0f : 100.0f)) + (float) d) / (fine ? 1000.0f : 100.0f))); proc.dirty = true; message ("SWING", String (proc.value ("swing") * 100, fine ? 1 : 0) + "%"); return; }
        const int k = pick == Pitch ? Milk : pick == Pad ? Hard : slideOf[pickSlide]; const int old = proc.note (pickCan); proc.grab (pickAll ? -1 : pickCan, { k });
        if (k == Milk && proc.scale() != kFree) { for (int j = 1; j <= 100 && proc.note (pickCan) == old; ++j) proc.turnBy (k, (float) (d * j) * .01f); } else proc.turnBy (k, by);   // die Toene rasten auf der Leiter: ein Druck ist ein Ton
        proc.release(); if (k == Milk) message ("PITCH", noteName (pickCan)); else message (k == Loud ? "LEVEL" : kTargetNames[k], reading (pickCan, k)); index = pickCan; listen();
    }

    int canAt (Point<float> p) const { if (p.y < 38 || p.y > 226) return -1; for (int i = 0; i < kCans; ++i) if (std::abs (p.x - SX (i)) < 54) return i; return -1; }
    int rowAt (Point<float> p) const { const int i = (int) std::floor ((p.y - 400) / 25); return p.y >= 400 && i < kCans ? i : -1; }
    int stepAt (float x) const { for (int s = 0; s < kSteps; ++s) if (x >= GX (s) - 2 && x < GX (s) + 37) return s; return -1; }
    int chipAt (Point<float> p) const { return p.x > 780 && p.x < 870 ? rowAt (p) : -1; }
    static bool in (Point<float> p, float x, float y, float w_, float h_) { return Rectangle<float> (x, y, w_, h_).contains (p); }
    String tipMain (Point<float> p) override
    {
        if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (proc.calf && p.y < 36 && p.x > 650) return p.x < 716 ? "Keeps the calf as your new beat." : "Sends the calf away and brings your own beat back."; if (p.y < 36) return p.x > 610 ? "Hold SHIFT while you drag and all five drums move together. Their differences stay." : "";
        if (choosing && in (p, 126, 398, 648, 129)) return p.y < 457 ? "The key everything is tuned to." : "Every can snaps to this scale, so all five always fit together. FREE lets any pitch through.";
        if (p.x < 46) { if (p.y > 40 && p.y < 176) return "Four beats. Click for another one, it starts with the next bar. Drag over several to play them in a row."; if (p.y > 178 && p.y < 220) return "Sends the cow and her cans away. You get a clean view of pitch, hits and noise."; if (rowAt (p) >= 0) return "Mutes this can."; }
        if (canAt (p) >= 0) return "Click to play it. Drag up or down for the pitch."; if (p.y > padY && p.y < 394) { if (p.x > 716) return p.y < fillY - 4 ? String ("The drum you touched last.") : p.x < 782 ? String ("Saves this drum for all your songs. You can type a name right away.") : proc.ownDrum (proc.selected()) ? String ("Takes this drum off your list. The sound stays in this song.") : String(); if (unitAt (p.x) >= 0) return p.y < padY + padH ? "The sound of this drum. Drag to the right for longer, up for harder. Click to hear it." : slideAt (p.y) == 0 ? "Left: the pitch falls like on a bongo. Right: it rises like a water drop. The middle is off." : slideAt (p.y) == 1 ? "Foam: mixes in noise. Left is pure tone, the middle is a snare, far right only hiss." : slideAt (p.y) == 2 ? "How loud this drum is." : fillTip[proc.fill (unitAt (p.x))]; } if (p.x > 790 && p.y < 226) return "Output level.";
        if (const int c = chipAt (p); c >= 0) return StringArray { "Drag up or down: every second step comes later.", "Key and scale for all five cans.", "Rolls a new beat. The sounds stay.", "Empties this beat.", p.x < 825 ? "Drag it onto a track: your beat as a seamless WAV loop in song tempo, drips and echoes included." : "Drag it onto a track: your beat as a MIDI clip, C1 to E1. Mute or CLEAR the beat here, or it plays twice." }[c];
        if (rowAt (p) >= 0) return p.x < 120 ? p.x < 54 || p.x > 100 ? "Previous or next drum. 24 of them, then your own." : "Click to play it. Drag up or down for the pitch." : "Click: hit, loud hit, off. Drag sideways to paint, drag up for a roll. Loud hits also sound harder and longer."; return {};
    }
    enum Drag { Nothing, Pitch, Cell_, Chain, Swinging, Wav, Midi, Pad, Slide };
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; from = p; drag = Nothing; moved = false; all = e.mods.isShiftDown(); const int row = rowAt (p); if (name) named (proc.selected(), true);
        if (choosing) { for (int i = 0; i < 12; ++i) if (keyBox (i).contains (p)) { proc.mark (false); proc.setParam ("key", (float) i); proc.dirty = true; proc.audition (0); return; } for (int i = 0; i < kScales; ++i) if (scaleBox (i).contains (p)) { proc.mark (false); proc.setParam ("scale", (float) i); proc.dirty = true; proc.audition (1); return; } choosing = false; if (in (p, 126, 398, 648, 129) || chipAt (p) == 1) return; }
        if (const int t = turnAt (p); t >= 0) { message (t ? "REDO" : "UNDO", proc.undo (t == 1) ? "DONE" : "NOTHING LEFT"); ed.redraw(); return; }
        if (proc.calf && p.y < 36 && p.x > 650) { const bool keep = p.x < 716; proc.wean (keep); message ("CALF", keep ? "KEPT" : "GONE"); return; } if (p.y < 36) return;
        if (p.y >= padY && p.y < 394)
        {
            if (p.x > 716) { const int s = proc.selected(); if (p.y < fillY - 2) return; if (p.x < 782) { const auto n = proc.saveDrum (s); if (n.isEmpty()) message ("DRUM", "COULD NOT BE SAVED"); else { message ("SAVED", n); naming (s); } } else if (p.x < 856 && proc.ownDrum (s)) { const auto n = proc.drumName (s); if (proc.deleteDrum (s)) message (n, "DELETED"); } return; }
            const int i = unitAt (p.x); if (i < 0) return; proc.select (i); index = i; if (p.y < padY + padH) { drag = Pad; choose(); proc.mark (true); proc.knock (i, jlimit (.4f, 1.0f, .8f)); return; }
            if (const int k = slideAt (p.y); k >= 0) { drag = Slide; slide = k; choose(); proc.mark (true); proc.grab (all ? -1 : i, { slideOf[k] }); level0 = proc.side (i, slideOf[k], proc.sour()); slideTo (p.x); return; }
            if (p.y >= fillY - 2) { proc.mark (false); proc.setFill (all ? -1 : i, (proc.fill (i) + (p.x < SX (i) - padW / 2 + 24 ? kFills - 1 : 1)) % kFills); message (all ? String ("ALL FIVE") : proc.drumName (i), kFillNames[proc.fill (i)]); proc.audition (i); } return;
        }
        if (p.x < 46 && p.y > 40 && p.y < 176) { drag = Chain; pattern = jlimit (0, 3, (int) ((p.y - 42) / 33)); proc.setChain (pattern, 1); if (proc.calf) proc.wean (true); return; }
        if (in (p, 4, 178, 44, 42)) { ed.setCows (! cowOn()); return; }
        if (row >= 0 && p.x < 34) { const String id = "mute" + String (row + 1); const bool on = proc.muted (row); proc.mark (false); proc.setParam (id, on ? 0.0f : 1.0f); proc.dirty = true; message (proc.drumName (row), on ? "BACK" : "MUTED"); return; }
        if (row >= 0 && p.x < 120 && (p.x < 54 || p.x > 100)) { proc.select (row); proc.nextDrum (row, p.x < 54 ? -1 : 1); message ("DRUM", proc.drumName (row)); return; }
        if (const int c = canAt (p) >= 0 ? canAt (p) : row >= 0 && p.x < 120 ? row : -1; c >= 0) { drag = Pitch; index = c; inRow = row >= 0; proc.select (c); choose(); proc.mark (true); level0 = proc.side (c, Milk, proc.sour()); note0 = proc.note (c); proc.knock (c, inRow ? .8f : jlimit (.5f, 1.0f, .55f + std::abs (p.x - SX (c)) / 45 * .65f)); return; }
        if (const int s = stepAt (p.x); row >= 0 && s >= 0 && p.x < 780)
        {
            drag = Cell_; beat = proc.shownBeat.load(); index = row; stepIndex = s; mode = 0; proc.mark (true); was = proc.beat (beat).c[row][s]; proc.edit (beat, [&] (Beat& b) { auto& q = b.c[row][s]; q.v = (uint8_t) ((q.v + 1) % 3); if (! q.v) q.n = 1; put = q.v; }); if (put) proc.audition (row, put > 1 ? 1.0f : .6f); return;
        }
        switch (chipAt (p))
        {
            case 0: drag = Swinging; choose(); proc.mark (true); level0 = proc.value ("swing"); proc.apvts.getParameter ("swing")->beginChangeGesture(); break; case 1: choosing = true; break; case 2: proc.newBeat(); message ("NEW BEAT", "FRESH FROM THE COW"); break; case 3: proc.mark (false); proc.calf = 0; proc.edit (proc.shownBeat.load(), [] (Beat& b) { b = Beat(); }); message ("BEAT", "EMPTY"); break; case 4: drag = p.x < 825 ? Wav : Midi; message (drag == Wav ? "DRAG WAV" : "DRAG MIDI", "TO A TRACK"); break; default: break;
        }
    }
    void slideTo (float x) { const int k = slideOf[slide]; float v = jlimit (0.0f, 1.0f, (x - SX (index) + padW / 2) / padW); if (k == Bend && std::abs (v - .5f) < .04f) v = .5f; proc.turnBy (k, v - level0); }
    void mouseDrag (const MouseEvent& e) override
    {
        if (browser || drag == Nothing) return; const float dx = e.position.x - from.x, up = from.y - e.position.y;
        if (drag == Pitch) { if (! moved) { if (std::abs (up) < 4) return; moved = true; proc.grab (all ? -1 : index, { Milk }); } proc.turnBy (Milk, up / (cowOn() || inRow ? 60.0f : 146.0f)); if (const int n = proc.note (index); n != note0) { note0 = n; proc.audition (index, .45f); } message ("PITCH", noteName (index)); }
        else if (drag == Pad) { if (! moved) { if (std::abs (up) + std::abs (dx) < 4) return; moved = true; proc.grab (all ? -1 : index, { Decay, Hard }); } proc.turnBy (Decay, dx / (padW - 16)); proc.turnBy (Hard, up / (padH - 16)); listen(); }
        else if (drag == Slide) { slideTo (e.position.x); listen(); }
        else if (drag == Swinging) { const float v = jlimit (0.0f, 1.0f, level0 + up / (e.mods.isShiftDown() ? 900.0f : 180.0f)); proc.apvts.getParameter ("swing")->setValueNotifyingHost (v); proc.dirty = true; message ("SWING", String (roundToInt (v * 100)) + "%"); }
        else if (drag == Chain) { const int to = jlimit (0, 3, (int) ((e.position.y - 42) / 33)), a = jmin (pattern, to), n = std::abs (to - pattern) + 1; if (a != proc.chainStart() || n != proc.chainLength()) { proc.setChain (a, n); String s; for (int i = a; i < a + n; ++i) s << (i > a ? " > " : "") << String::charToString ((juce_wchar) ('A' + i)); message ("BEAT", s); } }
        else if (drag == Wav || drag == Midi) { if (std::abs (dx) + std::abs (up) < 7) return; const bool w_ = drag == Wav; drag = Nothing; const auto f = w_ ? proc.writeWav() : proc.writeMidi(); if (f.existsAsFile()) { message (w_ ? "WAV" : "MIDI", "IN YOUR MUSIC FOLDER"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } else message (w_ ? "WAV" : "MIDI", "COULD NOT BE SAVED"); }
        else if (drag == Cell_)
        {
            if (! mode) { if (std::abs (up) > 9 && std::abs (up) > std::abs (dx)) { mode = 2; proc.edit (beat, [&] (Beat& b) { b.c[index][stepIndex].v = jmax ((uint8_t) 1, was.v); }); } else if (std::abs (dx) > 22) mode = 1; }
            const auto now = proc.beat (beat); if (mode == 2) { const int n = jlimit (1, kMaxRoll, was.n + roundToInt (up / 16)); if (n != now.c[index][stepIndex].n) proc.edit (beat, [&] (Beat& b) { b.c[index][stepIndex].n = (uint8_t) n; }); message ("ROLL", n > 1 ? String (n) + " HITS" : String ("OFF")); }
            else if (mode == 1) if (const int s = stepAt (e.position.x); s >= 0 && now.c[index][s].v != put) proc.edit (beat, [&] (Beat& b) { b.c[index][s] = { put, 1 }; });
        }
    }
    void listen() { const double t = clockNow(); if (t - heard < .14) return; heard = t; proc.audition (index, .7f); }
    void mouseUp (const MouseEvent&) override { if (drag == Pitch || drag == Pad || drag == Slide) proc.release(); if (drag == Swinging) proc.apvts.getParameter ("swing")->endChangeGesture(); if (drag != Nothing) proc.settle(); drag = Nothing; }
    void mouseDoubleClick (const MouseEvent& e) override
    {
        if (browser) return; const auto p = e.position; if (const int i = unitAt (p.x); i >= 0 && p.y >= padY && p.y < 367) { const int who = e.mods.isShiftDown() ? -1 : i, k = slideAt (p.y); proc.release(); proc.mark (false); if (k >= 0) proc.resetSound (who, slideOf[k]); else if (p.y < padY + padH) { proc.resetSound (who, Hard); proc.resetSound (who, Decay); } drag = Nothing; return; }
        if (chipAt (p) == 0) { proc.mark (false); proc.setParam ("swing", 0); message ("SWING", "0%"); }
    }

    CowaEditor& ed; CowaProcessor& proc; struct { float sour, drunk, stoned, spaced; } k {}; struct Hit_ { double at = -9; float v = 0; } shot[kCans]; struct Arm { float x, y; int can; double at = -9; } arm[2] { { 200, 128, 1 }, { 588, 128, 3 } }; struct Drop { float x, y, vx, vy, r; Colour c; }; std::vector<Drop> drops; Random dice { 7 };
    float time = 1.2f, tip = 0, peak[2] {}, eye = 0, level0 = 0; double last = clockNow(), until = 0; int side = 0, watching = 2, drag = Nothing, index = 0, stepIndex = 0, beat = 0, mode = 0, pattern = 0, note0 = 0; bool moved = false, inRow = false, choosing = false, all = false; int slide = 0; double heard = 0; struct Wave { std::array<float, 6> v { -1 }; int noise = -1; Path p; } waves[kCans]; std::unique_ptr<TextEditor> name; uint8_t put = 0; Grip grip { *this }; int turn = -1, pick = Nothing, pickCan = 0, pickSlide = 0; bool pickAll = false; Cell was; Point<float> from; String msgA, msgB;
};
void CowaEditor::say (const String& a, const String& b) { if (stage != nullptr) stage->message (a, b); }
int CowaEditor::screenTarget (Point<float> p) const
{
    if (stage->chipAt (p) == 0) return TSwing; if (p.x > 46 && p.x < 716 && p.y > 36 && p.y < 230) return TMilk; const int i = stage->unitAt (p.x), k = stage->slideAt (p.y); return i < 0 ? -1 : p.y >= padY && p.y < padY + padH ? (p.x < SX (i) ? (int) THard : (int) TDecay) : k == 0 ? (int) TBend : k == 1 ? (int) TFroth : -1;
}
std::vector<Rectangle<float>> CowaEditor::screenAreas (int t) const
{
    std::vector<Rectangle<float>> r; if (t == TSwing) r.push_back ({ 782, GY (0), 86, 21 }); for (int i = 0; i < kCans; ++i) { const float x = SX (i) - padW / 2; if (t == TMilk) r.push_back (proc.cows != 0 ? Rectangle<float> (SX (i) - 43, 126, 86, 100) : Rectangle<float> (SX (i) - 50, 44, 100, 176)); if (t == THard || t == TDecay) r.push_back (Rectangle<float> (t == THard ? x : SX (i), padY, padW / 2, padH).reduced (1.5f)); if (t == TBend || t == TFroth) r.push_back ({ x - 3, slideY[t == TFroth] - 7.5f, padW + 6, 15 }); } return r;
}

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
void CowaEditor::knob (const char* name, int target, float x, const char* tip) { addKnob ({ [name] { return String (name); }, [target] { return String (kGlobalIds[target]); }, x, 767, 26, 818, 17.5f, target, kTargetNames[target], tip }); }
CowaEditor::CowaEditor (CowaProcessor& p) : CowEditor (p, 885, "COWA-BONGO", "BANG THE HERD", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "COWA-BONGO"), cowa (p)
{
    auto s = std::make_unique<Stage> (*this); stage = s.get(); setScreen (std::move (s), 130);
    knob ("DRIPS", TDrips, 66, "Every hit repeats after itself, higher and faster and faster, like a dripping tap. 0 is off."); knob ("DRUNK", TDrunk, 138, "Timing and pitch stagger. 0 is sober."); knob ("STONED", TStoned, 210, "Lags behind, sounds lower and rings longer. 0 is off."); knob ("SPACED", TSpaced, 282, "Hits float off as echoes, left and right. Past the middle every echo climbs higher. 0 is off.");
    knob ("SOUR", TSour, 354, "Glides all five drums to a second set of sounds and pitches, the beat stays. Shape a drum while this is on the right and you change the sour set.");
    knob ("PUNCH", TPunch, 722, "More snap and weight for everything. 0 is clean, far right is squashed and dirty."); knob ("ROOM", TRoom, 805, "Puts the whole herd in a big wooden barn. 0 is dry."); knob ("LEVEL", TLevel, 888, "Final volume. Presets and RANDOM leave it alone.");
    auto round = [] (int x) { return Rectangle<int> (62, 62).withCentre ({ x, 767 }); };
    addPress (round (456), "SPILL", [this] { cowa.setParam ("spill", 1); say ("SPILL", "OOPS"); }, "Hold it: the cans tip over, the pitch pours away and the beat stops. Let go and they fill up again.", [this] { cowa.setParam ("spill", 0); });
    addPress (round (535), "BREED", [this] { cowa.breed(); pressed[0] = 6; stage->browser = false; }, "Your beat gets a calf: almost the same, a few hits different. Press again for another one, then KEEP it or go BACK.");
    addPress (round (614), "RANDOM", [this] { if (ModifierKeys::getCurrentModifiers().isShiftDown()) { cowa.randomiseCan (cowa.selected()); say ("RANDOM", cowa.drumName (cowa.selected())); } else cowa.randomise(); pressed[1] = 6; stage->browser = false; }, "New sounds, notes and beat. With SHIFT only the drum you touched last. LEVEL and MILK-SHAKE stay, UNDO brings everything back.");
    finish(); attachLamp (updates, "cowa-bongo");
    hood.attach (*badge->getParentComponent(), *badge, pixelFace(), "COWA-BONGO", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a, b); cowa.hoodMoved(); }); updates.useHood (hood);
}
CowaEditor::~CowaEditor() { stopTimer(); cowa.release(); if (cowa.value ("spill") > .5f) cowa.setParam ("spill", 0); }

int CowaEditor::lights() const
{
    return (pressed[0] > 0 ? 1 : 0) + (pressed[1] > 0 ? 2 : 0) + (cowa.value ("spill") > .5f ? 4 : 0);
}
String CowaEditor::knobText (int i) const
{
    const int t = specs[(size_t) i].target; const float x = cowa.value (kGlobalIds[t]); const int per = roundToInt (x * 100);
    switch (t)
    {
        case TDrips: { const int n = roundToInt (x * 8); return n ? String (n) + (n > 1 ? " DRIPS" : " DRIP") : String ("OFF"); } case TLevel: return x < .01f ? String ("SILENT") : String (40 * std::log10 (x / .75f), 1) + " DB"; case TSour: return x < .02f ? String ("FRESH") : x > .98f ? String ("ALL SOUR") : String (per) + "% SOUR"; default: return x < .01f ? String ("OFF") : String (per) + "%";
    }
}
void CowaEditor::paintPanel (Graphics& g)
{
    handText (g, "FUN", 210, 718, 15.5f, 1, ink.withAlpha (.8f), .4f); handText (g, "PUSH ME", 535, 718, 15.5f, 1, ink.withAlpha (.8f), .4f); handText (g, "OUTPUT", 805, 718, 15.5f, 1, ink.withAlpha (.8f), .4f);
    const char* names[3] = { "SPILL", "BREED", "RANDOM" }; const float x[3] = { 456, 535, 614 }; const bool lit[3] = { cowa.value ("spill") > .5f, pressed[0] > 0, pressed[1] > 0 }; for (int i = 0; i < 3; ++i) { handText (g, names[i], x[i], 818, 17.5f, 1, ink, .45f); if (lit[i]) light (g, Rectangle<float> (56, 56).withCentre ({ x[i], 767 }), 1, true, 12); }
}
void CowaEditor::tickPanel() { for (auto& x : pressed) if (x > 0) --x; }
