#include "SpectralDucker.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace spaceduck
{
namespace
{
    constexpr float silenceDb = -120.0f;
    constexpr float dbToNeper = 0.11512925465f;      // ln(10) / 20

    // Detektor-Kalibrierung (Begründung in docs/DSP-ARCHITEKTUR.md)
    constexpr float driveRangeDb       = 42.0f;      // so weit unter der lautesten Stelle beginnt die Absenkung
    constexpr float referenceSlope     = 3.0f;       // dB je Oktave, um die eine laute Stelle entfernte Bänder weniger beeinflusst
    constexpr float referenceFloorDb   = -50.0f;     // darunter wird nicht weiter normalisiert
    constexpr float gateLowDb          = -72.0f, gateHighDb = -58.0f;
    constexpr float referenceFallDbPerSec = 3.0f;
    constexpr float maxMakeupDb        = 6.0f;

    float powerToDb (float p) noexcept { return p > 1.0e-12f ? 10.0f * std::log10 (p) : silenceDb; }

    float ramp (float x, float lo, float hi) noexcept
    {
        const auto t = juce::jlimit (0.0f, 1.0f, (x - lo) / (hi - lo));
        return t * t * (3.0f - 2.0f * t);
    }
}

void SpectralDucker::prepare (double sampleRate)
{
    fs = sampleRate;
    display.sampleRate = sampleRate;
    const int order = fs <= 50000.0 ? 11 : fs <= 100000.0 ? 12 : 13;   // immer rund 43 ms
    fftSize = 1 << order;
    hop = fftSize / 8;
    numBins = fftSize / 2 + 1;
    fft = std::make_unique<juce::dsp::FFT> (order);

    synthWindow.resize ((size_t) fftSize);
    scWindow.resize ((size_t) fftSize);
    float sumMain = 0.0f, sumSc = 0.0f;
    for (int i = 0; i < fftSize; ++i)
    {
        const auto hann = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / fftSize);
        synthWindow[(size_t) i] = (float) hann;
        scWindow[(size_t) i] = (float) hann;
        sumMain += synthWindow[(size_t) i];
        sumSc += scWindow[(size_t) i];
    }
    mainPowerNorm = 4.0f / (sumMain * sumMain);
    scPowerNorm = 4.0f / (sumSc * sumSc);

    for (size_t c = 0; c < 2; ++c)
    {
        mainRing[c].resize ((size_t) fftSize);
        scRing[c].resize ((size_t) fftSize);
        scDelay[c].resize ((size_t) hop);
        overlapRing[c].resize ((size_t) fftSize);
        mainSpec[c].resize ((size_t) fftSize * 2);
        scSpec[c].resize ((size_t) fftSize * 2);
        mainPower[c].resize ((size_t) numBins);
        scPower[c].resize ((size_t) numBins);
        gain[c].resize ((size_t) numBins);
    }

    binLog2.resize ((size_t) numBins);
    binRange.resize ((size_t) numBins);
    shownGain.assign ((size_t) numBins, 1.0f);
    loudnessWeight.resize ((size_t) numBins);
    const auto binHz = (float) (fs / fftSize);
    for (int k = 0; k < numBins; ++k)
    {
        const auto hz = std::max ((float) k, 0.5f) * binHz;
        binLog2[(size_t) k] = std::log2 (hz);
        loudnessWeight[(size_t) k] = hz * hz / (hz * hz + 120.0f * 120.0f);
    }

    buildLayout();

    for (int p = 0; p <= DisplayData::numPoints; ++p)
    {
        const auto t = ((float) p - 0.5f) / (float) (DisplayData::numPoints - 1);
        const auto hz = DisplayData::minHz * std::pow (DisplayData::maxHz / DisplayData::minHz, t);
        if (p < DisplayData::numPoints)
            displayPosition[(size_t) p] = juce::jlimit (1.0f, (float) (numBins - 2), DisplayData::minHz / binHz
                * std::pow (DisplayData::maxHz / DisplayData::minHz, (float) p / (float) (DisplayData::numPoints - 1)));
        displayBin[(size_t) p] = juce::jlimit (1, numBins - 1, juce::roundToInt (hz / binHz));
    }

    outputCoeff = 1.0f - std::exp (-1.0f / (0.01f * (float) fs));
    bypassStep = 1.0f / (0.02f * (float) fs);
    rangeDirty = true;
    reset();
}

void SpectralDucker::reset() noexcept
{
    for (size_t c = 0; c < 2; ++c)
    {
        std::fill (mainRing[c].begin(), mainRing[c].end(), 0.0f);
        std::fill (scRing[c].begin(), scRing[c].end(), 0.0f);
        std::fill (scDelay[c].begin(), scDelay[c].end(), 0.0f);
        std::fill (overlapRing[c].begin(), overlapRing[c].end(), 0.0f);
        reduction[c].fill (0.0f);
        mainSmooth[c].fill (silenceDb);
        for (auto& h : targetHistory[c]) h.fill (0.0f);
    }
    shownReduction.fill (0.0f);
    for (auto& h : shownHistory) h.fill (0.0f);
    pos = hopCount = historyIndex = 0;
    scPeak.fill (silenceDb);
    scReference.fill (referenceFloorDb);
    mainReference = silenceDb;
    energyIn = energyOut = makeupDb = 0.0f;
    smoothedMix = settings.mix;
    outputGain = juce::Decibels::decibelsToGain (settings.outputDb);
    bypassFade = settings.bypass ? 1.0f : 0.0f;
    display.clear();
}

void SpectralDucker::buildLayout()
{
    layout = {};
    auto& b = layout;
    constexpr int n = numBands;
    const auto binHz = (float) (fs / fftSize);
    const auto lo = std::log2 (25.0f);
    const auto hi = std::log2 (std::min (18000.0f, 0.45f * (float) fs));
    const auto step = (hi - lo) / (float) (n - 1);
    bandOctaves = step;

    for (int i = 0; i < n; ++i)
    {
        const auto cl = lo + step * (float) i;
        const auto c = std::exp2 (cl);
        // Dreiecksfilter, unten nie schmaler als die FFT auflösen kann
        const auto left  = std::min (std::exp2 (cl - step), c - 1.5f * binHz);
        const auto right = std::max (std::exp2 (cl + step), c + 1.5f * binHz);
        const int first = std::max (1, (int) std::ceil (left / binHz));
        const int last  = std::min (numBins - 1, (int) std::floor (right / binHz));

        b.centreLog2.push_back (cl);
        b.firstBin.push_back (first);
        b.weightStart.push_back ((int) b.weights.size());
        for (int k = first; k <= last; ++k)
        {
            const auto hz = (float) k * binHz;
            b.weights.push_back (std::max (0.0f, hz <= c ? (hz - left) / (c - left)
                                                         : (right - hz) / (right - c)));
        }
    }
    b.weightStart.push_back ((int) b.weights.size());

    // Kubischer B-Spline über log. Frequenz: glättet und interpoliert in einem, ohne Überschwingen
    b.splineIndex.resize ((size_t) numBins * 4);
    b.splineWeight.resize ((size_t) numBins * 4);
    for (int k = 0; k < numBins; ++k)
    {
        const auto x = juce::jlimit (0.0f, (float) (n - 1), (binLog2[(size_t) k] - lo) / step);
        const auto i = std::min ((int) x, n - 2);
        const auto t = x - (float) i;
        const float w[4] { (1 - t) * (1 - t) * (1 - t) / 6.0f,
                           (3 * t * t * t - 6 * t * t + 4) / 6.0f,
                           (-3 * t * t * t + 3 * t * t + 3 * t + 1) / 6.0f,
                           t * t * t / 6.0f };
        for (int j = 0; j < 4; ++j)
        {
            b.splineIndex[(size_t) (k * 4 + j)] = juce::jlimit (0, n - 1, i - 1 + j);
            b.splineWeight[(size_t) (k * 4 + j)] = w[j];
        }
    }
}

void SpectralDucker::setSettings (const Settings& s) noexcept
{
    auto differs = [] (float a, float b) { return ! juce::exactlyEqual (a, b); };
    if (differs (s.lowCutHz, settings.lowCutHz) || differs (s.highCutHz, settings.highCutHz)
        || differs (s.protectLowHz, settings.protectLowHz) || differs (s.protectHighHz, settings.protectHighHz)
        || s.protect != settings.protect)
        rangeDirty = true;
    settings = s;
}

float SpectralDucker::rangeWeight (float f) const noexcept
{
    constexpr float edge = 1.0f / 6.0f;     // Oktaven zu jeder Seite
    float w = 1.0f;
    const auto low = std::log2 (std::min (settings.lowCutHz, settings.highCutHz));
    const auto high = std::log2 (std::max (settings.lowCutHz, settings.highCutHz));
    if (low > std::log2 (20.5f))     w *= ramp (f, low - edge, low + edge);
    if (high < std::log2 (19500.0f)) w *= 1.0f - ramp (f, high - edge, high + edge);
    if (settings.protect)
    {
        const auto a = std::log2 (std::min (settings.protectLowHz, settings.protectHighHz));
        const auto b = std::log2 (std::max (settings.protectLowHz, settings.protectHighHz));
        // Flanken liegen außerhalb: der geschützte Bereich selbst bleibt vollständig unberührt
        w *= 1.0f - ramp (f, a - 2 * edge, a) * (1.0f - ramp (f, b, b + 2 * edge));
    }
    return w;
}

void SpectralDucker::updateRangeWeights() noexcept
{
    const auto& b = layout;
    for (int k = 0; k < numBins; ++k)
        binRange[(size_t) k] = rangeWeight (binLog2[(size_t) k]);
    for (int i = 0; i < numBands; ++i)
        bandRange[(size_t) i] = rangeWeight (b.centreLog2[(size_t) i]);
    rangeDirty = false;
}

void SpectralDucker::bandLevels (const std::vector<float>& power, Bands& db) const noexcept
{
    const auto& b = layout;
    for (int i = 0; i < numBands; ++i)
    {
        const auto start = b.weightStart[(size_t) i], end = b.weightStart[(size_t) i + 1];
        const auto first = b.firstBin[(size_t) i];
        float sum = 0.0f;
        for (int j = start; j < end; ++j)
            sum += b.weights[(size_t) j] * power[(size_t) (first + j - start)];
        db[(size_t) i] = powerToDb (sum);
    }
}

void SpectralDucker::process (float* const* main, int numMain,
                              const float* const* sc, int numSc, int numSamples) noexcept
{
    numMain = std::min (numMain, 2);
    numSc = sc == nullptr ? 0 : std::min (numSc, 2);
    if (numMain < 1) return;
    activeMain = numMain;
    activeSc = numSc;

    auto clean = [] (float x) noexcept { return std::isfinite (x) ? juce::jlimit (-64.0f, 64.0f, x) : 0.0f; };
    const auto targetGain = juce::Decibels::decibelsToGain (settings.outputDb);
    float peak = 0.0f;
    auto scopePos = display.scopePosition.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        outputGain += outputCoeff * (targetGain - outputGain);
        bypassFade = juce::jlimit (0.0f, 1.0f, bypassFade + (settings.bypass ? bypassStep : -bypassStep));

        float mono = 0.0f;
        for (int c = 0; c < 2; ++c)
        {
            float s = 0.0f;
            if (numSc > 0)
                s = clean (sc[std::min (c, numSc - 1)][i]);
            scRing[(size_t) c][(size_t) pos] = std::exchange (scDelay[(size_t) c][(size_t) hopCount], s);
            peak = std::max (peak, std::abs (s));
            mono += 0.5f * s;
        }
        display.scope[(size_t) scopePos].store (mono, std::memory_order_relaxed);
        scopePos = (scopePos + 1) % DisplayData::scopeSize;
        for (int c = 0; c < numMain; ++c)
        {
            auto& ring = mainRing[(size_t) c][(size_t) pos];
            auto& ola = overlapRing[(size_t) c][(size_t) pos];
            const auto dry = ring;                         // exakt um die Latenz verzögert
            const auto wet = ola * outputGain;
            ring = clean (main[c][i]);
            ola = 0.0f;
            main[c][i] = bypassFade >= 1.0f ? dry : wet + bypassFade * (dry - wet);
        }

        if (++pos == fftSize) pos = 0;
        if (++hopCount == hop)
        {
            hopCount = 0;
            processFrame();
        }
    }

    display.scopePosition.store (scopePos, std::memory_order_release);
    if (peak > display.sidechainPeak.load (std::memory_order_relaxed))
        display.sidechainPeak.store (peak, std::memory_order_relaxed);
}

void SpectralDucker::processFrame() noexcept
{
    if (rangeDirty) updateRangeWeights();

    constexpr int nb = numBands;
    const auto frameSec = (float) (hop / fs);
    const bool stereo = activeMain == 2;
    const int channels = stereo ? 2 : 1;

    // --- 1. Fensterung und FFT ------------------------------------------------------------
    auto load = [this] (const std::vector<float>& ring, const std::vector<float>& win, std::vector<float>& dst)
    {
        const auto tail = fftSize - pos;
        for (int i = 0; i < tail; ++i)       dst[(size_t) i] = ring[(size_t) (pos + i)] * win[(size_t) i];
        for (int i = tail; i < fftSize; ++i) dst[(size_t) i] = ring[(size_t) (i - tail)] * win[(size_t) i];
        std::fill (dst.begin() + fftSize, dst.end(), 0.0f);
        fft->performRealOnlyForwardTransform (dst.data(), true);
    };
    auto powers = [this] (const std::vector<float>& spec, std::vector<float>& p, float norm)
    {
        for (int k = 0; k < numBins; ++k)
        {
            const auto re = spec[(size_t) k * 2], im = spec[(size_t) k * 2 + 1];
            p[(size_t) k] = (re * re + im * im) * norm;
        }
    };

    for (int c = 0; c < channels; ++c)
        load (mainRing[(size_t) c], synthWindow, mainSpec[(size_t) c]);
    for (int c = 0; c < channels; ++c)
        powers (mainSpec[(size_t) c], mainPower[(size_t) c], mainPowerNorm);

    if (activeSc == 2)
    {
        load (scRing[0], scWindow, scSpec[0]);
        load (scRing[1], scWindow, scSpec[1]);
        powers (scSpec[0], scPower[0], scPowerNorm);
        powers (scSpec[1], scPower[1], scPowerNorm);
    }
    else if (activeSc == 1)
    {
        load (scRing[0], scWindow, scSpec[0]);
        powers (scSpec[0], scPower[0], scPowerNorm);
        std::copy (scPower[0].begin(), scPower[0].end(), scPower[1].begin());
    }
    else
    {
        for (auto& p : scPower) std::fill (p.begin(), p.end(), 0.0f);
    }

    // Beide Kanäle bekommen denselben Detektor: geduckt wird über die ganze Stereobreite, die Balance bleibt stehen
    for (int k = 0; k < numBins; ++k)
        scPower[0][(size_t) k] = scPower[1][(size_t) k] = 0.5f * (scPower[0][(size_t) k] + scPower[1][(size_t) k]);

    // --- 2. Bandpegel und langsame Bezugspegel --------------------------------------------
    std::array<Bands, 2> scDb, mainDb;
    float mainMax = silenceDb;
    const auto mainFall = 1.0f - std::exp (-frameSec / 0.15f);
    for (int c = 0; c < channels; ++c)
    {
        bandLevels (scPower[(size_t) c], scDb[(size_t) c]);
        bandLevels (mainPower[(size_t) c], mainDb[(size_t) c]);
        for (int i = 0; i < nb; ++i)
        {
            const auto n = (size_t) i;
            auto& m = mainSmooth[(size_t) c][n];
            const auto x = mainDb[(size_t) c][n];
            m = x > m ? x : m + mainFall * (x - m);
            mainMax = std::max (mainMax, m);
        }
    }
    const auto fall = referenceFallDbPerSec * frameSec;

    // Jedes Band misst sich an der lautesten Stelle in seiner Nähe. Laute Hi-Hats rechnen so die Kick nicht leise.
    for (int i = 0; i < nb; ++i)
    {
        const auto n = (size_t) i;
        const auto level = bandRange[n] > 0.5f ? scDb[0][n] : silenceDb;
        scPeak[n] = std::max (level, scPeak[n] - fall);
        scReference[n] = std::max (scPeak[n], referenceFloorDb);
    }
    const auto drop = referenceSlope * bandOctaves;
    for (int i = 1; i < nb; ++i)      scReference[(size_t) i] = std::max (scReference[(size_t) i], scReference[(size_t) i - 1] - drop);
    for (int i = nb - 2; i >= 0; --i) scReference[(size_t) i] = std::max (scReference[(size_t) i], scReference[(size_t) i + 1] - drop);
    mainReference = std::max ({ mainMax, mainReference - fall, referenceFloorDb - 10.0f });

    // --- 3. Zielabsenkung, Attack/Release --------------------------------------------------
    const auto depth = settings.amount * maxDepthDb;
    const auto attack  = 1.0f - std::exp (-frameSec / (0.001f * std::max (0.1f, settings.attackMs)));
    const auto release = 1.0f - std::exp (-frameSec / (0.001f * std::max (1.0f, settings.releaseMs)));
    historyIndex = (historyIndex + 1) % 3;

    for (int c = 0; c < channels; ++c)
    {
        for (int i = 0; i < nb; ++i)
        {
            const auto n = (size_t) i;
            const auto level = scDb[(size_t) c][n];
            // Gerade Kennlinie: die Absenkung zeichnet das Spektrum des Sidechains nach
            const auto drive = juce::jlimit (0.0f, 1.0f, (level - scReference[n] + driveRangeDb) / driveRangeDb)
                             * ramp (level, gateLowDb, gateHighDb);
            // Wo der Hauptkanal praktisch nichts hat, gibt es nichts zu verdecken
            const auto overlap = ramp (mainSmooth[(size_t) c][n], mainReference - 60.0f, mainReference - 36.0f);
            auto& hist = targetHistory[(size_t) c];
            hist[(size_t) historyIndex][n] = depth * drive * overlap;
            if (c == 0)
            {
                // Nur fuer die Anzeige: dieselbe Absenkung, auch wenn auf der eigenen Spur gerade nichts klingt
                shownHistory[(size_t) historyIndex][n] = depth * drive;
                const auto aim = std::max ({ shownHistory[0][n], shownHistory[1][n], shownHistory[2][n] });
                auto& v = shownReduction[n];
                v += (aim > v ? attack : release) * (aim - v);
                if (v < 1.0e-5f) v = 0.0f;
            }

            // Kurzes Halten (3 Frames, 16 ms) nimmt tieffrequentes Flattern aus dem Detektor
            const auto target = std::max ({ hist[0][n], hist[1][n], hist[2][n] });
            auto& r = reduction[(size_t) c][n];
            r += (target > r ? attack : release) * (target - r);
            if (r < 1.0e-5f) r = 0.0f;
        }
    }

    // --- 4. Verstärkung pro Bin -------------------------------------------------------------
    smoothedMix += (1.0f - std::exp (-frameSec / 0.02f)) * (settings.mix - smoothedMix);
    if (std::abs (settings.mix - smoothedMix) < 1.0e-4f) smoothedMix = settings.mix;

    for (int k = 0; k < numBins; ++k)
    {
        const auto* idx = &layout.splineIndex[(size_t) k * 4];
        const auto* w = &layout.splineWeight[(size_t) k * 4];
        const auto db = (shownReduction[(size_t) idx[0]] * w[0] + shownReduction[(size_t) idx[1]] * w[1]
                       + shownReduction[(size_t) idx[2]] * w[2] + shownReduction[(size_t) idx[3]] * w[3]) * binRange[(size_t) k];
        shownGain[(size_t) k] = 1.0f + smoothedMix * ((db > 0.0f ? std::exp (-db * dbToNeper) : 1.0f) - 1.0f);
    }

    float eIn = 0.0f, eOut = 0.0f;
    for (int c = 0; c < channels; ++c)
    {
        const auto& r = reduction[(size_t) c];
        for (int k = 0; k < numBins; ++k)
        {
            const auto* idx = &layout.splineIndex[(size_t) k * 4];
            const auto* w = &layout.splineWeight[(size_t) k * 4];
            const auto db = (r[(size_t) idx[0]] * w[0] + r[(size_t) idx[1]] * w[1]
                           + r[(size_t) idx[2]] * w[2] + r[(size_t) idx[3]] * w[3]) * binRange[(size_t) k];
            const auto g = db > 0.0f ? std::exp (-db * dbToNeper) : 1.0f;
            gain[(size_t) c][(size_t) k] = g;
            const auto e = mainPower[(size_t) c][(size_t) k] * loudnessWeight[(size_t) k];
            eIn += e;
            eOut += e * g * g;
        }
    }

    const auto slow = 1.0f - std::exp (-frameSec / 3.0f);
    if (eIn > 1.0e-7f)                       // in Pausen einfrieren
    {
        energyIn += slow * (eIn - energyIn);
        energyOut += slow * (eOut - energyOut);
    }
    const auto wanted = settings.autoGain && energyOut > 0.0f
                      ? juce::jlimit (0.0f, maxMakeupDb, powerToDb (energyIn) - powerToDb (energyOut)) : 0.0f;
    makeupDb += (1.0f - std::exp (-frameSec / 0.3f)) * (wanted - makeupDb);
    if (std::abs (wanted - makeupDb) < 1.0e-4f) makeupDb = wanted;
    const auto makeup = std::exp (makeupDb * dbToNeper);

    // --- 5. Anwenden, inverse FFT, Overlap-Add ----------------------------------------------
    for (int c = 0; c < channels; ++c)
    {
        const auto& g = gain[(size_t) c];
        auto& spec = mainSpec[(size_t) c];
        for (int k = 0; k < numBins; ++k)
        {
            // Dry liegt im selben Spektrum: der Mix kann keinen Kammfilter erzeugen
            const auto total = 1.0f + smoothedMix * (g[(size_t) k] * makeup - 1.0f);
            spec[(size_t) k * 2] *= total;
            spec[(size_t) k * 2 + 1] *= total;
        }
    }
    for (int c = 0; c < channels; ++c)
    {
        auto& spec = mainSpec[(size_t) c];
        for (int k = 1; k < fftSize / 2; ++k)       // konjugiert-symmetrische Hälfte
        {
            spec[(size_t) (fftSize - k) * 2] = spec[(size_t) k * 2];
            spec[(size_t) (fftSize - k) * 2 + 1] = -spec[(size_t) k * 2 + 1];
        }
        fft->performRealOnlyInverseTransform (spec.data());
        auto& ola = overlapRing[(size_t) c];
        const auto tail = fftSize - pos;
        for (int i = 0; i < tail; ++i)       ola[(size_t) (pos + i)] += (1.0f / 3.0f) * spec[(size_t) i] * synthWindow[(size_t) i];
        for (int i = tail; i < fftSize; ++i) ola[(size_t) (i - tail)] += (1.0f / 3.0f) * spec[(size_t) i] * synthWindow[(size_t) i];
    }

    publishDisplay();
}

void SpectralDucker::publishDisplay() noexcept
{
    const int channels = activeMain;
    float maxRed = 0.0f;
    for (int p = 0; p < DisplayData::numPoints; ++p)
    {
        const auto a = displayBin[(size_t) p], b = std::max (a + 1, displayBin[(size_t) p + 1]);
        float s = 0.0f, m = 0.0f, g = 1.0f;
        for (int k = a; k < std::min (b, numBins); ++k) g = std::min (g, shownGain[(size_t) k]);
        for (int k = a; k < std::min (b, numBins); ++k)
            for (int c = 0; c < channels; ++c)
            {
                s = std::max (s, scPower[(size_t) c][(size_t) k]);
                m = std::max (m, mainPower[(size_t) c][(size_t) k]);
            }
        auto scValue = powerToDb (s), mainValue = powerToDb (m);
        if (b - a <= 2)     // unten liegen mehrere Bildpunkte in einem Bin: weich überblenden
        {
            const auto k = (int) displayPosition[(size_t) p];
            const auto t = displayPosition[(size_t) p] - (float) k;
            auto blend = [&] (auto& v, auto&& pick)
            {
                float x0 = v[0][(size_t) k], x1 = v[0][(size_t) k + 1];
                if (channels > 1) { x0 = pick (x0, v[1][(size_t) k]); x1 = pick (x1, v[1][(size_t) k + 1]); }
                return std::pair<float, float> (x0, x1);
            };
            const auto larger = [] (float x, float y) { return std::max (x, y); };
            const auto ps = blend (scPower, larger), pm = blend (mainPower, larger);
            scValue = powerToDb (ps.first) * (1 - t) + powerToDb (ps.second) * t;
            mainValue = powerToDb (pm.first) * (1 - t) + powerToDb (pm.second) * t;
            g = shownGain[(size_t) k] * (1 - t) + shownGain[(size_t) k + 1] * t;
        }
        const auto red = settings.bypass ? 0.0f : -20.0f * std::log10 (std::max (g, 1.0e-4f));
        maxRed = std::max (maxRed, red);
        display.sidechainDb[(size_t) p].store (scValue, std::memory_order_relaxed);
        display.mainDb[(size_t) p].store (mainValue, std::memory_order_relaxed);
        display.reductionDb[(size_t) p].store (red, std::memory_order_relaxed);
    }
    display.maxReductionDb.store (maxRed, std::memory_order_relaxed);
}
}
