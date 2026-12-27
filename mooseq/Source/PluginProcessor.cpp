#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace copycow;

// IDs as in all COPYCOW plugins with MILK-SHAKE: mod1Shape ... mod8ToNextDepth
static juce::String modId (int modulator, int part)
{
    static const char* const parts[] = { "Shape", "Rate", "Depth", "Target", "Sync",
                                         "ToNote", "ToVelocity", "ToGate", "ToSwing", "ToChance", "ToWild", "ToMemory", "ToNextRate", "ToNextDepth", "On" };
    static_assert (std::size (parts) == MooseqProcessor::numModParts);
    return "mod" + juce::String (modulator + 1) + parts[part];
}
static juce::String modName (int modulator, int part)
{
    static const char* const parts[] = { "Shape", "Rate", "Depth", "Target", "Sync",
                                         "to Note", "to Velocity", "to Gate", "to Swing", "to Chance", "to Wild", "to Memory", "to Next Rate", "to Next Depth", "On" };
    return "Mod " + juce::String (modulator + 1) + " " + parts[part];
}

static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::StringArray rates;
    for (auto& d : divisions)
        rates.add (d.name);

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto percent = [&layout] (const char* id, const char* name, float low, float value)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (low, 100.0f, 0.1f), value,
            juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    const auto choice = [&layout] (const char* id, const char* name, const char* off, const char* on)
    { layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, juce::StringArray { off, on }, 0)); };

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rate", 1 }, "Rate", rates, defaultDivision));
    percent ("gate", "Gate", 1.0f, 50.0f);
    percent ("swing", "Swing", 0.0f, 0.0f);
    choice ("marble", "Marble", "FIX", "MARBLE");
    percent ("wild", "Wild", 0.0f, 35.0f);
    percent ("memory", "Memory", 0.0f, 70.0f);
    choice ("hold", "Hold", "Off", "On");
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));

    // Since 0.4.0
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "arp", 2 }, "Arp", juce::StringArray (styleNames.data(), (int) styleNames.size()), 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "skip", 2 }, "Skip Muted", juce::StringArray { "Off", "On" }, 0));

    const juce::StringArray shapes (milkshake::kShapeNames, milkshake::kNumShapes), targets (targetNames.data(), (int) targetNames.size());
    const auto start = ShakeBank::blank();
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto& s = start.slot[m];
        const auto id = [m] (int part) { return juce::ParameterID { modId (m, part), 2 }; };
        const auto amount = [&] (int part, float low, float value)
        {
            auto look = juce::AudioParameterFloatAttributes().withLabel ("%")
                .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); })
                .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() * 0.01f; });
            layout.add (std::make_unique<juce::AudioParameterFloat> (id (part), modName (m, part), juce::NormalisableRange<float> (low, 1.0f), value, look));
        };
        layout.add (std::make_unique<juce::AudioParameterChoice> (id (MooseqProcessor::modShape), modName (m, MooseqProcessor::modShape), shapes, s.shape));
        amount (MooseqProcessor::modRate, 0.0f, s.rate);
        amount (MooseqProcessor::modDepth, -1.0f, 0.0f);
        layout.add (std::make_unique<juce::AudioParameterChoice> (id (MooseqProcessor::modTarget), modName (m, MooseqProcessor::modTarget), targets, s.target));
        layout.add (std::make_unique<juce::AudioParameterChoice> (id (MooseqProcessor::modSync), modName (m, MooseqProcessor::modSync), juce::StringArray { "FREE", "SYNC" }, 1));
        for (int t = 0; t < numTargets + 2; ++t)
            amount (MooseqProcessor::modTo + t, -1.0f, 0.0f);
    }

    // Since 0.5.0
    for (int m = 0; m < milkshake::kMods; ++m)
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { modId (m, MooseqProcessor::modOn), 3 }, modName (m, MooseqProcessor::modOn), juce::StringArray { "Off", "On" }, 1));
    return layout;
}

MooseqProcessor::MooseqProcessor()
    // Silent output: without an audio bus Live refuses to load a VST3 or stops calling it.
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      // Tag from before the rename. Keep it, saved sets depend on it.
      state (*this, nullptr, "COPYCOW_ARP", createLayout())
{
    const auto number = [this] (const char* id) { return dynamic_cast<juce::AudioParameterFloat*> (state.getParameter (id)); };
    const auto choice = [this] (const char* id) { return dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (id)); };
    rate   = choice ("rate");
    gate   = number ("gate");
    swing  = number ("swing");
    wild   = number ("wild");
    memory = number ("memory");
    marble = choice ("marble");
    hold   = choice ("hold");
    bypass = dynamic_cast<juce::AudioParameterBool*> (state.getParameter ("bypass"));
    arp    = choice ("arp");
    skip   = choice ("skip");
    for (int m = 0; m < milkshake::kMods; ++m)
        for (int part = 0; part < numModParts; ++part)
        {
            mods[(size_t) m][(size_t) part] = state.getParameter (modId (m, part));
            modValues[(size_t) m][(size_t) part] = state.getRawParameterValue (modId (m, part));
        }
    output.ensureSize (32768);
}

bool MooseqProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return l.getMainInputChannelSet().isDisabled()
        && (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono());
}

void MooseqProcessor::prepareToPlay (double, int)
{
    // Notes that were sounding when the host stopped us are released in the next block.
    engine.panic();
}

HostBlock MooseqProcessor::readHost (int numSamples)
{
    HostBlock b;
    b.numSamples = numSamples;
    b.sampleRate = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;

    if (auto* head = getPlayHead())
    {
        if (const auto pos = head->getPosition())
        {
            if (const auto bpm = pos->getBpm(); bpm && *bpm > 0.0 && std::isfinite (*bpm))
                lastBpm = juce::jlimit (1.0, 999.0, *bpm);

            if (const auto ppq = pos->getPpqPosition(); ppq && std::isfinite (*ppq))
            {
                b.ppq = *ppq;
                b.playing = pos->getIsPlaying();
            }

            if (const auto loop = pos->getLoopPoints(); loop && pos->getIsLooping())
            {
                b.looping = true;
                b.loopStart = loop->ppqStart;
                b.loopEnd = loop->ppqEnd;
            }
        }
    }

    b.bpm = lastBpm;
    return b;
}

void MooseqProcessor::run (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi, bool bypassed)
{
    audio.clear();

    int numIn = 0;
    for (const auto meta : midi)
    {
        if (numIn == (int) input.size())
            break;

        const auto* d = meta.data;
        if (meta.numBytes < 3)
            continue;

        MidiIn e;
        e.sample = meta.samplePosition;
        e.channel = (d[0] & 15) + 1;
        const int status = d[0] & 0xf0;

        if (status == 0x90 && d[2] > 0)       { e.type = MidiIn::Type::noteOn;  e.note = d[1] & 127; e.value = d[2] & 127; }
        else if (status == 0x80 || status == 0x90) { e.type = MidiIn::Type::noteOff; e.note = d[1] & 127; }
        else if (status == 0xb0 && d[1] == 64)     { e.type = MidiIn::Type::sustain; e.value = d[2]; }
        else if (status == 0xb0 && (d[1] == 120 || d[1] == 123)) { e.type = MidiIn::Type::allNotesOff; }
        else continue;

        input[(size_t) numIn++] = e;
    }

    const auto host = readHost (audio.getNumSamples());

    settings.stepLength = divisions[(size_t) rate->getIndex()].quarters;
    settings.gate   = gate->get() * 0.01;
    settings.swing  = swing->get() * 0.01;
    settings.wild   = wild->get() * 0.01;
    settings.memory = memory->get() * 0.01;
    settings.marble = marble->getIndex() == 1;
    settings.hold   = hold->getIndex() == 1;
    settings.style  = arp->getIndex();
    settings.skip   = skip->getIndex() == 1;
    settings.mods   = readMods().playing();
    settings.seed   = bank.seed();
    bank.read (settings.steps);

    if (bypassed)
        engine.processBypassed (host, input.data(), numIn);
    else
        engine.process (host, settings, input.data(), numIn);

    output.clear();
    const auto& out = engine.output();
    for (int i = 0; i < out.size(); ++i)
    {
        const auto& e = out[i];
        const juce::uint8 bytes[] = { (juce::uint8) (e.isOn ? 0x90 : 0x80), (juce::uint8) e.note, (juce::uint8) e.velocity };
        output.addEvent (bytes, 3, e.sample);
    }

    // The incoming notes are replaced, never mixed with the arp's own.
    midi.clear();
    midi.addEvents (output, 0, -1, 0);

    std::array<uint64_t, 2> heldBits {};
    for (int i = 0; i < engine.heldNotes().size(); ++i)
        heldBits[(size_t) (engine.heldNotes().note (i) / 64)] |= uint64_t (1) << (engine.heldNotes().note (i) % 64);
    view.heldLow = heldBits[0];
    view.heldHigh = heldBits[1];
    sinceView += host.numSamples;
    if (sinceView >= 256 || view.playhead != engine.currentStep())
    {
        sinceView = 0;
        ArpEngine::Preview p;
        engine.preview (settings, p);
        for (size_t i = 0; i < numSteps; ++i)
        {
            view.steps[i].store (p.heard[i].pack(), std::memory_order_relaxed);
            view.base[i].store (p.base[i].pack(), std::memory_order_relaxed);
        }
        for (size_t i = 0; i < view.now.size(); ++i)
            view.now[i].store (p.now[i], std::memory_order_relaxed);
        for (size_t i = 0; i < view.out.size(); ++i)
        {
            view.out[i].store (p.shake.out[i], std::memory_order_relaxed);
            view.phase[i].store (p.shake.phase[i], std::memory_order_relaxed);
        }
        view.marbles = p.marbles;
        view.shaking = Shaker::isActive (settings.mods);
    }
    view.playhead = engine.currentStep();
    view.bypassed = bypassed;
    view.blocks.fetch_add (1, std::memory_order_release);
}

void MooseqProcessor::processBlock (juce::AudioBuffer<float>& a, juce::MidiBuffer& m)         { run (a, m, bypass->get()); }
void MooseqProcessor::processBlockBypassed (juce::AudioBuffer<float>& a, juce::MidiBuffer& m) { run (a, m, true); }

void MooseqProcessor::tellHostAboutChange()
{
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void MooseqProcessor::randomise()
{
    bank.addRandom ((uint32_t) juce::Random::getSystemRandom().nextInt());
    tellHostAboutChange();
}

bool MooseqProcessor::keep()
{
    syncShake();
    const bool shaking = Shaker::isActive (readMods().playing());
    if (marble->getIndex() == 0 && arp->getIndex() == 0 && ! shaking)
        return false;

    Steps heard;
    for (size_t i = 0; i < heard.size(); ++i)
    {
        heard[i] = Step::unpack (view.steps[i].load());
        // With SKIP MUTED a silenced step must keep its place, or the loop gets shorter
        if (const auto drawn = Step::unpack (view.base[i].load()); skip->getIndex() == 1 && heard[i].degree < 0 && drawn.degree >= 0)
        {
            heard[i] = drawn;
            heard[i].chance = 0;
        }
    }
    bank.keep (heard);

    change (*marble, 0);
    change (*arp, 0);
    if (shaking)
        selectShake (0);     // it is in the pattern now
    tellHostAboutChange();
    return true;
}

void MooseqProcessor::change (juce::RangedAudioParameter& p, float value)
{
    const float v = p.convertTo0to1 (value);
    if (std::abs (p.getValue() - v) < 1.0e-6f)
        return;
    p.beginChangeGesture();
    p.setValueNotifyingHost (v);
    p.endChangeGesture();
}

ModSet MooseqProcessor::readMods() const
{
    ModSet s;
    for (size_t m = 0; m < mods.size(); ++m)
    {
        const auto value = [&] (int part) { return modValues[m][(size_t) part]->load (std::memory_order_relaxed); };
        auto& slot = s.slot[m];
        slot.shape  = juce::roundToInt (value (modShape));
        slot.sync   = value (modSync) > 0.5f;
        slot.rate   = value (modRate);
        slot.depth  = value (modDepth);
        slot.target = juce::roundToInt (value (modTarget));
        s.on[m]     = value (modOn) > 0.5f;
        for (int t = 0; t < numTargets + 2; ++t)
            slot.extra[t] = value (modTo + t);
    }
    return s;
}

void MooseqProcessor::applyMods (const ModSet& s)
{
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto& slot = s.slot[m];
        change (modParameter (m, modShape), (float) slot.shape);
        change (modParameter (m, modSync), slot.sync ? 1.0f : 0.0f);
        change (modParameter (m, modRate), slot.rate);
        change (modParameter (m, modTarget), (float) slot.target);
        change (modParameter (m, modDepth), slot.depth);
        change (modParameter (m, modOn), s.on[(size_t) m] ? 1.0f : 0.0f);
        for (int t = 0; t < numTargets + 2; ++t)
            change (modParameter (m, modTo + t), slot.extra[t]);
    }
    tellHostAboutChange();
}

void MooseqProcessor::assign (int m, int target, bool add)
{
    const auto now = readMods();
    const auto& slot = now.slot[m];
    change (modParameter (m, modOn), 1);

    if (add && now.hasAmount (m) && target != slot.target)
    {
        if (std::abs (slot.extra[target]) < 0.004f)
            change (modParameter (m, modTo + target), 0.4f);
        return;
    }
    change (modParameter (m, modTo + target), 0);          // or it would count twice
    change (modParameter (m, modTarget), (float) target);
    if (std::abs (slot.depth) < 0.004f)
        change (modParameter (m, modDepth), 0.4f);
}

void MooseqProcessor::selectShake (int i) { syncShake(); applyMods (shakes.select ((i + shakes.size()) % shakes.size())); }
void MooseqProcessor::randomShake()
{
    syncShake();
    applyMods (shakes.addRandom ((uint32_t) juce::Random::getSystemRandom().nextInt(), marble->getIndex() == 1));
}
void MooseqProcessor::clearShake()
{
    auto s = readMods();
    for (auto& slot : s.slot)
    {
        slot.depth = 0;
        std::fill (std::begin (slot.extra), std::end (slot.extra), 0.0f);
    }
    applyMods (s);
    syncShake();
}

void MooseqProcessor::editPattern (const Steps& s) { bank.edit (s); tellHostAboutChange(); }
void MooseqProcessor::selectPattern (int i)        { bank.select (i); tellHostAboutChange(); }

void MooseqProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (const auto xml = state.copyState().createXml())
    {
        auto* extra = xml->createNewChildElement ("MOOSEQ");
        extra->setAttribute ("look", look.load());
        extra->setAttribute ("size", sizePercent.load());
        extra->setAttribute ("mod", modOpen ? 1 : 0);
        bank.save (*extra);
        shakes.save (*extra);
        copyXmlToBinary (*xml, data);
    }
}

void MooseqProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;

    if (auto* extra = xml->getChildByName ("MOOSEQ"))
    {
        look = extra->getIntAttribute ("look");
        sizePercent = extra->getIntAttribute ("size");
        modOpen = extra->getIntAttribute ("mod") != 0;
        bank.load (*extra);
        shakes.load (*extra);
        xml->removeChildElement (extra, true);
    }
    else
    {
        bank.reset();   // saved by a version without patterns
        shakes.reset();
    }

    // Parameters the saved version didn't know yet start at their defaults.
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (xml->getChildByAttribute ("id", ranged->getParameterID()) == nullptr)
            {
                auto* e = xml->createNewChildElement ("PARAM");
                e->setAttribute ("id", ranged->getParameterID());
                e->setAttribute ("value", ranged->convertFrom0to1 (ranged->getDefaultValue()));
            }

    state.replaceState (juce::ValueTree::fromXml (*xml));
    ++loads;
}

juce::AudioProcessorEditor* MooseqProcessor::createEditor() { return new MooseqEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()        { return new MooseqProcessor(); }
