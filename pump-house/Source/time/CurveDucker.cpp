#include "CurveDucker.h"
#include <cmath>

namespace timeduck
{
void CurveDucker::prepare (double sampleRate)
{
    fs = sampleRate;
    display.sampleRate = sampleRate;
    const juce::dsp::ProcessSpec spec { fs, 512, 2 };
    for (auto* f : { &lowSplit, &highSplit, &lowAllpass }) f->prepare (spec);
    lowAllpass.setType (juce::dsp::LinkwitzRileyFilterType::allpass);
    paramCoeff = 1.0f - std::exp (-1.0f / (0.015f * (float) fs));
    fadeStep = 1.0f / (0.02f * (float) fs);
    reset();
}

void CurveDucker::reset() noexcept
{
    for (auto* f : { &lowSplit, &highSplit, &lowAllpass }) f->reset();
    freePhase = internalBeats = lastHostBeats = 0.0;
    wasPlaying = primed = false;
    filterCountdown = 0;
    lastBin = -1;
    binBefore = binAfter = 0.0f;
}

void CurveDucker::setCurve (const Curve& c) noexcept
{
    for (int i = 0; i <= tableSize; ++i)
        table[(size_t) i].store (c.valueAt ((float) i / (float) tableSize), std::memory_order_relaxed);
}

float CurveDucker::warp (float p, float skew) noexcept
{
    return std::abs (skew) < 0.001f ? p : std::pow (p, std::exp2 (-2.0f * skew));
}

float CurveDucker::curveAt (float p) const noexcept
{
    const auto x = juce::jlimit (0.0f, 1.0f, warp (p, skewNow)) * (float) tableSize;
    const auto i = juce::jmin ((int) x, tableSize - 1);
    const auto a = table[(size_t) i].load (std::memory_order_relaxed);
    const auto b = table[(size_t) i + 1].load (std::memory_order_relaxed);
    return a + (b - a) * (x - (float) i);
}

float CurveDucker::depth (float curve, float amount) noexcept
{
    const auto linear = juce::jmax (0.0f, 1.0f - amount * (1.0f - curve));
    return std::pow (linear, 1.0f + 2.0f * amount);
}

void CurveDucker::process (float* const* audio, int numChannels, int numSamples, const Transport& host) noexcept
{
    numChannels = juce::jmin (numChannels, 2);
    if (numChannels < 1) return;

    const bool lowOn = settings.lowCutHz > 20.5f, highOn = settings.highCutHz < 19500.0f;
    const bool rangeOn = lowOn || highOn;
    const auto nyquistLimit = 0.45f * (float) fs;
    const auto low = juce::jmin (settings.lowCutHz, settings.highCutHz), high = juce::jmax (settings.lowCutHz, settings.highCutHz);
    const auto lowTarget = lowOn ? juce::jmin (low, nyquistLimit) : 5.0f;
    const auto highTarget = highOn ? juce::jmin (high, nyquistLimit) : juce::jmin (20000.0f, nyquistLimit);
    const auto outputTarget = juce::Decibels::decibelsToGain (settings.outputDb);

    // Zwei gleiche Glättungsstufen verzögern zusammen um knapp smoothMs. Diese Zeit wird vorgezogen,
    // deshalb sitzt die Mitte jeder Flanke genau auf der gezeichneten Position.
    const auto smoothSec = 0.001f * juce::jmax (0.5f, settings.smoothMs);
    const auto smoothCoeff = 1.0f - std::exp (-1.0f / (0.5f * smoothSec * (float) fs));
    const auto lagSec = 0.839 * (double) smoothSec;      // hier erreicht eine Flanke ihre halbe Höhe

    const auto bpm = host.bpm > 1.0 && std::isfinite (host.bpm) ? host.bpm : 120.0;
    const auto beatsPerSample = bpm / (60.0 * fs);
    const auto cycle = juce::jmax (0.01, (double) settings.cycleBeats);

    // Songposition nur übernehmen, wenn sie sich bewegt. Sonst zählt der eigene Takt im Host-Tempo weiter,
    // damit Sync auch bei gestopptem Host oder ohne Songposition hörbar bleibt.
    const bool usable = host.valid && std::isfinite (host.beats);
    const bool moved = usable && ! juce::exactlyEqual (host.beats, lastHostBeats);
    const bool started = usable && host.playing && ! wasPlaying;
    const auto hostBeats = moved || started ? host.beats : internalBeats;
    if (usable) lastHostBeats = host.beats;
    const auto freeStep = (double) settings.rateHz / fs;

    // Beim Start der Wiedergabe beginnt auch der freie Modus vorn, damit jeder Export gleich klingt
    if (host.playing && ! wasPlaying) freePhase = 0.0;
    wasPlaying = host.playing;

    if (! primed)
    {
        amountNow = settings.amount;
        outputNow = outputTarget;
        skewNow = settings.skew;
        lowNow = lowTarget;
        highNow = highTarget;
        rangeFade = rangeOn ? 1.0f : 0.0f;
        bypassFade = settings.bypass ? 1.0f : 0.0f;
    }

    double phase = 0.0;
    float gain = 1.0f;
    auto scopePos = display.scopePosition.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        phase = settings.sync ? (hostBeats + beatsPerSample * (i + lagSec * fs)) / cycle
                              : freePhase + lagSec * settings.rateHz;
        phase += (double) settings.phase;
        phase -= std::floor (phase);
        freePhase += freeStep;
        if (freePhase >= 1.0) freePhase -= std::floor (freePhase);

        amountNow += paramCoeff * (settings.amount - amountNow);
        outputNow += paramCoeff * (outputTarget - outputNow);
        skewNow += paramCoeff * (settings.skew - skewNow);
        rangeFade = juce::jlimit (0.0f, 1.0f, rangeFade + (rangeOn ? fadeStep : -fadeStep));
        bypassFade = juce::jlimit (0.0f, 1.0f, bypassFade + (settings.bypass ? fadeStep : -fadeStep));

        const auto target = depth (curveAt ((float) phase), amountNow);      // vor der Glättung, damit die Flanken auf dem Raster bleiben
        if (! primed) { smooth1 = smooth2 = target; primed = true; }
        smooth1 += smoothCoeff * (target - smooth1);
        smooth2 += smoothCoeff * (smooth1 - smooth2);
        gain = smooth2;

        const bool filtering = rangeFade > 0.0f;
        if (--filterCountdown <= 0)
        {
            filterCountdown = filterInterval;
            constexpr float glide = 0.08f;
            lowNow *= std::pow (lowTarget / lowNow, glide);
            highNow *= std::pow (highTarget / highNow, glide);
            lowSplit.setCutoffFrequency (lowNow);
            highSplit.setCutoffFrequency (highNow);
            lowAllpass.setCutoffFrequency (highNow);
        }

        float peakIn = 0.0f, peakOut = 0.0f, mono = 0.0f;
        for (int c = 0; c < numChannels; ++c)
        {
            auto x = audio[c][i];
            if (! std::isfinite (x)) x = 0.0f;
            auto wet = x * gain;

            // Filter laufen immer mit, damit beim Einschalten kein Einschwingen hörbar wird
            float below = 0.0f, rest = 0.0f, middle = 0.0f, above = 0.0f;
            lowSplit.processSample (c, x, below, rest);
            highSplit.processSample (c, rest, middle, above);
            below = lowAllpass.processSample (c, below);
            if (filtering) wet += rangeFade * (below + middle * gain + above - wet);

            wet *= outputNow;
            const auto y = wet + bypassFade * (x - wet);
            audio[c][i] = y;
            peakIn = juce::jmax (peakIn, std::abs (x));
            mono += x;
            peakOut = juce::jmax (peakOut, std::abs (y));
        }

        display.scope[(size_t) scopePos].store (mono / (float) numChannels, std::memory_order_relaxed);
        scopePos = (scopePos + 1) % Display::scopeSize;

        // Anzeige: hörbare Position ohne den Glättungs-Vorlauf
        auto shown = phase - (settings.sync ? lagSec * fs * beatsPerSample / cycle : lagSec * settings.rateHz);
        shown -= std::floor (shown);
        const auto bin = juce::jmin (numBins - 1, (int) (shown * numBins));
        if (bin != lastBin)
        {
            if (lastBin >= 0)
            {
                // Bei schnellen Zyklen werden Fächer übersprungen, die Lücke wird mitgefüllt
                for (int b = lastBin, n = 0; b != bin && n < numBins; b = (b + 1) % numBins, ++n)
                {
                    display.before[(size_t) b].store (binBefore, std::memory_order_relaxed);
                    display.after[(size_t) b].store (binAfter, std::memory_order_relaxed);
                }
            }
            lastBin = bin;
            binBefore = binAfter = 0.0f;
        }
        binBefore = juce::jmax (binBefore, peakIn);
        binAfter = juce::jmax (binAfter, peakOut);
        phase = shown;
    }

    internalBeats = hostBeats + beatsPerSample * numSamples;
    display.phase.store ((float) phase, std::memory_order_relaxed);
    display.gain.store (settings.bypass ? 1.0f : gain, std::memory_order_relaxed);
    display.scopePosition.store (scopePos, std::memory_order_release);
}
}
