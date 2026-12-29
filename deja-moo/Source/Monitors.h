// Bilder fuer die Monitorwand: Glasmurmel, Neonkuh, Waechterkuh, Roehrenmonitor. Nur Zeichnen, kein Zustand.
#pragma once
#include "CowUi.h"

namespace wall
{
using namespace juce; using P = Point<float>;
const Colour ink (0xff170f3a), glassBlack (0xff06040f), white (0xffffffff), lilac (0xffb79cff), hot (0xffff4f97), cold (0xff7dffe6), gold (0xffffd84d);
inline Colour mix (Colour a, Colour b, float t) { return a.interpolatedWith (b, jlimit (0.0f, 1.0f, t)); }
inline Colour hue (float pan) { return pan < 0 ? mix (lilac, Colour (0xff4dffe0), -pan * 1.3f) : mix (lilac, hot, pan * 1.3f); }   // links tuerkis, rechts pink
inline void oval (Graphics& g, float x, float y, float rx, float ry, float turn, Colour c) { Path p; p.addEllipse (-rx, -ry, 2 * rx, 2 * ry); g.setColour (c); g.fillPath (p, AffineTransform::rotation (turn).translated (x, y)); }
inline void dot (Graphics& g, float x, float y, float r, Colour c) { g.setColour (c); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); }
inline void glow (Graphics& g, P at, float inner, float outer, Colour c) { ColourGradient q (c, at.x, at.y, c.withAlpha (0.0f), at.x + outer, at.y, true); q.addColour (inner / outer, c); g.setGradientFill (q); g.fillEllipse (at.x - outer, at.y - outer, 2 * outer, 2 * outer); }

// Glasmurmel mit Licht, Farbband und Spiegelung
inline void marble (Graphics& g, P at, float r, Colour col, float lit, float turn, float a = 1)
{
    if (lit > 0.02f) glow (g, at, r * 0.6f, r * 2.6f, col.withAlpha (0.66f * jmin (1.0f, lit) * a)); lit = jmin (1.0f, lit);
    { ColourGradient q (mix (col, white, 0.35f + lit * 0.3f).withAlpha (a), at.x - r * 0.3f, at.y - r * 0.35f, mix (col, Colour (0xff0a0620), 0.78f - lit * 0.3f).withAlpha (a), at.x + r * 0.8f, at.y + r * 0.8f, true); q.addColour (0.4, mix (col, ink, 0.28f - lit * 0.2f).withAlpha (a)); g.setGradientFill (q); g.fillEllipse (at.x - r, at.y - r, 2 * r, 2 * r); }
    {
        Graphics::ScopedSaveState save (g); Path round; round.addEllipse (at.x - r, at.y - r, 2 * r, 2 * r); g.reduceClipRegion (round); const auto t = AffineTransform::scale (r).rotated (turn).translated (at);
        Path b; b.startNewSubPath (-1, -0.5f); b.cubicTo (-0.2f, -0.7f, 0.1f, 0.5f, 1, 0.25f); b.lineTo (1, 0.62f); b.cubicTo (0, 0.9f, -0.3f, -0.1f, -1, -0.05f); b.closeSubPath(); g.setColour (mix (col, white, 0.72f).withAlpha (a * 0.85f)); g.fillPath (b, t);
        Path w; w.startNewSubPath (-1, -0.05f); w.cubicTo (-0.3f, 0, -0.1f, 0.8f, 0.4f, 1); w.lineTo (0.2f, 1); w.cubicTo (-0.3f, 0.8f, -0.4f, 0.2f, -1, 0.12f); w.closeSubPath(); g.setColour (white.withAlpha (a * 0.5f)); g.fillPath (w, t);
        glow (g, at.translated (r * 0.25f, r * 0.45f), r * 0.02f, r * 0.7f, mix (col, white, 0.5f).withAlpha (a * 0.6f));
    }
    g.setColour (mix (col, white, 0.3f).withAlpha (a)); g.drawEllipse (at.x - r * 0.97f, at.y - r * 0.97f, r * 1.94f, r * 1.94f, jmax (1.0f, r * 0.07f)); oval (g, at.x - r * 0.38f, at.y - r * 0.45f, r * 0.26f, r * 0.15f, -0.7f, white.withAlpha (a * 0.95f)); dot (g, at.x - r * 0.08f, at.y - r * 0.68f, r * 0.07f, white.withAlpha (a * 0.95f));
}

// Neonkuh, Blick nach rechts, Hufe auf y. seed bestimmt die Flecken: gleiche Murmel, gleiche Kuh
inline void cow (Graphics& g, float x, float y, float s, Colour col, int seed, float a, bool jump)
{
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (s).translated (x, y)); const PathStrokeType pen (2.6f / s * jmin (1.2f, s + 0.3f), PathStrokeType::curved, PathStrokeType::rounded); const Colour line = col.withAlpha (a), fill = ink.withAlpha (a), horn = gold.withAlpha (a); auto stroke = [&] (const Path& p, Colour c) { g.setColour (c); g.strokePath (p, pen); }; const float j = jump ? 9.0f : 0.0f;
    for (auto q : { P (-38, -j), P (-24, -j), P (16, j), P (29, j) }) { Path p; p.startNewSubPath (q.x, -30); p.lineTo (q.x + q.y, 0); p.lineTo (q.x + q.y + 9, 0); p.lineTo (q.x + 11, -30); g.setColour (fill); g.fillPath (p); stroke (p, line); }
    Path body; body.startNewSubPath (-44, -66); body.cubicTo (-20, -74, 16, -70, 34, -74); body.cubicTo (46, -66, 46, -40, 36, -30); body.lineTo (-38, -28); body.cubicTo (-50, -36, -52, -56, -44, -66); body.closeSubPath(); g.setColour (fill); g.fillPath (body);
    { Graphics::ScopedSaveState clip (g); g.reduceClipRegion (body); Random q (seed); for (int i = 0; i < 4; ++i) { const float ox = -36 + (float) i * 22 + q.nextFloat() * 8, oy = -64 + q.nextFloat() * 30, rx = 7 + q.nextFloat() * 9, ry = 6 + q.nextFloat() * 7; oval (g, ox, oy, rx, ry, q.nextFloat() * 3, col.withAlpha (a * 0.55f)); } } stroke (body, line);
    { Path t; t.startNewSubPath (-46, -62); t.quadraticTo (-62, -54, -56, -34); t.addEllipse (-59, -34, 6, 6); stroke (t, line); }
    Path head; head.startNewSubPath (36, -78); head.cubicTo (48, -90, 62, -86, 66, -76); head.lineTo (78, -62); head.cubicTo (80, -52, 68, -50, 62, -54); head.cubicTo (50, -54, 40, -60, 36, -78); head.closeSubPath(); g.setColour (fill); g.fillPath (head); stroke (head, line);
    { Path h; h.startNewSubPath (46, -84); h.quadraticTo (38, -96, 46, -100); h.startNewSubPath (57, -86); h.quadraticTo (64, -96, 58, -102); stroke (h, horn); } { Path e; e.addEllipse (-7, -3.4f, 14, 6.8f); e.applyTransform (AffineTransform::rotation (0.5f).translated (36, -80)); g.setColour (fill); g.fillPath (e); stroke (e, line); }
    dot (g, 56, -74, 3.6f, white.withAlpha (a)); dot (g, 57, -74, 1.7f, Colours::black.withAlpha (a));
}

// Die Nachtwache sitzt mit dem Ruecken zu uns. look: wohin der Kopf geht, ears: Zucken bei jedem Echo
inline void guard (Graphics& g, float x, float y, float s, float look, float ears)
{
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (s).translated (x, y)); const Colour skin (0xff0b0718), spot (0xff2b1a52), rim (0xffff4f97); const auto round = PathStrokeType::curved;
    auto shape = [&] (const Path& p, float w) { g.setColour (rim.withAlpha (0.25f)); g.strokePath (p, PathStrokeType (w * 3.2f, round)); g.setColour (skin); g.fillPath (p); g.setColour (rim); g.strokePath (p, PathStrokeType (w, round)); };
    { Path p; p.startNewSubPath (-74, 0); p.cubicTo (-70, -48, -36, -56, 0, -58); p.cubicTo (36, -56, 70, -48, 74, 0); shape (p, 2.8f); } oval (g, -38, -22, 18, 12, 0, spot); oval (g, 36, -30, 14, 10, 0, spot);
    g.addTransform (AffineTransform::rotation (look * 0.018f).translated (look * 1.6f, -56));
    for (float d : { -1.0f, 1.0f })
    {
        const auto side = AffineTransform::scale (d, 1.0f); Path e; e.startNewSubPath (0, 0); e.quadraticTo (30, -14, 40, 4); e.quadraticTo (20, 20, 4, 14); e.closeSubPath(); e.applyTransform (AffineTransform::rotation (-ears).translated (32, -46).followedBy (side)); g.setColour (skin); g.fillPath (e); g.setColour (rim); g.strokePath (e, PathStrokeType (2.8f, round));
        Path h; h.startNewSubPath (16, -66); h.quadraticTo (40, -70, 34, -94); h.quadraticTo (54, -70, 28, -58); h.closeSubPath(); h.applyTransform (side); g.setColour (Colour (0xff7a5520)); g.fillPath (h); g.setColour (gold); g.strokePath (h, PathStrokeType (2.8f, round));
    }
    { Path p; p.startNewSubPath (-14, 2); p.cubicTo (-40, -12, -44, -48, -28, -60); p.cubicTo (-14, -68, 14, -68, 28, -60); p.cubicTo (44, -48, 40, -12, 14, 2); p.closeSubPath(); shape (p, 2.8f); } oval (g, 16, -40, 12, 15, 0.3f, spot);
}

// Leicht gewoelbte Mattscheibe
inline Path tube (Rectangle<float> r)
{
    const float X = r.getX(), Y = r.getY(), W = r.getWidth(), H = r.getHeight(), q = jmin (11.0f, W * 0.12f); Path p; p.startNewSubPath (X + q, Y + 1); p.quadraticTo (X + W / 2, Y - 2, X + W - q, Y + 1); p.quadraticTo (X + W, Y + 2, X + W, Y + q); p.quadraticTo (X + W + 2, Y + H / 2, X + W, Y + H - q); p.quadraticTo (X + W, Y + H - 1, X + W - q, Y + H - 1); p.quadraticTo (X + W / 2, Y + H + 2, X + q, Y + H - 1); p.quadraticTo (X, Y + H - 1, X, Y + H - q); p.quadraticTo (X - 2, Y + H / 2, X, Y + q); p.quadraticTo (X, Y + 2, X + q, Y + 1); p.closeSubPath(); return p;
}
inline void cabinet (Graphics& g, Rectangle<float> r)
{
    { Path p; p.addRoundedRectangle (r, 9); DropShadow (Colours::black.withAlpha (0.7f), 14, { 0, 7 }).drawForPath (g, p); } ColourGradient q (Colour (0xff4b4368), r.getX(), r.getY(), Colour (0xff14101f), r.getX() + r.getWidth() * 0.4f, r.getBottom(), false); q.addColour (0.3, Colour (0xff2b2544)); g.setGradientFill (q); g.fillRoundedRectangle (r, 9); g.setColour (Colour (0xff6d628f)); g.drawRoundedRectangle (r.reduced (0.5f), 9, 1);
    if (r.getWidth() > 80) for (int i = 0; i < 4; ++i) { g.setColour (Colour (0xff0a0714)); g.fillRect (r.getRight() - 40 + (float) i * 5, r.getBottom() - 13, 2.5f, 8.0f); }
}
} // namespace wall
