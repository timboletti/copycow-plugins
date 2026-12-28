#include "Bell.h"
using namespace juce; using namespace theme;
static Path lines (const char* d) { return Drawable::parseSVGPath (d); }
void paintBell (Graphics& g, const BellPose& b)
{
    static const Path body = lines ("M-16 24H16L22 32L33 88H-33L-22 32Z"), loop = lines ("M-9 24V10H9V24M0 10V-40"), rim = lines ("M-31 79H31"),
                      spots = lines ("M-21 34L-9 36L-7 46L-16 52L-25 50M27 56L17 58L13 68L20 75L30 74M-29 68L-20 66L-14 73L-17 79M6 24L9 31L17 33L22 32"), clapper = lines ("M0 88V94M-5 94H5V103H-5Z");
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (b.size).translated (b.x, b.top));
    if (b.ring > 0.03f) // sound lines left and right of her
        for (int i = 0; i < 3; ++i) for (float side : { -1.0f, 1.0f })
        {
            const float x = side * (50.0f + (float) i * 10), h = 18.0f + (float) i * 8; const float dash[] = { 5, 3 }; Path p;
            for (int k = 0; k <= 8; ++k) { const float u = (float) k / 4 - 1, bend = std::abs (u) > 0.8f ? side * 5.0f : 0.0f; const Point<float> q (x - bend + (k % 2 == 0 ? -1.0f : 1.0f) * b.rough * 3.0f, 57 + u * h); if (k == 0) p.startNewSubPath (q); else p.lineTo (q); }
            Path d; PathStrokeType (1.6f).createDashedStroke (d, p, dash, 2); g.setColour (hot.withAlpha (jlimit (0.0f, 1.0f, b.ring * 1.5f - (float) i * 0.35f) * b.alpha)); g.fillPath (d);
        }
    auto draw = [&g] (const Path& p, float w, Colour c) { g.setColour (c); g.strokePath (p, PathStrokeType (w)); };
    if (std::abs (b.angle) > 0.02f) { Graphics::ScopedSaveState k (g); g.addTransform (AffineTransform::rotation (-b.angle)); const auto c = curve.withAlpha (jmin (0.22f, std::abs (b.angle)) * b.alpha); draw (body, 2, c); draw (loop, 2, c); } // where she swings to
    g.addTransform (AffineTransform::rotation (b.angle)); const auto c = curve.withAlpha (b.alpha);
    { Graphics::ScopedSaveState k (g); g.addTransform (AffineTransform::rotation (b.clapper, 0, 30)); draw (clapper, 2, hot.withAlpha (b.alpha)); }
    draw (body, 7, curve.withAlpha ((0.12f + 0.2f * b.ring) * b.alpha)); draw (body, 2, c); draw (loop, 2, c); draw (rim, 1.4f, c); draw (spots, 1.5f, curve.withAlpha (0.8f * b.alpha));
    g.setColour (dot.withAlpha (b.alpha)); g.setFont (screenFont (28)); g.drawText (String (b.number), Rectangle<float> (-15, 46, 30, 28), Justification::centred, false);
}
