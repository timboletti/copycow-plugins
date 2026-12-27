#pragma once
#include "Widgets.h"
#include "../PresetManager.h"

/** Preset list on the display: categories on the left, names on the right. A click loads; the list stays open for comparing. */
class PresetBrowser : public juce::Component
{
public:
    PresetBrowser() { setTitle ("Preset list"); setWantsKeyboardFocus (true); setOpaque (true); }
    std::function<void (int)> onPick;

    void show (const std::vector<PresetManager::Entry>& entries, int currentIndex)
    {
        groups.clear();
        for (int i = 0; i < (int) entries.size(); ++i)
        {
            const auto& e = entries[(size_t) i];
            if (groups.empty() || groups.back().name != e.category) groups.push_back ({ e.category, {} });
            groups.back().items.push_back ({ e.name, i });
        }
        group = juce::jlimit (0, juce::jmax (0, (int) groups.size() - 1), group);
        current = -1; setCurrent (currentIndex);
        repaint();
    }
    void setCurrent (int index)
    {
        if (index == current) return;
        current = index;
        for (int k = 0; k < (int) groups.size(); ++k)
            for (int n = 0; n < (int) groups[(size_t) k].items.size(); ++n)
                if (groups[(size_t) k].items[(size_t) n].index == index) { group = k; page = n / perPage; }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (theme::screen);
        g.setFont (theme::lcd (20.0f));
        g.setColour (theme::barDark.withAlpha (0.45f)); g.fillRect (0, 0, leftW, getHeight());
        for (int k = 0; k < (int) groups.size(); ++k)
        {
            const auto r = groupArea (k);
            if (k == group) { g.setColour (theme::bar); g.fillRect (r); }
            else if (overGroup == k) { g.setColour (theme::barDark); g.fillRect (r); }
            g.setColour (k == group ? juce::Colours::white : theme::pinkText);
            g.drawText (groups[(size_t) k].name.toUpperCase(), r.withTrimmedLeft (8), juce::Justification::centredLeft, false);
            g.setColour (theme::neon.withAlpha (k == group ? 1.0f : 0.55f));
            g.drawText (juce::String (groups[(size_t) k].items.size()), r.withTrimmedRight (8), juce::Justification::centredRight, false);
        }
        g.setColour (theme::pinkText); g.drawText ("CLOSE", closeArea(), juce::Justification::centredRight, false);
        if (groups.empty()) return;
        const auto& items = groups[(size_t) group].items;
        g.setColour (theme::yellow); g.drawText (groups[(size_t) group].name.toUpperCase(), leftW + 14, 0, 300, headH, juce::Justification::centredLeft, false);
        if (pages() > 1) { g.setColour (theme::neon); g.drawText ("< PAGE " + juce::String (page + 1) + "/" + juce::String (pages()) + " >", pageArea(), juce::Justification::centred, false); }
        for (int n = page * perPage; n < juce::jmin ((int) items.size(), (page + 1) * perPage); ++n)
        {
            const auto r = itemArea (n % perPage);
            const bool now = items[(size_t) n].index == current;
            if (now) { g.setColour (theme::pink.withAlpha (0.6f)); g.fillRect (r); }
            else if (overItem == n) { g.setColour (theme::barDark); g.fillRect (r); }
            g.setColour (now ? juce::Colours::white : theme::neon);
            g.drawText (items[(size_t) n].name, r.withTrimmedLeft (8), juce::Justification::centredLeft, true);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override { const int a = groupAt (e.getPosition()), b = itemAt (e.getPosition()); if (a != overGroup || b != overItem) { overGroup = a; overItem = b; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { overGroup = overItem = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition();
        if (closeArea().contains (p)) { setVisible (false); return; }
        if (const int k = groupAt (p); k >= 0) { group = k; page = 0; repaint(); return; }
        if (pages() > 1 && pageArea().contains (p)) { turn (p.x < pageArea().getCentreX() ? -1 : 1); return; }
        if (const int n = itemAt (p); n >= 0 && onPick) onPick (groups[(size_t) group].items[(size_t) n].index);
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (std::abs (w.deltaY) > 0.02f) turn (w.deltaY > 0 ? -1 : 1); }
    bool keyPressed (const juce::KeyPress& k) override { if (k != juce::KeyPress::escapeKey) return false; setVisible (false); return true; }

    juce::Rectangle<int> groupArea (int k) const { return { 4, 3 + k * 21, leftW - 8, 21 }; }
    juce::Rectangle<int> itemArea (int n) const  { const int w = (getWidth() - leftW - 20) / columns; return { leftW + 8 + (n / rows) * w, headH + (n % rows) * 27, w - 6, 25 }; }

private:
    struct Item { juce::String name; int index; };
    struct Group { juce::String name; std::vector<Item> items; };
    static constexpr int leftW = 190, headH = 32, rows = 9, columns = 4, perPage = rows * columns;
    juce::Rectangle<int> closeArea() const { return { getWidth() - 80, 0, 70, headH }; }
    juce::Rectangle<int> pageArea() const  { return { getWidth() - 260, 0, 150, headH }; }
    int pages() const { return groups.empty() ? 1 : juce::jmax (1, ((int) groups[(size_t) group].items.size() + perPage - 1) / perPage); }
    void turn (int d) { page = juce::jlimit (0, pages() - 1, page + d); repaint(); }
    int groupAt (juce::Point<int> p) const { for (int k = 0; k < (int) groups.size(); ++k) if (groupArea (k).contains (p)) return k; return -1; }
    int itemAt (juce::Point<int> p) const
    {
        if (groups.empty()) return -1;
        for (int n = 0; n < perPage; ++n) if (itemArea (n).contains (p)) { const int i = page * perPage + n; return i < (int) groups[(size_t) group].items.size() ? i : -1; }
        return -1;
    }
    std::vector<Group> groups;
    int group = 0, page = 0, current = -1, overGroup = -1, overItem = -1;
};
