#pragma once
#include "ui/Screen.h"
#include "ui/Milkshake.h"
#include "hood.h"
#include "updatelamp.h"

class ZapEditor final : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener
{
public:
    static constexpr int W = panel::W, H = panel::H;
    explicit ZapEditor (ZapProcessor&);
    ~ZapEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff181510)); }
    bool keyPressed (const juce::KeyPress&) override; // only while the preset list is open
    void showBrowser (bool s) { screen->showBrowser (s); }
    void openDrawer (bool);
    void stepSize (int direction); // 0: back to 90 %
    Milkshake& drawer() { return *milkshake; }
    copycow::Hood hood; copycow::ArrowKeys arrows; // the circuit under the badge; arrow keys for the chosen control
private:
    struct Backdrop : juce::Component { theme::Fade fade; Backdrop() { setInterceptsMouseClicks (false, false); setBufferedToImage (true); } void paint (juce::Graphics&) override; };
    struct Legends : juce::Component { Legends() { setInterceptsMouseClicks (false, false); setBufferedToImage (true); } void paint (juce::Graphics&) override; };
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { screen->sync(); }
    int contentWidth() const { return W + (proc.drawerOpen ? milk::Gap + milk::W : 0); }
    void resizeTo (float scale);
    void showCasing(); void requestChanged();
    void askSave();
    void askText (juce::String title, juce::String start, std::function<void (juce::String)>);
    template <class F> void forCells (F f) { for (auto& c : cells) f (*c); for (auto& c : screen->fields) f (*c); }

    theme::Look look; ZapProcessor& proc; UiContext ctx;
    juce::Component content; Backdrop backdrop; Legends legends;
    std::unique_ptr<Screen> screen; std::vector<std::unique_ptr<ParamCell>> cells;
    std::unique_ptr<RedButton> hit[2], bRoll[3], bKeep[4], bRandom, bSave; std::unique_ptr<Led> lamp[2][6]; std::unique_ptr<AmountKnob> amount; std::unique_ptr<SoundPicker> sound;
    std::unique_ptr<Milkshake> milkshake; std::unique_ptr<ModArcs> arcs; theme::Fade fade; std::unique_ptr<ModLever> modLever; std::unique_ptr<FootButton> bSize[2], bLook[3]; FootWord sizeWord; struct BadgeTip : juce::Component, juce::SettableTooltipClient {} badgeTip; float closedScale = 0, autoScale = 0;
    float glow[2] {}; std::unique_ptr<MapLayer> map; public: void setMapping (int mod); private:
    juce::TooltipWindow tips { this, 700 };
public:
    copycow::UpdateLamp updates; // stays the last member
private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZapEditor)
};
