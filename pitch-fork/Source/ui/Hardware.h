#pragma once
#include <array>
#include "Layout.h"
#include "LookAndFeel.h"
#include "../plugin/PluginProcessor.h"

/** Bauteile des Geraets. Gehaeuse, Reglerkoerper und Beschriftung stecken im Hintergrundbild,
    hier wird nur gezeichnet, was sich bewegt oder leuchtet. */
namespace hw
{
using APVTS = juce::AudioProcessorValueTreeState;
const layout::Control& control (const char* id);
const layout::Sprite& sprite (const juce::String& id);
juce::Image atlas();
inline juce::Rectangle<float> rect (const layout::Rect& r) { return { r.x, r.y, r.w, r.h }; }

/** Drehregler: nur der Zeiger dreht sich, das Licht auf der Kappe bleibt stehen. */
struct Knob final : juce::Slider
{
    Knob (APVTS&, const char* paramID, const char* layoutID, const juce::String& tip);
    Knob (APVTS&, const juce::String& paramID, juce::Point<float> centre, float radius, const juce::String& tip);
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    std::function<void (bool)> onDrag;
    void startedDragging() override { if (onDrag) onDrag (true); }
    void stoppedDragging() override { if (onDrag) onDrag (false); }
private:
    float radius; std::unique_ptr<APVTS::SliderAttachment> att;
};

/** Kippschalter fuer Parameter mit zwei Zustaenden. upValue = normierter Wert bei Hebel oben. */
struct Toggle final : juce::Button
{
    Toggle (APVTS&, const char* id, float upValue, const juce::String& tip);
    void paintButton (juce::Graphics&, bool, bool) override;
    void clicked() override;
private:
    juce::RangedAudioParameter& param; float up; const layout::Sprite& spr; juce::ParameterAttachment att; bool isUp = true;
};

/** Roter Taster mit stufenlosem Leuchten. setLight() kommt aus dem Editor-Timer. */
struct LampButton final : juce::Button
{
    LampButton (const char* id, const juce::String& tip);
    void paintButton (juce::Graphics&, bool, bool) override;
    bool hitTest (int, int) override;
    void setLight (float target, float speed);
private:
    const layout::Sprite& spr; float light = 0;
};

/** Leuchtbogen um einen modulierten Regler: von der Reglerstellung bis zum momentanen Wert. */
struct Arc final : juce::Component
{
    explicit Arc (const char* layoutID);
    Arc (juce::Point<float> centre, float radius);
    void set (bool visible, float base, float now);
    void paint (juce::Graphics&) override;
private:
    float radius, from = 0, to = 0;
};

/** Gehaeuse als fertiges Bild je Look. */
struct Case final : juce::Component
{
    struct Jpg { const char* data = nullptr; int size = 0; };
    explicit Case (std::array<Jpg, 3>);
    void setLook (int number);
    void paint (juce::Graphics&) override;
private:
    std::array<Jpg, 3> jpgs; size_t current = 0;
};

/** Unsichtbare Flaeche ueber der Plakette, zeigt Name und Version als Hinweis. */
struct Badge final : juce::Component, juce::SettableTooltipClient { Badge(); };

/** Klickflaeche der Fusszeile. Taster und Schrift stecken im Gehaeusebild, nur der Hebel von MOD wird gezeichnet. */
struct FooterButton final : juce::Button
{
    FooterButton (const juce::String& name, const juce::String& tip, juce::Rectangle<int> area);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    const char* lever = nullptr; bool round = true;
};

/** Eine LED der Schublade. */
struct Led final : juce::Component
{
    explicit Led (const juce::String& spriteID);
    void paint (juce::Graphics&) override;
    void set (float level) { if (std::abs (level - light) > .01f) { light = level; repaint(); } }
private:
    const layout::Sprite& spr; float light = 0;
};

struct Leds final : juce::Component
{
    Leds();
    void paint (juce::Graphics&) override;
    void setLevel (float amount); // 0..1
private:
    std::array<float, 8> light {}; juce::Point<float> origin;
};

/** Wert im Display. Klick: Liste, Umschalten oder Eintippen, je nach Parameter. Doppelklick auf Zahlen setzt sie zurueck. */
struct Value final : juce::Component, juce::SettableTooltipClient
{
    Value (APVTS&, const char* paramID, const char* layoutID);
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent&) override;
    void resized() override { if (editor) editor->setBounds (getLocalBounds()); }
    void setHot (bool h) { hot = h; repaint(); }
    juce::String text() const;
private:
    void edit(); void closeEditor (bool apply);
    juce::RangedAudioParameter& param; juce::ParameterAttachment att; std::unique_ptr<juce::TextEditor> editor; bool hot = false;
};

/** Feine Scanlines ueber allen Anzeigen. */
struct Scanlines final : juce::Component
{
    explicit Scanlines (bool forDrawer = false) : drawer (forDrawer) { setInterceptsMouseClicks (false, false); setBufferedToImage (true); }
    void paint (juce::Graphics&) override;
    bool drawer;
};
}
