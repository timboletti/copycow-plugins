#pragma once
#include <array>
#include "Layout.h"
#include "LookAndFeel.h"
#include "../plugin/PluginProcessor.h"
#include "arrowkeys.h"

/** Bauteile des Geraets. Gehaeuse, Reglerkoerper und Beschriftung stecken im Hintergrundbild,
    hier wird nur gezeichnet, was sich bewegt oder leuchtet. */
namespace hw
{
using APVTS = juce::AudioProcessorValueTreeState;
const layout::Control& control (const char* id);
const layout::Sprite& sprite (const juce::String& id);
juce::Image atlas();
inline juce::Rectangle<float> rect (const layout::Rect& r) { return { r.x, r.y, r.w, r.h }; }

/** Ein Druck auf die Pfeiltaste: PITCH und FORMANT in Halbtoenen, SEED eine Nummer, sonst 1 %. fein = ein Zehntel davon. */
float arrowValue (const juce::RangedAudioParameter&, int direction, bool fine);

/** Drehregler: nur der Zeiger dreht sich, das Licht auf der Kappe bleibt stehen. */
struct Knob final : juce::Slider, copycow::ArrowTarget
{
    Knob (APVTS&, const char* paramID, const char* layoutID, const juce::String& tip);
    Knob (APVTS&, const juce::String& paramID, juce::Point<float> centre, float radius, const juce::String& tip);
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    void arrow (int direction, bool fine) override { param.setValueNotifyingHost (step != nullptr ? step (direction, fine) : arrowValue (param, direction, fine)); if (onTouch) onTouch (3); }
    juce::RangedAudioParameter* arrowParameter() override { return &param; }
    std::function<float (int, bool)> step;    // eigene Schrittweite, z. B. RATE im Takt
    /** 0 = Maus weg, 1 = Maus darueber, 2 = wird gedreht, 3 = Pfeiltaste */
    std::function<void (int)> onTouch;
    std::function<void()> onType;             // Rechtsklick
    void setExtra (float e) { if (std::abs (e - extra) > 1.0e-4f) { extra = e; repaint(); } }   // Zeiger weiter gedreht als der Parameter (FORMANT bei LINK)
    void startedDragging() override { if (onTouch) onTouch (2); }
    void stoppedDragging() override { if (onTouch) onTouch (1); }
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); if (onTouch) onTouch (1); }
    void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); if (onTouch) onTouch (0); }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu() && onType) onType(); else Slider::mouseDown (e); }
private:
    juce::RangedAudioParameter& param; float radius, extra = 0; std::unique_ptr<APVTS::SliderAttachment> att;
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

/** Feine Scanlines ueber allen Anzeigen. */
struct Scanlines final : juce::Component
{
    explicit Scanlines (bool forDrawer = false) : drawer (forDrawer) { setInterceptsMouseClicks (false, false); setBufferedToImage (true); }
    void paint (juce::Graphics&) override;
    bool drawer;
};
}
