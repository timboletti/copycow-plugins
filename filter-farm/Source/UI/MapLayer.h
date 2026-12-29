#pragma once
#include "Drawer.h"

/** MAP of the MILK-SHAKE drawer: lies over the device while a target is being chosen, and takes all clicks.
    In the drawer it covers only RATE and DEPTH of all modulators, the rest stays usable. */
class MapLayer : public juce::Component
{
public:
    explicit MapLayer (FilterFarmProcessor& p) : proc (p) { setTitle ("Choose a target"); setWantsKeyboardFocus (true); setMouseClickGrabsKeyboardFocus (false); }

    std::array<Knob*, fs::kNumOwnTargets> ownKnobs {};
    std::vector<Knob*> drawerKnobs;                 // rate, depth, rate, depth ...
    std::function<void()> onEnd;
    int mod = -1;                                   // the modulator that gets a target, -1: not active

    void start (int m)
    {
        mod = m; over = -1;
        setVisible (m >= 0);
        if (m >= 0) { toFront (false); if (isShowing()) grabKeyboardFocus(); repaint(); }
    }
    /** Follows changes made elsewhere. */
    void tick()
    {
        if (mod < 0) return;
        const int now = assigned();
        if (now != shown) { shown = now; repaint(); }
    }
    bool hitTest (int x, int y) override { return x < theme::width || targetAt ({ (float) x, (float) y }) >= 0; }

    /** Centre and radius of a target's knob. */
    std::pair<juce::Point<float>, float> spot (int target) const
    {
        if (target < fs::kNumOwnTargets) { const auto* k = ownKnobs[(size_t) target]; return { k->middle(), k->radius }; }
        const int i = target - fs::kNumOwnTargets;                                      // rates of all modulators, then depths
        const auto* k = drawerKnobs[(size_t) (i % milkshake::kMods * 2 + i / milkshake::kMods)];
        return { k->middle() + k->getParentComponent()->getPosition().toFloat(), k->radius };
    }
    int targetAt (juce::Point<float> p) const
    {
        if (mod >= 0)
            for (int t = 0; t < fs::kNumTargets; ++t)
            {
                const auto [c, r] = spot (t);
                if (c.getDistanceFrom (p) <= r + (t < fs::kNumOwnTargets ? 9.0f : 3.0f)) return t;
            }
        return -1;
    }

    void paint (juce::Graphics& g) override
    {
        if (mod < 0) return;
        juce::Path dark;
        dark.setUsingNonZeroWinding (false);
        dark.addRectangle (0.0f, 0.0f, (float) theme::width, (float) theme::height);
        dark.addRectangle (theme::screenArea.toFloat());
        for (int t = 0; t < fs::kNumOwnTargets; ++t) { const auto [c, r] = spot (t); dark.addEllipse (juce::Rectangle<float> (2 * r + 12, 2 * r + 12).withCentre (c)); }
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillPath (dark);

        const int have = assigned();
        for (int t = 0; t < fs::kNumTargets; ++t)
        {
            const auto [c, r] = spot (t);
            const bool own = t < fs::kNumOwnTargets;
            const float size = 2 * r + (own ? 12.0f : 3.0f);                             // the drawer has less room
            const auto ring = juce::Rectangle<float> (size, size).withCentre (c);
            const auto colour = (have >> t) & 1 ? theme::yellow : theme::neonGlow;
            if (t == over) { g.setColour (colour.withAlpha (0.2f)); g.fillEllipse (ring); }
            g.setColour (colour.withAlpha (0.3f)); g.drawEllipse (ring, own ? 8.0f : 5.0f);
            g.setColour (colour);                  g.drawEllipse (ring, t == over ? 4.0f : 2.5f);
        }

        auto line = theme::screenArea.toFloat().removeFromBottom (30.0f);
        g.setColour (theme::barDark); g.fillRect (line);
        line = line.reduced (14, 0);
        g.setFont (theme::lcd (20));
        g.setColour (theme::yellow);   g.drawText ("MOD " + juce::String (mod + 1), line, juce::Justification::centredLeft, false);
        g.setColour (theme::neon);     g.drawText (over >= 0 ? juce::String (fs::kTargetNames[over]) : juce::String ("CLICK THE KNOB IT SHOULD MOVE"), line.withTrimmedLeft (62), juce::Justification::centredLeft, false);
        g.setColour (theme::pinkText); g.drawText ("SHIFT ADDS   ESC CANCELS", line, juce::Justification::centredRight, false);
    }
    void mouseMove (const juce::MouseEvent& e) override { hover (targetAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override   { hover (-1); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int t = targetAt (e.position);
        const bool add = e.mods.isShiftDown();
        if (t >= 0) proc.assignTarget (mod, t, add);
        if (t < 0 || ! add) { if (onEnd) onEnd(); }
        else repaint();
    }

private:
    int assigned() const
    {
        const auto s = proc.modulation().slot[mod];
        int bits = 0;
        for (int t = 0; t < fs::kNumTargets; ++t) if (std::abs (milkshake::amount (s, t)) > 0.004f) bits |= 1 << t;
        return bits;
    }
    void hover (int t)
    {
        if (t == over) return;
        over = t;
        setMouseCursor (t >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
    FilterFarmProcessor& proc;
    int over = -1, shown = 0;
};
