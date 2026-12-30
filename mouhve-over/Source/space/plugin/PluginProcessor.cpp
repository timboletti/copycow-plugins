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
    presets.onNameChange = [this] { history.poke(); };
    history.attach (*this, {}, [this] { return juce::var (juce::Array<juce::var> { presets.currentName(), hood.mode.load(), hood.noise.load() }); },
                    [this] (const juce::var& v)
                    {
                        const auto* a = v.getArray();
                        if (a == nullptr || a->size() != 3) return;
                        state.state.setProperty ("presetName", (*a)[0].toString(), nullptr);
                        hood.mode = (int) (*a)[1]; hood.noise = (float) (*a)[2];
                    });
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
    hoodSound.prepare (sampleRate);
    boardLowCut.prepare (sampleRate);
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
    const auto channels = juce::jmin (2, main.getNumChannels()), samples = buffer.getNumSamples();
    levels.measure (levels.before, main, channels, samples);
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

    // Platine unter der Plakette. Das Leiern (wobble) bleibt weg, es würde das Timing um bis zu 18 ms verschieben
    const auto mode = settings.bypass ? 0 : hood.mode.load (std::memory_order_relaxed);
    const auto hiss = settings.bypass ? 0.0f : hood.noise.load (std::memory_order_relaxed);
    if (channels > 0 && (mode != 0 || hiss > 0.0f || hoodSound.active() || boardLowCut.active()))
        for (int i = 0; i < samples; i += 64)
        {
            const auto n = juce::jmin (64, samples - i);
            auto* left = main.getWritePointer (0, i);
            auto* right = channels > 1 ? main.getWritePointer (1, i) : nullptr;
            hoodSound.begin (mode, hiss, n);
            hoodSound.finish (left, right, n);
            boardLowCut.process (left, right, n, mode != 0 || hiss > 0.0f || hoodSound.active());
        }
    levels.measure (levels.after, main, channels, samples);
}

void SpaceDuckProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, false); }
void SpaceDuckProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, true); }

juce::AudioProcessorEditor* SpaceDuckProcessor::createEditor() { return new SpaceDuckEditor (*this); }

void SpaceDuckProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (const auto xml = state.copyState().createXml())
    {
        xml->setAttribute ("hoodMode", hood.mode.load());
        xml->setAttribute ("hoodNoise", hood.noise.load());
        copyXmlToBinary (*xml, dest);
    }
}

void SpaceDuckProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return;

    const auto saved = juce::ValueTree::fromXml (*xml);
    state.replaceState (saved);
    hood.load (saved);
    history.reset();
}
