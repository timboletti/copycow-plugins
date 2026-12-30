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
        mod = m; over = -1; overClear = false;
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
            const bool mine = (have >> t) & 1;                                           // white: this one is being moved already
            const auto colour = mine ? juce::Colours::white : theme::neonGlow;
            if (mine || t == over) { g.setColour (colour.withAlpha (mine ? 0.3f : 0.2f)); g.fillEllipse (ring); }
            g.setColour (colour.withAlpha (mine ? 0.5f : 0.2f));                 g.drawEllipse (ring, (mine ? 11.0f : 6.0f) * (own ? 1.0f : 0.6f));
            g.setColour (colour.withAlpha (mine || t == over ? 1.0f : 0.75f));   g.drawEllipse (ring, mine ? (own ? 4.5f : 3.5f) : t == over ? 4.0f : 2.0f);
        }

        auto line = theme::screenArea.toFloat().removeFromBottom (30.0f);
        g.setColour (theme::barDark); g.fillRect (line);
        line = line.reduced (14, 0);
        g.setFont (theme::lcd (20));
        juce::String moved; int count = 0;
        for (int t = 0; t < fs::kNumTargets; ++t) if (((have >> t) & 1) != 0 && ++count <= 3) moved << (moved.isEmpty() ? "MOVES " : ", ") << fs::kTargetNames[t];
        if (count > 3) moved << " +" << (count - 3);
        const bool taken = over >= 0 && ((have >> over) & 1) != 0;
        g.setColour (juce::Colours::white); g.drawText ("MOD " + juce::String (mod + 1), line, juce::Justification::centredLeft, false);
        g.setColour (taken || (over < 0 && count > 0) ? juce::Colours::white : theme::neon);
        g.drawText (over >= 0 ? juce::String (fs::kTargetNames[over]) + (taken ? ", CLICK TO LET GO" : "") : count > 0 ? moved : juce::String ("CLICK THE KNOB IT SHOULD MOVE"), line.withTrimmedLeft (62), juce::Justification::centredLeft, false);
        if (count > 0)
        {
            const auto c = clearArea();
            g.setColour (overClear ? juce::Colours::white : theme::pinkText); g.fillRoundedRectangle (c, 4);
            g.setColour (theme::screen); g.drawText ("CLEAR", c, juce::Justification::centred, false);
            line.removeFromRight (c.getWidth() + 14);
        }
        g.setColour (theme::pinkText); g.drawText ("SHIFT ADDS   ESC CANCELS", line, juce::Justification::centredRight, false);
    }
    void mouseMove (const juce::MouseEvent& e) override { const bool c = onClear (e.position); if (c != overClear) { overClear = c; repaint(); } hover (c ? -1 : targetAt (e.position), c); }
    void mouseExit (const juce::MouseEvent&) override   { hover (-1); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (onClear (e.position)) { overClear = false; proc.clearMod (mod); repaint(); return; }
        const int t = targetAt (e.position);
        const bool add = e.mods.isShiftDown();
        if (t >= 0 && ((assigned() >> t) & 1) != 0) { proc.releaseTarget (mod, t); repaint(); return; }      // clicked again: let go, and stay here
        if (t >= 0) proc.assignTarget (mod, t, add);
        if (t < 0 || ! add) { if (onEnd) onEnd(); }
        else repaint();
    }

    /** CLEAR at the end of the line, only while there is something to clear. */
    static juce::Rectangle<float> clearArea() { return theme::screenArea.toFloat().removeFromBottom (30.0f).removeFromRight (76.0f).reduced (6, 5); }
private:
    bool onClear (juce::Point<float> p) const { return mod >= 0 && clearArea().expanded (4).contains (p) && assigned() != 0; }
    int assigned() const
    {
        const auto s = proc.modulation().slot[mod];
        int bits = 0;
        for (int t = 0; t < fs::kNumTargets; ++t) if (std::abs (milkshake::amount (s, t)) > 0.004f) bits |= 1 << t;
        return bits;
    }
    void hover (int t, bool hand = false)
    {
        if (hand) setMouseCursor (juce::MouseCursor::PointingHandCursor);
        if (t == over) { if (! hand && t < 0) setMouseCursor (juce::MouseCursor::NormalCursor); return; }
        over = t;
        setMouseCursor (t >= 0 || hand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
    FilterFarmProcessor& proc;
    int over = -1, shown = 0; bool overClear = false;
};
