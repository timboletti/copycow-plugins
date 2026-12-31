#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace rump;

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l; using F = AudioParameterFloat;
    auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)); }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; });
    auto knob = [&] (const String& id, const String& name, float def) { l.add (std::make_unique<F> (ParameterID { id, 1 }, name, NormalisableRange<float> (0, 1), def, percent)); };
    auto flip = [&] (const String& id, const String& name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    const char* nice[3] = { "Clap", "Rim", "Snare" }; const float level[3] { .75f, .6f, .66f };
    for (int h : { 0, 2, 1 })   // wie am Geraet
    {
        const String n = nice[h]; StringArray types; for (int i = 0; i < 9; ++i) types.add (h ? String (kTypeNames[h][i]) : String (kTypeNames[0][i]) + " / " + kTypeNames[3][i]);
        flip (RumpProcessor::id (h, "On"), n + " On", true); if (h == 0) l.add (std::make_unique<AudioParameterChoice> (ParameterID { "clapEngine", 1 }, "Clap Engine", StringArray { "Synth", "Human" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { RumpProcessor::id (h, "Type"), 1 }, n + " Type", types, 1)); knob (RumpProcessor::id (h, "Tune"), n + " Tune", .5f); knob (RumpProcessor::id (h, "Decay"), n + " Decay", .45f);
        knob (RumpProcessor::id (h, RumpProcessor::bodyId (h)), n + " " + RumpProcessor::bodyId (h), h ? .5f : .3f); knob (RumpProcessor::id (h, RumpProcessor::edgeId (h)), n + " " + (h ? RumpProcessor::edgeId (h) : "Loose"), .5f); knob (RumpProcessor::id (h, "Vary"), n + " Vary", .15f);
        if (h == 0) knob ("clapSpread", "Clap Spread", .4f); if (h == 2) knob ("snareCut", "Snare Hi Cut", 1); knob (RumpProcessor::id (h, "Late"), n + " Late", 0); knob (RumpProcessor::id (h, "Level"), n + " Level", level[h]);
    }
    knob ("snap", "Snap", .3f); knob ("drive", "Drive", .15f); knob ("comp", "Comp", .25f); knob ("room", "Room", .25f); knob ("size", "Size", .35f); flip ("gate", "Gate", false); knob ("wide", "Wide", .3f); knob ("level", "Level", .75f); flip ("hq", "HQ", true);
    l.add (std::make_unique<F> (ParameterID { "trim", 1 }, "Trim", NormalisableRange<float> (.25f, 2.5f), 1.0f, AudioParameterFloatAttributes().withAutomatable (false)));
    StringArray d; for (auto* n : kDiceNames) d.add (n); l.add (std::make_unique<AudioParameterChoice> (ParameterID { "dice", 1 }, "Random Kind", d, (int) Any, AudioParameterChoiceAttributes().withAutomatable (false)));
    return l;
}

RumpProcessor::RumpProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "RUMPSHOT", makeLayout())
{
    auto raw = [this] (const String& i) { auto* p = apvts.getRawParameterValue (i); jassert (p != nullptr); return p; };
    for (int h = 0; h < 3; ++h) row[h] = { raw (id (h, "Type")), raw (id (h, "Tune")), raw (id (h, "Decay")), raw (id (h, bodyId (h))), raw (id (h, edgeId (h))), raw (id (h, "Level")), raw (id (h, "Late")), raw (id (h, "Vary")), raw (id (h, "On")) };
    human = raw ("clapEngine"); spread = raw ("clapSpread"); cut = raw ("snareCut"); snapKnob = raw ("snap"); drive = raw ("drive"); comp = raw ("comp"); room = raw ("room"); size = raw ("size"); gate = raw ("gate"); wide = raw ("wide"); out = raw ("level"); trim = raw ("trim"); hq = raw ("hq");
    setLatencySamples (kLatency); loadPreset (0);
    user.attach (*this, "RUMP-SHOT", { "level", "hq", "dice" }, [this] (const String& n) { presetName = n; dirty = false; }, {}, [this] (const XmlElement&) { freshUser = true; });
}
Settings RumpProcessor::settings() const
{
    Settings s; auto x = [] (std::atomic<float>* p) { return (double) jlimit (0.0f, 1.0f, p->load()); };
    for (int h = 0; h < 3; ++h) { const auto& r = row[h]; s.type[h] = jlimit (0, 8, roundToInt (r.type->load())) + (h == 0 && human->load() > .5f ? kSynth : 0); s.tune[h] = x (r.tune); s.decay[h] = x (r.decay); s.body[h] = x (r.body); s.edge[h] = x (r.edge); s.level[h] = x (r.level); s.late[h] = x (r.late); s.vary[h] = x (r.vary); s.on[h] = r.on->load() > .5f; }
    s.spread = x (spread); s.hicut = x (cut); s.snap = x (snapKnob); s.drive = x (drive); s.comp = x (comp); s.room = x (room); s.size = x (size); s.wide = x (wide); s.gate = gate->load() > .5f; s.out = x (out); s.trim = trim->load(); s.hq = hq->load() > .5f || isNonRealtime(); return s;
}

//==============================================================================
void RumpProcessor::prepareToPlay (double sr, int) { rate = sr; engine.set (settings()); engine.prepare (sr); hoodSound.prepare (sr); lowCut.prepare (sr); rolling = false; setLatencySamples (kLatency); wanted = 0; }
bool RumpProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono(); }
// wake: auch ein Sound, der schlaeft, ist zu hoeren. Nur beim Klick auf seine Kuh
void RumpProcessor::play (float v, int only, bool wake)
{
    if (only >= 0 && ! wake && row[only].on->load() < .5f) return; engine.trigger (v, only); ++struck; for (int h = 0; h < 3; ++h) if (only < 0 ? row[h].on->load() > .5f : only == h) { force[h] = v; ++hits[h]; }
}
// ANALOG, BARN FIND und NOISE machen leises Rumpeln, das vorher nicht da war. 80 Hz mit 12 dB je Oktave: darunter hoert auch die tiefste Snare auf
void RumpProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
    static constexpr double damp = 1.4142136; float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? jmin (1.0f, mix + fade) : jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c) if (x[c] != nullptr) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
    }
}
void RumpProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(), channels = audio.getNumChannels(); engine.set (settings()); if (total == 0 || channels == 0) { midi.clear(); return; }
    float* l = audio.getWritePointer (0); float* r = channels > 1 ? audio.getWritePointer (1) : nullptr; int at = 0; float spare[256]; { bool go = false; if (auto* ph = getPlayHead()) if (const auto pos = ph->getPosition()) go = pos->getIsPlaying(); rolling = go; }
    if (const int w = wanted.exchange (0); w != 0) { if (w & 8) play (1, -1, false); else for (int h = 0; h < 3; ++h) if (w & (1 << h)) play (1, h, true); }
    auto run = [&] (int to) { while (at < to) { const int n = r ? to - at : jmin (256, to - at); stretch (engine, hoodSound, lowCut, hood, l + at, r ? r + at : spare, n); if (! r) for (int i = 0; i < n; ++i) l[at + i] = (l[at + i] + spare[i]) * .5f; at += n; } };
    for (const auto e : midi)
    {
        const auto m = e.getMessage(); if (! m.isNoteOn()) continue; run (jlimit (at, total, e.samplePosition)); lastMidi = Time::getMillisecondCounter();
        int only = -1; for (int h = 0; h < 3; ++h) if (m.getNoteNumber() == kSoundKey[h]) only = h; play (m.getFloatVelocity(), only, false);
    }
    run (total);
    midi.clear(); for (int c = 2; c < channels; ++c) audio.clear (c, 0, total);
    auto up = [] (std::atomic<float>& a, float v) { if (v > a.load()) a = v; }; for (int i = 0; i < 2; ++i) up (peak[i], audio.getMagnitude (jmin (i, channels - 1), 0, total)); for (int i = 0; i < 6; ++i) { up (voicePeak[i], engine.peaks[i]); engine.peaks[i] = 0; }
}

//==============================================================================
// Platine unter der Plakette: Leiern auf die Tonhoehe jedes Sounds, Waerme und Rauschen am Ende. Bei CLEAN und NOISE 0 aendert sich kein Bit
void RumpProcessor::stretch (Engine& e, copycow::HoodSound& h, LowCut& low, const copycow::HoodState& st, float* l, float* r, int total)
{
    const int mode = st.mode.load (std::memory_order_relaxed); const float noise = st.noise.load (std::memory_order_relaxed);
    for (int i = 0; i < total; i += 64)
    {
        const int n = jmin (64, total - i); h.begin (mode, noise, n); for (int k = 0; k < 3; ++k) e.bendTo (k, mode ? h.cents (k) : 0.0f); e.run (l + i, r + i, n); h.finish (l + i, r + i, n); low.run (l + i, r + i, n, h.active());
        if (h.active()) for (int k = i; k < i + n; ++k) { l[k] = jlimit (-1.0f, 1.0f, l[k]); r[k] = jlimit (-1.0f, 1.0f, r[k]); }
    }
    // Ganz am Ausgang, hinter allem: 4 dB leiser. Der Klang aendert sich dadurch nicht
    FloatVectorOperations::multiply (l, kOutGain, total); FloatVectorOperations::multiply (r, kOutGain, total);
}
AudioBuffer<float> RumpProcessor::render (Settings s, double sr, double seconds, int only, const copycow::HoodState* board) const
{
    auto e = std::make_unique<Engine>(); e->set (s); e->prepare (sr); const int n = (int) (sr * seconds); AudioBuffer<float> b (2, n + kLatency); b.clear(); if (board) { copycow::HoodSound h; h.prepare (sr); for (int i = 0; i < 700; ++i) h.begin (board->mode.load(), board->noise.load(), 64); for (int k = 0; k < 3; ++k) e->bendTo (k, board->mode.load() ? h.cents (k) : 0.0f); e->trigger (1, only); LowCut low; low.prepare (sr); if (h.active()) low.mix = 1; stretch (*e, h, low, *board, b.getWritePointer (0), b.getWritePointer (1), n + kLatency); }
    else { e->trigger (1, only); e->run (b.getWritePointer (0), b.getWritePointer (1), n + kLatency); }
    AudioBuffer<float> o (2, n); for (int c = 0; c < 2; ++c) o.copyFrom (c, 0, b, c, kLatency, n); return o;
}
File RumpProcessor::writeWav() const
{
    auto s = settings(); s.hq = true; auto b = render (s, rate, 6, -1, &hood); int n = b.getNumSamples();
    while (n > 64 && jmax (std::abs (b.getSample (0, n - 1)), std::abs (b.getSample (1, n - 1))) < 1.0e-4f * kOutGain) --n; if (n < 65) return {}; b.applyGainRamp (n - jmin (n, (int) (rate * .005)), jmin (n, (int) (rate * .005)), 1, 0);
    // Im Musikordner, damit Projekte die Datei auch morgen noch finden
    const auto f = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("COPYCOW/RUMP-SHOT").getNonexistentChildFile (File::createLegalFileName (presetName), ".wav", false); if (f.getParentDirectory().createDirectory().failed()) return {};
    auto os = f.createOutputStream(); if (os == nullptr) return {}; WavAudioFormat w; std::unique_ptr<AudioFormatWriter> wr (w.createWriterFor (os.get(), rate, 2, 24, {}, 0)); if (wr == nullptr) return {}; os.release(); return wr->writeFromAudioSampleBuffer (b, 0, n) ? f : File();
}

//==============================================================================
int RumpProcessor::numBanks() const { return numElementsInArray (kBanks); }
int RumpProcessor::bankSize (int b) const { return kBanks[b].size; }
String RumpProcessor::bankName (int b) const { return kBanks[b].name; }
String RumpProcessor::presetTitle (int i) const { return kPresets[i].name; }
void RumpProcessor::setParam (const String& i, float v)
{
    if (auto* p = apvts.getParameter (i)) { const float x = p->convertTo0to1 (v); if (! approximatelyEqual (p->getValue(), x)) { p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture(); } } else jassertfalse;
}
// Presets und RANDOM kommen aehnlich laut heraus. Danach zaehlen nur noch die Regler, nichts regelt heimlich nach
void RumpProcessor::even()
{
    auto s = settings(); for (auto& y : s.vary) y = 0; s.out = .75; s.trim = .25; s.hq = false; const double sr = 24000; const auto b = render (s, sr, .5); const float* l = b.getReadPointer (0); const float* r = b.getReadPointer (1); const int n = b.getNumSamples(), w = (int) (sr * .05); double a = 0, m = 0, k = 0;
    for (int i = 0; i < n; ++i) { a += l[i] * l[i] + r[i] * r[i]; if (i >= w) a -= l[i - w] * l[i - w] + r[i - w] * r[i - w]; m = jmax (m, a / w / 2); k = jmax (k, (double) jmax (std::abs (l[i]), std::abs (r[i]))); }
    setParam ("trim", (float) jlimit (.25, 2.5, jmin (.2 / jmax (std::sqrt (m) * 4, 1e-4), 1.4 / jmax (k * 4, 1e-4))));
}
void RumpProcessor::loadPreset (int i)
{
    const int n = numPresets(); presetIndex = (i % n + n) % n; const auto& q = kPresets[presetIndex]; const PresetSound* s[3] = { &q.clap, &q.rim, &q.snare };
    for (int h = 0; h < 3; ++h) { const auto& p = *s[h]; setParam (id (h, "On"), (float) p.on); setParam (id (h, "Type"), (float) (p.type % 9)); setParam (id (h, "Tune"), p.tune); setParam (id (h, "Decay"), p.decay); setParam (id (h, bodyId (h)), p.body); setParam (id (h, edgeId (h)), p.edge); setParam (id (h, "Level"), p.level); setParam (id (h, "Late"), p.late); setParam (id (h, "Vary"), p.vary); }
    setParam ("clapEngine", q.clap.type >= kSynth ? 1.0f : 0.0f); static const char* const fx[8] = { "snap", "drive", "comp", "room", "size", "wide", "clapSpread", "snareCut" }; for (int k = 0; k < 8; ++k) setParam (fx[k], q.fx[k]); setParam ("gate", q.gate ? 1.0f : 0.0f); even(); presetName = q.name; dirty = false; user.leave();
}
void RumpProcessor::randomise()
{
    static const char* const a[] = { "CHEEKY", "SLAPPY", "GOLDEN", "STOLEN", "MIDNIGHT", "NERVOUS", "SWEATY", "CRISPY", "LOUD", "SUNBURNT" }; static const char* const b[] = { "BACKSIDE", "HIGH FIVE", "TIN ROOF", "MILK PAIL", "BARN DOOR", "APPLAUSE", "KNUCKLES", "FENCE POST", "CRICKET", "STAMPEDE" };
    const int w = jlimit (0, (int) kDice - 1, pick ("dice")); auto set = [this] (const String& i, float v) { setParam (i, jlimit (0.0f, 1.0f, v)); }; auto chance = [this] (float p) { return random.nextFloat() < p; };
    if (w == Similar)   // derselbe Schlag, ein bisschen anders
    {
        auto shift = [&] (const String& i, float d) { set (i, value (i) + in (-d, d)); }; for (int h = 0; h < 3; ++h) for (auto* k : { "Tune", "Decay", bodyId (h), edgeId (h) }) shift (id (h, k), .09f); for (auto* k : { "snap", "comp", "size", "wide", "clapSpread" }) shift (k, .08f);
        for (auto* k : { "drive", "room" }) if (value (k) > .01f) shift (k, .08f); if (value ("snareCut") < .985f) shift ("snareCut", .08f); even(); dirty = true; return;   // was aus ist, bleibt aus
    }
    const bool T = w == Tight, B = w == Big, D = w == Dirty, O = w == Odd; int up[3]; for (auto& x : up) x = chance (B ? .92f : T ? .55f : .7f) ? 1 : 0; while (up[0] + up[1] + up[2] < (B ? 2 : 1)) up[random.nextInt (3)] = 1; int lead; do lead = random.nextInt (3); while (! up[lead]); const float base = O ? in (.1f, .9f) : in (.38f, .62f);
    using V = std::vector<int>; static const V odd[3] = { { 4, 6, 8, 7 }, { 5, 7, 8, 6 }, { 5, 7, 8, 4 } }, clean[3] = { { 0, 1, 2, 3, 4 }, { 0, 1, 2, 3, 6 }, { 0, 1, 2, 4, 8 } }, tight[3] = { { 2, 1, 5 }, { 0, 2, 3, 7 }, { 2, 4, 6 } }; const V* list = O ? odd : w == Clean ? clean : T ? tight : nullptr;
    for (int h = 0; h < 3; ++h)
    {
        set (id (h, "On"), (float) up[h]); setParam (id (h, "Type"), (float) (list ? list[h][(size_t) random.nextInt ((int) list[h].size())] : random.nextInt (9))); set (id (h, "Tune"), base + in (-.07f, .07f)); set (id (h, "Decay"), T ? in (.08f, .32f) : B ? in (.45f, .75f) : in (.25f, .6f)); set (id (h, bodyId (h)), h ? in (.25f, .8f) : chance (.8f) ? in (.1f, .5f) : in (.5f, 1));
        set (id (h, "Level"), h == lead ? in (.72f, .8f) : in (.45f, .68f)); set (id (h, edgeId (h)), h ? in (.25f, .8f) : T ? in (0, .35f) : in (.1f, B || O ? .85f : .65f)); set (id (h, "Vary"), h ? in (0, .35f) : in (.1f, .8f)); set (id (h, "Late"), h == lead || chance (.6f) ? 0 : in (.05f, B || O ? .7f : .35f));
    }
    set ("snap", in (T ? .3f : .1f, .65f)); set ("drive", D ? in (.45f, .95f) : w == Clean ? in (0, .1f) : in (0, .35f)); set ("comp", in (.1f, B || D ? .7f : .4f)); set ("room", T ? in (0, .12f) : B ? in (.4f, .8f) : chance (.25f) ? 0 : in (.08f, .45f)); set ("size", T ? in (.05f, .25f) : B ? in (.4f, .85f) : in (.15f, .6f));
    set ("wide", in (0, B ? .8f : .5f)); set ("snareCut", chance (.6f) ? 1 : in (.45f, .9f)); set ("clapSpread", T ? in (0, .4f) : in (.1f, 1)); set ("clapEngine", chance (.5f) ? 1.0f : 0.0f); set ("gate", chance (B ? .4f : .1f) ? 1.0f : 0.0f); even();
    presetName = String (a[random.nextInt (numElementsInArray (a))]) + " " + b[random.nextInt (numElementsInArray (b))]; dirty = false; user.leave();
}

//==============================================================================
// UNDO laeuft ganz auf dem Nachrichten-Thread, nur forget kommt auch von woanders. LEVEL, HQ und WHAT gehoeren dazu, Groesse und Look nicht
RumpProcessor::Snap RumpProcessor::snap() const { Snap s; for (auto* p : getParameters()) s.v.push_back (p->getValue()); s.name = presetName; s.index = presetIndex; s.dirty = dirty; s.own = user.take(); return s; }
void RumpProcessor::rest() { if (forget.exchange (false)) { past.clear(); future.clear(); } resting = snap(); }
void RumpProcessor::settle() { if (forget.load()) { rest(); return; } auto now = snap(); if (now == resting) return; past.push_back (resting); if (past.size() > 100) past.erase (past.begin()); future.clear(); resting = std::move (now); }
bool RumpProcessor::undo (bool redo)
{
    if (forget.load()) rest(); auto& from = redo ? future : past; auto& to = redo ? past : future; if (from.empty()) return false; to.push_back (snap()); const Snap s = from.back(); from.pop_back(); const auto& all = getParameters();
    for (int i = 0; i < all.size() && i < (int) s.v.size(); ++i) if (! approximatelyEqual (all[i]->getValue(), s.v[(size_t) i])) { all[i]->beginChangeGesture(); all[i]->setValueNotifyingHost (s.v[(size_t) i]); all[i]->endChangeGesture(); } presetName = s.name; presetIndex = s.index; dirty = s.dirty; user.give (s.own); resting = snap(); return true;
}

//==============================================================================
// Projekte aus 1.0.0: SYNC lief andersherum (jetzt LOOSE, dieselbe Parameter-ID), und der Clap-DECAY war bei gleicher Stellung laenger. Umgerechnet klingen sie wie vorher
static void convert (ValueTree& s)
{
    auto at = [&] (const char* id) { return s.getChildWithProperty ("id", id); }; if (auto c = at ("clapSync"); c.isValid()) c.setProperty ("value", 1 - (float) c.getProperty ("value", .5f), nullptr);
    if (auto c = at ("clapDecay"); c.isValid()) c.setProperty ("value", (float) jlimit (0.0, 1.0, (std::log (.06 / .022) + (double) (float) c.getProperty ("value", .45f) * std::log (13.0)) / std::log (27.0)), nullptr);
}
void RumpProcessor::getStateInformation (MemoryBlock& data)
{
    auto s = apvts.copyState(); hood.save (s); user.save (s); s.setProperty ("fassung", 101, nullptr); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); if (cow >= 0) s.setProperty ("cow", cow, nullptr); s.setProperty ("size", sizePercent, nullptr); if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
}
void RumpProcessor::setStateInformation (const void* data, int bytes)
{
    auto xml = getXmlFromBinary (data, bytes); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return; auto s = ValueTree::fromXml (*xml); if (! s.hasProperty ("fassung")) convert (s); hood.load (s); apvts.replaceState (s);
    presetName = s.getProperty ("presetName", "HIT").toString(); presetIndex = 0; for (int i = 0; i < numPresets(); ++i) if (presetTitle (i) == presetName) presetIndex = i;   // ueber den Namen, Nummern koennen sich aendern
    dirty = s.getProperty ("dirty", false); if (s.hasProperty ("cow")) cow = jlimit (0, 1, (int) s.getProperty ("cow")); look = jlimit (0, 3, (int) s.getProperty ("look", 1)); sizePercent = jlimit (50, 150, (int) s.getProperty ("size", 90)); user.load (s); forget = true;
}
AudioProcessorEditor* RumpProcessor::createEditor() { return new RumpEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RumpProcessor(); }
