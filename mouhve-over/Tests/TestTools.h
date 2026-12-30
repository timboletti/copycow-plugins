#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "shared/Presets.h"
#include <chrono>
#include <iostream>
#include <random>

using Audio = juce::AudioBuffer<float>;
extern int failures, checks, allocations;
extern bool countAllocations;
extern std::function<void()> beforePicture;       // laeuft kurz vor dem Bild, damit die Pegel stehen

inline void check (bool ok, const juce::String& what, const juce::String& measured = {})
{
    ++checks;
    if (! ok) ++failures;
    std::cout << (ok ? "  ok    " : "  FEHLER ") << what << (measured.isEmpty() ? "" : "   [" + measured + "]") << std::endl;
}
inline juce::String dB (double v) { return juce::String (v, 2) + " dB"; }
inline double toDb (double v) { return 20.0 * std::log10 (std::max (v, 1e-12)); }

inline Audio noise (int ch, int n, float amp, unsigned seed)
{
    Audio b (ch, n);
    std::mt19937 rng (seed);
    std::normal_distribution<float> d (0.0f, amp);
    for (int c = 0; c < ch; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, d (rng));
    return b;
}
inline Audio sine (int ch, int n, double fs, double hz, float amp)
{
    Audio b (ch, n);
    for (int c = 0; c < ch; ++c) for (int i = 0; i < n; ++i)
        b.setSample (c, i, amp * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / fs));
    return b;
}

inline double rms (const Audio& b, int ch, int a, int z)
{
    double s = 0; for (int i = a; i < z; ++i) s += juce::square ((double) b.getSample (ch, i));
    return std::sqrt (s / (z - a));
}
/** Restfehler gegen das um die Latenz verschobene Original, relativ zum Signal. */
inline double nullDepth (const Audio& in, const Audio& out, int latency, int from)
{
    double e = 0, s = 0;
    for (int c = 0; c < in.getNumChannels(); ++c)
        for (int i = std::max (from, latency); i < in.getNumSamples(); ++i)
        {
            const double x = in.getSample (c, i - latency);
            e += juce::square (out.getSample (c, i) - x);
            s += x * x;
        }
    return 10.0 * std::log10 (std::max (e, 1e-30) / s);
}
/** Mittlere Leistung in einem Frequenzbereich (Hann, gemittelt). */
inline double bandPower (const Audio& b, int ch, double fs, double lo, double hi, int from)
{
    constexpr int order = 13, n = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> d (n * 2);
    double sum = 0; int frames = 0;
    for (int p = from; p + n <= b.getNumSamples(); p += n / 2)
    {
        std::fill (d.begin(), d.end(), 0.0f);
        for (int i = 0; i < n; ++i)
            d[(size_t) i] = b.getSample (ch, p + i) * (0.5f - 0.5f * (float) std::cos (juce::MathConstants<double>::twoPi * i / n));
        fft.performFrequencyOnlyForwardTransform (d.data(), true);
        for (int k = (int) std::ceil (lo * n / fs); k <= (int) (hi * n / fs); ++k) sum += juce::square ((double) d[(size_t) k]);
        ++frames;
    }
    return 10.0 * std::log10 (std::max (sum / std::max (1, frames), 1e-30));
}


/** Bedient jeden Schalter und jedes Wertefeld eines Editors und prueft, dass genau der richtige Parameter reagiert. */
void editorTests (juce::AudioProcessorEditor&, juce::AudioProcessorValueTreeState&, std::map<juce::String, const char*> switches);
/** Laedt jedes Werkspreset und vergleicht mit den frueheren. */
void factoryTests (juce::AudioProcessor&, juce::AudioProcessorValueTreeState&, ducks::PresetManager&, std::function<juce::String()> extra, const std::vector<ducks::PresetManager::Factory>& former);
/** Standbild fuer die Sichtpruefung, wahlweise verkleinert oder ausgeschaltet. */
void writeSnapshot (juce::AudioProcessorEditor&, const juce::StringArray& args, const juce::File&);
void spaceDuckTests();
int spaceDuckTool (const juce::StringArray&);
