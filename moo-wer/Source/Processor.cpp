#include "Processor.h"
#include "Editor.h"
using namespace juce;
using MP = MowerProcessor;

namespace
{
String hzText (float u) { const double f = mower::hzOf (u); return f < 1000 ? String (roundToInt (f)) + " Hz" : String (f / 1000, 1) + " kHz"; }
AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&l] (const String& id, const String& name, NormalisableRange<float> r, float def, std::function<String (float)> show, std::function<float (const String&)> read, const String& label = {}) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel (label).withStringFromValueFunction ([show] (float v, int) { return show (v); }).withValueFromStringFunction (read))); };
    auto flag = [&l] (const String& id, const String& name) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, false)); };
    auto percent = [] (float v) { return String (roundToInt (v * 100)); }; auto fromPercent = [] (const String& t) { return t.getFloatValue() / 100; };
    auto fromHz = [] (const String& t) { const double f = t.getDoubleValue() * (t.containsIgnoreCase ("k") ? 1000 : 1); return (float) jlimit (0.0, 1.0, mower::posOf (jmax (1.0, f))); };
    const NormalisableRange<float> unit (0, 1); const mower::Settings d;
    add ("amount", "Amount", unit, d.amount, percent, fromPercent, "%"); add ("focus", "Focus", unit, d.focus, percent, fromPercent, "%"); add ("speed", "Speed", unit, d.speed, percent, fromPercent, "%"); add ("mix", "Mix", unit, d.mix, percent, fromPercent, "%");
    add ("low", "Low Edge", unit, 0, hzText, fromHz); add ("high", "High Edge", unit, 1, hzText, fromHz);
    add ("line", "Line", { -62, 0 }, d.line, [] (float v) { return String (v + 14, 1); }, [] (const String& t) { return t.getFloatValue() - 14; }, "dB");
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray { "SOFT", "HARD" }, 0)); flag ("ruffle", "Ruffle"); flag ("delta", "Delta"); flag ("bypass", "Matched Bypass");
    for (int i = 0; i < mower::kPoints; ++i)
    {
        const String n = "Point " + String (i + 1) + " "; flag (MP::pointId (i, "On"), n + "On"); add (MP::pointId (i, "Freq"), n + "Frequency", unit, 0.25f + 0.25f * (float) i, hzText, fromHz);
        add (MP::pointId (i, "Eat"), n + "Eat", { -1, 1 }, 0, [] (float v) { return String (mower::times (v), 2); }, [] (const String& t) { const float x = jlimit (0.0f, 3.0f, t.getFloatValue()); return x >= 1 ? (x - 1) / 2 : x - 1; }, "x"); add (MP::pointId (i, "Q"), n + "Q", unit, 0.406f, [] (float v) { return String (MP::qOf (MP::widthOf (v)), 2); }, fromPercent);
    }
    return l;
}

// Name, AMOUNT, FOCUS, SPEED, MIX, von, bis, Modus, Punkte { Hz, Appetit, Q }
const char* const banks[MP::kBanks] = { "VOICE", "DRUMS", "SYNTH", "BASS", "MIX", "RUFFLE" };
const MP::Preset presets[MP::kBanks * MP::kPerBank] = {
    { "VOCAL SPA",      .55f, .50f, .60f, 1,    220,  14000, 0, {} },
    { "LISP LOST",      .62f, .45f, .88f, 1,    3800, 13000, 0, {} },
    { "NOSE JOB",       .60f, .65f, .45f, 1,    500,  2600,  0, { { 1050, .45f, .55f } } },
    { "MORNING VOICE",  .55f, .35f, .30f, 1,    110,  700,   0, {} },
    { "CLOSE MIC",      .48f, .40f, .35f, 1,    90,   12000, 0, { { 230, .55f, .45f }, { 3000, -.5f, .35f } } },
    { "SHOUTING FARMER",.60f, .50f, .80f, 1,    900,  9000,  1, { { 3200, .30f, .40f } } },
    { "COW CHOIR",      .42f, .60f, .35f, 1,    250,  9000,  0, {} },
    { "PODCOW",         .45f, .35f, .50f, 1,    110,  11000, 0, { { 6500, .35f, .45f } } },
    { "ROBOT ICE",      .70f, .78f, .72f, 1,    1800, 12000, 0, {} },

    { "HAT GROOMER",    .62f, .40f, .80f, 1,    2400, 16000, 0, {} },
    { "CYMBAL COMB",    .55f, .55f, .55f, 1,    3000, 16000, 0, {} },
    { "SNARE RING",     .78f, .80f, .50f, 1,    180,  1800,  0, {} },
    { "TOM HUM",        .80f, .72f, .25f, 1,    60,   600,   0, {} },
    { "ROOM TAMER",     .50f, .35f, .40f, 1,    180,  8000,  0, { { 450, .45f, .40f } } },
    { "TIN BUCKET",     .68f, .60f, .70f, 1,    600,  7000,  0, {} },
    { "STAMPEDE",       .55f, .50f, .75f, 1,    40,   16000, 1, {} },
    { "OVERHEADS",      .45f, .35f, .62f, 1,    1200, 16000, 1, {} },
    { "LOOP DOCTOR",    .52f, .50f, .68f, .9f,  200,  16000, 0, { { 90, -1, .25f } } },

    { "FRESH COAT",     .50f, .55f, .50f, 1,    40,   16000, 0, {} },
    { "ACID REFLUX",    .78f, .70f, .85f, 1,    180,  16000, 0, {} },
    { "SCREAMING SAW",  .60f, .50f, .55f, 1,    1500, 14000, 0, { { 3500, .40f, .40f } } },
    { "GLASS PAD",      .48f, .62f, .22f, 1,    700,  16000, 0, {} },
    { "SELF OSCILLATE", .95f, .90f, .80f, 1,    250,  12000, 0, {} },
    { "FM TEETH",       .66f, .68f, .70f, 1,    900,  16000, 0, {} },
    { "WARM ORGAN",     .40f, .40f, .30f, 1,    120,  5000,  0, {} },
    { "PLUCK POLISH",   .52f, .50f, .90f, 1,    800,  14000, 0, {} },
    { "FILTER PEAK",    .72f, .75f, .60f, 1,    300,  9000,  1, {} },

    { "BARN BOOM",      .70f, .60f, .30f, 1,    40,   440,   0, {} },
    { "REESE LEASH",    .58f, .50f, .55f, 1,    180,  6000,  0, { { 70, -1, .25f } } },
    { "WOLF NOTE",      .90f, .88f, .30f, 1,    60,   400,   0, {} },
    { "GROWL CAGE",     .62f, .48f, .72f, 1,    300,  9000,  1, {} },
    { "BASS GUITAR",    .48f, .55f, .40f, 1,    90,   4000,  0, { { 800, .30f, .45f } } },
    { "FRET NOISE",     .60f, .45f, .92f, 1,    1800, 9000,  0, {} },
    { "MUDDY BOOTS",    .55f, .35f, .28f, 1,    130,  500,   0, {} },
    { "SUB SAFE",       .55f, .50f, .50f, 1,    150,  16000, 0, {} },
    { "303 LEASH",      .75f, .72f, .78f, .9f,  250,  7000,  0, {} },

    { "GENTLE TOUCH",   .25f, .25f, .35f, 1,    40,   16000, 0, {} },
    { "BUS PASS",       .30f, .30f, .45f, 1,    150,  14000, 0, { { 60, -1, .25f } } },
    { "HARSH BUS",      .42f, .35f, .60f, 1,    1800, 12000, 0, {} },
    { "MOO THERAPY",    1,    .30f, .70f, .8f,  40,   16000, 0, {} },
    { "MASTER KISS",    .20f, .20f, .40f, 1,    200,  16000, 0, {} },
    { "LOUD PARTS",     .40f, .30f, .60f, 1,    800,  14000, 1, {} },
    { "PHONE VIDEO",    .65f, .45f, .55f, 1,    200,  12000, 0, { { 2500, .35f, .40f } } },
    { "SMALL ROOM",     .60f, .50f, .25f, 1,    80,   1200,  0, {} },
    { "OLD RECORD",     .50f, .40f, .45f, 1,    1000, 9000,  0, {} },

    { "BAD HAIR DAY",   .45f, .80f, .70f, 1,    40,   16000, 2, {} },
    { "ELECTRIC FENCE", .80f, 1,    .90f, .8f,  330,  16000, 2, {} },
    { "GLASS UDDER",    1,    .95f, .25f, .6f,  240,  16000, 2, {} },
    { "SINGING PIPES",  .70f, .90f, .12f, .7f,  200,  5000,  2, {} },
    { "ANGRY WASP",     .85f, .75f, 1,    .7f,  900,  12000, 2, {} },
    { "BELL COW",       .60f, 1,    .20f, .8f,  700,  9000,  2, {} },
    { "HOLLOW LOG",     .75f, .60f, .30f, .7f,  90,   1500,  2, {} },
    { "RUSTY GATE",     .90f, .85f, .60f, .55f, 500,  7000,  2, {} },
    { "A BIT OF EDGE",  .22f, .55f, .55f, 1,    1500, 14000, 2, {} } };
}

MowerProcessor::MowerProcessor() : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "MOOWER", makeLayout())
{
    const char* const ids[] = { "amount", "focus", "speed", "mix", "low", "high", "line", "mode", "ruffle", "delta", "bypass" }; for (size_t i = 0; i < p.size(); ++i) p[i] = apvts.getRawParameterValue (ids[i]);
    const char* const w[] = { "On", "Freq", "Eat", "Q" }; for (int i = 0; i < mower::kPoints; ++i) for (int k = 0; k < 4; ++k) pt[(size_t) i][(size_t) k] = apvts.getRawParameterValue (pointId (i, w[k]));
    loadPreset (findPreset ("FRESH COAT")); setLatencySamples (1024);
    history.attach (*this, {}, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), quality.load(), live.load() }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 7) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; quality = (int) (*a)[5]; setLive ((*a)[6]); } });
}
void MowerProcessor::setParam (const String& id, float v)
{
    auto* q = apvts.getParameter (id); if (q == nullptr) { jassertfalse; return; } const float n = q->convertTo0to1 (v); if (approximatelyEqual (q->getValue(), n)) return; q->beginChangeGesture(); q->setValueNotifyingHost (n); q->endChangeGesture();
}
mower::Settings MowerProcessor::settings() const
{
    mower::Settings s; auto f = [this] (int i) { return p[(size_t) i]->load (std::memory_order_relaxed); }; s.amount = f (0); s.focus = f (1); s.speed = f (2); s.mix = f (3); s.lo = jmin (f (4), f (5)); s.hi = jmax (f (4), f (5)); s.line = f (6); s.hard = f (7) > 0.5f; s.ruffle = f (8) > 0.5f; s.delta = f (9) > 0.5f; s.bypass = f (10) > 0.5f;
    for (size_t i = 0; i < mower::kPoints; ++i) { auto g = [this, i] (size_t k) { return pt[i][k]->load (std::memory_order_relaxed); }; s.pts[i] = { g (0) > 0.5f, g (1), g (2), widthOf (g (3)) }; }
    s.quality = quality; s.live = live; s.solo = solo; if (s.solo >= mower::kPoints || (s.solo >= 0 && ! s.pts[(size_t) s.solo].on)) s.solo = -1; return s;
}
bool MowerProcessor::fitLine() { const float t = engine.topNow.load(); if (t < -76) return false; setParam ("line", (float) jlimit (-62, 0, roundToInt (t - 12))); return true; }
void MowerProcessor::setHard (bool h) { if (h && ! flag ("mode")) fitLine(); setParam ("mode", h ? 1.0f : 0.0f); }
void MowerProcessor::setLive (bool b) { live = b; setLatencySamples (engine.latency (b)); }

//==============================================================================
const char* MowerProcessor::bankName (int b) { return banks[b]; }
const MowerProcessor::Preset& MowerProcessor::preset (int i) { return presets[jlimit (0, numPresets() - 1, i)]; }
int MowerProcessor::findPreset (const String& n) { for (int i = 0; i < numPresets(); ++i) if (n == presets[i].name) return i; return -1; }
void MowerProcessor::loadPreset (int i)
{
    presetIndex = (i % numPresets() + numPresets()) % numPresets(); const auto& q = presets[presetIndex]; auto pos = [] (float hz) { return (float) jlimit (0.0, 1.0, mower::posOf (hz)); };
    setParam ("amount", q.amount); setParam ("focus", q.focus); setParam ("speed", q.speed); setParam ("mix", q.mix); setParam ("low", pos (q.low)); setParam ("high", pos (q.high));
    if (q.mode == 1 && ! fitLine()) setParam ("line", -33); setParam ("mode", q.mode == 1 ? 1.0f : 0.0f); setParam ("ruffle", q.mode == 2 ? 1.0f : 0.0f);
    for (int k = 0; k < mower::kPoints; ++k) { const auto& t = q.p[k]; setParam (pointId (k, "On"), t.hz > 0 ? 1.0f : 0.0f); if (t.hz > 0) { setParam (pointId (k, "Freq"), pos (t.hz)); setParam (pointId (k, "Eat"), t.eat); setParam (pointId (k, "Q"), t.q); } }
    solo = -1; presetName = q.name; dirty = false;
}

//==============================================================================
void MowerProcessor::prepareToPlay (double sr, int) { engine.prepare (sr); setLatencySamples (engine.latency (live)); }
bool MowerProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet(), mono = AudioChannelSet::mono(), stereo = AudioChannelSet::stereo(); if (wrapperType == wrapperType_AudioUnit && i == mono && o == stereo) return true; return (o == stereo || o == mono) && i == o;
}
void MowerProcessor::run (AudioBuffer<float>& a, bool hostBypass)
{
    ScopedNoDenormals no; const int n = a.getNumSamples(), channels = a.getNumChannels(); if (n == 0 || channels == 0) return; if (getMainBusNumInputChannels() == 1 && channels > 1) a.copyFrom (1, 0, a, 0, 0, n);
    auto s = settings(); s.hostBypass = hostBypass; const int mode = hood.mode.load (std::memory_order_relaxed); const float noise = hood.noise.load (std::memory_order_relaxed); float* l = a.getWritePointer (0); float* r = channels > 1 ? a.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; i += 64) engine.process (l + i, r ? r + i : nullptr, jmin (64, n - i), s, mode, noise); for (int c = 2; c < channels; ++c) a.clear (c, 0, n);
}
void MowerProcessor::getStateInformation (MemoryBlock& d)
{
    auto s = apvts.copyState(); s.setProperty ("preset", presetIndex, nullptr); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); s.setProperty ("size", sizePercent, nullptr); s.setProperty ("quality", quality.load(), nullptr); s.setProperty ("live", live.load(), nullptr); s.setProperty ("rate", rate, nullptr);
    if (cows == 0 || cows == 1) s.setProperty ("cows", cows, nullptr); hood.save (s); if (auto x = s.createXml()) copyXmlToBinary (*x, d);
}
void MowerProcessor::setStateInformation (const void* d, int size)
{
    auto x = getXmlFromBinary (d, size); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; auto s = ValueTree::fromXml (*x); apvts.replaceState (s);
    presetName = s.getProperty ("presetName", "FRESH COAT").toString(); presetIndex = jmax (0, findPreset (presetName)); dirty = s.getProperty ("dirty", false); look = jlimit (0, 3, (int) s.getProperty ("look", 1)); sizePercent = jlimit (50, 150, (int) s.getProperty ("size", 90)); setQuality (s.getProperty ("quality", (int) mower::Whole)); setLive (s.getProperty ("live", false)); rate = jlimit (0, 2, (int) s.getProperty ("rate", 0));
    cows = s.hasProperty ("cows") ? jlimit (0, 1, (int) s["cows"]) : -1; hood.load (s); solo = -1; history.reset();
}
AudioProcessorEditor* MowerProcessor::createEditor() { return new MowerEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MowerProcessor(); }
