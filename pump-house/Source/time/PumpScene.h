#pragma once
#include "shared/LookAndFeel.h"
#include "shared/Drawing.h"

namespace timeduck
{
/** Was sich nicht bewegt, hinter und vor der Milch. */
struct PumpDrawing { ducks::Drawing back, front; };

/** Schwengelpumpe in der Scheune. volume 0..1 = Fuellstand der Milchkanne, lever 0..1 = Stellung des Schwengels. Gezeichnet auf 252 x 151. */
inline void paintPump (juce::Graphics& g, juce::Rectangle<float> area, float volume, bool filling, float time, float lever, PumpDrawing* still = nullptr)
{
    using namespace juce;
    namespace colours = ducks::colours;
    constexpr float width = 252.0f, height = 151.0f, ground = 136.0f;
    const auto milk = colours::pointer;
    volume = jlimit (0.0f, 1.0f, volume);
    lever = jlimit (0.0f, 1.0f, lever);

    const Graphics::ScopedSaveState whole (g);
    g.addTransform (RectanglePlacement (RectanglePlacement::centred).getTransformToFit ({ 0, 0, width, height }, area));

    auto polygon = [] (std::initializer_list<Point<float>> points)
    {
        Path p; bool first = true;
        for (auto q : points) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; }
        p.closeSubPath();
        return p;
    };
    auto stroke = [] (Graphics& to, const Path& p, Colour c, float w, bool glow = true)
    {
        if (glow) { to.setColour ((c == colours::curve ? colours::glow : c).withAlpha (0.2f)); to.strokePath (p, PathStrokeType (w + 6.0f, PathStrokeType::curved, PathStrokeType::rounded)); }
        to.setColour (c); to.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
    };
    auto fill = [] (Graphics& to, const Path& p, Colour c) { to.setColour (c); to.fillPath (p); };

    constexpr float cx = 172.0f, top = 82.0f, bottom = ground - 2.0f;
    Path can;
    can.startNewSubPath (cx - 23, bottom); can.lineTo (cx - 23, top + 10); can.cubicTo (cx - 23, top, cx - 12, top, cx - 12, top - 7);
    can.lineTo (cx + 12, top - 7); can.cubicTo (cx + 12, top, cx + 23, top, cx + 23, top + 10); can.lineTo (cx + 23, bottom); can.closeSubPath();

    PumpDrawing own;
    auto& drawing = still != nullptr ? *still : own;
    if (drawing.back.isEmpty())
    {
        auto keep = [] (ducks::Drawing& d, const Path& p, Colour c, float w, bool glow = true)
        {
            if (glow) d.stroke (p, w + 6.0f, (c == colours::curve ? colours::glow : c).withAlpha (0.2f));
            d.stroke (p, w, c);
        };
        // --- Scheune
        auto& back = drawing.back;
        const auto barn = polygon ({ { 22, ground }, { 22, 58 }, { 46, 30 }, { 126, 8 }, { 206, 30 }, { 230, 58 }, { 230, ground } });
        back.fill (barn, colours::barDark.withAlpha (0.32f));
        for (float x = 40; x < 226; x += 18) back.rect (x - 0.5f, 62.0f, 1.0f, ground - 62.0f, colours::bar.withAlpha (0.45f));
        back.rect (22.0f, 57.5f, 208.0f, 1.0f, colours::bar.withAlpha (0.45f));
        keep (back, barn, colours::bar, 2.0f, false);
        Path window, frame; window.addEllipse (118, 21, 16, 16); frame.addEllipse (119, 22, 14, 14);
        back.fill (window, colours::screen); back.stroke (frame, 2.0f, colours::bar);
        back.rect (118.0f, 28.2f, 16.0f, 1.6f, colours::bar); back.rect (125.2f, 21.0f, 1.6f, 16.0f, colours::bar);
        back.rect (6.0f, ground - 0.75f, width - 12.0f, 1.5f, colours::axis);
        back.fill (can, colours::screen);

        // --- Milchkanne und Pumpe
        auto& front = drawing.front;
        keep (front, can, colours::curve, 2.4f);
        Path rim; rim.startNewSubPath (cx - 16, top - 8); rim.lineTo (cx + 16, top - 8); keep (front, rim, colours::curve, 4.0f);
        for (int i = 1; i < 4; ++i) front.rect (cx + 15.0f, bottom - (bottom - top) * (float) i / 4.0f - 0.8f, 7.0f, 1.6f, colours::axis);
        auto part = [&] (const Path& p, Colour c) { front.fill (p, c); keep (front, p, colours::curve, 2.4f); };
        part (polygon ({ { 112, ground }, { 112, 58 }, { 130, 58 }, { 130, ground } }), colours::barDark);
        part (polygon ({ { 107, 58 }, { 110, 44 }, { 132, 44 }, { 135, 58 } }), colours::bar);
        part (polygon ({ { 104, ground }, { 104, ground - 7 }, { 138, ground - 7 }, { 138, ground } }), colours::bar);
        Path spout; spout.startNewSubPath (131, 66); spout.lineTo (158, 66); spout.cubicTo (168, 66, 170, 68, 170, 71); keep (front, spout, colours::curve, 7.0f);
    }
    drawing.back.draw (g);

    // --- Milch
    const auto surface = bottom - (bottom - top) * volume;
    if (volume > 0.004f)
    {
        const Graphics::ScopedSaveState inside (g);
        g.reduceClipRegion (can);
        Path m; m.startNewSubPath (cx - 30, bottom + 2);
        for (float x = -30; x <= 30; x += 1) m.lineTo (cx + x, surface + (filling ? 1.6f * std::sin (x * 0.45f + time * 18.0f) : 0.0f));
        m.lineTo (cx + 30, bottom + 2); m.closeSubPath();
        fill (g, m, milk);
    }
    if (filling)
    {
        Path jet; jet.startNewSubPath (cx - 3, 69); jet.cubicTo (cx, 72, cx, 76, cx, jmax (77.0f, surface));
        stroke (g, jet, milk, 4.0f, false);
    }
    drawing.front.draw (g);

    // --- Schwengel unten = leise
    const auto angle = degreesToRadians (38.0f - 56.0f * lever);
    const Point<float> pivot (101, 50), rod (121, 32.0f + 8.0f * lever), end (101 - 58 * std::cos (angle), 50 + 58 * std::sin (angle));
    Path piston; piston.startNewSubPath (121, 44); piston.lineTo (rod); stroke (g, piston, colours::curve, 3.0f);
    Path arm; arm.startNewSubPath (rod); arm.lineTo (pivot); arm.lineTo (end); stroke (g, arm, colours::hot, 4.5f);
    g.setColour (colours::screen); g.fillEllipse (Rectangle<float> (8, 8).withCentre (pivot));
    g.setColour (colours::point); g.drawEllipse (Rectangle<float> (8, 8).withCentre (pivot), 2.0f);
    g.fillEllipse (Rectangle<float> (10, 10).withCentre (end));
}
}
