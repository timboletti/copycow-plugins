#pragma once
#include "LookAndFeel.h"

/** Farm hinter der Kurve. Der Boden ist eine federnde Flaeche: Bei jedem Step wird genau das Stueck darunter angestossen,
    so stark wie der Pitch dort ist. Hohe Steps springen hoch, tiefe sacken ab, beide federn nach und geben die Welle an die Nachbarn weiter.
    Reine Anzeige, nimmt keine Klicks an. */
class Fields final : public juce::Component
{
public:
    enum Mode { off, calm, lively, numModes };
    Fields() { setInterceptsMouseClicks (false, false); }
    static const char* name (int mode) { static const char* const n[numModes] = { "FIELDS OFF", "FIELDS CALM", "FIELDS LIVELY" }; return n[juce::jlimit (0, numModes - 1, mode)]; }
    void setMode (int);
    /** 40-mal pro Sekunde. pitch: -1..1 bezogen auf RANGE und DRY WET, moving: die Kurve laeuft */
    void tick (float pitch, bool moving);
    /** Ein Step beginnt. centre und width als Anteil der Breite, value -1..1 */
    void step (float centre, float width, float value);
    void shake();                                                 // RANDOMIZE: alles huepft durcheinander
    bool bouncing() const { return energy > .12f || flying; }
    float bounce (float x) const;                                 // Auslenkung des Bodens in Punkten, positiv = hoch
    float level (int field) const { return levels[(size_t) field]; }
    float hill (int field, float x) const;                        // Oberkante eines Felds
    void paint (juce::Graphics&) override;

private:
    static constexpr int nodes = 128;
    struct Bubble { float x = 0, y = 0, radius = 0, vx = 0, vy = 0, age = 0, life = 0; int tint = 0; };
    void bubble (float x, float size);
    float reach() const { return (float) getHeight() * (mode == lively ? .62f : .19f); }
    void paintField (juce::Graphics&, int) const; void paintBarn (juce::Graphics&) const; void paintFence (juce::Graphics&) const; void paintBubbles (juce::Graphics&) const;
    std::array<float, nodes> height {}, speed {}; std::array<Bubble, 48> bubbles {}; std::array<float, 3> levels {};
    int mode = calm, skip = 0, nextBubble = 0; float drift = 0, energy = 0, barnLift = 0, barnSpeed = 0; bool flying = false; juce::Random dice { 7 };
};
