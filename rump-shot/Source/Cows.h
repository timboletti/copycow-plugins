// Drei Kuehe, je Display eine, gezeichnet wie im Mockup (Canvas im Browser). Ink bildet dessen Befehle nach, damit beide gleich aussehen.
#pragma once
#include "CowUi.h"

namespace cows
{
using namespace juce;
constexpr float tau = MathConstants<float>::twoPi;
const Colour W (0xfffff8e8), BG (0xff060908), inner (0xff26302b);

struct Ink
{
    explicit Ink (Graphics& gr) : g (gr) {}
    struct State { AffineTransform m; float alpha = 1, lw = 1; Colour fill, line; bool dull = false, dash = false; } s; std::vector<State> stack; Path p; Graphics& g;
    void save() { stack.push_back (s); g.saveState(); } void restore() { s = stack.back(); stack.pop_back(); g.restoreState(); }
    void translate (float x, float y) { s.m = AffineTransform::translation (x, y).followedBy (s.m); } void rotate (float a) { s.m = AffineTransform::rotation (a).followedBy (s.m); } void scale (float x, float y) { s.m = AffineTransform::scale (x, y).followedBy (s.m); }
    Point<float> at (float x, float y) const { return Point<float> (x, y).transformedBy (s.m); }
    bool started = false;   // Path::isEmpty zaehlt einen Anfangspunkt nicht mit
    void begin() { p.clear(); started = false; } void move (float x, float y) { p.startNewSubPath (at (x, y)); started = true; } void line (float x, float y) { if (! started) move (x, y); else p.lineTo (at (x, y)); } void close() { p.closeSubPath(); }
    void curve (float a, float b, float c, float d, float x, float y) { p.cubicTo (at (a, b), at (c, d), at (x, y)); } void quad (float a, float b, float x, float y) { p.quadraticTo (at (a, b), at (x, y)); }
    void oval (float x, float y, float rx, float ry, float rot = 0) { Path e; e.addEllipse (-rx, -ry, 2 * rx, 2 * ry); p.addPath (e, AffineTransform::rotation (rot).translated (x, y).followedBy (s.m)); }
    void box (float x, float y, float w, float h) { move (x, y); line (x + w, y); line (x + w, y + h); line (x, y + h); close(); }
    Colour tint (Colour c) const { if (s.dull) { const float l = c.getFloatRed() * .213f + c.getFloatGreen() * .715f + c.getFloatBlue() * .072f; auto f = [l] (float v) { return (l + (v - l) * .35f) * .55f; }; c = Colour::fromFloatRGBA (f (c.getFloatRed()), f (c.getFloatGreen()), f (c.getFloatBlue()), c.getFloatAlpha()); } return c.withMultipliedAlpha (jlimit (0.0f, 1.0f, s.alpha)); }
    void fill() { g.setColour (tint (s.fill)); g.fillPath (p); } void fill (Colour c, float a = 1) { const float k = s.alpha; s.alpha = a; s.fill = c; fill(); s.alpha = k; }
    void stroke() { const PathStrokeType t (s.lw * std::sqrt (std::abs (s.m.getDeterminant())), PathStrokeType::curved, PathStrokeType::rounded); g.setColour (tint (s.line)); if (s.dash) { Path d; const float k[2] = { 7, 6 }; t.createDashedStroke (d, p, k, 2); g.fillPath (d); } else g.strokePath (p, t); }
    void stroke (Colour c, float w) { s.line = c; s.lw = w; stroke(); }
    void clip() { g.reduceClipRegion (p); }
};

inline float clamp (float x) { return jlimit (0.0f, 1.0f, x); }
inline float ease (float x) { x = clamp (x); return x * x * (3 - 2 * x); }
inline float dice (int a, int b, int c, int d) { uint32 h = (uint32) (a + 11) * 374761393u ^ (uint32) (b + 7) * 668265263u ^ (uint32) (c + 3) * 2246822519u ^ (uint32) (d + 1) * 3266489917u; h = (h ^ (h >> 15)) * 2246822519u; h = (h ^ (h >> 13)) * 3266489917u; return (float) (h ^ (h >> 16)) / 4294967296.0f; }

struct Face { float T = 0, ear = 0, horn = -1, hl = 1, hw = 1, lx = 0, ly = 0, oh = 0; int patch = 1; bool shut = false, wink = false; };
inline void face (Ink& c, float x, float y, float k, float sway, Colour col, const Face& o)
{
    c.save(); c.translate (x, y); c.rotate (sway); c.scale (k, k); const float lw = 4 / jmax (1.0f, k * .85f), hl = o.hl, hw = o.hw;
    for (int d : { -1, 1 })
    {
        c.save(); c.scale ((float) d, 1); c.begin(); c.move (16 - 6 * hw, -33); c.curve (20, -33 - hl, 27, -34 - 5 * hl, 28, -33 - 17 * hl); c.curve (30 + 7 * hw, -34 - 5 * hl, 28 + 5 * hw, -25, 22, -24); c.close(); c.fill (BG); const bool lit = d > 0 && o.horn >= 0; const float h = lit ? o.horn : 0; c.fill (lit ? col : W, lit ? .35f + .65f * h : .45f); c.stroke (W, lw * (1 + h * .5f));
        c.translate (27, -17); c.rotate (-o.ear * 1.2f - std::sin (o.T * 2.3f) * .05f); c.begin(); c.move (0, -5); c.curve (14, -16, 30, -12, 36, -1); c.curve (26, 9, 10, 9, 0, 5); c.close(); c.fill (BG); c.fill (Colour (0xffff8fb4), .7f); c.stroke (W, lw); c.restore();
    }
    auto skull = [&] { c.begin(); c.move (0, -36); c.curve (22, -36, 31, -26, 29, -8); c.curve (27, 6, 25, 10, 25, 20); c.line (-25, 20); c.curve (-25, 10, -27, 6, -29, -8); c.curve (-31, -26, -22, -36, 0, -36); c.close(); }; const float e = (float) o.patch;
    skull(); c.fill (BG); c.fill (W, .16f); c.save(); c.clip(); c.begin(); c.oval (17 * e, -14, 17, 20, .2f * e); c.fill (col, 1); c.restore(); skull(); c.stroke (W, lw);
    for (int d : { -1, 1 }) { const float ex = (float) d * 13, ey = -9; const bool on = d == o.patch; const Colour q = on ? BG : W; c.begin(); if (o.shut || (o.wink && on)) { c.move (ex - 6, ey - 1); c.quad (ex, ey + 5, ex + 6, ey - 1); c.stroke (q, 3.2f); } else { c.oval (ex + o.lx, ey + o.ly, 5.4f, 5.4f); c.fill (q); } }
    c.begin(); c.oval (0, 20, 31, 16); c.fill (BG); c.fill (Colour (0xffff8fb4), .85f); c.stroke (W, lw); for (int d : { -1, 1 }) { c.begin(); c.oval ((float) d * 12, 17, 3.2f, 4.4f, (float) d * .4f); c.fill (W); }
    c.begin(); if (o.oh > 0) c.oval (0, 28, 4, 3.2f * o.oh + .6f); else { c.move (-8, 27); c.quad (0, 32, 8, 27); } c.stroke (W, 2.6f); c.restore();
}
inline void trunk (Ink& c, Colour col, float bob, float GY, float e)
{
    auto p = [&] { c.begin(); c.move (-24, 104 + bob); c.curve (-50, 122, -58, 150, -58, GY); c.line (58, GY); c.curve (58, 150, 50, 122, 24, 104 + bob); c.close(); };
    p(); c.fill (BG); c.fill (W, .13f); c.save(); c.clip(); c.begin(); c.oval (e * 50, 190, 26, 30, .3f * e); c.fill (col, 1); c.restore(); p(); c.stroke (W, 4);
}
inline void tube (Ink& c, std::array<float, 8> P, float w) { for (int i = 0; i < 2; ++i) { c.begin(); c.move (P[0], P[1]); c.curve (P[2], P[3], P[4], P[5], P[6], P[7]); c.stroke (i ? inner : W, i ? w - 7 : w); } }
inline void rays (Ink& c, float x, float y, float q, Colour col, int n, float r0, float l, float a0, float a1) { if (q >= 1 || q < 0) return; const float k = c.s.alpha; c.s.alpha = 1 - q; c.begin(); for (int i = 0; i < n; ++i) { const float a = a0 + (a1 - a0) * (float) i / (float) (n - 1), r = r0 + q * 12; c.move (x + std::cos (a) * r, y + std::sin (a) * r); c.line (x + std::cos (a) * (r + l), y + std::sin (a) * (r + l)); } c.stroke (col, 3.6f); c.s.alpha = k; }
inline void scratch (Ink& c, int n, float x0, float y0, float w, float h, int k) { if (n < 1) return; c.begin(); for (int i = 0; i < n; ++i) { const float q = x0 + dice (i, k, 7, 1) * w, z = y0 + dice (i, k + 3, 8, 1) * h; c.move (q, z); c.line (q + 5, z - 7); } c.stroke (Colour (0xffff6a2c), 2.6f); }
inline void stick (Ink& c, float x, float y, float ang, float sl, Colour col) { c.begin(); c.move (x - std::cos (ang) * 12, y - std::sin (ang) * 12); c.line (x + std::cos (ang) * sl, y + std::sin (ang) * sl); c.stroke (W, 8); c.stroke (Colour (0xffffa53d), 3.4f); c.begin(); c.oval (x, y, 7.5f, 7.5f); c.fill (col); c.stroke (W, 3); }

// age: Sekunden seit dem Schlag, next: Sekunden bis zum naechsten (nur bei LATE bekannt), side: SNARE schlaegt abwechselnd links und rechts
struct Now { float T = 0, age = 9, next = 9, vel = 1; bool on = true, side = false; };
// Figur im Feld, 372 x 236. Alle holen vor dem Schlag aus und treffen genau auf den Ton. Aus heisst: sie schlaeft
inline void act (Graphics& gr, int h, const rump::Settings& v, const Now& n, Colour col)
{
    Ink c (gr); const bool on = n.on; const float T = n.T + (float) h * 1.7f, age = on ? n.age : 9, hit = jmax (0.0f, 1 - age / .16f), nx = on ? n.next : 9, vel = n.vel, ray = age / (.1f + (float) rump::lengthOf (h, v) * .6f), rl = (8 + 12 * (float) v.snap) * vel, bob = hit * 3 * vel + std::sin (T * 1.6f), GY = 206, dirt = (float) v.drive; const bool blink = ! on || std::sin (T * .9f) > .985f;
    // ROOM hinter allen dreien
    if (v.room > .01) { const float k = .86f - .4f * (float) v.size, w = 340 * k, q = 118 * k, x = 186 - w / 2, y = 94 - q / 2; c.save(); c.s.alpha = .14f + .36f * (float) v.room + .3f * hit; c.s.dash = v.gate; const Colour air (0xff7d8a83); c.begin(); c.box (x, y, w, q); c.stroke (air, 1.8f); const float e[4][4] { { 8, 38, x, y }, { 364, 38, x + w, y }, { 8, 172, x, y + q }, { 364, 172, x + w, y + q } }; for (auto& p : e) { c.begin(); c.move (p[0], p[1]); c.line (p[2], p[3]); c.stroke (air, 1.8f); } c.restore(); }   // einzeln, gestrichelt verbindet JUCE sonst die Linien
    c.begin(); c.move (16, 167); c.line (326, 167); c.stroke (Colour (0xff6f7c75), 3.4f); c.save(); c.s.dull = ! on;
    if (h == rump::Clap)
    {
        // CLAP: so viele Hufe, wie HANDS klatschen, bei der Menge hoechstens elf im Bild
        c.translate (186, 166 - GY * .8f); c.scale (.8f, .8f); const float cl = jmax (ease (1 - age / .2f), ease (1 - nx / .07f)), CY = 158 + bob * .5f, open = (1 - cl) * (25 + 5 * std::sin (T * 1.6f)), sc = 1.2f - .3f * (float) v.tune[0]; const int N = jmin (11, rump::handsAt (v.body[0], v.type[0])); const float os = (float) v.edge[0], sp = (float) v.spread; const bool crowd = rump::CK[v.type[0]][19] > 0;
        auto tail = [&] { c.begin(); c.move (48, 190); c.curve (100, 206, 78, 150, 102 + std::sin (T * 1.3f) * 5, 128); }; tail(); c.stroke (W, 9); c.stroke (inner, 3.4f); c.begin(); c.oval (103 + std::sin (T * 1.3f) * 5, 121, 7, 11, .3f); c.fill (col); c.stroke (W, 3);
        trunk (c, col, bob, GY, 1); Face f; f.T = T; f.ear = hit * .25f; f.shut = blink || hit > .25f; face (c, 0, 88 + bob, 1, 0, col, f);
        auto hoof = [&] (int d, float x, float y, float al, bool full, float op) { c.save(); c.translate ((float) d * (5 + op) + x, CY + y - op * .25f); c.scale ((float) d * sc, sc); c.rotate (-.2f * open / 30); c.s.alpha = al; c.begin(); c.move (-4, -20); c.line (-4, 19); c.curve (5, 19, 12, 14, 19, 10); c.line (19, -10); c.curve (12, -14, 5, -20, -4, -20); c.close(); if (full) { c.fill (BG); c.fill (col, .62f + .38f * hit * vel); } c.stroke (full ? W : col, (2 + (float) v.level[0] * 2.6f) / sc); if (full) { c.begin(); c.move (-3, 0); c.line (8, 0); c.stroke (W, 2.4f); scratch (c, roundToInt (dirt * 6), 1, -8, 13, 18, d + 2); } c.restore(); };
        for (int i = N - 1; i > 0; --i) { const float a = (float) i * 2.4f, r = 9 + (float) i * 2.2f, gap = (float) rump::gapAt (v.type[0], os), lt = crowd ? gap * dice (i, 2, 5, 3) : (float) (N - i) * gap, q = jmax (ease (1 - std::abs (age - lt) / .13f), os < .1f ? cl : 0), op = (1 - q) * (26 + 4 * std::sin (T * 1.6f + (float) i * os * 3)), sx = (i & 1 ? 1.0f : -1.0f) * sp * (34 + (float) i * 11); for (int d : { -1, 1 }) hoof (d, sx + std::cos (a) * r * (1 - sp * .6f), std::sin (a) * r * .8f, .4f + .4f * q * (age < 1 ? 1.0f : 0.0f), false, op); }
        for (int e : { -1, 1 }) { const float d = (float) e; tube (c, { d * 45, 136 + bob, d * 74, 146 + bob, d * (70 + open * .4f), 172, d * (5 + open + 21 * sc), CY - open * .25f + 1 }, 21); } for (int d : { -1, 1 }) hoof (d, 0, 0, 1, true, open); rays (c, 0, CY + 2, ray, col, 5, 27, rl, .5f, 2.64f);
    }
    else if (h == rump::Snare)
    {
        // SNARE: sitzt hinter der Trommel. TUNE ist die Breite, DECAY die Hoehe, WIRES der Teppich
        c.translate (186, 166 - GY * .8f); c.scale (.8f, .8f); const float dw = 58 * (1.14f - .28f * (float) v.tune[2]), dh = 24 + 26 * (float) v.decay[2], dy = 186 - dh, sd = n.side ? 1.0f : -1.0f, z = hit * 2.5f;
        trunk (c, col, bob, GY, -1); Face f; f.T = T; f.patch = -1; f.ear = hit * .2f; f.shut = blink; f.ly = on ? 2.5f : 0; f.lx = on ? sd * hit * 2 : 0; face (c, 0, 86 + bob, 1, sd * hit * .06f, col, f);
        c.begin(); for (float d : { -1.0f, 1.0f }) { c.move (d * dw * .5f, 190); c.line (d * dw * .7f, GY); } c.stroke (Colour (0xff6f7c75), 3.4f);
        c.save(); c.translate (0, z); c.begin(); c.move (-dw, dy); c.line (-dw, dy + dh); c.curve (-dw * .6f, dy + dh + 13, dw * .6f, dy + dh + 13, dw, dy + dh); c.line (dw, dy); c.close(); c.fill (BG); c.fill (col, .22f + .3f * hit); c.stroke (W, 3.6f);
        c.s.alpha = .5f; c.begin(); for (int i = -2; i <= 2; ++i) { const float q = (float) i * dw * .42f, ii = (float) (i * i); c.move (q, dy + 12 - ii * 1.4f); c.line (q, dy + dh + 4 - ii * 1.6f); } c.stroke (W, 2); c.s.alpha = 1; scratch (c, roundToInt (dirt * 9), -dw * .8f, dy + 16, dw * 1.5f, dh - 10, 3);
        c.begin(); for (int i = 0; i <= 18; ++i) c.line (-dw * .8f + dw * 1.6f * (float) i / 18, dy + dh + 2 + 6 * std::sqrt (jmax (0.0f, 1 - square ((float) i / 9 - 1))) + (i % 2 ? 1.0f : -1.0f) * (float) v.body[2] * 5 * (1 + hit * std::sin (T * 90))); c.stroke (col, 2.8f);
        c.begin(); c.oval (0, dy, dw, 12); c.fill (BG); c.fill (col, .3f + .7f * hit * vel); c.stroke (W, 3 + (float) v.level[2] * 2.2f); c.restore();
        const float st = jmax (ease (1 - age / .17f), ease (1 - nx / .06f)), nd = nx < .06f ? -sd : sd; rays (c, sd * 14, dy - 8, ray, col, 5, 12, rl * (.3f + .7f * (float) v.hicut), -2.7f, -.44f);
        for (float d : { -1.0f, 1.0f }) { const float q = on ? 1 - (approximatelyEqual (d, nd) ? st : 0) : 0, x = d * 68, y = dy - 22 - q * 14 + std::sin (T * 1.6f + d) * 2 * q, a = std::atan2 (dy - 3 + z - y, d * 14 - x) + d * q * 1.05f; tube (c, { d * 45, 132 + bob, d * 78, 134 + bob, d * 88, y + 14, x, y }, 19); stick (c, x, y, a, 50, col); }
    }
    else
    {
        // RIM: der Stock am Schwanz klopft ans eigene Horn. TUNE ist die Laenge, BODY die Dicke
        const float hl = 1.5f - .75f * (float) v.tune[1], hw = .7f + .8f * (float) v.body[1], k = 1.3f, st = jmax (ease (1 - age / .16f), ease (1 - nx / .06f)), X0 = 164, Y0 = 116 + hit * 2, l = 1 - st;
        c.save(); c.begin(); c.box (0, 30, 372, 135); c.clip(); c.begin(); c.move (X0 - 34, 140); c.curve (X0 - 74, 148, X0 - 84, 160, X0 - 88, 180); c.line (X0 + 88, 180); c.curve (X0 + 84, 160, X0 + 74, 148, X0 + 34, 140); c.close(); c.fill (BG); c.fill (W, .13f); c.stroke (W, 4); c.restore();
        const float tx = X0 + 31 * k, ty = Y0 - (33 + 12 * hl) * k, x = tx + 66 + l * 6, y = ty + 22 - l * 10 + std::sin (T * 1.4f) * 2 * l, ang = std::atan2 (ty - y, tx + 4 - x) + l * .75f;
        c.begin(); c.move (X0 + 74, 166); c.curve (X0 + 150, 176, x + 44, y + 44, x, y); c.stroke (W, 9); c.stroke (inner, 3.4f);
        Face f; f.T = T; f.ear = hit * .3f; f.shut = blink; f.wink = hit > .2f; f.horn = hit * vel; f.hl = hl; f.hw = hw; f.oh = hit > .15f ? hit : 0; f.lx = on ? 1.5f : 0; f.ly = on ? -1.5f : 0; face (c, X0, Y0, k, -hit * .05f, col, f); scratch (c, roundToInt (dirt * 5), tx - 6, ty - 4, 8, 20, 4);
        stick (c, x, y, ang, std::hypot (tx + 4 - x, ty - y) - 1, col); rays (c, tx, ty - 4, ray, col, 5, 13, rl, -2.6f, -.9f);
    }
    c.restore(); if (! on) for (int i = 0; i < 3; ++i) { float q = T * .3f + (float) i / 3; q -= std::floor (q); cowui::text (gr, "Z", 240 + q * 34 + std::sin (q * 9) * 4, 92 - q * 42, Colour (0xff96a19a).withAlpha (std::sin (q * 3.14f)), std::round (18 + q * 16)); }
}
} // namespace cows
