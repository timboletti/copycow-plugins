#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace spaceduck
{
/** Alle Reglerwerte in Klartext-Einheiten, pro Block vom Prozessor gefüllt. */
struct Settings
{
    float amount = 0.45f;        // 0..1
    float attackMs = 5.0f;
    float releaseMs = 120.0f;
    float lowCutHz = 20.0f;      // 20 = offen
    float highCutHz = 20000.0f;  // 20000 = offen
    float mix = 1.0f;            // 0..1
    float outputDb = 0.0f;
    bool protect = false;
    float protectLowHz = 200.0f;
    float protectHighHz = 800.0f;
    bool autoGain = false;
    bool bypass = false;
};

/** Lock-freier Weg vom Audio-Thread zur Oberfläche: nur atomare floats. */
struct DisplayData
{
    static constexpr int numPoints = 160;
    static constexpr float minHz = 20.0f, maxHz = 20000.0f;
    std::array<std::atomic<float>, numPoints> sidechainDb, mainDb, reductionDb;
    std::atomic<float> sidechainPeak { 0.0f };   // GUI setzt nach dem Lesen auf 0
    std::atomic<float> maxReductionDb { 0.0f };

    // Letzte Sidechain-Samples (mono). Die Oberfläche rechnet daraus den Bass mit feinerer Auflösung
    static constexpr int scopeSize = 32768;
    std::array<std::atomic<float>, scopeSize> scope;
    std::atomic<int> scopePosition { 0 };
    std::atomic<double> sampleRate { 48000.0 };

    DisplayData() { clear(); }
    void clear() noexcept
    {
        for (auto& v : sidechainDb) v = -120.0f;
        for (auto& v : mainDb)      v = -120.0f;
        for (auto& v : reductionDb) v = 0.0f;
        for (auto& v : scope)       v = 0.0f;
        sidechainPeak = 0.0f;
        maxReductionDb = 0.0f;
    }
};

/** Spektraler Sidechain-Ducker: STFT mit 8-facher Überlappung, siehe docs/DSP-ARCHITEKTUR.md. */
class SpectralDucker
{
public:
    static constexpr int numBands = 32;
    static constexpr float maxDepthDb = 30.0f;

    void prepare (double sampleRate);
    void reset() noexcept;

    int getLatencySamples() const noexcept { return fftSize; }
    void setSettings (const Settings&) noexcept;

    /** main wird in-place bearbeitet. sidechain darf nullptr / 0 Kanäle sein. Beliebige Blocklänge. */
    void process (float* const* main, int numMain,
                  const float* const* sidechain, int numSidechain, int numSamples) noexcept;

    DisplayData display;

private:
    struct BandLayout
    {
        std::vector<float> centreLog2;
        std::vector<int> firstBin, weightStart;   // weightStart hat numBands + 1 Einträge
        std::vector<float> weights;
        std::vector<int> splineIndex;             // pro Bin: 4 Stützstellen
        std::vector<float> splineWeight;          // pro Bin: 4 B-Spline-Gewichte
    };

    void buildLayout();
    void processFrame() noexcept;
    void updateRangeWeights() noexcept;
    float rangeWeight (float log2Hz) const noexcept;
    void bandLevels (const std::vector<float>& power, std::array<float, numBands>& db) const noexcept;
    void publishDisplay() noexcept;

    double fs = 48000.0;
    int fftSize = 2048, hop = 256, numBins = 1025;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> synthWindow, scWindow;
    float mainPowerNorm = 1.0f, scPowerNorm = 1.0f;

    BandLayout layout;

    std::array<std::vector<float>, 2> mainRing, scRing, overlapRing;
    std::array<std::vector<float>, 2> scDelay;        // ein Schritt, damit das Ducking nicht vor dem Schlag beginnt
    std::array<std::vector<float>, 2> mainSpec, scSpec, mainPower, scPower, gain;
    std::vector<float> binLog2, binRange;
    std::array<float, numBands> bandRange {};

    int pos = 0, hopCount = 0;
    int activeMain = 2, activeSc = 0;

    Settings settings;
    bool rangeDirty = true;

    using Bands = std::array<float, numBands>;
    std::array<Bands, 2> reduction {}, mainSmooth {};
    std::array<std::array<Bands, 3>, 2> targetHistory {};
    int historyIndex = 0;
    Bands shownReduction {};                // fuer die Anzeige, unabhaengig vom eigenen Signal
    std::array<Bands, 3> shownHistory {};
    std::vector<float> shownGain;
    Bands scPeak {}, scReference {};       // gehaltener Pegel je Band und daraus der örtliche Bezug
    float bandOctaves = 0.3f;
    float mainReference = -120.0f;
    float energyIn = 0.0f, energyOut = 0.0f, makeupDb = 0.0f;
    float smoothedMix = 1.0f;
    std::vector<float> loudnessWeight;

    float outputGain = 1.0f, bypassFade = 0.0f;
    float outputCoeff = 0.0f, bypassStep = 0.0f;
    std::array<int, DisplayData::numPoints + 1> displayBin {};
    std::array<float, DisplayData::numPoints> displayPosition {};   // exakte Bin-Position
};
}
