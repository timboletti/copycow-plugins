#pragma once
#include "Widgets.h"

/** MILK-SHAKE: the modulation section that folds out on the right. 8 modulators, each one a row on the display
    with its two knobs next to it, or all of them together in a table. */
class Drawer : public juce::Component
{
public:
    static constexpr int panelWidth = 424, gap = 6;
    static constexpr float top = 102.0f, pitch = 90.0f;                  // rows, in the drawer
    static float rowY (int m) { return top + pitch * (float) m; }

    explicit Drawer (FilterFarmProcessor&);
    void useLook (int look);
    void tick (bool dimmed);                       // 30 times per second while visible
    void showMapping (int mod) { screen.mapping = mod; screen.repaint(); }        // -1: nobody is choosing a target
    std::function<void (int)> onMap;               // MAP was clicked
    std::vector<Knob*> knobs;                      // rate, depth, rate, depth ...

    /** The drawer's display: rows, table, or a list to pick a shape, target or note value from. */
    class Screen : public juce::Component, public juce::TooltipClient
    {
    public:
        static constexpr float width = 230, height = 753, head = 28;
        static constexpr float curveL = 28, curveR = 160, curveMid = 35, curveAmp = 26, line = 66;      // inside a row; `line` is where ON, MAP, target and shape start
        static constexpr float gridL = 74, gridCol = (width - gridL - 3) / 8, gridRow = (height - head - 5) / (float) fs::kNumTargets, listRow = 36;

        explicit Screen (FilterFarmProcessor&);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void tick (bool dimmed);
        juce::String getTooltip() override { return mapping >= 0 ? juce::String() : hintAt (getMouseXYRelative().toFloat()); }
        juce::String hintAt (juce::Point<float>) const;
        static juce::Rectangle<float> clearBox (int m) { return { 67, head + pitch * (float) m + 69, 17, 18 }; }      // X next to MAP: clears only this one
        void show (bool asTable, int list = -1) { table = asTable; pick = list; repaint(); }      // list: 3 * modulator + Shapes, Targets or Times
        enum List { Shapes, Targets, Times };
        std::function<void (int)> onMap;
        int mapping = -1;
    private:
        void paintRows (juce::Graphics&, const milkshake::Settings&);
        void paintTable (juce::Graphics&, const milkshake::Settings&);
        void paintList (juce::Graphics&, const milkshake::Settings&);
        int  listCount() const { return pick % 3 == Targets ? fs::kNumTargets : pick % 3 == Times ? milkshake::kNumNotes : (int) milkshake::kNumShapes; }
        int  listItem (juce::Point<float> p) const { return p.y < 34 ? -1 : (int) ((p.y - 34) / listRow) * 2 + (p.x > width * 0.5f ? 1 : 0); }
        juce::RangedAudioParameter* param (int mod, const char* what) const { return proc.apvts.getParameter (FilterFarmProcessor::modId (mod, what)); }
        static void put (juce::RangedAudioParameter*, float plainValue);
        juce::RangedAudioParameter* cellParam (int mod, int target) const;

        static constexpr int points = 96;                          // of a curve, a bit more than three seconds
        FilterFarmProcessor& proc;
        std::array<std::array<float, points>, milkshake::kMods> trace {}, wave {};      // what arrives at the target, and the bare shape
        int blink = 0, tracePos = 0, pick = -1;
        bool table = false, dim = false;
        juce::RangedAudioParameter* dragged = nullptr;
        float dragStart = 0; bool moved = false;
    };

private:
    /** Rendered housing with everything printed on it, cached. */
    struct Housing : juce::Component
    {
        Housing (Drawer& d, int lookIndex) : owner (d), look (lookIndex) { setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
        Drawer& owner;
        const int look;
    };
    struct Leds : juce::Component
    {
        Leds() { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
        std::array<float, milkshake::kMods> level {};
    };

    FilterFarmProcessor& proc;
    Housing metal { *this, 0 }, wood { *this, 1 }, fur { *this, 2 };
    theme::LookSwitcher housings;
    Leds leds;
    Screen screen;
    std::vector<std::unique_ptr<Knob>> owned;
    PushButton random { "Milkshake Random", "RANDOM", "Mixes 2 to 5 fresh movements, mostly in time with the song." };
    PushButton clear { "Milkshake Clear", "CLEAR", "Clears all eight. The X next to MAP clears only that one." };
};
