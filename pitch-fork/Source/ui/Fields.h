#pragma once
#include "LookAndFeel.h"

/** Felder und Huegel hinter der Kurve, nur im unteren Drittel des Displays. Hoher Ton laesst sie wachsen, tiefer Ton macht sie flach.
    Bewusst traege, damit auch schnelle Raten ruhig bleiben. Reine Anzeige, nimmt keine Klicks an. */
class Fields final : public juce::Component
{
public:
    enum Mode { off, calm, lively, numModes };
    Fields() { setInterceptsMouseClicks (false, false); }
    static const char* name (int mode) { static const char* const n[numModes] = { "FIELDS OFF", "FIELDS CALM", "FIELDS LIVELY" }; return n[juce::jlimit (0, numModes - 1, mode)]; }
    void setMode (int m) { mode = m; setVisible (m != off); repaint(); }
    /** 40-mal pro Sekunde. pitch: -1..1 bezogen auf RANGE und DRY WET. moving: die Kurve laeuft */
    void tick (float pitch, bool moving);
    float level (int field) const { return levels[(size_t) field]; }
    float hill (int field, float x) const;     // Oberkante eines Felds
    void paint (juce::Graphics&) override;

private:
    void paintField (juce::Graphics&, int) const; void paintBarn (juce::Graphics&) const; void paintFence (juce::Graphics&) const;
    int mode = calm, skip = 0; float drift = 0; std::array<float, 3> levels {};
};
