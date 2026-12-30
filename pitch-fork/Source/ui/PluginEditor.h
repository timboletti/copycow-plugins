#pragma once
#include "CurveEditor.h"
#include "Milkshake.h"
#include "Settings.h"
#include "hood.h"
#include "updatelamp.h"

class PitchForkEditor final : public juce::AudioProcessorEditor, private juce::ChangeListener, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater, private juce::Timer
{
public:
    static constexpr int baseW = layout::width, baseH = layout::height; // gezeichnet wird auf dieser Flaeche
    static constexpr int fullW = 960;                                   // SIZE 100 % ist so breit wie bei den anderen COPYCOW-Plugins
    explicit PitchForkEditor (PitchForkProcessor&);
    ~PitchForkEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (colours::bg); }
    void resized() override;
    void updateLights();                  // vom Timer; auch fuer Tests aufrufbar
    void setDrawerOpen (bool);
    void setLook (int number);
    void setMoreOpen (bool);
    void setScale (float);                // 1 = 1200 Punkte breit
    void stepScale (int direction);       // 0 = Standardgroesse 90 %
    copycow::ArrowKeys& arrowKeys() { return arrows; }   // fuer Tests

private:
    hw::Knob& knob (const char* pid, const juce::String& name, const juce::String& tip, const char* layoutID = nullptr);
    void toggle (const char* pid, float upValue, const juce::String& tip);
    juce::TextButton& key (const juce::String& text, int x, int w, const juce::String& tip, const char* style = "");
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override;
    void timerCallback() override { updateLights(); }
    void showPresetMenu(); void showGridMenu(); void stepPreset (int); void askPresetName();
    float raw (const char* pid) const { return proc.state.getRawParameterValue (pid)->load(); }
    static int widthFor (bool open) { return open ? baseW + layout::shakeGap + layout::shakeWidth : baseW; }   // die Schublade klappt nach rechts auf
    float scaleNow() const { return (float) getWidth() / (float) widthFor (proc.shakeOpen); }
    float fittingScale (float wanted, bool open) const;
    void touch (hw::Knob&, const juce::String& name, int state);
    void refreshFields();                 // Ziele im Display fuer MAP

    PitchForkProcessor& proc;
    CopycowLook look;
    juce::Component content, display;     // display = alles im grossen Bildschirm, wird bei Bypass gedimmt
    hw::Case panel;
    CurveEditor curve;
    juce::OwnedArray<hw::Knob> knobs; juce::OwnedArray<hw::Toggle> toggles; hw::Knob* linked = nullptr;   // FORMANT, solange LINK an ist
    hw::LampButton randomize, on; std::unique_ptr<juce::ParameterAttachment> onAtt;
    juce::OwnedArray<lcd::Chip> chips; lcd::MorePage page; lcd::MoreButton more; lcd::Readout readout; lcd::Meter meter;
    hw::Knob* touched = nullptr; juce::String touchedName; bool turning = false; int keyed = 0;   // Bilder, die der Wert nach einer Pfeiltaste stehen bleibt
    juce::String boardName, boardValue;                                                                  // Platine
    void showValue (const juce::String& name, const juce::String& value);
    hw::Badge badge; hw::Scanlines scan;
    ShakeDrawer drawer; MapOverlay overlay; juce::OwnedArray<hw::Arc> arcs; std::array<std::function<void (bool, float, float)>, pitchfork::kOwnTargets> glow; milkshake::Settings shakeNow;
    static juce::Rectangle<int> mini (int x) { return { x - 16, layout::footerY - 17, 32, 34 }; }
    hw::FooterButton smaller { "Smaller", "Make the window smaller", mini (108) }, larger { "Larger", "Make the window larger", mini (140) }, normalSize { "Size", "Back to the standard size (90 %)", { 42, layout::footerY - 17, 48, 34 } },
        mod { "Mod", "Opens MILK-SHAKE on the right: eight modulators that move the knobs for you", { 1062, layout::footerY - 28, 112, 56 } };
    hw::FooterButton looks[3] { { "Look 1", "Metal", mini (603) }, { "Look 2", "Wood", mini (635) }, { "Look 3", "Cowhide", mini (667) } };
    int shownLook = 0; float closedScale = 0, autoScale = 0;
    juce::OwnedArray<juce::TextButton> lcdButtons; std::vector<juce::TextButton*> keysForCurve;
    juce::TextButton *presetName = nullptr, *grid = nullptr, *undo = nullptr, *redo = nullptr, *tools[3] {};
    float flash = 0; int gridSize = 16;
    std::unique_ptr<juce::AlertWindow> nameWindow;
    juce::TooltipWindow tooltips { this, 700 };
    copycow::ArrowKeys arrows; copycow::Hood hood;
    copycow::UpdateLamp updates; // immer als letztes
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchForkEditor)
};
