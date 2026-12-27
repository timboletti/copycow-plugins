#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include "Curve.h"

namespace timeduck
{
struct Settings
{
    float amount = 1.0f;          // 0..1, 1 = Stille am tiefsten Punkt
    bool sync = true;
    float cycleBeats = 1.0f;      // Zykluslänge in Viertelnoten, wenn sync
    float rateHz = 2.0f;          // sonst
    float skew = 0.0f;            // -1..1, verschiebt die Mitte der Kurve
    float phase = 0.0f;           // 0..1
    float smoothMs = 4.0f;
    float lowCutHz = 20.0f;       // 20 = offen
    float highCutHz = 20000.0f;   // 20000 = offen
    float outputDb = 0.0f;
    bool bypass = false;
};

/** Was der Host über die Zeit meldet. Fehlt die Songposition, steht sie still oder ist der Host gestoppt,
    läuft der Takt im Host-Tempo aus eigener Kraft weiter. */
struct Transport
{
    bool valid = false, playing = false;
    double beats = 0.0, bpm = 120.0;
};

/** Lautstärkekurve im Takt, ohne Latenz. Siehe docs/PUMP-HOUSE-DSP.md. */
class CurveDucker
{
public:
    static constexpr int tableSize = 2048;
    static constexpr int numBins = 256;       // Wellenform-Anzeige über einen Zyklus

    void prepare (double sampleRate);
    void reset() noexcept;
    void setSettings (const Settings& s) noexcept { settings = s; }
    void setCurve (const Curve&) noexcept;    // von jedem Thread, lock-frei
    void process (float* const* audio, int numChannels, int numSamples, const Transport&) noexcept;

    static float warp (float phase, float skew) noexcept;
    /** Lautstärke für einen Kurvenwert. Linear klingt eine Kurve zu flach, weil das Ohr in dB hört.
        Deshalb wird sie mit steigendem Amount steiler: 50 % fällt um 12 dB, 80 % um 36 dB, 100 % bis Stille. */
    static float depth (float curve, float amount) noexcept;

    struct Display
    {
        std::atomic<float> phase { 0 }, gain { 1 };
        std::atomic<double> sampleRate { 48000.0 };
        // Letzte Eingangs-Samples (mono) für das Spektrum in der Oberfläche
        static constexpr int scopeSize = 8192;
        std::array<std::atomic<float>, scopeSize> scope;
        std::atomic<int> scopePosition { 0 };
        std::array<std::atomic<float>, numBins> before, after;
        Display() { for (auto& v : before) v = 0; for (auto& v : after) v = 0; for (auto& v : scope) v = 0; }
    } display;

private:
    float curveAt (float phase) const noexcept;

    std::array<std::atomic<float>, tableSize + 1> table;
    Settings settings;
    double fs = 48000.0;
    double freePhase = 0.0, internalBeats = 0.0;
    bool wasPlaying = false, primed = false;
    double lastHostBeats = 0.0;
    float smooth1 = 1.0f, smooth2 = 1.0f;
    float amountNow = 1.0f, outputNow = 1.0f, skewNow = 0.0f, paramCoeff = 0.0f;
    float bypassFade = 0.0f, rangeFade = 0.0f, fadeStep = 0.0f;
    float lowNow = 5.0f, highNow = 20000.0f;
    int filterCountdown = 0, lastBin = -1;
    float binBefore = 0.0f, binAfter = 0.0f;

    static constexpr int filterInterval = 32;
    juce::dsp::LinkwitzRileyFilter<float> lowSplit, highSplit, lowAllpass;
};
}
