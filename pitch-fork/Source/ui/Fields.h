#pragma once
#include "LookAndFeel.h"

/** Felder und Huegel hinter der Kurve, nur im unteren Drittel des Displays. Hoher Ton laesst sie wachsen, tiefer Ton macht sie flach.
    Der Grundzustand ist traege. Bei jedem Ereignis (neuer Durchlauf, Anschlag, Sprung im Pitch, RANDOMIZE) blubbert das Land:
    Beulen steigen auf, wabbeln nach und spucken Blasen. CALM blubbert, LIVELY kocht ueber. Reine Anzeige, nimmt keine Klicks an. */
class Fields final : public juce::Component
{
public:
    enum Mode { off, calm, lively, numModes };
    Fields() { setInterceptsMouseClicks (false, false); }
    static const char* name (int mode) { static const char* const n[numModes] = { "FIELDS OFF", "FIELDS CALM", "FIELDS LIVELY" }; return n[juce::jlimit (0, numModes - 1, mode)]; }
    void setMode (int m) { mode = m; setVisible (m != off); bumps = {}; bubbles = {}; repaint(); }
    /** 40-mal pro Sekunde. pitch: -1..1 bezogen auf RANGE und DRY WET. phase: Abspielposition 0..1. moving: die Kurve laeuft */
    void tick (float pitch, float phase, bool moving, float mix = 1);
    /** Ein Ereignis. strength 0..1, x 0..1 oder negativ fuer ueberall */
    void burst (float strength, float x = -1);
    bool boiling() const;
    float level (int field) const { return levels[(size_t) field]; }
    float hill (int field, float x) const;     // Oberkante eines Felds
    void paint (juce::Graphics&) override;

private:
    void paintField (juce::Graphics&, int) const; void paintBarn (juce::Graphics&) const; void paintFence (juce::Graphics&) const; void paintBubbles (juce::Graphics&) const;
    struct Bump { float x = 0, width = 1, size = 0, age = 99; };
    struct Bubble { float x = 0, y = 0, radius = 0, vx = 0, vy = 0, age = 0, life = 0; int tint = 0; };
    void bubble (float x, float power);
    float swell (int field, float x) const;    // was die Beulen gerade dazugeben
    int mode = calm, skip = 0, nextBump = 0, nextBubble = 0; float drift = 0, lastPhase = 0, lastPitch = 0, quiet = 9; std::array<float, 3> levels {};
    std::array<Bump, 16> bumps {}; std::array<Bubble, 130> bubbles {}; juce::Random dice { 7 };
};
