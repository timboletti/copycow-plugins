#include "MapOverlay.h"

using namespace copycow;

MapOverlay::MapOverlay (MooseqProcessor& p, juce::Rectangle<int> d, juce::Rectangle<int> m) : processor (p), display (d), message (m)
{
    setTitle ("Map");
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setVisible (false);
}

void MapOverlay::show (int m, std::vector<Spot> s)
{
    modulator = m;
    spots = std::move (s);
    hovered = -1;
    setVisible (true);
    toFront (false);
    if (! message.isEmpty() && isShowing())
        grabKeyboardFocus();                // for Esc
    repaint();
}

int MapOverlay::spotAt (juce::Point<float> p) const
{
    for (size_t i = 0; i < spots.size(); ++i)
    {
        const auto& s = spots[i];
        if (s.isKnob ? s.area.getCentre().getDistanceFrom (p) <= s.area.getWidth() / 2 + s.reach : s.area.expanded (s.reach).contains (p))
            return (int) i;
    }
    return -1;
}

bool MapOverlay::hitTest (int x, int y) { return ! message.isEmpty() || spotAt (juce::Point<int> (x, y).toFloat()) >= 0; }

void MapOverlay::hover (int i)
{
    if (i == hovered)
        return;
    hovered = i;
    repaint();
}

void MapOverlay::mouseMove (const juce::MouseEvent& e) { hover (spotAt (e.position)); }

void MapOverlay::mouseDown (const juce::MouseEvent& e)
{
    const int i = spotAt (e.position);
    if (i >= 0)
    {
        processor.assign (modulator, spots[(size_t) i].target, e.mods.isShiftDown());
        repaint();
        if (e.mods.isShiftDown())
            return;                         // stays on for more targets
    }
    if (onDone)
        onDone();
}

bool MapOverlay::keyPressed (const juce::KeyPress& k)
{
    if (k != juce::KeyPress::escapeKey)
        return false;
    if (onDone)
        onDone();
    return true;
}

void MapOverlay::paint (juce::Graphics& g)
{
    const juce::Colour possible { 0xff2df5d0 }, assigned { 0xffffe45c }, pink { 0xffff6ba6 };
    const auto outline = [] (const Spot& s, float distance)
    {
        juce::Path p;
        if (s.isKnob) p.addEllipse (s.area.expanded (distance));
        else          p.addRoundedRectangle (s.area.expanded (distance), 3.0f);
        return p;
    };

    if (! message.isEmpty())
    {
        juce::Path shade;
        shade.setUsingNonZeroWinding (false);
        shade.addRectangle (getLocalBounds());
        shade.addRectangle (display);
        for (auto& s : spots)
            if (s.isKnob)
                shade.addPath (outline (s, 6));
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillPath (shade);
    }

    const auto now = processor.readMods();
    for (size_t i = 0; i < spots.size(); ++i)
    {
        const auto& s = spots[i];
        const bool taken = std::abs (milkshake::amount (now.slot[modulator], s.target)) >= 0.004f, over = (int) i == hovered;
        const auto colour = taken ? assigned : possible;
        const auto path = outline (s, ! s.isKnob ? 0.0f : message.isEmpty() ? 1.5f : 6.0f);
        if (over)
        {
            g.setColour (colour.withAlpha (0.2f));
            g.fillPath (path);
        }
        g.setColour (colour.withAlpha (0.3f));
        g.strokePath (path, juce::PathStrokeType (message.isEmpty() ? 5.0f : 8.0f));
        g.setColour (colour);
        g.strokePath (path, juce::PathStrokeType (over ? 4.0f : 2.5f));
    }

    if (message.isEmpty())
        return;
    g.setColour (juce::Colour (0xff33205f));
    g.fillRect (message);
    const float y = (float) message.getCentreY();
    const float x = ScreenText::draw (g, "MOD " + juce::String (modulator + 1), (float) message.getX() + 14, y, 20, assigned) + 16;
    ScreenText::draw (g, hovered >= 0 ? juce::String (targetNames[(size_t) spots[(size_t) hovered].target]) : juce::String ("CLICK WHAT IT SHOULD MOVE"), x, y, 20, juce::Colour (0xff7dffe6));
    ScreenText::draw (g, "SHIFT ADDS   ESC CANCELS", (float) message.getRight() - 14, y, 20, pink, ScreenText::right);
}
