#pragma once
#include "ui/Parts.h"
#include "updatelamp.h"

// What the display writes for a parameter, and what the panel calls it right now.
juce::String shownValue (const MooProcessor&, int pid);
juce::String shownLabel (const MooProcessor&, int pid);
bool hasNoEffect (const MooProcessor&, int pid);

class Knob final : public juce::Slider             // the body is part of the device picture; only pointer, lettering and glow are drawn
{
public:
    Knob (MooProcessor&, int pid, float radius, float labelOffset); void paint (juce::Graphics&) override; bool hitTest (int, int) override; void refresh();
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private:
    void menu(); MooProcessor& proc; const int pid; int target = -1; const float radius, labelOffset; float live = -1; juce::String label; bool dim = false, popup = false;
    juce::SliderParameterAttachment att;
};
class ModeSwitch final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ModeSwitch (MooProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void refresh();
private:
    MooProcessor& proc; int shown = -1;
};

class LedRow final : public juce::Component { public: explicit LedRow (MooProcessor& p) : proc (p) {} MooProcessor& proc; float level = 0; void paint (juce::Graphics&) override; };

class Display final : public juce::Component, public juce::TooltipClient
{
public:
    explicit Display (MooProcessor&); void paint (juce::Graphics&) override; void tick (double seconds); juce::String getTooltip() override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    std::function<void (int)> onStep; std::function<void()> onList; juce::Rectangle<int> nameArea() const; float output = 0;
private:
    struct Cutter { double at, step; float left, total, pace; bool pink; int last; float lane; }; struct Chip { float x, y, vx, vy, lane, size, bend, glow, age, life; bool pink; };
    std::vector<Cutter> cutters; std::vector<Chip> chips; float heard[moo::Engine::kBins] {}; float place = -1, shake = 0, reel = 0, drum = 0, heat = 0, often = 0; double now = 0, time = 0; juce::Image still[2]; float stillScale = 0; void harvest (juce::Graphics&); void machine (juce::Graphics&, float x, float y);
    int valueAt (juce::Point<float>) const; juce::Rectangle<float> cellFor (int pid) const; bool inWave (juce::Point<float>) const; void setTime (float x); float nameWidth() const;
    MooProcessor& proc; float bins[moo::Engine::kBins] {}; juce::Random rnd; bool dragging = false; juce::Image glass; juce::Label edit; int editing = -1;
};

class FootKey final : public juce::Component, public juce::SettableTooltipClient        // small button of the footer: part of the picture, only sign and touch are drawn
{
public:
    FootKey (int glyphIndex, const juce::String& title, const juce::String& tip) : glyph (glyphIndex) { setTitle (title); setTooltip (tip); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); if (onClick) onClick(); } void mouseUp (const juce::MouseEvent&) override { down = false; repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
    std::function<void()> onClick;
private:
    const int glyph; bool down = false;       // glyph -1: just a click area over the word
};
class ModSwitch final : public juce::Component, public juce::SettableTooltipClient      // lever down: MILK-SHAKE is open
{
public:
    explicit ModSwitch (MooProcessor& p) : proc (p) { setTitle ("MILK-SHAKE"); setTooltip ("Opens MILK-SHAKE: eight modulators that move the knobs for you"); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); } std::function<void()> onClick;
private:
    MooProcessor& proc;
};

class MapLayer final : public juce::Component       // while MAP is active: darkens the device and catches the click on a knob
{
public:
    struct Spot { int target; juce::Point<float> at; float ring, reach; };
    explicit MapLayer (MooProcessor& p) : proc (p) { setWantsKeyboardFocus (true); setTitle ("Map"); }
    void start (int m) { mod = m; over = -1; setVisible (m >= 0); if (m >= 0) { toFront (false); if (isShowing()) grabKeyboardFocus(); } repaint(); }
    void paint (juce::Graphics&) override; bool hitTest (int, int) override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    std::vector<Spot> spots; std::vector<Spot> rate, depth; std::function<void()> onDone; int mod = -1;
private:
    std::vector<Spot> all() const; int find (juce::Point<float>) const; MooProcessor& proc; int over = -1;
};

struct Badge final : juce::Component, juce::SettableTooltipClient { Badge() { setTitle ("Version"); setTooltip ("MOUH-SAIC " JucePlugin_VersionString); } };        // the name plate: hover shows the version
class MooEditor final : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener
{
public:
    static constexpr float kBase = 1120.0f / (float) kW;       // 100 % is as wide as it always was
    explicit MooEditor (MooProcessor&); ~MooEditor() override; void resized() override; void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff100f16)); }
    void toggleDrawer(); void changeSize (int direction); Shaker& drawerDisplay() { return shaker; } void map (int mod); MapLayer& layer() { return mapLayer; }
private:
    struct Body final : juce::Component { Body (int l, bool d) : look (l), drawer (d) { setInterceptsMouseClicks (false, false); setBufferedToImage (true); } void paint (juce::Graphics&) override; const int look; const bool drawer; };
    void timerCallback() override; void changeListenerCallback (juce::ChangeBroadcaster*) override { sync(); } void sync(); void step (int); void menu(); void save(); void showBodies(); void fitWindow();
    int fullHeight() const { return proc.drawerOpen ? kDrawerY + kDrawerH : kH; }
    void knob (int pid, float x, float y, float r, float labelY); Lamp& lamp (const juce::String&, float x, float y, float r, const juce::String& tip, std::function<void()>);
    theme::Look look; MooProcessor& proc; juce::Component content; Body cases[3] { { 1, false }, { 2, false }, { 3, false } }, drawers[3] { { 1, true }, { 2, true }, { 3, true } }; int shownLook = 1;
    Display display; LedRow leds; ModeSwitch mode; Badge badge; ModSwitch modSwitch; Shaker shaker; MapLayer mapLayer; std::vector<std::unique_ptr<FootKey>> feet;
    std::vector<std::unique_ptr<Knob>> knobs; std::vector<std::unique_ptr<Lamp>> lamps; std::vector<std::unique_ptr<ModKnob>> modKnobs; std::vector<std::unique_ptr<ModLed>> modLeds; std::vector<juce::Component*> drawerParts;
    Lamp *freeze = nullptr, *undo = nullptr, *styles[3] {}, *groups[kNumGroups] {}; juce::Image keep[2];
    std::unique_ptr<juce::ButtonParameterAttachment> freezeAtt; juce::TooltipWindow tips { this, 700 }; double last = 0; bool resizing = false;
    copycow::UpdateLamp updates;        // last, so that it goes first
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MooEditor)
};
