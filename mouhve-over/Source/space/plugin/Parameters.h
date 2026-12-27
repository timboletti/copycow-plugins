#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/SpectralDucker.h"

namespace spaceduck
{
namespace ids
{
    inline constexpr auto amount = "amount", attack = "attack", release = "release",
        lowCut = "lowCut", highCut = "highCut", mix = "mix", output = "output",
        protect = "protect", protectLow = "protectLow",
        protectHigh = "protectHigh", autoGain = "autoGain", bypass = "bypass";
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** Hält die atomaren Zeiger, damit der Audio-Thread keine Namen nachschlagen muss. */
class ParameterReader
{
public:
    explicit ParameterReader (juce::AudioProcessorValueTreeState&);
    Settings read() const noexcept;

private:
    std::atomic<float> *amount, *attack, *release, *lowCut, *highCut, *mix, *output,
        *protect, *protectLow, *protectHigh, *autoGain, *bypass;
};
}
