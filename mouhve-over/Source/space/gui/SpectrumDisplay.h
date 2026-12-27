#pragma once
#include <juce_dsp/juce_dsp.h>
#include "shared/LookAndFeel.h"
#include "plugin/PluginProcessor.h"

namespace spaceduck
{
/** Weidezaun: die Latten sinken, wo abgesenkt wird, das Sidechain-Spektrum geht durch die Lücke. Cut- und Protect-Grenzen sind ziehbar. */
class SpectrumDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    SpectrumDisplay (SpaceDuckProcessor&, ducks::DuckLookAndFeel&);
    void update (float seconds);

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    static constexpr int numPickets = 32;
    /** Wie tief der Zaun bei einer Absenkung sinkt, 0..1. Kleine Werte sind gespreizt, 30 dB = 1. */
    static float sinkFor (float reductionDb) noexcept { return (1.0f - std::exp (-juce::jlimit (0.0f, 30.0f, reductionDb) / 9.0f)) / (1.0f - std::exp (-30.0f / 9.0f)); }

private:
    enum Handle { none = -1, low, high, protectLow, protectHigh, protectBody };
    juce::Rectangle<float> plot() const;
    float xForHz (float) const;
    float hzForX (float) const;
    float value (Handle h) const { return params[(size_t) h]->convertFrom0to1 (params[(size_t) h]->getValue()); }
    void setValue (Handle, float hz);
    Handle handleAt (juce::Point<float>) const;
    bool protectOn() const { return protectParam->getValue() > 0.5f; }

    SpaceDuckProcessor& processor;
    ducks::DuckLookAndFeel& look;
    std::array<juce::RangedAudioParameter*, 4> params;
    juce::RangedAudioParameter* protectParam;
    std::array<float, DisplayData::numPoints> sc, red;
    float quietSeconds = 10.0f;

    // Feine Bassanalyse: rund 170 ms statt 43 ms, damit der Grundton der Kick als Spitze zu sehen ist
    void analyseBass();
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> buffer, window;
    std::array<float, DisplayData::numPoints> bass {};
    Handle hover = none, drag = none;
    float dragStartHz = 0, dragStartLow = 0, dragStartHigh = 0;
};

class LevelMeter : public juce::Component
{
public:
    LevelMeter (SpaceDuckProcessor& p, ducks::DuckLookAndFeel& l) : processor (p), look (l) {}
    void update (float seconds);
    void paint (juce::Graphics&) override;
private:
    SpaceDuckProcessor& processor;
    ducks::DuckLookAndFeel& look;
    float level = -90.0f, hold = -90.0f, holdAge = 0.0f;
};
}
