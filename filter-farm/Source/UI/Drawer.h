#pragma once
#include "Widgets.h"

/** MILKSHAKE: the fold-out modulation section below the device. 8 modulators, shown as columns or as a table. */
class Drawer : public juce::Component
{
public:
    static constexpr int height = 376;

    explicit Drawer (FilterFarmProcessor&);
    void useLook (int look);
    void tick (bool dimmed);                       // 30 times per second while visible
    void showMapping (int mod) { screen.mapping = mod; screen.repaint(); }        // -1: nobody is choosing a target
    std::function<void (int)> onMap;               // MAP was clicked
    std::vector<Knob*> knobs;                      // for the value readout on the main display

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
    /** The drawer's display: columns, table, or a list to pick a shape or target from. */
    class Screen : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Screen (FilterFarmProcessor&);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void tick (bool dimmed);
        juce::String getTooltip() override { return hintAt (getMouseXYRelative()); }
        juce::String hintAt (juce::Point<int>) const;
        void showTable (bool b) { table = b; pick = -1; repaint(); }
        std::function<void (int)> onMap;
        int mapping = -1;
    private:
        void paintColumns (juce::Graphics&, const milkshake::Settings&);
        void paintTable (juce::Graphics&, const milkshake::Settings&);
        void paintPicker (juce::Graphics&, const milkshake::Settings&);
        juce::RangedAudioParameter* param (int mod, const char* what) const { return proc.apvts.getParameter (FilterFarmProcessor::modId (mod, what)); }
        static void put (juce::RangedAudioParameter*, float plainValue);
        juce::RangedAudioParameter* cellParam (int mod, int target) const;

        FilterFarmProcessor& proc;
        std::array<std::array<float, 64>, milkshake::kMods> trace {};
        milkshake::Engine idle;                    // draws the curve of modulators that are on but have no depth yet
        int idleStep = -1;
        int blink = 0, tracePos = 0, pick = -1;               // pick: 2 * modulator + (0 shape, 1 target)
        bool table = false, dim = false;
        juce::RangedAudioParameter* dragged = nullptr;
        float dragStart = 0; bool moved = false;
    };

    FilterFarmProcessor& proc;
    Housing metal { *this, 0 }, wood { *this, 1 }, fur { *this, 2 };
    theme::LookSwitcher housings;
    Leds leds;
    Screen screen;
    std::vector<std::unique_ptr<Knob>> owned;
    PushButton random { "Milkshake Random", "RANDOM", "Mixes 2 to 5 fresh movements, mostly in time with the song." };
    PushButton clear { "Milkshake Clear", "CLEAR", "Stops all movement. Shapes, speeds and targets stay for later." };
};
