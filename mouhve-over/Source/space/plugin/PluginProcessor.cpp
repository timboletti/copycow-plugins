#include "PluginProcessor.h"
#include "SpacePresets.h"
#include "gui/PluginEditor.h"
#include "shared/LookChoice.h"

using namespace spaceduck;

SpaceDuckProcessor::SpaceDuckProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "SpaceDuckState", spaceduck::createParameterLayout()),
      presets (state, "MOOVE OVER", "SPACE DUCK", spaceduck::factoryPresets())
{
    bypassParameter = state.getParameter (spaceduck::ids::bypass);
    ducks::appearance::startWithLastLook (state.state, getName());
}

bool SpaceDuckProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    const auto out = l.getMainOutputChannelSet();
    if ((out != mono && out != stereo) || l.getMainInputChannelSet() != out) return false;
    if (l.inputBuses.size() < 2) return true;
    const auto sc = l.getChannelSet (true, 1);
    return sc.isDisabled() || sc == mono || sc == stereo;
}

void SpaceDuckProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setSettings (reader.read());
    engine.prepare (sampleRate);
    setLatencySamples (engine.getLatencySamples());
}

double SpaceDuckProcessor::getTailLengthSeconds() const
{
    return getSampleRate() > 0.0 ? engine.getLatencySamples() / getSampleRate() : 0.0;
}

bool SpaceDuckProcessor::isSidechainConnected() const
{
    const auto* bus = getBus (true, 1);
    return bus != nullptr && bus->isEnabled();
}

void SpaceDuckProcessor::run (juce::AudioBuffer<float>& buffer, bool forceBypass) noexcept
{
    const juce::ScopedNoDenormals noDenormals;
    auto settings = reader.read();
    settings.bypass = settings.bypass || forceBypass;
    engine.setSettings (settings);

    auto main = getBusBuffer (buffer, false, 0);
    if (isSidechainConnected())
    {
        const auto sc = getBusBuffer (buffer, true, 1);
        engine.process (main.getArrayOfWritePointers(), main.getNumChannels(),
                        sc.getArrayOfReadPointers(), sc.getNumChannels(), buffer.getNumSamples());
    }
    else
    {
        engine.process (main.getArrayOfWritePointers(), main.getNumChannels(), nullptr, 0, buffer.getNumSamples());
    }
}

void SpaceDuckProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, false); }
void SpaceDuckProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, true); }

juce::AudioProcessorEditor* SpaceDuckProcessor::createEditor() { return new SpaceDuckEditor (*this); }

void SpaceDuckProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (const auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void SpaceDuckProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return;

    state.replaceState (juce::ValueTree::fromXml (*xml));
}
