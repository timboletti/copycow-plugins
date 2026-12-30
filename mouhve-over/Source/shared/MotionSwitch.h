#pragma once
#include "LookAndFeel.h"
#include "LookChoice.h"

namespace ducks
{
/** ANIM: hält die Bewegung im Bild an. Die Stellung steht im Projekt, neue Instanzen starten mit der letzten Wahl. */
class MotionSwitch : public juce::Button
{
public:
    MotionSwitch (juce::AudioProcessorValueTreeState& s, DuckLookAndFeel& l) : Button ("Anim"), state (s), look (l)
    {
        onClick = [this] { appearance::chooseMotion (state.state, state.processor.getName(), ! moves (state)); repaint(); };
    }
    static bool moves (const juce::AudioProcessorValueTreeState& s) { return (bool) s.state.getProperty (appearance::motion, true); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto on = moves (state);
        g.setFont (look.font (18.0f));
        g.setColour (over ? juce::Colours::white : on ? colours::value : colours::label);
        g.drawText ("ANIM", 0, 0, 34, getHeight(), juce::Justification::centredLeft, false);
        const juce::Rectangle<float> r (38.0f, ((float) getHeight() - 13.0f) * 0.5f, 28.0f, 13.0f);
        g.setColour (on ? colours::value.withAlpha (0.35f) : colours::barDark); g.fillRoundedRectangle (r, 6.5f);
        g.setColour (on ? colours::value : colours::label); g.drawRoundedRectangle (r, 6.5f, 1.5f);
        g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre ({ on ? r.getRight() - 6.5f : r.getX() + 6.5f, r.getCentreY() }));
    }
private:
    juce::AudioProcessorValueTreeState& state;
    DuckLookAndFeel& look;
};
}
