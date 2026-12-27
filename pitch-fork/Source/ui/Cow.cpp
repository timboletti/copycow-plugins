#include "Cow.h"
using namespace juce;

namespace
{
const Colour amber (0xffffa94d), plum (0xff33205f), brown (0xff4a1633), wine (0xff8a1f3f), rose (0xffff8fb4);

void line (Graphics& g, std::initializer_list<Point<float>> pts, Colour c, float w)
{
    Path p; bool first = true; for (auto& a : pts) { if (first) p.startNewSubPath (a); else p.lineTo (a); first = false; }
    g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
}
void oval (Graphics& g, float x, float y, float a, float b, Colour c) { g.setColour (c); g.fillEllipse (x - a, y - b, 2 * a, 2 * b); }
}

void Cow::tick (const State& s, Rectangle<float> plot)
{
    now = s; time += .025f; hay = jmax (0.0f, hay - .025f);
    const float height = 64.0f;
    goal = { jlimit (plot.getX() + 26, plot.getRight() - 44, s.at.x), jlimit (plot.getY() + height, plot.getBottom() - 1, s.at.y) };
    if (! started) { pos = last = goal; started = true; }
    const float dx = s.at.x - last.x, dy = s.at.y - last.y; last = s.at;
    const bool wrapped = dx < -plot.getWidth() * .3f;
    // Laeuft so schnell, wie sie vorankommt. Steht die Kurve, steht auch die Kuh.
    const float step = s.frozen || wrapped ? 0.0f : jmin (10.0f, std::abs (dx)); speed += (step - speed) * .3f; legs += .05f * step + (step > .02f ? .05f : 0.0f);
    if (wrapped) pos = goal; else { pos.x = goal.x; pos.y += (goal.y - pos.y) * .5f; }
    const float want = wrapped || step < .02f ? 0.0f : jlimit (-.45f, .45f, std::atan2 (dy, jmax (1.0f, dx)) * .5f); tilt += (want - tilt) * .25f;
    const float u = jlimit (-1.0f, 1.0f, s.semitones / 12); size += (u - size) * .35f;
    // Kleiner Abstand zwischen An und Aus, sonst flackert sie an der Grenze
    if (animal == Kind::calf ? size < .38f : animal == Kind::bull ? size > -.38f : false) animal = Kind::cow;
    if (size > .48f) animal = Kind::calf; else if (size < -.48f) animal = Kind::bull;
    sleeping = s.tape && s.semitones < (sleeping ? -27.0f : -31.0f);   // Tape-Stop: das Band steht fast
}

void Cow::paint (Graphics& g, float alpha) const
{
    const bool calf = animal == Kind::calf, bull = animal == Kind::bull, awake = ! sleeping, startled = hay > .1f; const float high = jmax (0.0f, size), low = jmax (0.0f, -size);
    alpha *= .35f + .65f * now.mix; if (now.resting) alpha *= .6f; if (alpha < .01f) return;
    const Colour ink = bull ? amber : colours::curve, skin = bull ? brown : plum, spot = bull ? wine : colours::active;
    const bool layer = alpha < .99f; if (layer) g.beginTransparencyLayer (alpha);
    {
        Graphics::ScopedSaveState save (g);
        const float moving = jmin (1.0f, speed), hop = awake ? (std::abs (std::sin (legs * 2)) * (1.5f + high * 4) + (startled ? 6 * std::abs (std::sin (time * 16)) : 0.0f)) * jmax (moving, startled ? 1.0f : 0.0f) : 0.0f;
        const float wobble = awake ? std::sin (time * 2.6f) * now.drift * .3f : 0.0f, scale = 1.08f - size * .28f;
        g.addTransform (AffineTransform::scale (scale * (1 + low * .22f), scale).rotated (tilt + wobble).translated (pos.x, pos.y - hop));
        const float by = awake ? -30.0f : -14.0f;
        if (awake) { int i = 0; for (float x : { -15.0f, -8.0f, 8.0f, 15.0f }) line (g, { { x, by + 9 }, { x + std::sin (legs * 4 + (float) i++ * 1.6f) * 5 * moving, 0 } }, ink, bull ? 4.4f : 3.2f); }
        const float tail = std::sin (time * (calf ? 9.0f : 4.0f)) * (awake ? 4.0f : 1.0f); line (g, { { -22, by - 4 }, { -31, by }, { -31 + tail, by + 11 } }, ink, 2.6f);
        if (! bull && ! calf && awake) oval (g, -6, by + 13, 6, 4, rose);
        const float breath = awake ? 0.0f : std::sin (time * 2) * .8f; const Rectangle<float> body (-23, by - 13 - breath, 46, 25 + breath); const float corner = bull ? 9.0f : 12.0f;
        g.setColour (skin); g.fillRoundedRectangle (body, corner);
        oval (g, -10, by - 5, 8, 6, spot); if (! calf) oval (g, 9, by + 4, 8, 5, spot);
        g.setColour (ink); g.drawRoundedRectangle (body, corner, 2.6f);

        const bool grazing = now.resting && awake;   // Original laeuft durch: sie frisst
        const float chew = grazing ? std::sin (time * 7) * 1.5f : awake ? std::sin (time * 3) * 1.5f : 0.0f;
        g.addTransform (AffineTransform::scale (calf ? 1.2f : 1.0f).translated (28, by + (grazing ? 14 : awake ? -13 : -1) + chew));
        if (bull) { line (g, { { -6, -9 }, { -14, -15 }, { -11, -24 } }, colours::pointer, 3.6f); line (g, { { 7, -9 }, { 15, -15 }, { 12, -24 } }, colours::pointer, 3.6f); }
        else if (calf) { line (g, { { -2, -11 }, { -4, -17 } }, ink, 2); line (g, { { 3, -11 }, { 4, -18 } }, ink, 2); }
        else { line (g, { { -5, -10 }, { -8, -18 } }, ink, 2.6f); line (g, { { 6, -10 }, { 10, -18 } }, ink, 2.6f); }
        line (g, { { -10, -6 }, { -18, calf ? -1.0f : -4.0f }, { -10, -1 } }, ink, 2.4f);
        const Rectangle<float> face (-11, -11, 23, 22); g.setColour (skin); g.fillRoundedRectangle (face, 7); g.setColour (ink); g.drawRoundedRectangle (face, 7, 2.6f);
        oval (g, 4, 8, 11, 6.5f, bull ? Colour (0xffc4506a) : rose); g.setColour (ink); g.drawEllipse (-7, 1.5f, 22, 13, 2); oval (g, 1, 8, 1.4f, 1.4f, colours::display); oval (g, 8, 8, 1.4f, 1.4f, colours::display);
        const float eye = startled ? 5.0f : calf ? 4.2f : 2.9f;
        for (float x : { -4.0f, 6.0f })
        {
            if (sleeping) { line (g, { { x - 3, -3 }, { x + 3, -3 } }, colours::dot, 1.8f); continue; }
            oval (g, x, -3, eye, eye, calf || startled ? Colours::white : colours::dot); oval (g, x + .8f, -3, calf ? 2.3f : 1.5f, calf ? 2.3f : 1.5f, colours::display);
        }
        if (bull && awake) { line (g, { { -9, -9 }, { -1, -5.5f } }, ink, 2.6f); line (g, { { 11, -9 }, { 3, -5.5f } }, ink, 2.6f); }
    }
    if (sleeping) for (int i = 0; i < 3; ++i) { const float a = std::fmod (time * .4f + (float) i / 3, 1.0f); g.setColour (colours::dot.withAlpha (1 - a)); g.setFont (CopycowLook::font (14 + a * 12)); g.drawText ("Z", Rectangle<float> (pos.x + 34 + a * 22, pos.y - 44 - a * 34, 24, 24), Justification::centred); }
    if (layer) g.endTransparencyLayer();
}

void Cow::paintHay (Graphics& g, Rectangle<float> r) const
{
    if (hay <= 0) return;
    const float a = hay, x = r.getX() + r.getWidth() * (1.05f - a * 1.1f), y = r.getBottom() - 34 - std::sin (a * MathConstants<float>::pi) * r.getHeight() * .45f, fade = jmin (1.0f, a * 5);
    {
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (1.2f - a * 1.1f).scaled (1.35f).translated (x, y));
        line (g, { { 0, 74 }, { 0, 0 } }, colours::pointer.withAlpha (fade), 4.5f);
        line (g, { { -16, -28 }, { -16, -2 }, { 16, -2 }, { 16, -28 } }, colours::dot.withAlpha (fade), 3.5f); line (g, { { 0, 0 }, { 0, -30 } }, colours::dot.withAlpha (fade), 3.5f);
    }
    for (int i = 0; i < 26; ++i)
    {   // Heuhalme fliegen hinterher und fallen
        const float k = (float) ((i * 37) % 26) / 26, age = jlimit (0.0f, 1.0f, (1 - a) * 1.4f - k * .4f), sx = x - 20 - (float) (i * 53 % 90) - age * 40, sy = y - 26 - std::sin (age * 3.1f) * (20 + (float) (i * 29 % 50)) + age * age * 70, turn = age * 6 + (float) i;
        line (g, { { sx, sy }, { sx + std::cos (turn) * 9, sy + std::sin (turn) * 9 } }, colours::dot.withAlpha (fade * .9f), 2);
    }
}
