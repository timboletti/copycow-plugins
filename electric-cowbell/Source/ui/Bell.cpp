#include "Bell.h"
using namespace juce; using namespace theme;
void paintBell (Graphics& g, const BellPose& b)
{
    const Colour gold = dot.withMultipliedAlpha (b.alpha), dark (0xff2a1238), shade = Colour (0xffd98f2b).withMultipliedAlpha (b.alpha);
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (b.size).translated (b.x, b.top));
    // sound lines left and right of the rim, they travel outwards
    if (b.ring > 0.03f)
        for (int i = 0; i < 3; ++i)
        {
            const float a = std::fmod (b.age * 2.6f + (float) i / 3, 1.0f), r = 33 + a * 26;
            for (float side : { -1.0f, 1.0f })
            {
                Path p; for (int k = 0; k <= 10; ++k) { const float w = -0.55f + (float) k * 0.11f, rr = r + (k % 2 == 0 ? -1.0f : 1.0f) * b.rough * 3.5f; const Point<float> q (side * std::cos (w) * rr, 44 + std::sin (w) * rr); if (k == 0) p.startNewSubPath (q); else p.lineTo (q); }
                g.setColour (curve.withAlpha (jmin (1.0f, b.ring * 1.4f) * (1 - a) * b.alpha)); g.strokePath (p, PathStrokeType (2.2f, PathStrokeType::mitered, PathStrokeType::rounded));
            }
        }
    g.addTransform (AffineTransform::rotation (b.angle));
    if (b.ring > 0.01f) { g.setGradientFill (ColourGradient (dot.withAlpha (0.42f * b.ring), 0, 40, dot.withAlpha (0.0f), 0, 82, true)); g.fillEllipse (-42, -2, 84, 84); }
    // strap and loop
    g.setColour (hot.withMultipliedAlpha (b.alpha)); g.fillRect (-5.0f, -8.0f, 10.0f, 18.0f); g.setColour (dark); for (float y : { -2.0f, 4.0f }) g.fillEllipse (-1.3f, y - 1.3f, 2.6f, 2.6f);
    g.setColour (shade); g.drawRoundedRectangle (-9, 8, 18, 14, 4, 3.6f);
    // clapper
    { Graphics::ScopedSaveState k (g); g.addTransform (AffineTransform::rotation (b.clapper, 0, 22)); g.setColour (Colours::white.withAlpha (b.alpha)); g.fillRect (-1.5f, 40.0f, 3.0f, 22.0f); g.fillEllipse (-5.5f, 58, 11, 11); }
    // body: folded sheet metal like a real cowbell
    Path body; body.startNewSubPath (-13, 17); body.lineTo (13, 17); body.quadraticTo (17, 17, 18, 21); body.lineTo (26, 56); body.quadraticTo (26.5f, 60, 22, 60); body.lineTo (-22, 60); body.quadraticTo (-26.5f, 60, -26, 56); body.lineTo (-18, 21); body.quadraticTo (-17, 17, -13, 17); body.closeSubPath();
    g.setColour (screenBg); g.fillPath (body); g.setColour (gold); g.fillPath (body);
    {
        Graphics::ScopedSaveState k (g); g.reduceClipRegion (body); g.setColour (dark.withMultipliedAlpha (b.alpha));
        auto spot = [&g] (float x, float y, float w, float h, float a) { Path p; p.addEllipse (-w, -h, 2 * w, 2 * h); p.addEllipse (w * 0.2f, -h * 1.1f, w * 1.2f, h * 1.4f); g.fillPath (p, AffineTransform::rotation (a).translated (x, y)); };
        spot (-17, 25, 8, 6, 0.4f); spot (19, 36, 6, 7, 0.2f); spot (-20, 50, 6, 5, -0.5f); spot (9, 19, 5, 3.5f, 0);
        g.setColour (shade); g.fillRect (-30.0f, 54.0f, 60.0f, 3.0f);
    }
    g.setColour (shade); g.strokePath (body, PathStrokeType (2));
    g.setColour (dark.withMultipliedAlpha (b.alpha)); g.setFont (screenFont (32)); g.drawText (String (b.number), Rectangle<float> (-15, 26, 30, 26), Justification::centred, false);
}
