#pragma once
#include "ui/Screen.h"
#include "ui/Milkshake.h"
#include "updatelamp.h"

class ZapEditor final : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener
{
public:
    static constexpr int W = panel::W, H = panel::H;
    explicit ZapEditor (ZapProcessor&);
    ~ZapEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff181510)); }
    void showBrowser (bool s) { screen->showBrowser (s); }
    void setExtChannel (int); // which channel the lower plate shows
    void toggleChannel (int); // its small red button: in or out, one channel always stays
    void choose (int channel); // a channel was touched: with the CHANNEL switch on 1 or 2, the switch follows
    void setLockMode (bool);
    void openDrawer (bool);
    void stepSize (int direction); // 0: back to 90 %
    Milkshake& drawer() { return *milkshake; }
private:
    struct Backdrop : juce::Component { theme::Fade fade; Backdrop() { setInterceptsMouseClicks (false, false); setBufferedToImage (true); } void paint (juce::Graphics&) override; };
    struct Legends : juce::Component { Legends() { setInterceptsMouseClicks (false, false); setBufferedToImage (true); } void paint (juce::Graphics&) override; };
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { screen->sync(); }
    int contentHeight() const { return H + (proc.drawerOpen ? milk::Gap + milk::H : 0); }
    void resizeTo (float scale);
    void showCasing();
    void askSave();
    void askText (juce::String title, juce::String start, std::function<void (juce::String)>);
    template <class F> void forCells (F f) { for (auto& c : cells) f (*c); for (auto& c : screen->fields) f (*c); }

    theme::Look look; ZapProcessor& proc; UiContext ctx;
    juce::Component content; Backdrop backdrop; Legends legends; juce::Component extPage[2];
    std::unique_ptr<Screen> screen; std::vector<std::unique_ptr<ParamCell>> cells;
    std::unique_ptr<RedButton> hit[2], sel[2], bRoll[3], bRandom, bUndo, bSave; std::unique_ptr<Led> meter[2][8]; std::unique_ptr<ChannelTag> tag[2];
    std::unique_ptr<Milkshake> milkshake; std::unique_ptr<ModArcs> arcs; theme::Fade fade; std::unique_ptr<ModLever> modLever; std::unique_ptr<FootButton> bSize[2], bLook[3]; FootWord sizeWord; struct BadgeTip : juce::Component, juce::SettableTooltipClient {} badgeTip; float closedScale = 0, autoScale = 0;
    float level[2] {}, glow[2] {}; int extChannel = 0; std::unique_ptr<MapLayer> map; public: void setMapping (int mod); private:
    juce::TooltipWindow tips { this, 600 };
    copycow::UpdateLamp updates; // stays the last member
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZapEditor)
};
