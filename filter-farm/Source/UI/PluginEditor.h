#pragma once
#include "StepGrid.h"
#include "Drawer.h"
#include "PresetBrowser.h"
#include "MapLayer.h"
#include "updatelamp.h"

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
    /** The 16 red LEDs: brightness follows the steps. */
    struct Leds : juce::Component
    {
        Leds() { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
        void update (int activeStep, bool running, bool plays);
        std::array<float, 16> level {};
        int look = 0;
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
            g.setColour (theme::pinkText); g.drawText ("STEP", r, juce::Justification::centredLeft, false);
            g.setColour (theme::yellow);   g.drawText (number, r.withTrimmedLeft (44), juce::Justification::centredLeft, false);
            g.setColour (theme::neon);     g.drawText (pattern, r.withTrimmedLeft (70), juce::Justification::centredLeft, false);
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
    int  deviceHeight() const { return theme::height + (drawer.isVisible() ? 8 + Drawer::height : 0); }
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
    /** The metal plaque: name and version on hover. */
    struct Plaque : juce::Component, juce::SettableTooltipClient { Plaque() { setTitle ("FILTER-FARM " JucePlugin_VersionString); setTooltip (getTitle()); } } plaque;
    Screen screen { *this };
    Glass glass;
    Leds leds;
    MiniScreen mini;
    Glass miniGlass;
    juce::TooltipWindow tooltips { this, 900 };

    Drawer drawer;
    // ---- footer: SIZE, LOOKS, MOD. None of them is a host parameter.
    MiniButton smaller { "Smaller", "Smaller window", 3, 17 }, bigger { "Bigger", "Bigger window", 4, 17 };
    struct Word : juce::Button { Word() : juce::Button ("Normal size") {} void paintButton (juce::Graphics&, bool, bool) override {} } normalSize;
    std::array<MiniButton, theme::numLooks> lookButtons { MiniButton { "Look 1", "Metal", 0, 15.0f }, MiniButton { "Look 2", "Wood", 1, 15.0f }, MiniButton { "Look 3", "Cowhide", 2, 15.0f } };
    DrawerLever modButton;
    float scaleBeforeOpen = 0.0f, scaleWhenOpened = 0.0f;
    juce::String message; int messageTicks = 0;

    // ---- display, first line
    juce::TextButton prev { "<" }, next { ">" }, save { "SAVE" }, open { "OPEN" }, undo { "UNDO" }, redo { "REDO" };
    juce::TextButton toA { "HEAR A" }, toB { "HEAR B" }, hqButton { "HQ" };
    PresetField presetBox { "Preset", "Opens the preset list." };
    PresetBrowser browser;
    MapLayer mapLayer { proc };
    // ---- display, second line
    Field division { "Step", "Length of one step." }, feel { "Feel" }, direction { "Direction" };
    Field startFrom { "Start", "Song Position: the pattern stays locked to the bars. Step 1 On Play: begins at step 1 and runs on through loops, so odd lengths keep shifting." };
    Field transition { "Transition", "How the filter travels from one step to the next." };
    Field restMode { "Off Steps", "What you hear on skipped steps and after a step's gate has closed. Hold keeps the last filter setting and ignores gates." };
    Field character { "Character", "Clean: transparent. Warm: rounded. Acid: sharp and squelchy. Grit: rough and overdriven." };
    StepGrid grid;
    // ---- display, last line
    juce::TextButton editA { "EDIT A" }, editB { "EDIT B" }, copyAB { "COPY > B" }, swapAB { "SWAP" }, seedLock { "LOCK" };
    Field rndStyle { "Randomize" };
    juce::Label seedBox, followBox, valueEntry;

    // ---- mini display
    juce::TextButton stepBack { "<" }, stepOn { ">" }, stepMute { "ON" };
    Field stepType { "Type", "Filter type of this step." };

    // ---- plate, row 1
    PushButton run { "Run", "RUN", "Starts and stops the sequencer. It moves only while the host plays, unless Host Sync is off." };
    PushButton reset { "Reset", "RESET", "Makes the current grid position step 1." };
    LeverSwitch hostSync { "Host Sync", "HOST SYNC", "Up: follows the song. Down: runs freely at the Rate knob's speed." };
    Knob freeRate { "Free Rate", "RATE", "Steps per second when Host Sync is off. With Host Sync on it sets the step length." }, stepRate { "Step", "RATE", "Length of one step." };
    Knob swing { "Swing", "SWING" }, length { "Length", "LENGTH" }, glide { "Glide Time", "GLIDE TIME", "Share of the step used for the transition." };
    Knob release { "Gate Release", "RELEASE", "How quickly a step's gate closes." };
    Knob stCut { "Step Cutoff", "CUTOFF" }, stRes { "Step Resonance", "RESONANCE" }, stDrv { "Step Drive", "DRIVE" }, stProb { "Step Probability", "PROBABILITY" }, stGate { "Step Gate", "GATE" };
    // ---- plate, row 2
    PushButton rndGo { "Randomize", "RANDOMIZE", "Grows a new pattern in the style chosen on the display. Amount sets how much changes." };
    Knob rndAmount { "Random Amount", "AMOUNT", "Full: a completely new pattern. Lower: your pattern stays and is only varied." };
    PushButton skipMuted { "Skip Muted", "SKIP MUTED", "Lit: muted steps are left out of the count, so the pattern gets shorter and runs in odd lengths." };
    Knob morph { "Morph", "MORPH", "Blends every step value from pattern A to pattern B. Can be automated." };
    Knob cutOff { "Cutoff All", "CUTOFF", "Moves the cutoff of all steps." }, resOff { "Resonance All", "RESONANCE", "Moves the resonance of all steps." }, drvOff { "Drive All", "DRIVE", "Moves the drive of all steps." };
    Knob input { "Input", "INPUT" }, output { "Output", "OUTPUT" }, mix { "Mix", "MIX" };
    LeverSwitch safety { "Safety", "SAFETY", "Up: gently rounds off peaks above 0 dB. The lamp flashes when it catches one." };
    SafetyLamp safetyLamp;
    PushButton on { "On", "ON", "Lit: the effect is on. Off passes the untouched signal through." };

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
    float levelMeter = 0;

public:
    copycow::UpdateLamp updates;            // red lamp next to the plaque. Has to stay the last member

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FilterFarmEditor)
};
