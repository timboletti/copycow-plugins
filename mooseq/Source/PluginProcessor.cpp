#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace copycow;

// IDs as in all COPYCOW plugins with MILK-SHAKE: mod1Shape ... mod8ToDepth8
static juce::String modId (int modulator, int part)
{
    static const char* const parts[] = { "Shape", "Rate", "Depth", "Target", "Sync",
                                         "ToNote", "ToVelocity", "ToGate", "ToSwing", "ToChance", "ToWild", "ToOctave", "ToMarbles", "ToMemory", "ToDrunk", "ToStoned", "ToSpaced", "ToLength",
                                         "ToRate1", "ToRate2", "ToRate3", "ToRate4", "ToRate5", "ToRate6", "ToRate7", "ToRate8",
                                         "ToDepth1", "ToDepth2", "ToDepth3", "ToDepth4", "ToDepth5", "ToDepth6", "ToDepth7", "ToDepth8", "On", "Range" };
    static_assert (std::size (parts) == MooseqProcessor::numModParts);
    return "mod" + juce::String (modulator + 1) + parts[part];
}
static juce::String modName (int modulator, int part)
{
    static const char* const parts[] = { "Shape", "Rate", "Depth", "Target", "Sync",
                                         "to Note", "to Velocity", "to Gate", "to Swing", "to Chance", "to Wild", "to Octave", "to Marbles", "to Memory", "to Drunk", "to Stoned", "to Spaced Out", "to Length",
                                         "to Mod 1 Rate", "to Mod 2 Rate", "to Mod 3 Rate", "to Mod 4 Rate", "to Mod 5 Rate", "to Mod 6 Rate", "to Mod 7 Rate", "to Mod 8 Rate",
                                         "to Mod 1 Depth", "to Mod 2 Depth", "to Mod 3 Depth", "to Mod 4 Depth", "to Mod 5 Depth", "to Mod 6 Depth", "to Mod 7 Depth", "to Mod 8 Depth", "On", "Range" };
    static_assert (std::size (parts) == MooseqProcessor::numModParts);
    return "Mod " + juce::String (modulator + 1) + " " + parts[part];
}

/** ARP as a parameter. Up to 1.2 it had nine positions, and automation is saved as a share of the way from the first
    to the last. So the old figures sit at every second of 17 positions, the new ones in between; the last three
    gaps repeat their neighbour. */
static constexpr std::array<int, 17> orderAt { onward, stairs, backward, split, thereAndBack, stroll, outIn, shuffle, inOut, drawn, leader, leader, asPlayed, asPlayed, diceOrder, diceOrder, choir };
static int placeOfOrder (int order)
{
    for (size_t i = 0; i < orderAt.size(); ++i)
        if (orderAt[i] == order)
            return (int) i;
    return 0;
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
    percent ("wild", "Wild", 0.0f, 0.0f);
    choice ("hold", "Hold", "Off", "On");
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "skip", 2 }, "Skip Muted", juce::StringArray { "Off", "On" }, 0));

    // Since 1.0.0
    juce::StringArray ways;
    for (const int o : orderAt)
        ways.add (orderNames[(size_t) o]);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "order", 4 }, "Arp", ways, 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "climb", 4 }, "Climb", 1, 4, 1));
    for (auto [id, title, on] : { std::tuple { "keep", "Keep", false }, { "sound", "Sound", true } })
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 4 }, title, juce::StringArray { "Off", "On" }, on ? 1 : 0));

    // Switches up to 1.2. On and off are the two ends of the knob, so automation still fits
    for (auto [id, title] : { std::pair { "drunk", "Drunk" }, { "stoned", "Stoned" }, { "spaced", "Spaced Out" } })
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 4 }, title, juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));

    const juce::StringArray shapes (milkshake::kShapeNames, milkshake::kNumShapes), targets (targetNames.data(), (int) targetNames.size());
    const auto start = ShakeBank::blank();
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto& s = start.slot[m];
        const auto id = [m] (int part) { return juce::ParameterID { modId (m, part), part > MooseqProcessor::modTo + targetMemory ? 6 : 2 }; };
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
        for (int t = 0; t < allTargets; ++t)
            amount (MooseqProcessor::modTo + t, -1.0f, 0.0f);
    }

    // Since 0.5.0
    for (int m = 0; m < milkshake::kMods; ++m)
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { modId (m, MooseqProcessor::modOn), 3 }, modName (m, MooseqProcessor::modOn), juce::StringArray { "Off", "On" }, 1));
    // Since 1.1.0
    percent ("marbles", "Marbles", 0.0f, 0.0f);
    percent ("memory", "Memory", 0.0f, 70.0f);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "restart", 5 }, "Restart", juce::StringArray { "Off", "On" }, 1));
    for (int m = 0; m < milkshake::kMods; ++m)
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { modId (m, MooseqProcessor::modRange), 4 }, modName (m, MooseqProcessor::modRange), juce::StringArray { "100 %", "200 %", "300 %", "400 %" }, 0));
    // Since 1.3.0
    juce::StringArray counts { "Off" };
    for (size_t i = 1; i < lengths.size(); ++i)
        counts.add (juce::String (lengths[i]));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "length", 6 }, "Length", counts, 0));
    return layout;
}

MooseqProcessor::MooseqProcessor()
    // Without an audio bus Live refuses to load a VST3 or stops calling it.
    : AudioProcessor (JucePlugin_IsMidiEffect ? BusesProperties() : BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      // Tag from before the rename. Keep it, saved sets depend on it.
      state (*this, nullptr, "COPYCOW_ARP", createLayout())
{
    const auto get = [this] (const char* id) { return state.getRawParameterValue (id); };
    raw = { get ("rate"), get ("gate"), get ("swing"), get ("wild"), get ("marbles"), get ("memory"), get ("restart"), get ("hold"), get ("skip"), get ("order"), get ("climb"), get ("drunk"), get ("stoned"), get ("spaced"), get ("keep"), get ("sound"), get ("length") };
    bypass = dynamic_cast<juce::AudioParameterBool*> (state.getParameter ("bypass"));
    for (int m = 0; m < milkshake::kMods; ++m)
        for (int part = 0; part < numModParts; ++part)
        {
            mods[(size_t) m][(size_t) part] = state.getParameter (modId (m, part));
            modValues[(size_t) m][(size_t) part] = state.getRawParameterValue (modId (m, part));
        }
    output.ensureSize (32768);
    loadPreset (presets::start);
    history.attach (*this, { "bypass", "keep" }, [this] { return juce::var (readExtras()); }, [this] (const juce::var& v) { applyExtras (v.toString()); });
}

bool MooseqProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (JucePlugin_IsMidiEffect)
        return l.getMainInputChannelSet().isDisabled() && out.isDisabled();
    return l.getMainInputChannelSet().isDisabled()
        && (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono());
}

void MooseqProcessor::prepareToPlay (double sampleRate, int)
{
    voices.prepare (sampleRate);
    hoodSound.prepare (sampleRate);
    lowCut.prepare (sampleRate);
    // Notes that were sounding when the host stopped us are released in the next block.
    engine.panic();
}

int MooseqProcessor::readOrder() const { return orderAt[(size_t) juce::jlimit (0, (int) orderAt.size() - 1, juce::roundToInt (raw.order->load (std::memory_order_relaxed)))]; }

ArpSettings MooseqProcessor::readSettings() const
{
    const auto on = [] (const std::atomic<float>* p) { return p->load (std::memory_order_relaxed) > 0.5f; };
    const auto part = [] (const std::atomic<float>* p) { return (double) p->load (std::memory_order_relaxed) * 0.01; };
    const auto index = [] (const std::atomic<float>* p, int last) { return juce::jlimit (0, last, juce::roundToInt (p->load (std::memory_order_relaxed))); };
    ArpSettings s;
    s.stepLength = divisions[(size_t) index (raw.rate, (int) divisions.size() - 1)].quarters;
    s.gate   = part (raw.gate);
    s.swing  = part (raw.swing);
    s.wild   = part (raw.wild);
    s.marbles = part (raw.marbles);
    s.memory = part (raw.memory);
    s.restart = on (raw.restart);
    s.order  = readOrder();
    s.length = index (raw.length, (int) lengths.size() - 1);
    s.bars = numBars; s.split = partsPerBar;
    s.low = lowWay; s.high = highWay;
    s.over = over;
    s.steady = steady;
    for (size_t i = 0; i < figs.size(); ++i)
        s.figs[i] = figs[i].load (std::memory_order_relaxed);
    for (size_t b = 0; b < drawing.size(); ++b)
        for (size_t i = 0; i < drawing[b].size(); ++i)
            s.drawing[b][i] = drawing[b][i].load (std::memory_order_relaxed);
    s.climb  = juce::jmax (1, index (raw.climb, 4));
    s.drunk  = part (raw.drunk);
    s.stoned = part (raw.stoned);
    s.spaced = part (raw.spaced);
    s.hold   = on (raw.hold);
    s.skip   = on (raw.skip);
    s.keep   = on (raw.keep);
    s.keepFrom = keepFrom.load();
    s.jam    = jam.load();
    s.seed   = seed.load();
    s.asleep = asleep.load();
    for (size_t i = 0; i < belt.size(); ++i)
        s.belt[i] = belt[i].load (std::memory_order_relaxed);
    for (size_t i = 0; i < s.line.size(); ++i)
        s.line[i] = (uint8_t) (line.load() >> (3 * i) & 7);
    s.mods = readMods().playing();
    return s;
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

// Everything that is not a note, except what the herd uses itself: sustain and "all notes off"
static bool isForTheInstrument (const juce::uint8* d, int numBytes)
{
    const int status = d[0] & 0xf0;
    if (status == 0xb0)
        return numBytes == 3 && d[1] != 64 && d[1] != 120 && d[1] != 123;
    return (status == 0xc0 || status == 0xd0) ? numBytes == 2 : status == 0xe0 && numBytes == 3;
}

/** The built-in sound, and what is under the badge. */
void MooseqProcessor::render (juce::AudioBuffer<float>& audio, const NoteOutput& notes, bool audible, bool bypassed)
{
    if (! audible)
        voices.silence();
    const int channels = audio.getNumChannels(), total = audio.getNumSamples();
    const bool on = audible && ! bypassed;
    float* const left = channels > 0 ? audio.getWritePointer (0) : nullptr;
    float* const right = channels > 1 ? audio.getWritePointer (1) : nullptr;
    for (int next = 0, start = 0; start < total; start += 64)
    {
        const int n = juce::jmin (64, total - start);
        hoodSound.begin (on ? hood.mode.load (std::memory_order_relaxed) : 0, on ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n);
        for (int v = 0; v < Voices::count; ++v)
            voices.detune (v, hoodSound.cents (v));
        for (int i = start; i < start + n; ++i)
        {
            for (; next < notes.size() && notes[next].sample <= i; ++next)
            {
                if (! notes[next].isOn) voices.off (notes[next].note);
                else if (audible)       voices.on (notes[next].note, (float) notes[next].velocity / 127.0f);
            }
            const float x = voices.next();
            if (left != nullptr)  left[i] = x;
            if (right != nullptr) right[i] = x;
        }
        if (left != nullptr)
        {
            float* const r = right != nullptr ? right + start : nullptr;
            hoodSound.finish (left + start, r, n);
            lowCut.process (left + start, r, n, hoodSound.active());
        }
    }
}

void MooseqProcessor::run (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi, bool bypassed)
{
    audio.clear();
    output.clear();

    int numIn = 0;
    for (const auto meta : midi)
    {
        if (numIn == (int) input.size())
            break;

        const auto* d = meta.data;
        // In front of an instrument the wheels, pedals and pressure belong to that instrument
        if (JucePlugin_IsMidiEffect && isForTheInstrument (d, meta.numBytes))
            output.addEvent (d, meta.numBytes, meta.samplePosition);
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

    for (int i = 0; i < numIn && jam.load(); ++i)
        if (input[(size_t) i].type == MidiIn::Type::noteOn)
            jam = false;                    // someone plays: the herd waits for keys from now on
    auto settings = readSettings();
    if (settings.keep && ! keepIsSet)
        keepFrom = settings.keepFrom = engine.roundToKeep (settings);
    keepIsSet = settings.keep;
    // STUTTER, or the whole bar while somebody draws on it
    const int round = loopOf (settings).length;
    if (const int steps = barWish.load() ? round : stutterWish.load(); steps > 0)
    {
        if (! stuttering)
        {
            stutterEnd = engine.stepNumber() + 1;
            if (barWish.load())
                stutterEnd = (stutterEnd - 1) - ((stutterEnd - 1) % round + round) % round + round;
        }
        settings.stutter = steps;
        settings.stutterFrom = stutterEnd - steps;
        stuttering = true;
    }
    else
        stuttering = false;
    for (size_t i = 0; i < treatRequests.size(); ++i)
        if (const int t = treatRequests[i].exchange (0); t > 0)
            engine.treat ((int) i, (Food) (t - 1));

    if (bypassed)
        engine.processBypassed (host, input.data(), numIn);
    else
        engine.process (host, settings, input.data(), numIn);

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

    render (audio, out, raw.sound->load() > 0.5f && ! JucePlugin_IsMidiEffect, bypassed);

    // --- display
    if (! bypassed)
        for (int i = 0; i < engine.numShown(); ++i)
        {
            const auto& s = engine.shown (i).serving;
            const auto write = view.fifo.write (1);
            if (write.blockSize1 > 0)
                view.steps[(size_t) write.startIndex1] = { s.number, s.index, s.foods, s.say, s.mouths, s.octave, s.swapped, s.marble, (float) (settings.stepLength * 60.0 / host.bpm), engine.shown (i).offset };
        }
    const auto herd = engine.herd (settings);
    for (size_t i = 0; i < view.notes.size(); ++i)
    {
        view.notes[i].store ((int) i < herd.size ? herd.note[i] : 0, std::memory_order_relaxed);
        view.pressed[i].store ((int) herd.pressed[i], std::memory_order_relaxed);
        view.treats[i].store ((int) engine.currentTreats()[i], std::memory_order_relaxed);
    }
    view.cows = herd.size;
    view.ownChord = engine.heldNotes().size() == 0 && herd.size > 0;
    if (engine.heldNotes().size() > 0)
    {
        std::array<uint64_t, 2> bits {};
        for (int i = 0; i < herd.size; ++i)
            bits[herd.note[(size_t) i] / 64u] |= uint64_t (1) << (herd.note[(size_t) i] % 64u);
        lastLow = bits[0];
        lastHigh = bits[1];
    }
    const auto now = engine.modulated (settings);
    for (size_t i = 0; i < now.size(); ++i)
        view.now[i].store (now[i], std::memory_order_relaxed);
    for (size_t i = 0; i < view.out.size(); ++i)
    {
        view.out[i].store (engine.shakeNow().out[i], std::memory_order_relaxed);
        view.rate[i].store (engine.shakeNow().rate[i], std::memory_order_relaxed);
        view.depth[i].store (engine.shakeNow().depth[i], std::memory_order_relaxed);
    }
    view.shaking = Shaker::isActive (settings.mods);
    view.playhead = engine.currentStep();
    view.blocks.fetch_add (1, std::memory_order_release);
}

void MooseqProcessor::processBlock (juce::AudioBuffer<float>& a, juce::MidiBuffer& m)         { run (a, m, bypass->get()); }
void MooseqProcessor::processBlockBypassed (juce::AudioBuffer<float>& a, juce::MidiBuffer& m) { run (a, m, true); }

void MooseqProcessor::tellHostAboutChange()
{
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    if (! busyHand)
        history.poke();
}

void MooseqProcessor::apply (const presets::Preset& p, bool withRate)
{
    if (withRate)
        setValue ("rate", (float) p.rate);
    setValue ("keep", 0);
    for (size_t i = 0; i < belt.size(); ++i)
        belt[i] = p.belt[i];
    seed = p.seed;
    for (auto [id, v] : { std::pair { "order", placeOfOrder (p.order) }, { "length", p.length }, { "climb", p.climb }, { "gate", p.gate }, { "swing", p.swing }, { "wild", p.wild }, { "marbles", p.marbles }, { "memory", p.memory }, { "restart", (int) p.restart }, { "skip", (int) p.skip },
                          { "drunk", p.drunk }, { "stoned", p.stoned }, { "spaced", p.spaced } })
        setValue (id, (float) v);
}

void MooseqProcessor::loadPreset (int i)
{
    preset = juce::negativeAwareModulo (i, presets::total);
    const auto p = presets::make (preset);
    apply (p, true);
    Pattern whole;                      // one round, one part. A drawing stays for later
    whole.drawing = readPattern().drawing;
    applyPattern (whole);
    line = sorted;
    asleep = 0;
    name = juce::String (p.name);
    dirty = untouched = false;
    tellHostAboutChange();
}

void MooseqProcessor::randomise()
{
    thrown = 1u + (uint32_t) juce::Random::getSystemRandom().nextInt (0x7ffffffe);
    cookThrow();
}

void MooseqProcessor::setStyle (int s)
{
    s = juce::jlimit (0, (int) presets::numStyles - 1, s);
    if (s == recipe)
        return;
    recipe = s;
    if (thrown != 0 && untouched)
        cookThrow();
    else
        tellHostAboutChange();
}

/** Only the food and the way through the herd. Timing, moods, marbles and the number of bars are the player's choice. */
void MooseqProcessor::cookThrow()
{
    const auto t = presets::cook (recipe, thrown, bars(), split());
    setValue ("keep", 0);
    if (t.split != split())
        setSplit (t.split);
    for (size_t i = 0; i < belt.size(); ++i)
        belt[i] = t.belt[i];
    seed = t.seed;
    for (int i = 0; i < maxParts; ++i)
        setFigure (i, t.figs[(size_t) i]);
    lowWay = t.low;
    highWay = t.high;
    setValue ("climb", (float) t.climb);
    setValue ("length", (float) t.length);
    setValue ("restart", t.restart ? 1.0f : 0.0f);
    asleep = 0;
    steady = true;
    name = juce::String (t.name);
    dirty = false;
    untouched = true;
    tellHostAboutChange();
}

void MooseqProcessor::setFoods (int place, Foods f)
{
    if (foods (place) == f)
        return;
    belt[(size_t) place] = f;
    byHand();
}

void MooseqProcessor::setFigure (int part, int f)
{
    auto& order = *state.getParameter ("order");
    if (part == 0 && figureHeld) order.setValueNotifyingHost (order.convertTo0to1 ((float) placeOfOrder (f)));     // the gesture is already open
    else if (part == 0) change (order, (float) placeOfOrder (f));
    else           figs[(size_t) part] = (uint8_t) f;
    byHand();
}

void MooseqProcessor::holdHistory (bool on, bool withFigure)
{
    if (figureHeld)
        state.getParameter ("order")->endChangeGesture();
    figureHeld = on && withFigure;
    if (figureHeld)
        state.getParameter ("order")->beginChangeGesture();
    busyHand = on;
    if (! on)
        history.poke();
}

void MooseqProcessor::setBars (int n)
{
    n = juce::jlimit (1, maxBars, n);
    for (int i = numParts(); i < n * split(); ++i)
        figs[(size_t) i] = (uint8_t) figure (i - numParts());
    for (int b = bars(); b < n; ++b)
        for (size_t i = 0; i < (size_t) numSteps; ++i)
            drawing[(size_t) b][i] = drawing[(size_t) (b - bars())][i].load();
    numBars = n;
    changed();
}

void MooseqProcessor::setSplit (int n)
{
    std::array<int, maxParts> now {};
    for (int i = 0; i < maxParts; ++i)
        now[(size_t) i] = figure (i);
    for (int i = 1; i < bars() * n; ++i)
        figs[(size_t) i] = (uint8_t) now[(size_t) (i * split() / n)];
    partsPerBar = n;
    changed();
}

void MooseqProcessor::draw (int bar, int place, int to)
{
    drawing[(size_t) bar][(size_t) place] = (uint8_t) juce::jlimit (0, 23, to);
    byHand();
}

MooseqProcessor::Pattern MooseqProcessor::readPattern() const
{
    const auto s = readSettings();
    return { s.bars, s.split, s.low, s.high, s.steady, s.figs, s.drawing };
}

void MooseqProcessor::applyPattern (const Pattern& p)
{
    numBars = p.bars; partsPerBar = p.split; lowWay = p.low; highWay = p.high; steady = p.steady;
    for (size_t i = 0; i < figs.size(); ++i)
        figs[i] = p.figs[i];
    for (size_t b = 0; b < drawing.size(); ++b)
        for (size_t i = 0; i < drawing[b].size(); ++i)
            drawing[b][i] = p.drawing[b][i];
}

std::vector<int> MooseqProcessor::herdLine() const
{
    std::array<uint8_t, maxCows> ranks {};
    const int n = lineUp (readSettings(), view.cows, ranks);
    return { ranks.begin(), ranks.begin() + n };
}

void MooseqProcessor::moveCow (int from, int to)
{
    auto now = herdLine();
    const int n = (int) now.size();
    if (from < 0 || from >= n || to < 0 || to >= n || from == to)
        return;
    const int cow = now[(size_t) from];
    now.erase (now.begin() + from);
    now.insert (now.begin() + to, cow);
    for (int rank = 0; rank < maxCows; ++rank)   // cows that aren't there line up behind
        if (std::find (now.begin(), now.end(), rank) == now.end())
            now.push_back (rank);
    uint32_t packed = 0;
    for (size_t i = 0; i < now.size(); ++i)
        packed |= (uint32_t) now[i] << (3 * i);
    line = packed;
    changed();
}

void MooseqProcessor::toggleSleep (int rank) { asleep = (uint8_t) (asleep.load() ^ (1u << rank)); changed(); }

juce::File MooseqProcessor::writeMidiClip()
{
    // The same engine, playing from bar 1 at a tempo that puts 24000 samples into a quarter
    auto s = readSettings();
    s.hold = s.jam = false;
    s.over = -1;
    std::vector<MidiIn> keys;
    const uint64_t chord[] = { lastLow.load(), lastHigh.load() };
    for (int n = 0; n < 128; ++n)
        if (chord[n / 64] >> (n % 64) & 1)
            keys.push_back ({ MidiIn::Type::noteOn, 0, 1, n, 100 });
    if (keys.empty())
        s.jam = true;

    const int bars = 4, end = bars * 4 * 24000, size = 480;
    const auto player = std::make_unique<ArpEngine>();
    juce::MidiMessageSequence track;
    const auto tick = [] (int sample) { return std::round (sample * 960.0 / 24000.0); };
    for (int at = 0; at <= end; at += size)
    {
        HostBlock b;
        b.numSamples = size; b.sampleRate = 48000; b.bpm = 120; b.playing = true; b.ppq = at / 24000.0;
        player->process (b, s, at == 0 ? keys.data() : nullptr, at == 0 ? (int) keys.size() : 0);
        for (int i = 0; i < player->output().size(); ++i)
        {
            const auto& e = player->output()[i];
            const int when = at + e.sample;
            if (e.isOn && when < end - 60)
                track.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) e.velocity).withTimeStamp (tick (when)));
            else if (! e.isOn && when < end)
                track.addEvent (juce::MidiMessage::noteOff (1, e.note).withTimeStamp (tick (when)));
        }
    }
    track.updateMatchedPairs();
    for (int i = track.getNumEvents(); --i >= 0;)
        if (track.getEventPointer (i)->message.isNoteOn() && track.getEventPointer (i)->noteOffObject == nullptr)
            track.addEvent (juce::MidiMessage::noteOff (1, track.getEventPointer (i)->message.getNoteNumber()).withTimeStamp (tick (end)));
    track.addEvent (juce::MidiMessage::endOfTrack().withTimeStamp (tick (end)));
    track.sort();
    juce::MidiFile file;
    file.setTicksPerQuarterNote (960);
    file.addTrack (track);
    const auto target = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("MOOSEQ " + juce::File::createLegalFileName (name) + ".mid");
    target.deleteFile();
    juce::FileOutputStream stream (target);
    return stream.openedOk() && file.writeTo (stream) ? target : juce::File();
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
        slot.range  = 1 + juce::jlimit (0, 3, juce::roundToInt (value (modRange)));
        for (int t = 0; t < allTargets; ++t)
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
        change (modParameter (m, modRange), (float) (slot.range - 1));
        for (int t = 0; t < allTargets; ++t)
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
        change (modParameter (m, modTo + target), 0.4f);
        return;
    }
    change (modParameter (m, modTo + target), 0);          // or it would count twice
    change (modParameter (m, modTarget), (float) target);
    if (std::abs (slot.depth) < 0.004f)
        change (modParameter (m, modDepth), 0.4f);
}

void MooseqProcessor::letGo (int m, int target)
{
    if (readMods().slot[m].target == target)
        change (modParameter (m, modDepth), 0);
    change (modParameter (m, modTo + target), 0);
}

void MooseqProcessor::clearModulator (int m)
{
    change (modParameter (m, modDepth), 0);
    change (modParameter (m, modRange), 0);
    for (int t = 0; t < allTargets; ++t)
        change (modParameter (m, modTo + t), 0);
}

void MooseqProcessor::selectShake (int i) { syncShake(); applyMods (shakes.select ((i + shakes.size()) % shakes.size())); }
void MooseqProcessor::randomShake()
{
    syncShake();
    applyMods (shakes.addRandom ((uint32_t) juce::Random::getSystemRandom().nextInt()));
}
void MooseqProcessor::clearShake()
{
    auto s = readMods();
    for (auto& slot : s.slot)
    {
        slot.depth = 0;
        slot.range = 1;
        std::fill (std::begin (slot.extra), std::end (slot.extra), 0.0f);
    }
    applyMods (s);
    syncShake();
}

/** Everything UNDO has to know that is no parameter. */
juce::String MooseqProcessor::readExtras() const
{
    juce::XmlElement x ("EXTRAS");
    const auto p = readPattern();
    const auto hex = [] (const auto& list) { juce::String s; for (const auto& v : list) s << juce::String::toHexString ((int) v).paddedLeft ('0', 2); return s; };
    x.setAttribute ("pattern", juce::String (p.bars) + " " + juce::String (p.split) + " " + juce::String (p.low) + " " + juce::String (p.high) + " " + juce::String (p.steady ? 1 : 0));
    x.setAttribute ("figures", hex (p.figs).substring (2));          // the first one is a parameter
    for (size_t b = 0; b < p.drawing.size(); ++b)
        x.setAttribute ("drawing" + juce::String ((int) b), hex (p.drawing[b]));
    x.setAttribute ("foods", hex (readSettings().belt));
    x.setAttribute ("line", (int) line.load());
    x.setAttribute ("asleep", (int) asleep.load());
    x.setAttribute ("seed", juce::String ((juce::int64) seed.load()));
    x.setAttribute ("preset", preset);
    x.setAttribute ("name", name);
    x.setAttribute ("dirty", dirty ? 1 : 0);
    x.setAttribute ("style", juce::String (recipe) + " " + juce::String ((juce::int64) thrown) + " " + juce::String (untouched ? 1 : 0));
    x.setAttribute ("hood", juce::String (hood.mode.load()) + " " + juce::String (hood.noise.load(), 4));
    shakes.save (x);
    return x.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}

void MooseqProcessor::applyExtras (const juce::String& text)
{
    const auto x = juce::parseXML (text);
    if (x == nullptr)
        return;
    const auto numbers = [&x] (const char* id) { return juce::StringArray::fromTokens (x->getStringAttribute (id), " ", {}); };
    const auto read = [&x] (const juce::String& id, auto& list, size_t from) { const auto s = x->getStringAttribute (id); for (size_t i = from; i < list.size(); ++i) list[i] = (uint8_t) s.substring (2 * (int) (i - from), 2 * (int) (i - from) + 2).getHexValue32(); };
    const auto p = numbers ("pattern");
    Pattern pattern;
    pattern.bars = p[0].getIntValue(); pattern.split = p[1].getIntValue(); pattern.low = p[2].getIntValue(); pattern.high = p[3].getIntValue(); pattern.steady = p[4] == "1";
    read ("figures", pattern.figs, 1);
    for (size_t b = 0; b < pattern.drawing.size(); ++b)
        read ("drawing" + juce::String ((int) b), pattern.drawing[b], 0);
    applyPattern (pattern);
    Belt foodsNow {};
    read ("foods", foodsNow, 0);
    for (size_t i = 0; i < belt.size(); ++i)
        belt[i] = foodsNow[i];
    line = (uint32_t) x->getIntAttribute ("line");
    asleep = (uint8_t) x->getIntAttribute ("asleep");
    seed = (uint32_t) x->getStringAttribute ("seed").getLargeIntValue();
    preset = x->getIntAttribute ("preset");
    name = x->getStringAttribute ("name");
    dirty = x->getIntAttribute ("dirty") != 0;
    const auto s = numbers ("style"), h = numbers ("hood");
    recipe = s[0].getIntValue(); thrown = (uint32_t) s[1].getLargeIntValue(); untouched = s[2] == "1";
    hood.mode = h[0].getIntValue(); hood.noise = h[1].getFloatValue();
    shakes.load (*x);
    tellHostAboutChange();
}

void MooseqProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (const auto xml = state.copyState().createXml())
    {
        auto* extra = xml->createNewChildElement ("MOOSEQ");
        extra->setAttribute ("look", look.load());
        extra->setAttribute ("version", 3);                         // 3: since 1.3.0, see convert()
        extra->setAttribute ("size", sizePercent.load());
        if (cows >= 0)
            extra->setAttribute ("cows", cows.load());
        extra->setAttribute ("mod", modOpen ? 1 : 0);
        extra->setAttribute ("jam", jam ? 1 : 0);
        extra->setAttribute ("preset", preset);
        extra->setAttribute ("name", name);
        extra->setAttribute ("dirty", dirty ? 1 : 0);
        extra->setAttribute ("seed", juce::String ((juce::int64) seed.load()));
        extra->setAttribute ("line", (int) line.load());
        extra->setAttribute ("asleep", (int) asleep.load());
        extra->setAttribute ("keepFrom", juce::String (keepFrom.load()));
        extra->setAttribute ("style", recipe);
        extra->setAttribute ("throw", juce::String ((juce::int64) thrown));
        extra->setAttribute ("untouched", untouched ? 1 : 0);
        extra->setAttribute ("hoodMode", hood.mode.load());
        extra->setAttribute ("hoodNoise", hood.noise.load());
        const auto hex = [] (const auto& list) { juce::String s; for (const auto& x : list) s << juce::String::toHexString ((int) x).paddedLeft ('0', 2); return s; };
        const auto p = readPattern();
        extra->setAttribute ("bars", p.bars);
        extra->setAttribute ("split", p.split);
        extra->setAttribute ("low", p.low);
        extra->setAttribute ("high", p.high);
        extra->setAttribute ("steady", p.steady ? 1 : 0);
        extra->setAttribute ("figures", hex (p.figs));
        for (size_t b = 0; b < p.drawing.size(); ++b)
            extra->setAttribute ("drawing" + juce::String ((int) b + 1), hex (p.drawing[b]));
        juce::String all;
        for (auto& f : belt)
            all << juce::String::toHexString ((int) f.load()).paddedLeft ('0', 2);
        extra->setAttribute ("foods", all);
        shakes.save (*extra);
        copyXmlToBinary (*xml, data);
    }
}

/** Projects from before 1.3: DRUNK, STONED and SPACED OUT were switches and WILD made them stronger, ARP had nine
    positions, MILK-SHAKE had 16 note values instead of 30 and only NEXT RATE and NEXT DEPTH. */
void MooseqProcessor::convert (juce::XmlElement& xml, const juce::XmlElement* extra)
{
    if (extra != nullptr && extra->getIntAttribute ("version") >= 3)
        return;
    const auto at = [&xml] (const juce::String& id) { return xml.getChildByAttribute ("id", id); };
    const auto old = [&at] (const juce::String& id, double fallback) { auto* e = at (id); return e != nullptr ? e->getDoubleAttribute ("value") : fallback; };
    const auto put = [&xml, &at] (const juce::String& id, double value)
    {
        auto* e = at (id);
        if (e == nullptr)
        {
            e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", id);
        }
        e->setAttribute ("value", value);
    };

    put ("order", placeOfOrder (juce::jlimit (0, (int) choir, juce::roundToInt (old ("order", 0)))));
    const char* const moods[] = { "drunk", "stoned", "spaced" };
    std::array<bool, 3> on {};
    for (size_t i = 0; i < 3; ++i)
    {
        on[i] = old (moods[i], 0) > 0.5;
        put (moods[i], on[i] ? 50.0 + 0.5 * juce::jlimit (0.0, 100.0, old ("wild", 0)) : 0.0);
    }
    constexpr int oldNextRate = 9, oldNextDepth = 10;
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const int next = (m + 1) % milkshake::kMods;
        if (at (modId (m, modRate)) != nullptr && old (modId (m, modSync), 1) > 0.5)
            put (modId (m, modRate), milkshake::rateFromV1 ((float) old (modId (m, modRate), 0)));
        const int target = juce::roundToInt (old (modId (m, modTarget), -1));
        if (target == oldNextRate)  put (modId (m, modTarget), firstRate + next);
        if (target == oldNextDepth) put (modId (m, modTarget), firstDepth + next);
        const auto stem = "mod" + juce::String (m + 1);
        if (const double x = old (stem + "ToNextRate", 0); std::abs (x) > 0)  put (modId (m, modTo + firstRate + next), x);
        if (const double x = old (stem + "ToNextDepth", 0); std::abs (x) > 0) put (modId (m, modTo + firstDepth + next), x);
        // What moved WILD moved the strength of the moods that were on
        const double wild = old (modId (m, modTo + targetWild), 0) + (target == targetWild ? old (modId (m, modDepth), 0) : 0);
        for (size_t i = 0; i < 3; ++i)
            if (on[i] && std::abs (wild) > 0)
                put (modId (m, modTo + targetDrunk + (int) i), juce::jlimit (-1.0, 1.0, 0.5 * wild));
    }
}

void MooseqProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;

    const bool before1 = xml->getChildByAttribute ("id", "order") == nullptr;
    auto* extra = xml->getChildByName ("MOOSEQ");
    shakes.reset();
    if (extra != nullptr)
    {
        look = extra->getIntAttribute ("look");
        sizePercent = extra->getIntAttribute ("size");
        modOpen = extra->getIntAttribute ("mod") != 0;
        cows = extra->getIntAttribute ("cows", -1);
        if (! before1)
            shakes.load (*extra);
    }

    if (before1)
    {
        // Another instrument by now: keep RATE, GATE, SWING, HOLD, looks and size, nothing that surprises
        for (auto* e : xml->getChildIterator())
            if (e->getStringAttribute ("id").startsWith ("mod") || e->getStringAttribute ("id") == "wild" || e->getStringAttribute ("id") == "memory")
                e->setAttribute ("id", "gone");
        auto* e = xml->createNewChildElement ("PARAM");
        e->setAttribute ("id", "sound");
        e->setAttribute ("value", 0);
    }

    convert (*xml, extra);

    // Parameters the saved version didn't know yet start at their defaults.
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (xml->getChildByAttribute ("id", ranged->getParameterID()) == nullptr)
            {
                auto* e = xml->createNewChildElement ("PARAM");
                e->setAttribute ("id", ranged->getParameterID());
                e->setAttribute ("value", ranged->convertFrom0to1 (ranged->getDefaultValue()));
            }

    const auto saved = extra != nullptr ? *extra : juce::XmlElement ("MOOSEQ");
    if (extra != nullptr)
        xml->removeChildElement (extra, true);
    keepIsSet = true;                       // keepFrom is known, don't take another round
    state.replaceState (juce::ValueTree::fromXml (*xml));

    // Up to 1.1 the number meant a recipe. The name decides; a preset that left the list keeps its name and all its values
    const auto p = presets::recipe (saved.getIntAttribute ("preset"));
    name = saved.getStringAttribute ("name", juce::String (p.name)).substring (0, 40);
    preset = juce::jmax (0, presets::find (name.toStdString()));
    dirty = saved.getIntAttribute ("dirty") != 0;
    jam = ! before1 && saved.getIntAttribute ("jam") != 0;
    seed = (uint32_t) saved.getStringAttribute ("seed", "1").getLargeIntValue();
    asleep = (uint8_t) (saved.getIntAttribute ("asleep") & 63);
    keepFrom = saved.getStringAttribute ("keepFrom").getLargeIntValue();
    keepIsSet = true;
    const auto all = saved.getStringAttribute ("foods"), single = saved.getStringAttribute ("belt");   // 1.0 had one food per place
    for (int i = 0; i < numSteps; ++i)
        belt[(size_t) i] = all.length() == 2 * numSteps ? (Foods) all.substring (2 * i, 2 * i + 2).getHexValue32()
                         : single.length() == numSteps  ? bit ((Food) juce::jlimit (0, (int) marble, (int) (single[i] - '0')))
                                                        : p.belt[(size_t) i];
    Pattern pattern;
    pattern.steady = saved.getIntAttribute ("steady") != 0;         // not in projects from before 1.3
    pattern.bars = juce::jlimit (1, maxBars, saved.getIntAttribute ("bars", 1));
    const int parts = saved.getIntAttribute ("split", 1);
    pattern.split = parts == 2 || parts == 4 ? parts : 1;
    pattern.low = juce::jlimit (0, (int) wayDice, saved.getIntAttribute ("low", wayUp));
    pattern.high = juce::jlimit (0, (int) wayDice, saved.getIntAttribute ("high", wayDown));
    const auto read = [&saved] (const juce::String& id, auto& list, int last)
    {
        const auto s = saved.getStringAttribute (id);
        for (size_t i = 0; i < list.size(); ++i)
            list[i] = (uint8_t) juce::jlimit (0, last, s.substring (2 * (int) i, 2 * (int) i + 2).getHexValue32());
    };
    read ("figures", pattern.figs, numOrders - 1);
    for (size_t b = 0; b < pattern.drawing.size(); ++b)
        read ("drawing" + juce::String ((int) b + 1), pattern.drawing[b], 23);
    applyPattern (pattern);
    const auto stored = (uint32_t) saved.getIntAttribute ("line", (int) sorted);
    int seen = 0;
    for (int i = 0; i < maxCows; ++i)
        seen |= 1 << (stored >> (3 * i) & 7);
    line = seen == 63 ? stored : sorted;
    recipe = juce::jlimit (0, (int) presets::numStyles - 1, saved.getIntAttribute ("style"));
    thrown = (uint32_t) saved.getStringAttribute ("throw").getLargeIntValue();
    untouched = saved.getIntAttribute ("untouched") != 0;
    hood.mode = juce::jlimit (0, 2, saved.getIntAttribute ("hoodMode"));      // not in projects from before 1.4: CLEAN
    hood.noise = juce::jlimit (0.0f, 1.0f, (float) saved.getDoubleAttribute ("hoodNoise"));
    ++loads;
    history.reset();
}

juce::AudioProcessorEditor* MooseqProcessor::createEditor() { return new MooseqEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()        { return new MooseqProcessor(); }
