#pragma once
#include "StepGrid.h"
#include "Drawer.h"
#include "PresetBrowser.h"
#include "MapLayer.h"
#include "updatelamp.h"
#include "hood.h"

class FilterFarmEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FilterFarmEditor (FilterFarmProcessor&);
    ~FilterFarmEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    /** Rendered housing plus everything printed on it, cached. One for each look. */
    struct Housing : juce::Component
    {
        Housing (FilterFarmEditor& e, int lookIndex) : owner (e), look (lookIndex) { setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics& g) override { owner.paintHousing (g, look); }
        FilterFarmEditor& owner;
        const int look;
    };
    /** Display background: raster, meters and status line. */
    struct Screen : juce::Component
    {
        explicit Screen (FilterFarmEditor& e) : owner (e) { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics& g) override { owner.paintScreen (g); }
        FilterFarmEditor& owner;
    };
    /** Scanlines over the display, and the dimming when the effect is off. */
    struct Glass : juce::Component
    {
        Glass() { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics& g) override
        {
            g.setColour (juce::Colours::black.withAlpha (0.24f));
            for (int y = 2; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
            if (dimmed) g.fillAll (theme::screen.withAlpha (0.65f));
        }
        bool dimmed = false;
    };
    /** Small display above the step knobs: which step they belong to. */
    struct MiniScreen : juce::Component
    {
        MiniScreen() { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics& g) override
        {
            g.fillAll (theme::screen);
            g.setFont (theme::lcd (22.0f));
            const auto r = getLocalBounds().withTrimmedLeft (32);
            g.setColour (theme::yellow);   g.drawText (number, r, juce::Justification::centredLeft, false);
            g.setColour (theme::neon);     g.drawText (pattern, r.withTrimmedLeft (26), juce::Justification::centredLeft, false);
        }
        juce::String number, pattern;
    };

    void timerCallback() override;
    void layout();
    void paintHousing (juce::Graphics&, int look);
    void updateLook();
    void paintScreen (juce::Graphics&);
    void updateStepKnobs();
    void updatePresetBox();
    void updateEnablement();
    void updateStatus();
    void editStep (std::function<void (fs::Step&)>);
    void savePreset();
    void loadPreset (int index);
    void setMorph (float percent);
    void typeValue (Knob&);
    void updateModulation();
    int  deviceWidth() const { return theme::width + (drawer.isVisible() ? Drawer::gap + Drawer::panelWidth : 0); }
    void applySize (float scale);           // resizes the window; the whole interface scales with it
    void stepSize (int direction);
    void openDrawer (bool open);
    void startMapping (int mod);             // -1: stop
    static float largestScale (bool open);

    FilterFarmProcessor& proc;
    FilterFarmLook look;
    juce::Component content;
    Housing metal { *this, 0 }, wood { *this, 1 }, fur { *this, 2 };
    theme::LookSwitcher housings;
    /** The metal plaque. Pointing at it uncovers the board below, with name and version. */
    struct Plaque : juce::Component { Plaque() { setTitle ("FILTER-FARM " JucePlugin_VersionString); } } plaque;
    Screen screen { *this };
    Glass glass;
    MiniScreen mini;
    Glass miniGlass;
    juce::TooltipWindow tooltips { this, 700 };

    Drawer drawer;
    // ---- footer: SIZE, LOOKS, MOD. None of them is a host parameter.
    MiniButton smaller { "Smaller", "Makes the window smaller.", 3, 17 }, bigger { "Bigger", "Makes the window bigger.", 4, 17 };
    struct Word : juce::Button { Word() : juce::Button ("Normal size") {} void paintButton (juce::Graphics&, bool, bool) override {} } normalSize;
    std::array<MiniButton, theme::numLooks> lookButtons { MiniButton { "Look 1", "Painted metal.", 0, 15.0f }, MiniButton { "Look 2", "Barn wood.", 1, 15.0f }, MiniButton { "Look 3", "Cowhide with leather.", 2, 15.0f } };
    DrawerLever modButton;
    float scaleBeforeOpen = 0.0f, scaleWhenOpened = 0.0f;
    juce::String messageName, message; int messageTicks = 0;
    void say (const juce::String& name, const juce::String& value) { messageName = name; message = value; messageTicks = 45; }

    // ---- display, first line
    juce::TextButton prev { "<" }, next { ">" }, save { "SAVE" }, open { "OPEN" };
    TurnButton undo { false, "Undo: takes back the last change you made, a preset or RANDOMIZE too." }, redo { true, "Redo: brings back what you just took back." };
    juce::TextButton toA { "HEAR A" }, toB { "HEAR B" };
    QualityField quality;
    PresetField presetBox { "Preset", "Opens the preset list." };
    PresetBrowser browser;
    MapLayer mapLayer { proc };
    // ---- display, second line
    Field stepLength { "Step", "How long one step lasts, from 8 bars to 1/64. T is a triplet, D is dotted. Works only with HOST SYNC up." };
    Field direction { "Direction", "The order of the steps. Ping Pong runs there and back, Drunk staggers a step ahead or back." };
    Field startFrom { "Start", "Song Position stays locked to the bars. Step 1 On Play starts at step 1 and lets odd lengths keep shifting." };
    Field transition { "Transition", "How the filter moves to the next step. Instant jumps, Smooth rounds the edge, Glide slides as long as GLIDE TIME says." };
    Field restMode { "Off Steps", "Steps that are off: Dry lets the untouched sound through, Silence cuts it, Hold keeps the last filter setting." };
    Field character { "Character", "Clean is clear, Warm is round, Acid is sharp and squelchy, Grit is rough and overdriven. HQ makes them differ more." };
    StepGrid grid;
    // ---- display, last line
    juce::TextButton editA { "EDIT A" }, editB { "EDIT B" }, copyAB { "COPY > B" }, swapAB { "SWAP" }, seedLock { "LOCK" };
    Field rndStyle { "Randomize" };
    juce::Label seedBox, followBox, valueEntry;

    // ---- mini display
    juce::TextButton stepBack { "<" }, stepOn { ">" }, stepMute { "ON" };
    Field stepType { "Type", "Lowpass keeps the lows, Highpass the highs, Bandpass the middle. Notch cuts a hole, Ladder is a fat lowpass." };

    // ---- plate, row 1
    PushButton run { "Run", "RUN", "Starts and stops the steps. With HOST SYNC up they move only while the song plays." };
    PushButton reset { "Reset", "RESET", "Jumps back to step 1 right now." };
    LeverSwitch hostSync { "Host Sync", "FREE", "Up is HOST SYNC, locked to the song. Down is FREE, it runs on its own at the speed of RATE.", "HOST SYNC" };
    Knob freeRate { "Free Rate", "RATE", "Speed in steps per second, slow on the left, fast on the right." }, stepRate { "Step", "RATE", "How long one step lasts: long on the left, short on the right." };
    Knob swing { "Swing", "SWING", "Delays every second step for a shuffled groove. All the way left is straight." }, length { "Length", "LENGTH", "How many steps the pattern has before it starts again." };
    Knob glide { "Glide Time", "GLIDE TIME", "How long the filter slides into a step. Does nothing while TRANSITION is Instant." };
    Knob release { "Gate Release", "RELEASE", "How softly a step ends: short cuts it off, long lets it fade. Does nothing while OFF STEPS is Hold." };
    Knob stCut { "Step Cutoff", "CUTOFF", "How bright this step is. Dark on the left with Lowpass and Ladder." }, stRes { "Step Resonance", "RESONANCE", "Whistle at the cutoff of this step: soft on the left, sharp on the right." };
    Knob stDrv { "Step Drive", "DRIVE", "How dirty this step is. 0 is off." }, stProb { "Step Probability", "PROBABILITY", "How often this step plays. At 50 % it is left out about every second time." };
    Knob stGate { "Step Gate", "GATE", "How much of the step you hear the filter. Short gates chop." };
    // ---- plate, row 2
    PushButton rndGo { "Randomize", "RANDOMIZE", "Grows a new pattern in the style shown on the display. AMOUNT sets how much changes." };
    Knob rndAmount { "Random Amount", "AMOUNT", "For RANDOMIZE: full right is a completely new pattern, lower only varies yours." };
    PushButton skipMuted { "Skip Muted", "SKIP MUTED", "Lit: steps that are off are jumped over, so the pattern gets shorter and odd." };
    Knob morph { "Morph", "MORPH", "Blends from pattern A on the left to pattern B on the right." };
    Knob cutOff { "Cutoff All", "CUTOFF", "Makes all steps darker or brighter at once. In the middle nothing changes." }, resOff { "Resonance All", "RESONANCE", "Adds or takes whistle on all steps at once. In the middle nothing changes." }, drvOff { "Drive All", "DRIVE", "Makes all steps dirtier or cleaner at once. In the middle nothing changes." };
    Knob input { "Input", "INPUT", "Level going into the filter. More input also means more dirt with DRIVE." }, output { "Output", "OUTPUT", "Level coming out at the end." };
    Knob mix { "Mix", "MIX", "From the untouched sound on the left to the filtered sound on the right." };
    LeverSwitch safety { "Safety", "SAFETY", "Up: softly catches peaks above 0 dB. The lamp flashes when it does." };
    SafetyLamp safetyLamp;
    LevelScreen levels;
    PushButton on { "On", "ON", "Lit: the effect works. Off: you hear the untouched sound." };

    struct Print { juce::String text; float x, y, size, width; };
    std::vector<Print> prints;              // labels on the plate
    std::array<Knob*, fs::kNumOwnTargets> targetKnobs {};
    std::vector<Knob*> knobs;
    std::vector<PushButton*> pushButtons;
    std::vector<LeverSwitch*> levers;
    std::vector<std::unique_ptr<ButtonLink>> links;

    std::unique_ptr<juce::FileChooser> chooser;
    Knob* typing = nullptr;
    juce::Rectangle<int> statusArea;
    juce::String statusName, statusValue, shownPreset { "?" };
    fs::Step shownStep;
    int shownIndex = -1, shownPattern = -1, presetCount = -1;

public:
    copycow::ArrowKeys arrows;              // arrow up and down for the knob clicked last
    copycow::Hood hood;                     // the board under the plaque
    copycow::UpdateLamp updates;            // red lamp next to the plaque. Has to stay the last member

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FilterFarmEditor)
};
