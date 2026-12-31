#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace buck;

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l; using F = AudioParameterFloat; const Settings def; const char* names[kKnobs] = { "Tune", "Sweep", "Decay", "Snap", "Hold", "Click", "Attack", "Shape", "Drive", "Boom", "Comp", "Rumble", "Vary", "Trim" };
    auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)); }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; });
    for (int k = 0; k < kKnobs; ++k) l.add (std::make_unique<F> (ParameterID { BuckProcessor::knobId (k), 1 }, names[k], NormalisableRange<float> (0, 1), def.v[(size_t) k], percent));
    StringArray c; for (auto* n : kCircuitNames) c.add (n); l.add (std::make_unique<AudioParameterChoice> (ParameterID { "circuit", 1 }, "Circuit", c, (int) Punch));
    auto dB = AudioParameterFloatAttributes().withLabel ("dB"); for (auto n : { "Low", "Mid", "High" }) l.add (std::make_unique<F> (ParameterID { "eq" + String (n), 1 }, "EQ " + String (n), NormalisableRange<float> (-15, 15), 0.0f, dB));
    NormalisableRange<float> hz (120, 7500); hz.setSkewForCentre (950); l.add (std::make_unique<F> (ParameterID { "eqMidHz", 1 }, "EQ Mid Freq", hz, 400.0f, AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "eqOn", 1 }, "EQ On", true)); l.add (std::make_unique<AudioParameterBool> (ParameterID { "keys", 1 }, "Keys", false)); l.add (std::make_unique<AudioParameterBool> (ParameterID { "hq", 1 }, "HQ", true)); StringArray d; for (auto* n : kDiceNames) d.add (n); l.add (std::make_unique<AudioParameterChoice> (ParameterID { "dice", 1 }, "Random Kind", d, (int) Clean, AudioParameterChoiceAttributes().withAutomatable (false)));
    l.add (std::make_unique<F> (ParameterID { "level", 1 }, "Level", NormalisableRange<float> (0, 1), .75f, percent)); l.add (std::make_unique<AudioParameterBool> (ParameterID { "on", 1 }, "On", true));
    l.add (std::make_unique<F> (ParameterID { "mix", 1 }, "Dry/Wet", NormalisableRange<float> (0, 1), 1.0f, percent));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "velo", 1 }, "Velocity", true));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "curve", 1 }, "Curve", 0, 127, 0, AudioParameterIntAttributes().withAutomatable (false)));   // welche gemessene Kurve, 0 = keine. Kommt mit dem Preset
    return l;
}

BuckProcessor::BuckProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "BUCKIT", makeLayout())
{
    auto raw = [this] (const char* id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; };
    for (int k = 0; k < kKnobs; ++k) knob[(size_t) k] = raw (knobId (k)); circuit = raw ("circuit"); low = raw ("eqLow"); mid = raw ("eqMid"); midHz = raw ("eqMidHz"); high = raw ("eqHigh"); eq = raw ("eqOn"); hq = raw ("hq"); keys = raw ("keys"); level = raw ("level"); on = raw ("on"); mix = raw ("mix"); curve = raw ("curve"); velo = raw ("velo");
    // Was ein Preset nicht anfasst: alles am Ausgang, QUALITY, KEYS, VELO und das Rad bei RANDOM
    user.attach (*this, "BUCK-IT", { "level", "on", "hq", "keys", "velo", "dice" }, [this] (const String& n) { presetName = n; dirty = false; }, {}, [this] (const XmlElement&) { freshUser = true; });
    loadPreset (0);
    history.attach (*this, {}, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), user.take() }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 6) { user.give ((*a)[5]); presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; } });
}
Settings BuckProcessor::settings() const
{
    Settings s; for (size_t k = 0; k < kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, knob[k]->load()); s.circuit = jlimit (0, (int) kCircuits - 1, roundToInt (circuit->load()));
    s.low = low->load(); s.mid = mid->load(); s.midHz = midHz->load(); s.high = high->load(); s.eq = eq->load() > 0.5f; s.hq = hq->load() > 0.5f; s.level = level->load(); s.on = on->load() > 0.5f; s.mix = jlimit (0.0f, 1.0f, mix->load()); s.curve = roundToInt (curve->load()); return s;
}

//==============================================================================
void BuckProcessor::prepareToPlay (double sr, int) { rate = sr; engine.set (settings()); engine.prepare (sr); engine.set (settings()); hoodSound.prepare (sr); lowCut.prepare (sr); makeUp = {}; engine.lean = 1; numHeld = 0; done = wanted.load(); peak = 0; }
bool BuckProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono(); }
void BuckProcessor::play (double n, float velocity) { if (on->load() < 0.5f) return; engine.trigger (n, velocity); ++hits; }

// Ohne KEYS klingt jede Note gleich hoch. Mit KEYS gilt die Note, eine zweite bei gehaltener erster gleitet hinueber
void BuckProcessor::note (const MidiMessage& m)
{
    if (m.isNoteOn())
    {
        const int n = m.getNoteNumber(); lastMidi = Time::getMillisecondCounter(); if (numHeld < (int) held.size()) held[(size_t) numHeld++] = n;
        const float hard = veloOn() ? m.getFloatVelocity() : 1.0f;
        if (! keysOn()) { play (tuneNote(), hard); return; }
        int k = n; while (k > 72) k -= 12; while (k < 12) k += 12; playing = k; if (numHeld > 1 && on->load() > 0.5f) { engine.slide (k); if (! engine.busy()) ++hits; } else play (k, hard);
    }
    else if (m.isNoteOff()) { int j = 0; for (int i = 0; i < numHeld; ++i) if (held[(size_t) i] != m.getNoteNumber()) held[(size_t) j++] = held[(size_t) i]; numHeld = j; }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) numHeld = 0;
}
void BuckProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
    static constexpr double damp = 1.4142136; float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? jmin (1.0f, mix + fade) : jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c) if (x[c] != nullptr) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
    }
}
static double leanOf (const copycow::HoodSound& h) { const float c = h.cents (0); return approximatelyEqual (c, 0.0f) ? 1.0 : std::pow (2.0, c / 1200.0); }
void BuckProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(), channels = audio.getNumChannels(); engine.set (settings());
    if (total == 0 || channels == 0) { for (const auto e : midi) note (e.getMessage()); midi.clear(); return; }
    float* l = audio.getWritePointer (0); float* r = channels > 1 ? audio.getWritePointer (1) : nullptr; if (const int w = wanted.load(); w != done) { done = w; play (shownNote(), 1); }
    // In Stuecken von 64: erst sagt die Platine, wie verstimmt es ist, dann spielt die Kick, dann kommen Waerme und Rauschen
    auto next = midi.cbegin(); const auto last = midi.cend();
    for (int from = 0; from < total; from += 64)
    {
        const int n = jmin (64, total - from), end = from + n; const bool live = on->load() > 0.5f; hoodSound.begin (live ? hood.mode.load (std::memory_order_relaxed) : 0, live ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n);
        engine.lean = leanOf (hoodSound); int at = from; auto run = [&] (int to) { if (to > at) { engine.process (l + at, r ? r + at : nullptr, to - at); at = to; } };
        for (; next != last && ((*next).samplePosition < end || end == total); ++next) { run (jlimit (at, end, (*next).samplePosition)); note ((*next).getMessage()); } run (end);
        hoodSound.finish (l + from, r ? r + from : nullptr, n); makeUp.run (l + from, r ? r + from : nullptr, n, live ? hood.mode.load (std::memory_order_relaxed) : 0, rate.load()); lowCut.run (l + from, r ? r + from : nullptr, n, hoodSound.active());
    }
    for (int c = 0; c < jmin (2, channels); ++c) audio.applyGain (c, 0, total, kTrim);
    midi.clear(); for (int c = 2; c < channels; ++c) audio.clear (c, 0, total);
    const float m = audio.getMagnitude (0, 0, total); if (m > peak.load()) peak = m; int p = scopeAt.load(); for (int i = 0; i < total; ++i) { scope[(size_t) p].store (l[i], std::memory_order_relaxed); p = (p + 1) & 4095; } scopeAt = p;
}

//==============================================================================
std::vector<float> BuckProcessor::renderKick (double sr, int factor, double seconds, bool bare, bool board) const
{
    Engine e; auto s = settings(); s.level = .75f; s.on = true; if (bare) { s.v[Rumble] = s.v[Vary] = 0; s.v[Out] = .75f; s.eq = false; } e.set (s); e.prepare (sr, factor); e.set (s); std::vector<float> out ((size_t) (sr * seconds)); std::array<float, 256> skip {};
    for (int i = 0; i < (bare ? 1 : (int) (sr / 25600) + 1); ++i) e.process (skip.data(), nullptr, 256); const int n = (int) out.size();
    if (board && (hood.mode.load() || hood.noise.load() > 0))   // wie im Plugin, mit einer Sekunde Vorlauf, damit das Leiern schon laeuft
    {
        copycow::HoodSound h; LowCut cut; MakeUp up; h.prepare (sr); cut.prepare (sr); for (int i = 0; i < (int) sr; i += 64) { std::fill (skip.begin(), skip.end(), 0.0f); h.begin (hood.mode.load(), hood.noise.load(), 64); h.finish (skip.data(), nullptr, 64); up.run (skip.data(), nullptr, 64, hood.mode.load(), sr); cut.run (skip.data(), nullptr, 64, h.active()); }
        e.lean = leanOf (h); e.trigger (shownNote(), 1); for (int at = 0; at < n; at += 64) { const int m = jmin (64, n - at); h.begin (hood.mode.load(), hood.noise.load(), m); e.lean = leanOf (h); e.process (out.data() + at, nullptr, m); h.finish (out.data() + at, nullptr, m); up.run (out.data() + at, nullptr, m, hood.mode.load(), sr); cut.run (out.data() + at, nullptr, m, true); } return out;
    }
    e.trigger (shownNote(), 1); for (int at = 0; at < n; at += 256) { if (at > 2048 && ! e.busy()) break; e.process (out.data() + at, nullptr, jmin (256, n - at)); }
    return out;
}
File BuckProcessor::writeWav() const
{
    const double sr = rate.load(); auto x = renderKick (sr, 16, 8, false, true); size_t n = x.size(); for (auto& y : x) y *= kTrim; while (n > 64 && std::abs (x[n - 1]) < 1.0e-4f) --n; const size_t fade = jmin (n, (size_t) (sr * 0.005)); for (size_t i = 0; i < fade; ++i) x[n - 1 - i] *= (float) i / (float) fade; if (n < 65) return {};
    // Im Musikordner, damit Projekte die Datei auch morgen noch finden
    const String name = File::createLegalFileName (presetName + " " + MidiMessage::getMidiNoteName (roundToInt (shownNote()), true, true, 3)); const auto f = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("COPYCOW/BUCK-IT").getNonexistentChildFile (name, ".wav", false);
    if (f.getParentDirectory().createDirectory().failed()) return {}; auto os = f.createOutputStream(); if (os == nullptr) return {}; WavAudioFormat w; std::unique_ptr<AudioFormatWriter> wr (w.createWriterFor (os.get(), sr, 1, 24, {}, 0)); if (wr == nullptr) return {}; os.release();
    const float* ch[1] = { x.data() }; return wr->writeFromFloatArrays (ch, 1, (int) n) ? f : File();
}

//==============================================================================
int BuckProcessor::numBanks() const { return numElementsInArray (kBanks); }
int BuckProcessor::bankSize (int b) const { return kBanks[b].size; }
String BuckProcessor::bankName (int b) const { return kBanks[b].name; }
String BuckProcessor::presetTitle (int i) const { return kPresets[i].name; }
void BuckProcessor::setParam (const String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) { const float x = p->convertTo0to1 (v); if (! approximatelyEqual (p->getValue(), x)) { p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture(); } } else jassertfalse;
}
void BuckProcessor::loadPreset (int i)
{
    const int n = numPresets(); presetIndex = (i % n + n) % n; const auto& q = kPresets[presetIndex]; for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), (float) q.v[k] / 100); setParam ("circuit", (float) q.circuit); setParam ("tune", (float) (q.note - kLowest) / kTuneRange);
    setParam ("eqLow", q.low); setParam ("eqMid", q.mid); setParam ("eqMidHz", q.midHz); setParam ("eqHigh", q.high); setParam ("eqOn", 1); setParam ("mix", 1); setParam ("curve", (float) q.curve); presetName = q.name; dirty = false; user.leave();
}
// Das Rad sagt, was herauskommen darf. Grundton immer zwischen E und H. ANY wuerfelt erst die Art, meistens sauber
void BuckProcessor::randomise()
{
    struct Span { float a, b; }; struct Kind { std::vector<int> circuits; int noteA, noteB; Span sweep, decay, snap, hold, click, attack, shape, drive, boom, comp, vary; float rumble; Span low, mid, high; };
    static const Kind kinds[kDice] = {
        {}, { { Punch, Punch, Moo, Hoof, Metal }, 29, 34, { .4f, .7f }, { .3f, .52f }, { .25f, .52f }, { .12f, .38f }, { .1f, .42f }, { .46f, .62f }, { 0, .16f }, { 0, 0 }, { 0, .2f }, { 0, .2f }, { 0, 0 }, 0, { -1, 2 }, { -6, 0 }, { -3, 3 } },
        { { Punch, Punch, Metal, Hoof, Skin }, 31, 37, { .4f, .78f }, { .1f, .28f }, { .05f, .34f }, { .06f, .24f }, { .25f, .55f }, { .5f, .66f }, { 0, .16f }, { 0, .04f }, { 0, 0 }, { .05f, .18f }, { 0, 0 }, 0, { -1, 2 }, { -5, 0 }, { 0, 4 } },
        { { Moo, Moo, Metal, Punch, Dust }, 28, 32, { .2f, .5f }, { .5f, .82f }, { .3f, .55f }, { .05f, .3f }, { 0, .22f }, { .4f, .58f }, { 0, .12f }, { 0, .06f }, { .1f, .55f }, { 0, .15f }, { 0, .08f }, .15f, { 0, 2 }, { -5, 0 }, { -9, -1 } },
        { { Skin, Skin, Skin, Dust }, 30, 38, { .25f, .5f }, { .18f, .5f }, { .2f, .5f }, { 0, .12f }, { .15f, .55f }, { .45f, .65f }, { .1f, .65f }, { 0, .06f }, { 0, .2f }, { 0, .2f }, { .08f, .28f }, 0, { -1, 2 }, { -5, 1 }, { -6, 2 } },
        { { Hard, Hard, Punch, Hoof, Skin }, 29, 34, { .45f, .85f }, { .3f, .5f }, { .25f, .58f }, { .1f, .3f }, { .2f, .6f }, { .5f, .7f }, { .3f, .8f }, { .35f, .8f }, { 0, .2f }, { .1f, .45f }, { 0, .1f }, .25f, { 0, 2 }, { -5, 2 }, { -6, 1 } },
        { { Rubber, Rubber, Metal, Dust, Hoof }, 27, 38, { .3f, 1 }, { .25f, .7f }, { .3f, .85f }, { 0, .2f }, { .1f, .6f }, { .35f, .75f }, { .4f, 1 }, { 0, .25f }, { 0, .3f }, { 0, .2f }, { 0, .3f }, .3f, { -2, 2 }, { -6, 4 }, { -6, 4 } }, {} };
    static const char* const a[] = { "KNOCKED OVER", "HEAVY", "FLYING", "MIDNIGHT", "RUSTY", "STUBBORN", "SWOLLEN", "LOOSE", "HOLLOW", "ANGRY", "SLEEPY", "BORROWED" }; static const char* const b[] = { "BUCKET", "HOOF", "BARN DOOR", "UDDER", "TROUGH", "BULL", "MILKMAN", "FENCE", "CHURN", "HEIFER", "TRACTOR", "SALOON" };
    auto set = [this] (int k, float v) { setParam (knobId (k), jlimit (0.0f, 1.0f, v)); }; int d = jlimit (0, (int) kDice - 1, roundToInt (value ("dice")));
    // Pegel nach der Spitze stellen, damit nichts anstoesst
    auto level = [&] { for (int i = 0; i < 2; ++i) { if (i == 0) set (Out, .45f); float top = .05f; for (auto y : renderKick (24000, 2, .3, false)) top = jmax (top, std::abs (y)); set (Out, jmin (.85f, value ("out") * (float) std::pow (.77 / top, 1 / 2.4094))); } };
    if (d == Similar)   // dieselbe Kick, ein bisschen anders
    {
        for (int k : { (int) Sweep, (int) Decay, (int) Snap, (int) Hold, (int) Click, (int) Attack, (int) Shape }) { const float v = value (knobId (k)); set (k, v + in (-.09f, .09f)); } for (int k : { (int) Drive, (int) Boom, (int) Comp }) if (const float v = value (knobId (k)); v > .02f) set (k, v * in (.7f, 1.3f));
        setParam ("eqMid", jlimit (-15.0f, 15.0f, value ("eqMid") + in (-1.5f, 1.5f))); setParam ("eqHigh", jlimit (-15.0f, 15.0f, value ("eqHigh") + in (-1.5f, 1.5f))); level(); dirty = true; return;
    }
    if (d == Any) { static const int often[] = { Clean, Clean, Clean, Clean, Tight, Tight, Deep, Deep, Drum, Dirty, Odd }; d = often[random.nextInt (numElementsInArray (often))]; }
    const auto& q = kinds[d]; auto of = [this] (Span x) { return in (x.a, x.b); }; const int c = q.circuits[(size_t) random.nextInt ((int) q.circuits.size())]; setParam ("circuit", (float) c); set (Tune, (float) (q.noteA + random.nextInt (q.noteB - q.noteA + 1) - kLowest) / kTuneRange);
    set (Sweep, of (q.sweep)); set (Decay, of (q.decay)); set (Snap, of (q.snap)); set (Hold, of (q.hold)); set (Click, of (q.click)); set (Attack, of (q.attack)); set (Shape, of (q.shape) * (d != Dirty && d != Odd && c == Metal ? .4f : 1)); set (Drive, of (q.drive)); set (Boom, random.nextFloat() < .5f ? of (q.boom) : 0); set (Comp, of (q.comp)); set (Vary, of (q.vary)); set (Rumble, random.nextFloat() < q.rumble ? in (.3f, .65f) : 0);
    setParam ("eqLow", std::round (of (q.low))); setParam ("eqMid", std::round (of (q.mid))); setParam ("eqMidHz", in (240, 700)); setParam ("eqHigh", std::round (of (q.high))); setParam ("eqOn", 1); setParam ("mix", 1); setParam ("curve", 0); level();
    presetName = String (a[random.nextInt (numElementsInArray (a))]) + " " + b[random.nextInt (numElementsInArray (b))]; dirty = false; user.leave();
}

//==============================================================================
void BuckProcessor::getStateInformation (MemoryBlock& data)
{
    auto s = apvts.copyState(); hood.save (s); user.save (s); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); s.setProperty ("cow", cow, nullptr); s.setProperty ("size", sizePercent, nullptr); if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
}
void BuckProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return; auto s = ValueTree::fromXml (*xml); apvts.replaceState (s);
    presetName = s.getProperty ("presetName", "KICK").toString(); presetIndex = 0; for (int i = 0; i < numPresets(); ++i) if (presetTitle (i) == presetName) presetIndex = i;   // ueber den Namen, Nummern koennen sich aendern
    dirty = s.getProperty ("dirty", false); cow = jlimit (-1, 1, (int) s.getProperty ("cow", -1)); look = jlimit (0, 3, (int) s.getProperty ("look", 1)); sizePercent = jlimit (50, 150, (int) s.getProperty ("size", 90)); hood.load (s); user.load (s); history.reset();
}
AudioProcessorEditor* BuckProcessor::createEditor() { return new BuckEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BuckProcessor(); }
