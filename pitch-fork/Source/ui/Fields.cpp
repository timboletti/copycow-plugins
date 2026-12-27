#include "Fields.h"
using namespace juce;

namespace
{
// Alle Masse vom unteren Rand aus, damit die Hoehe des Bereichs frei bleibt
struct Land { float base, height, wave, start, speed; Colour earth, furrow; };
const Land lands[3] = { { 14, 20, .0052f, .4f, 1.2f, Colour (0xff130d33), Colour (0xff2b2160) },
                        { 6, 18, .0070f, 2.6f, 2.4f, Colour (0xff1a1144), Colour (0xff372a78) },
                        { -3, 14, .0056f, 4.4f, 4.0f, Colour (0xff22164f), Colour (0xff45348f) } };
const Colour wood (0xff4a1633), beam (0xff8a3a5c), window (0xffc9a93a), post (0xff5a47a8), sun (0xff4a3a1c);
constexpr float barnX = 236, postGap = 58;

void line (Graphics& g, std::initializer_list<Point<float>> pts, Colour c, float w)
{
    Path p; bool first = true; for (auto& a : pts) { if (first) p.startNewSubPath (a); else p.lineTo (a); first = false; }
    g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
}
}

void Fields::tick (float pitch, bool moving)
{
    if (mode == off || ! moving) return;
    drift += .025f;
    for (int i = 0; i < 3; ++i)
    {   // hinten traeger als vorne
        const float seconds = (mode == lively ? 2.0f : 6.0f) / (9.0f + 2.0f * (float) i); auto& l = levels[(size_t) i];
        l += (jlimit (-1.0f, 1.0f, pitch) - l) * (1 - std::exp (-.025f / seconds));
    }
    if ((++skip & 1) == 0) repaint();   // 20 Bilder pro Sekunde reichen
}

float Fields::hill (int i, float x) const
{
    const auto& l = lands[i]; const float u = levels[(size_t) i];
    const float shape = (std::sin (x * l.wave + l.start + drift * l.speed * .02f) + .45f * std::sin (x * l.wave * 2.1f + l.start * 2 + drift * l.speed * .03f)) * .5f + .6f;
    return (float) getHeight() - l.base - shape * l.height * (1 + u * .8f);
}

void Fields::paintField (Graphics& g, int i) const
{
    const auto& l = lands[i]; const float w = (float) getWidth(), h = (float) getHeight(); constexpr float step = 14;
    auto edge = [&] (float down) { Path p; for (float x = 0; x <= w + step; x += step) { const Point<float> q (x, hill (i, x) + down); if (x == 0) p.startNewSubPath (q); else p.lineTo (q); } return p; };
    Path area = edge (0); area.lineTo (w + step, h); area.lineTo (0, h); area.closeSubPath(); g.setColour (l.earth); g.fillPath (area);
    g.setColour (l.furrow); for (float d : { 7.0f, 16.0f, 28.0f }) g.strokePath (edge (d), PathStrokeType (1));   // Furchen
    g.strokePath (edge (0), PathStrokeType (2));
}

void Fields::paintBarn (Graphics& g) const
{
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (.68f).translated (barnX, jmax (27.0f, hill (1, barnX) + 4)));
    Path p; p.startNewSubPath (-19, 0); for (auto q : { Point<float> (-19, -19), { -12, -31 }, { 0, -37 }, { 12, -31 }, { 19, -19 }, { 19, 0 } }) p.lineTo (q); p.closeSubPath();
    g.setColour (wood); g.fillPath (p); g.setColour (beam); g.strokePath (p, PathStrokeType (2)); g.drawRect (-7.0f, -15.0f, 14.0f, 15.0f, 1.6f);
    line (g, { { -7, -15 }, { 7, 0 } }, beam, 1.4f); line (g, { { 7, -15 }, { -7, 0 } }, beam, 1.4f); g.setColour (window); g.fillRect (-3.0f, -28.0f, 6.0f, 6.0f);
}

void Fields::paintFence (Graphics& g) const
{
    for (float down : { 4.0f, 8.0f })
    { Path p; for (float x = 24; x < (float) getWidth(); x += postGap) { const Point<float> q (x, hill (2, x) - down); if (x < 25) p.startNewSubPath (q); else p.lineTo (q); } g.setColour (post); g.strokePath (p, PathStrokeType (1.4f)); }
    for (float x = 24; x < (float) getWidth(); x += postGap) { const float y = hill (2, x); line (g, { { x, y + 2 }, { x, y - 11 } }, post, 2.4f); }
}

void Fields::paint (Graphics& g)
{
    const float x = (float) getWidth() * .8f, y = (float) getHeight() - 38 - levels[0] * 9; g.setColour (sun); g.fillEllipse (x - 12, y - 12, 24, 24);
    paintField (g, 0); paintField (g, 1); paintBarn (g); paintField (g, 2); paintFence (g);
}
