#pragma once
#include "LookAndFeel.h"

/** Die Kuh auf der Kurve. Hoher Ton = Kalb, tiefer Ton = Bulle. Reine Anzeige: nimmt keine Klicks an und laeuft nur, wenn sich die Kurve bewegt. */
class Cow
{
public:
    struct State
    {
        juce::Point<float> at;                    // Punkt auf der Kurve
        float semitones = 0, drift = 0, mix = 1;  // drift und mix 0..1
        bool frozen = false, resting = false;     // resting: EVERY laesst gerade das Original durch
        bool tape = false;
    };
    void tick (const State&, juce::Rectangle<float> plot);   // 40-mal pro Sekunde
    /** Neue Kurve: eine Heugabel wirft Heu durchs Display */
    void throwHay() { hay = 1; }
    bool busy() const { return hay > 0 || std::abs (pos.y - goal.y) > .5f; }   // braucht weitere Bilder, auch wenn die Kurve steht
    void paint (juce::Graphics&, float alpha) const;
    void paintHay (juce::Graphics&, juce::Rectangle<float> plot) const;
    enum class Kind { calf, cow, bull };
    Kind kind() const { return animal; }
    bool asleep() const { return sleeping; }
    juce::Point<float> position() const { return pos; }

private:
    State now; Kind animal = Kind::cow;
    juce::Point<float> pos, goal, last; float time = 0, legs = 0, tilt = 0, speed = 0, size = 0, hay = 0; bool started = false, sleeping = false;
};
