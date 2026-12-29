#pragma once
#include "Modulation.h"
#include "PitchEngines.h"
#include "VoiceColour.h"
#include "milkshake.h"
#include <atomic>

namespace pitchfork
{
enum class Quality { lowLatency, balanced, high };
enum class Character { clean, tape };

/** Ziele der MILKSHAKE-Modulation. Presets und Projekte speichern den Namen, Automationen von modnTarget die Nummer. */
enum ModTarget { tPitch, tDepth, tSmooth, tMutate, tDrift, tPhase, tSpread, tFormant, tDrive, tMix, tLevel, tRate,
    tFine, tMotion, tHumanize, tSteps, tAttack, tRelease, tLength, tThresh, tOffset, tLfoDepth, tLfoRate, // seit 1.13
    tDrunk, tStoned, tSpaced, // seit 1.14
    kOwnTargets, tModRate = kOwnTargets, tModDepth = tModRate + milkshake::kMods, kAllTargets = tModDepth + milkshake::kMods };   // tModRate + n = Tempo von Modulator n (ab 0)
inline constexpr const char* kTargetNames[kAllTargets] = { "PITCH", "DEPTH", "SMOOTH", "MUTATE", "DRIFT", "PHASE", "SPREAD", "FORMANT", "DRIVE", "DRY WET", "GAIN", "RATE",
    "FINE", "MOTION", "HUMANIZE", "STEPS", "ATTACK", "RELEASE", "LENGTH", "THRESH", "OFFSET", "LFO DEPTH", "LFO RATE", "DRUNK", "STONED", "SPACED OUT",
    "MOD1 RATE", "MOD2 RATE", "MOD3 RATE", "MOD4 RATE", "MOD5 RATE", "MOD6 RATE", "MOD7 RATE", "MOD8 RATE",
    "MOD1 DEPTH", "MOD2 DEPTH", "MOD3 DEPTH", "MOD4 DEPTH", "MOD5 DEPTH", "MOD6 DEPTH", "MOD7 DEPTH", "MOD8 DEPTH" };

struct CoreParams
{
    milkshake::Settings shake;  // alle Staerken 0 = keine Modulation
    bool bypass = false;
    ModParams mod;
    Quality quality = Quality::balanced;
    Character character = Character::clean;
    float mix = 1, gain = 1;
    float formant = 0;          // Halbtoene
    bool formantLink = true;    // true: Formanten wandern mit der Tonhoehe, false: sie bleiben stehen
    float drive = 0;            // 0..1
};

/** Engine plus zugehoerige Verzoegerungen fuer Dry, Pitchverlauf und Resync. */
class Voice
{
public:
    void prepare (std::unique_ptr<PitchEngine>, double fs);
    void start();
    int latency() const { return L; }
    /** Zeit, bis nach start() nur noch gueltiges Material am Ausgang liegt. */
    /** Pitchverhaeltnis, das gerade am Ausgang anliegt. */
    float ratioAtOutput (int n) const { return std::sqrt (rOut[0][n - 1] * rOut[1][n - 1]); }
    int warmup() const { return L + fadeLen * 4 + kChunk; }
    void process (const float* const* in, const float* const* ratio, const uint8_t* resync, float* const* wet, float* const* dry, int n);
private:
    std::unique_ptr<PitchEngine> engine;
    Ring<float> dryRing[2], ratioRing[2];
    Ring<uint8_t> resyncRing;
    int64_t w = 0;
    int L = 0, fadeLen = 1, sinceMove = 0;
    float wetGain = 0;
    float rOut[2][kChunk] {}; uint8_t sOut[kChunk] {};
};

/** Gesamte Signalverarbeitung ohne JUCE-Abhaengigkeit. process() ist allokations- und sperrfrei. */
class PitchForkCore
{
public:
    void prepare (double sampleRate, const CoreParams& initial);
    void reset();
    void process (float* const* io, int numChannels, int numSamples, const CoreParams&, const Transport&);

    /** Latenz, die zu diesen Einstellungen gehoert. */
    int latencyFor (Quality) const;
    /** Latenz des gerade hoerbaren Signalwegs. */
    int currentLatency() const { return latencyNow.load (std::memory_order_relaxed); }

    TripleBuffer<Curve> curveQueue;

    // Anzeige (Audio -> GUI)
    std::atomic<float> uiPhase { 0 }, uiSemiL { 0 }, uiSemiR { 0 };
    std::atomic<float> uiShake { 0 };            // Halbtoene, die MILK-SHAKE gerade auf PITCH gibt
    std::atomic<bool> uiActive { true };
    std::atomic<float> uiTarget[kOwnTargets] {};  // momentaner Wert je Ziel, 0..1 des Reglerwegs
    milkshake::Engine shake;                      // Oberflaeche liest nur shake.out
    static bool shakeActive (const milkshake::Settings&);
    static float normalised (ModTarget, const CoreParams&);

    static float semitonesToRatio (float st, Character);

private:
    enum Slot { tdLow, tdBalanced, hqLinked, hqDual, tapeLow, tapeBalanced, tapeHigh, numSlots };
    static Slot slotFor (const CoreParams&, bool linked);
    /** High Quality rechnet Drive mit 4-fachem Oversampling, das kostet zusaetzliche Latenz. */
    static bool isHigh (Slot s) { return s == hqLinked || s == hqDual || s == tapeHigh; }
    int latencyOf (Slot s) const { return voices[s].latency() + (isHigh (s) ? TubeDriveHQ::latency : 0); }
    void processChunk (float* const* io, int ch, int n, const CoreParams&, const Transport&, bool shaking);
    /** Rechnet die Reglerstellung + Versatz um. Versatz 0 laesst den Wert bitgenau stehen. */
    static float shift (ModTarget, float plain, float offset);
    /** Rate: im Takt von Notenwert zu Notenwert, frei stufenlos. Liefert die neue Reglerstellung 0..1. */
    static float shiftRate (ModParams&, float offset);
    static float shiftLength (ModParams&, float offset);
    static float shiftLfoRate (ModParams&, float offset);

    Voice voices[numSlots];
    ModulationEngine mod;
    FormantShifter formant;
    TubeDrive drive; TubeDriveHQ driveHQ; Ring<float> dryHQ[2]; int64_t dryW = 0; bool ranPlain = true, ranHQ = false;
    double fs = 48000;
    Slot active = tdBalanced, next = tdBalanced;
    int warm = 0, xfade = 0, xfadeLen = 1, linkedHold = 0;
    float mix = 1, gain = 1, smooth = 0, smoothFast = 0;
    float dull = 0, dullState[2][2] {};       // STONED macht die gepitchte Stimme dumpfer
    // Formant, Drive, Mix und Level wirken am Ausgang: ihre Modulation wartet die Latenz ab
    Ring<float> late[4]; int64_t lateW = 0;
    float follow = 0, followFall = 0; bool hitNext = false; int shakeTail = 0;
    std::atomic<int> latencyNow { 0 };
};
} // namespace pitchfork
