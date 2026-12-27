#include "Parameters.h"
#include "shared/ParameterTools.h"

namespace spaceduck
{
using namespace juce;
using namespace ducks;

AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    const NormalisableRange<float> percent (0.0f, 100.0f, 0.1f);

    layout.add (makeFloat (ids::amount, "Amount", percent, 45.0f, percentText, number));
    layout.add (makeFloat (ids::attack, "Attack", logRange (1.0f, 250.0f), 2.0f, msText, timeNumber));
    layout.add (makeFloat (ids::release, "Release", logRange (10.0f, 2000.0f), 120.0f, msText, timeNumber));
    layout.add (makeFloat (ids::lowCut, "Low Cut", logRange (20.0f, 20000.0f), 20.0f, hzText, number));
    layout.add (makeFloat (ids::highCut, "High Cut", logRange (20.0f, 20000.0f), 20000.0f, hzText, number));
    layout.add (makeFloat (ids::mix, "Mix", percent, 100.0f, percentText, number));
    layout.add (makeFloat (ids::output, "Output", { -24.0f, 12.0f, 0.01f }, 0.0f, dbText, number));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::protect, 1 }, "Protect", false));
    layout.add (makeFloat (ids::protectLow, "Protect Low", logRange (20.0f, 20000.0f), 200.0f, hzText, number));
    layout.add (makeFloat (ids::protectHigh, "Protect High", logRange (20.0f, 20000.0f), 500.0f, hzText, number));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::autoGain, 1 }, "Auto Gain", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bypass, 1 }, "Bypass", false));
    return layout;
}

ParameterReader::ParameterReader (AudioProcessorValueTreeState& s)
    : amount (s.getRawParameterValue (ids::amount)), attack (s.getRawParameterValue (ids::attack)),
      release (s.getRawParameterValue (ids::release)), lowCut (s.getRawParameterValue (ids::lowCut)),
      highCut (s.getRawParameterValue (ids::highCut)), mix (s.getRawParameterValue (ids::mix)),
      output (s.getRawParameterValue (ids::output)),
      protect (s.getRawParameterValue (ids::protect)), protectLow (s.getRawParameterValue (ids::protectLow)),
      protectHigh (s.getRawParameterValue (ids::protectHigh)), autoGain (s.getRawParameterValue (ids::autoGain)),
      bypass (s.getRawParameterValue (ids::bypass))
{
}

Settings ParameterReader::read() const noexcept
{
    Settings s;
    s.amount = amount->load() * 0.01f;
    s.attackMs = attack->load();
    s.releaseMs = release->load();
    s.lowCutHz = lowCut->load();
    s.highCutHz = highCut->load();
    s.mix = mix->load() * 0.01f;
    s.outputDb = output->load();
    s.protect = protect->load() > 0.5f;
    s.protectLowHz = protectLow->load();
    s.protectHighHz = protectHigh->load();
    s.autoGain = autoGain->load() > 0.5f;
    s.bypass = bypass->load() > 0.5f;
    return s;
}
}
