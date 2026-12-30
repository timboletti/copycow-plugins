#pragma once
#include "LookChoice.h"
#include "LookAndFeel.h"
#include "Presets.h"
#include "DeviceSize.h"
#include "history.h"
#include "hood.h"
#include "updatelamp.h"

namespace ducks
{
/** Das COPYCOW-Gerät, das beide Plugins teilen: Gehäusebild, Regler, Schalter, LEDs und Display mit Presets.
    Beschriftung, Titel und Logo sind Teil der Bilder, siehe Design/README.md. */
class DuckEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    /** off = Gerät mit allem aus, on = dieselbe Ansicht mit allem an, nur an den Schaltstellen deckend. */
    struct HousingImages { juce::Image off, on; };
    DuckEditor (juce::AudioProcessor&, juce::AudioProcessorValueTreeState&, PresetManager&, std::array<HousingImages, appearance::numLooks>, juce::Point<int> onCentre,
                copycow::HoodState& hoodState, copycow::History& history);
    ~DuckEditor() override;
    void resized() override;
    void refresh (float seconds);          // auch vom Test für Standbilder benutzt

    static constexpr int designWidth = device::width, designHeight = device::height;
    static constexpr int numLeds = 12;
    static constexpr int row1 = device::row1, row2 = device::row2;
    static constexpr int large = 54, medium = 40, small = 29;      // Reglerradien, siehe Design/README.md

protected:
    using APVTS = juce::AudioProcessorValueTreeState;

    /** Drehregler plus Wert im Display. Klick auf den Wert erlaubt die Eingabe. */
    void addKnob (const char* id, const juce::String& name, const juce::String& tip, juce::Point<int> centre, int radius, int readoutColumn, int readoutRow);
    /** Kippschalter. upValue ist der Parameterwert (0 oder 1) in der oberen Stellung. */
    void addToggle (const char* id, const juce::String& name, const juce::String& tip, juce::Point<int> centre, int upValue);
    /** Roter Taster, der beim Drücken kurz aufleuchtet. */
    void addPushButton (const juce::String& name, const juce::String& tip, juce::Point<int> centre, std::function<void()> onPress);
    /** Schwarzes Schild oben links auf einer Aluplatte, x und y sind die Ecke der Platte. */
    void addSign (const juce::String& text, juce::Point<int> plateCorner);
    /** Zwei Regler können sich eine Stelle teilen, sichtbar ist dann immer nur einer. */
    void setKnobVisible (const char* id, bool);
    void setLed (int index, float brightness);
    void setReduction (const juce::String& text) { reductionText = text; }
    bool isOn() const { return state.getRawParameterValue ("bypass")->load() < 0.5f; }

    /** Hier hinein kommen die Anzeigen des Plugins. Nullpunkt oben links, 880 x 250. */
    juce::Component& getScreen() { return screen; }
    static constexpr int headerHeight = 30, readoutTop = 204;

    virtual void update (float seconds) = 0;

    APVTS& state;
    PresetManager& presets;
    DuckLookAndFeel look;

private:
    static constexpr int footer = device::footer;
    struct Housing : juce::Component
    {
        juce::Image image;
        void paint (juce::Graphics&) override;
    };
    /** Ausschnitt aus dem Zustandsbild, stufenlos überblendet. */
    struct Sprite : juce::Component
    {
        Sprite (const DuckEditor& e) : editor (e) { setInterceptsMouseClicks (false, false); }
        void place (juce::Point<int> centre, int radius) { setBounds (juce::Rectangle<int> (radius * 2, radius * 2).withCentre (centre)); }
        void setLevel (float);
        void paint (juce::Graphics&) override;
        const DuckEditor& editor;
        float level = 0.0f;
    };
    struct Switch : juce::Button
    {
        Switch (const juce::String& n) : Button (n) { setWantsKeyboardFocus (true); }
        void paintButton (juce::Graphics&, bool, bool) override;
    };
    struct Screen : juce::Component
    {
        Screen (DuckEditor& e) : editor (e) { setOpaque (true); }
        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        DuckEditor& editor;
        float brightness = 1.0f;
    };
    struct ArrowButton : juce::Button
    {
        ArrowButton (bool r) : Button (r ? "Next preset" : "Previous preset"), right (r) {}
        void paintButton (juce::Graphics&, bool, bool) override;
        const bool right;
    };
    /** Gebogener Pfeil für Rückgängig und Wiederholen. */
    struct TurnButton : juce::Button
    {
        TurnButton (copycow::History& h, bool f) : Button (f ? "Redo" : "Undo"), history (h), forward (f) {}
        bool lit() const { return forward ? history.canRedo() : history.canUndo(); }
        void paintButton (juce::Graphics&, bool, bool) override;
        copycow::History& history;
        const bool forward;
    };
    static constexpr int turnRight = device::turnRight;
    struct Sign : juce::Component
    {
        juce::Path text;
        void paint (juce::Graphics&) override;
    };
    struct NameButton : juce::Button
    {
        NameButton (DuckLookAndFeel& l) : Button ("Presets"), look (l) {}
        void paintButton (juce::Graphics&, bool, bool) override;
        DuckLookAndFeel& look;
    };
    /** Regler, der sich nach einem Klick auch mit den Pfeiltasten stellen lässt. */
    struct Dial : juce::Slider, copycow::ArrowTarget
    {
        juce::RangedAudioParameter* parameter = nullptr;
        void arrow (int direction, bool fine) override { parameter->setValueNotifyingHost (copycow::ArrowKeys::next (*parameter, direction, fine)); }
        juce::RangedAudioParameter* arrowParameter() override { return parameter; }
    };
    struct Knob
    {
        juce::String id, name;
        Dial slider;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
        juce::Label value;
        juce::Point<int> readout;
        bool visible = true;
    };
    struct Toggle
    {
        Toggle (const juce::String& n, const DuckEditor& e) : button (n), down (e) {}
        Switch button;
        Sprite down;
        juce::RangedAudioParameter* parameter = nullptr;
        int upValue = 0;
    };

    struct Push
    {
        Push (const juce::String& n, const DuckEditor& e) : button (n), light (e) {}
        Switch button;
        Sprite light;
    };

    void timerCallback() override { refresh (1.0f / 40.0f); }
    void updatePresetName();
    void showPresetMenu();
    void beginSave();
    void finishSave();

    juce::Component content;
    void showLook (int look);
    void addFooterButton (const juce::String& name, const juce::String& tip, juce::Rectangle<int>, std::function<void()>);
    void changeSize (int direction);           // 0 = zurück auf die Standardgröße

    std::array<Housing, appearance::numLooks> housings;
    std::array<juce::Image, appearance::numLooks> states;
    int shownLook = 0;                         // ab 0 gezählt
    struct Badge : juce::Component, juce::SettableTooltipClient {} badge;
    std::vector<std::unique_ptr<Switch>> footerButtons;
    bool ready = false;
    std::array<std::unique_ptr<Sprite>, numLeds> leds;
    Sprite onLight;
    Switch onButton { "On" };
    Screen screen;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::vector<std::unique_ptr<Push>> pushButtons;
    ArrowButton previous { false }, next { true };
    NameButton presetButton { look };
    copycow::History& history;
    TurnButton undo { history, false }, redo { history, true };
    std::vector<std::unique_ptr<Sign>> signs;
    juce::String shownPreset, reductionText;
    juce::TextEditor presetName;
    juce::TooltipWindow tooltips { this, 700 };
    copycow::Hood hood;
    copycow::ArrowKeys arrows;
    copycow::UpdateLamp updates;               // muss das letzte Member bleiben
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DuckEditor)
};
}
