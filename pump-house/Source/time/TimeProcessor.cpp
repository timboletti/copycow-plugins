#include "TimeProcessor.h"
#include "TimePresets.h"
#include "TimeEditor.h"
#include "shared/ParameterTools.h"

using namespace timeduck;

const std::vector<Division>& timeduck::divisions()
{
    static const std::vector<Division> list {
        { "4 Bars", 16 }, { "2 Bars", 8 }, { "1/1", 4 }, { "1/2 D", 3 }, { "1/2", 2 }, { "1/4 D", 1.5f }, { "1/2 T", 4.0f / 3 },
        { "1/4", 1 }, { "1/8 D", 0.75f }, { "1/4 T", 2.0f / 3 }, { "1/8", 0.5f }, { "1/16 D", 0.375f }, { "1/8 T", 1.0f / 3 },
        { "1/16", 0.25f }, { "1/16 T", 1.0f / 6 }, { "1/32", 0.125f } };
    return list;
}

static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    using namespace ducks;
    AudioProcessorValueTreeState::ParameterLayout l;
    const NormalisableRange<float> percent (0.0f, 100.0f, 0.1f);
    StringArray names;
    for (auto& d : divisions()) names.add (d.name);
    auto signedPercent = [] (float v) { const auto r = roundToInt (v); return (r > 0 ? "+" : "") + String (r) + " %"; };
    auto rateText = [] (float v) { return String (v, v < 10.0f ? 2 : 1) + " Hz"; };

    l.add (makeFloat (ids::amount, "Amount", percent, 80.0f, percentText, number));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::sync, 1 }, "Timing", StringArray { "Free", "Sync" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::division, 1 }, "Division", names, 7));
    l.add (makeFloat (ids::rate, "Rate", logRange (0.05f, 30.0f), 2.0f, rateText, number));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::shape, 1 }, "Curve", shapeNames, 0));
    l.add (makeFloat (ids::skew, "Skew", { -100.0f, 100.0f, 0.1f }, 0.0f, signedPercent, number));
    l.add (makeFloat (ids::phase, "Phase", percent, 0.0f, percentText, number));
    l.add (makeFloat (ids::smooth, "Smooth", logRange (0.5f, 200.0f), 4.0f, msText, timeNumber));
    l.add (makeFloat (ids::lowCut, "Low Cut", logRange (20.0f, 20000.0f), 20.0f, hzText, number));
    l.add (makeFloat (ids::highCut, "High Cut", logRange (20.0f, 20000.0f), 20000.0f, hzText, number));
    l.add (makeFloat (ids::output, "Output", { -24.0f, 12.0f, 0.01f }, 0.0f, dbText, number));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bypass, 1 }, "Bypass", false));
    return l;
}

TimeDuckProcessor::TimeDuckProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "TimeDuckState", createLayout()),
      presets (state, "PUMP HOUSE", "TIME DUCK", timeduck::factoryPresets()),
      custom (Curve::forShape (Shape::pump))
{
    auto raw = [this] (const char* id) { return state.getRawParameterValue (id); };
    amount = raw (ids::amount); sync = raw (ids::sync); division = raw (ids::division); rate = raw (ids::rate);
    shape = raw (ids::shape); skew = raw (ids::skew); phase = raw (ids::phase);
    smooth = raw (ids::smooth); lowCut = raw (ids::lowCut); highCut = raw (ids::highCut); output = raw (ids::output);
    bypass = raw (ids::bypass);
    presets.getExtra = [this] { const juce::ScopedLock l (curveLock); return custom.toString(); };
    presets.setExtra = [this] (const juce::String& s)
    {
        { const juce::ScopedLock l (curveLock); custom = Curve::fromString (s); }
        updateCurve();
    };
    state.addParameterListener (ids::shape, this);
    ducks::appearance::startWithLastLook (state.state, getName());
    updateCurve();
    presets.onNameChange = [this] { history.poke(); };
    history.attach (*this, {}, [this] { return juce::var (juce::Array<juce::var> { presets.currentName(), presets.getExtra(), hood.mode.load(), hood.noise.load() }); },
                    [this] (const juce::var& v)
                    {
                        const auto* a = v.getArray();
                        if (a == nullptr || a->size() != 4) return;
                        presets.setExtra ((*a)[1].toString());
                        state.state.setProperty ("presetName", (*a)[0].toString(), nullptr);
                        hood.mode = (int) (*a)[2]; hood.noise = (float) (*a)[3];
                    });
}

TimeDuckProcessor::~TimeDuckProcessor() { state.removeParameterListener (ids::shape, this); }

Curve TimeDuckProcessor::getCurve() const
{
    const auto s = (Shape) juce::jlimit (0, 7, juce::roundToInt (shape->load()));
    if (s != Shape::custom) return Curve::forShape (s);
    const juce::ScopedLock l (curveLock);
    return custom;
}

void TimeDuckProcessor::updateCurve()
{
    engine.setCurve (getCurve());
    ++curveVersion;
}

void TimeDuckProcessor::setCustomCurve (const Curve& c)
{
    { const juce::ScopedLock l (curveLock); custom = c; }
    auto* p = state.getParameter (ids::shape);
    if (juce::roundToInt (shape->load()) != (int) Shape::custom)
    {
        if (! editingCurve) p->beginChangeGesture();
        p->setValueNotifyingHost (1.0f);
        if (! editingCurve) p->endChangeGesture();
    }
    updateCurve();
    if (! editingCurve) history.poke();
}

void TimeDuckProcessor::beginCurveEdit()
{
    if (std::exchange (editingCurve, true)) return;
    state.getParameter (ids::shape)->beginChangeGesture();
}

void TimeDuckProcessor::endCurveEdit()
{
    if (! std::exchange (editingCurve, false)) return;
    state.getParameter (ids::shape)->endChangeGesture();
    history.poke();
}

static juce::String funkyName (juce::Random& r)
{
    static const juce::StringArray first { "Funky", "Wobbly", "Disco", "Greasy", "Cosmic", "Sleepy", "Bouncy", "Electric", "Rubber",
        "Moody", "Turbo", "Velvet", "Dizzy", "Sweaty", "Lunar", "Holy", "Galloping", "Midnight", "Sticky", "Barefoot", "Jurassic",
        "Hypnotic", "Grumpy", "Glitter", "Runaway", "Psychedelic" };
    static const juce::StringArray second { "Udder", "Heifer", "Hoof", "Milkshake", "Cowbell", "Butter", "Barn", "Stampede", "Tractor",
        "Haystack", "Gumboot", "Calf", "Yoghurt", "Pasture", "Bull", "Cheese", "Moo", "Farmer", "Bucket", "Meadow", "Rodeo", "Cream",
        "Bovine", "Dung Beetle", "Silo", "Buffalo" };
    static const juce::StringArray tail { " 3000", " Deluxe", " Express", " Boogie", " Shuffle", " in Space" };
    auto pick = [&r] (const juce::StringArray& a) { return a[r.nextInt (a.size())]; };
    return pick (first) + " " + pick (second) + (r.nextInt (5) == 0 ? pick (tail) : juce::String());
}

void TimeDuckProcessor::randomise (juce::Random& r)
{
    auto between = [&r] (float a, float b) { return a + (b - a) * r.nextFloat(); };
    auto chance = [&r] (float p) { return r.nextFloat() < p; };

    ducks::PresetManager::Values v;
    for (auto* base : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base)) v[p->paramID] = p->convertFrom0to1 (p->getValue());

    v[ids::amount] = between (60.0f, 100.0f);
    v[ids::skew] = chance (0.35f) ? 0.0f : between (-45.0f, 55.0f);
    v[ids::phase] = chance (0.75f) ? 0.0f : 25.0f * (float) (1 + r.nextInt (3));
    v[ids::smooth] = between (2.0f, 14.0f);
    v[ids::rate] = 0.5f * std::pow (16.0f, r.nextFloat());
    v[ids::lowCut] = chance (0.8f) ? 20.0f : between (120.0f, 600.0f);
    v[ids::highCut] = chance (0.7f) ? 20000.0f : v[ids::lowCut] > 21.0f ? between (3000.0f, 12000.0f) : between (120.0f, 500.0f);

    juce::String drawn;
    if (chance (0.5f))
    {
        // Grundform in einem geraden, punktierten oder triolischen Wert, meist Viertel
        static const int lengths[] { 7, 7, 7, 7, 10, 10, 10, 8, 12, 13, 4 };
        v[ids::division] = (float) lengths[r.nextInt ((int) std::size (lengths))];
        v[ids::shape] = (float) r.nextInt (7);
    }
    else
    {
        // Eigenes Muster: ein oder zwei Takte mit 3 bis 7 Pumpern auf dem 16tel-Raster, die Eins sitzt immer
        std::vector<int> hits { 0 };
        for (int step = 1; step < 16; ++step)
            if (chance (step % 4 == 0 ? 0.6f : step % 2 == 0 ? 0.28f : 0.12f) && hits.size() < 7) hits.push_back (step);
        std::vector<CurvePoint> points;
        for (size_t i = 0; i < hits.size(); ++i)
        {
            const auto start = (float) hits[i] / 16.0f, end = i + 1 < hits.size() ? (float) hits[i + 1] / 16.0f : 1.0f;
            const auto length = juce::jmin (end - start, between (0.12f, 0.25f));
            points.push_back ({ start, i == 0 ? 0.0f : between (0.0f, 0.4f), between (0.05f, 0.5f) });
            points.push_back ({ start + length * 0.92f, 1.0f, 0.0f });
            points.push_back ({ end, 1.0f, 0.0f });
        }
        drawn = Curve (points).toString();
        v[ids::shape] = (float) Shape::custom;
        v[ids::division] = chance (0.8f) ? 2.0f : 1.0f;
        v[ids::skew] = v[ids::phase] = 0.0f;
        v[ids::rate] = between (0.25f, 1.0f);
    }
    presets.applyValues (v, drawn.isNotEmpty() ? drawn : presets.getExtra(), funkyName (r));
}

bool TimeDuckProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && l.getMainInputChannelSet() == out;
}

void TimeDuckProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    hoodSound.prepare (sampleRate);
    boardLowCut.prepare (sampleRate);
    setLatencySamples (0);
}

void TimeDuckProcessor::run (juce::AudioBuffer<float>& buffer, bool forceBypass) noexcept
{
    const juce::ScopedNoDenormals noDenormals;
    Settings s;
    s.amount = amount->load() * 0.01f;
    s.sync = sync->load() > 0.5f;
    s.cycleBeats = divisions()[(size_t) juce::jlimit (0, (int) divisions().size() - 1, juce::roundToInt (division->load()))].beats;
    s.rateHz = rate->load();
    s.skew = skew->load() * 0.01f;
    s.phase = phase->load() * 0.01f;
    s.smoothMs = smooth->load();
    s.lowCutHz = lowCut->load();
    s.highCutHz = highCut->load();
    s.outputDb = output->load();
    s.bypass = forceBypass || bypass->load() > 0.5f;
    engine.setSettings (s);

    Transport t;
    if (auto* head = getPlayHead())
        if (const auto p = head->getPosition())
        {
            t.playing = p->getIsPlaying();
            if (const auto bpm = p->getBpm()) t.bpm = *bpm;
            if (const auto beats = p->getPpqPosition()) { t.beats = *beats; t.valid = true; }
        }
    const auto channels = juce::jmin (2, getMainBusNumOutputChannels()), samples = buffer.getNumSamples();
    levels.measure (levels.before, buffer, channels, samples);
    engine.process (buffer.getArrayOfWritePointers(), channels, samples, t);

    // Platine unter der Plakette. Das Leiern (wobble) bleibt weg, es würde den Takt um bis zu 18 ms verschieben
    const auto mode = s.bypass ? 0 : hood.mode.load (std::memory_order_relaxed);
    const auto hiss = s.bypass ? 0.0f : hood.noise.load (std::memory_order_relaxed);
    if (channels > 0 && (mode != 0 || hiss > 0.0f || hoodSound.active() || boardLowCut.active()))
        for (int i = 0; i < samples; i += 64)
        {
            const auto n = juce::jmin (64, samples - i);
            hoodSound.begin (mode, hiss, n);
            auto* left = buffer.getWritePointer (0, i);
            auto* right = channels > 1 ? buffer.getWritePointer (1, i) : nullptr;
            hoodSound.finish (left, right, n);
            boardLowCut.process (left, right, n, mode != 0 || hiss > 0.0f || hoodSound.active());
        }
    levels.measure (levels.after, buffer, channels, samples);
}

juce::AudioProcessorEditor* TimeDuckProcessor::createEditor() { return new TimeDuckEditor (*this); }

void TimeDuckProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (const auto xml = state.copyState().createXml())
    {
        xml->setAttribute ("curve", presets.getExtra());
        xml->setAttribute ("hoodMode", hood.mode.load());
        xml->setAttribute ("hoodNoise", hood.noise.load());
        copyXmlToBinary (*xml, dest);
    }
}

void TimeDuckProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return;
    const auto curve = xml->getStringAttribute ("curve");
    xml->removeAttribute ("curve");
    const auto saved = juce::ValueTree::fromXml (*xml);
    state.replaceState (saved);
    presets.setExtra (curve);
    hood.load (saved);
    history.reset();
}
