#pragma once
#include "LookAndFeel.h"

/** Die Kuh auf der Kurve. Sie schlendert in eigenem, ruhigem Tempo, egal wie schnell die Kurve laeuft, und dreht am Rand um.
    Auf einem Berg wird sie zum Kalb, im Tal zum Bullen. Reine Anzeige: nimmt keine Klicks an und geht nur, solange sich etwas bewegt. */
class Cow
{
public:
    struct State
    {
        float y = 0, semitones = 0;               // Kurve dort, wo die Kuh gerade ist
        float pitch = 0;                          // was der Effekt gerade wirklich macht
        float drift = 0, mix = 1;                 // 0..1
        bool moving = false;
        bool frozen = false, resting = false;     // resting: EVERY laesst gerade das Original durch
        bool tape = false;
    };
    void tick (const State&, juce::Rectangle<float> plot);   // 40-mal pro Sekunde
    /** Neue Kurve: eine Heugabel wirft Heu durchs Display */
    float across() const { return along; }                  // 0..1, Platz im Display
    void throwHay() { hay = 1; }
    bool busy() const { return hay > 0 || std::abs (pos.y - goal) > .5f || std::abs (facing - side) > .02f; }   // braucht weitere Bilder, auch wenn die Kurve steht
    void paint (juce::Graphics&, float alpha) const;
    void paintHay (juce::Graphics&, juce::Rectangle<float> plot) const;
    enum class Kind { calf, cow, bull };
    Kind kind() const { return animal; }
    bool asleep() const { return sleeping; }
    juce::Point<float> position() const { return pos; }

private:
    State now; Kind animal = Kind::cow;
    juce::Point<float> pos; float goal = 0, along = .3f, side = 1, facing = 1, time = 0, legs = 0, tilt = 0, speed = 0, size = 0, hay = 0, slowPitch = 0, rest = 0; bool started = false, sleeping = false;
};
