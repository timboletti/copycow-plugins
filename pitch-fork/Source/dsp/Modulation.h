#pragma once
#include "Curve.h"

namespace pitchfork
{
enum class Trigger { host, audio };
enum class Scale { off, semitones, major, minor, pentatonic, fifths };

struct ModParams
{
    // Zeit
    bool sync = true;
    double cycleBeats = 4;      // Zykluslaenge in Vierteln (sync)
    double cycleHz = 1;         // Zyklen pro Sekunde (frei)
    // Nur fuer die Modulation von Rate: Notenwerte in Vierteln, eingestellte Stufe und Reglerstellung 0..1
    static constexpr int numRates = 13;
    double rateBeats[numRates] = { 256, 128, 64, 32, 16, 8, 4, 2, 1, .5, .25, .125, .0625 };
    int rateIndex = 6; float rateNorm = .5f;
    bool rateMoves = false;     // Rate oder Length wird gerade moduliert
    int length = 1;             // steckt schon in cycleBeats und cycleHz
    int lfoIndex = 9; float lfoNorm = .5f;   // dasselbe fuer die LFO-Rate
    float phase = 0;            // 0..1
    Trigger trigger = Trigger::host;
    float triggerThreshold = 0.1f;
    bool loop = true, freeze = false;
    bool fast = false;          // Regler werden gerade moduliert: kuerzere Glaettung
    int every = 1;              // Kurve nur in jedem n-ten Zyklus
    // Tonhoehe
    float range = 12, offset = 0, depth = 1, motion = 1;
    float attackMs = 0, releaseMs = 0, smoothMs = 0;
    float stereoPhase = 0;      // 0..0.5 Zyklus Versatz rechts
    float stereoSpread = 0;     // Halbtoene zwischen L und R
    Scale scale = Scale::off;
    // Variation
    float mutate = 0, humanize = 0, drift = 0, stepChance = 0;
    uint32_t seed = 1;
    // MOOD: 0 = nuechtern, dann rechnet alles wie bisher
    float drunk = 0, stoned = 0, spaced = 0;
    // LFO
    float lfoDepth = 0; int lfoShape = 0; bool lfoSync = false; double lfoHz = 2, lfoBeats = 1;
};

struct Transport { bool playing = false; double ppq = 0, bpm = 120; };

/** Erzeugt aus Kurve + Parametern pro Sample ein Pitchverhaeltnis fuer L und R.
    Kennt keine Pitch Engine. Kontrollrate: 8 Samples, dazwischen linear. */
class ModulationEngine
{
public:
    static constexpr int controlStep = 8;
    void prepare (double sampleRate);
    void reset();
    void setCurve (const Curve& c) { curve = c; }

    /** monoIn wird nur fuer den Audio-Trigger gelesen. resync[i] = 1 am Zyklusanfang (fuer Tape). */
    void process (const ModParams&, const Transport&, const float* monoIn,
                  float* semiL, float* semiR, uint8_t* resync, int n);

    float currentPhase() const { return displayPhase; }
    bool currentCycleActive() const { return displayActive; }

    static float quantise (float semitones, Scale);

private:
    struct Env { float y = 0, s1 = 0, s2 = 0; };
    float target (const ModParams&, double position, double beats, double seconds, bool& active) const;
    float envelope (Env&, float x, const ModParams&) const;
    /** Verschiebung in Halbtoenen, die nicht eingerastet wird: Schwanken, Absacken, Auseinanderdriften. */
    float sway (const ModParams&, double position, double seconds, int channel) const;
    /** Traegheit (STONED) und Ueberschwingen (DRUNK) hinter der Huellkurve. */
    struct Mood { float lag = 0, y = 0, v = 0; };
    float stagger (Mood&, float x, const ModParams&) const;

    Curve curve;
    double fs = 48000;
    double freeBeats = 0, freePos = 0, lfoPos = 0, seconds = 0, expectedPpq = -1;
    double trigPos = 0; long trigCount = 0; bool triggered = false;
    double frozenPos = 0; bool wasFrozen = false;
    long lastCycle = 0; bool wasPlaying = false, first = true;
    double hostStartCycle = 0, hostStartPpq = 0, lastBeats = 0;
    Env envL, envR; Mood moodL, moodR;
    float lastL = 0, lastR = 0;
    float fast = 0, slow = 0; int hold = 0;
    int counter = 0; float incL = 0, incR = 0, targetL = 0, targetR = 0;
    struct { float range = 0, offset = 0, depth = 0, motion = 0, mutate = 0; } sm; // geglaettete Reglerwerte
    float displayPhase = 0; bool displayActive = true;
};
} // namespace pitchfork
