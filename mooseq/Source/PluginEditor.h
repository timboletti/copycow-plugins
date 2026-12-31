#pragma once
#include "DeviceParts.h"
#include "MapOverlay.h"
#include "MilkshakeDrawer.h"
#include "LadderScreen.h"
#include "hood.h"
#include "updatelamp.h"

/** The COPYCOW device at 100 %: housing and lettering are one rendered picture per look
    (see design/), the moving parts sit on top. */
/** The MOD switch lies on its side. Lever to the right: the drawer is open. */
class ModSwitch final : public juce::Button
{
public:
    ModSwitch();
    void showLook (int);
    void paintButton (juce::Graphics&, bool, bool) override;

private:
    juce::Image down;
};

class DevicePanel final : public juce::Component
{
public:
    static constexpr int width = 960, height = 926, numLooks = 3;

    explicit DevicePanel (MooseqProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh (bool jump);
    void showLook (int);                // 1..numLooks
    int currentLook() const             { return look; }

    std::array<HotSpot, numLooks> looks { HotSpot { "Metal" }, HotSpot { "Wood" }, HotSpot { "Cowhide" } };
    HotSpot smaller { "Smaller" }, larger { "Larger" }, normal { "Size 90 %" };
    ModSwitch mod;
    LadderScreen screen;
    HotSpot badge { "MOOSEQ " JucePlugin_VersionString };

private:
    static juce::Image picture (int look);

    MooseqProcessor& processor;
    juce::Image housing;
    int look = 1;

    DeviceKnob arp, rate, climb, length, gate, swing, wild, marbles, memory, drunk, stoned, spaced, style;
    DeviceButton skip, keep, random;
    std::array<DeviceLed, 3> moodLeds;

    using State = juce::AudioProcessorValueTreeState;
    std::array<std::unique_ptr<State::SliderAttachment>, 11> knobAttachments;
    std::array<std::unique_ptr<State::ButtonAttachment>, 2> switchAttachments;
    bool ready = false;                     // from here on knobs tell the display what they do
};

class MooseqEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MooseqEditor (MooseqProcessor&);
    ~MooseqEditor() override                    { tooltips.setLookAndFeel (nullptr); }
    void paint (juce::Graphics& g) override     { g.fillAll (juce::Colours::black); }
    void resized() override                     {}

    static constexpr int gap = 6;           // between the device and its drawer
    DevicePanel panel;
    MilkshakeDrawer drawer;
    MapOverlay deviceMap, drawerMap;

    /** MAP for a modulator; -1 ends it. */
    void startMapping (int modulator);
    int mappedModulator() const             { return mapping; }

private:
    void timerCallback() override;
    void chooseLook (int);
    void chooseSize (int percent);
    void openDrawer (bool);
    void applySaved (bool jump);

    /** Hints in the colours of the display. */
    struct TipLook final : juce::LookAndFeel_V4
    {
        static juce::TextLayout layout (const juce::String&, float width);
        juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
        void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    };

    MooseqProcessor& processor;
    ScreenText::Keep face;
    TipLook tipLook;
    juce::TooltipWindow tooltips { this, 700 };
    int size = 100, sizeWhenClosed = 0;     // 0: opening the drawer didn't have to shrink the window
    int mapping = -1;
    uint32_t seenLoads = 0;
    copycow::ArrowKeys arrows;
public:
    copycow::ArrowKeys& arrowKeys()         { return arrows; }
    copycow::Hood hood;                     // under the badge
private:
    copycow::UpdateLamp updates;            // last, so that it goes first

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MooseqEditor)
};
