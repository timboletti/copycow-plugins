#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace hay;

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l; using P = HayProcessor; auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)); }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; });
    auto knob = [&] (int k, const char* n, float v) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { P::knobId (k), 1 }, n, NormalisableRange<float> (0, 1), v, percent)); };
    auto choice = [&] (int k, const char* n, const StringArray& c, int v) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { P::knobId (k), 1 }, n, c, v)); }; auto flag = [&] (const char* id, const char* n, bool v) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, n, v)); };
    StringArray types, rates; for (auto& t : kType) types.add (t.name); for (auto& r : kRates) rates.add (r.name);
    choice (P::OType, "Open Type", types, 3); knob (P::OTune, "Open Tune", .5f); knob (P::ODecay, "Open Decay", .55f); knob (P::OColor, "Open Color", .12f); knob (P::ODirt, "Open Dirt", .55f); knob (P::OWide, "Open Wide", .25f); knob (P::OLevel, "Open Level", .75f);
    choice (P::CType, "Closed Type", types, 4); knob (P::CTune, "Closed Tune", .5f); knob (P::CDecay, "Closed Decay", .38f); knob (P::CColor, "Closed Color", .3f); knob (P::CTak, "Closed Tak", .6f); knob (P::CWide, "Closed Wide", .1f); knob (P::CLevel, "Closed Level", .75f);
    knob (P::Swing, "Swing", 0); knob (P::Human, "Human", .1f); flag ("choke", "Choke", false); knob (P::Swirl, "Swirl", 0); knob (P::Graze, "Graze", 0); choice (P::RateK, "Move Rate", rates, 5); choice (P::ShapeK, "Move Shape", StringArray (kShapes, 6), 0);
    knob (P::Drunk, "Drunk", 0); knob (P::Stoned, "Stoned", 0); knob (P::Spaced, "Spaced Out", 0); choice (P::FillK, "Fill Type", StringArray (kFills, 5), 0); choice (P::Every, "Fill Every", { "OFF", "8 BARS", "4 BARS", "2 BARS", "BAR" }, 0); flag ("go", "Fill Go", false);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "what", 1 }, "Random What", StringArray { "BEAT", "BOTH", "SOUND" }, 1, AudioParameterChoiceAttributes().withAutomatable (false))); knob (P::Level, "Level", .75f); flag ("seq", "Sequencer", true);
    for (int i = 0; i < 2; ++i) { const int o = i * 6; static const char* const n[2][6] = { { "Layer 1 Type", "Layer 1 Tune", "Layer 1 Decay", "Layer 1 Color", "Layer 1 Pan", "Layer 1 Level" }, { "Layer 2 Type", "Layer 2 Tune", "Layer 2 Decay", "Layer 2 Color", "Layer 2 Pan", "Layer 2 Level" } }; choice (P::AType + o, n[i][0], types, i ? 7 : 8); knob (P::ATune + o, n[i][1], .5f); knob (P::ADecay + o, n[i][2], .5f); knob (P::AColor + o, n[i][3], .2f); knob (P::APan + o, n[i][4], i ? .65f : .35f); knob (P::ALevel + o, n[i][5], 0); }
    knob (P::OCut, "Open Cut", 1); knob (P::CCut, "Closed Cut", 1); knob (P::ACut, "Layer 1 Cut", 1); knob (P::BCut, "Layer 2 Cut", 1); choice (P::SwirlOn, "Swirl Hat", { "OPEN", "BOTH", "CLOSED" }, 1); choice (P::GrazeOn, "Graze Hat", { "OPEN", "BOTH", "CLOSED" }, 1); knob (P::OPan, "Open Pan", .5f); knob (P::CPan, "Closed Pan", .5f);   // hinten angehaengt, damit die alten Nummern bleiben
    return l;
}
HayProcessor::HayProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "HAYHAT", makeLayout())
{
    auto get = [this] (const char* id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; }; for (int k = 0; k < kKnobs; ++k) knob[(size_t) k] = get (knobId (k)); choke = get ("choke"); hold = get ("go"); seq = get ("seq"); loadPreset (0); mine = beat;
}
Settings HayProcessor::settings() const
{
    Settings s; s.ot = raw (OTune); s.od = raw (ODecay); s.oc = raw (OColor); s.ox = raw (ODirt); s.ow = raw (OWide); s.ol = raw (OLevel); s.ct = raw (CTune); s.cd = raw (CDecay); s.cc = raw (CColor); s.cx = raw (CTak); s.cw = raw (CWide); s.cl = raw (CLevel); s.out = raw (Level); s.oq = raw (OCut); s.cq = raw (CCut); s.op = raw (OPan); s.cp = raw (CPan);
    s.om = typeId (0); s.cm = typeId (1); s.choke = choke->load() > .5f; s.shape = pick (ShapeK); s.swirlOn = pick (SwirlOn); s.swirl = raw (Swirl); s.li = bpmNow.load() / 15 / kRates[pick (RateK)].steps; s.drunk = raw (Drunk); s.stoned = raw (Stoned); for (int i = 0; i < 2; ++i) { const int o = i * 6; s.ly[(size_t) i] = { layerId (i), raw (ATune + o), raw (ADecay + o), raw (AColor + o), raw (APan + o), raw (ALevel + o), raw (ACut + i) }; } return s;
}
Groove HayProcessor::groove() const { Groove g; g.swing = raw (Swing); g.human = raw (Human); g.graze = raw (Graze); g.grazeOn = pick (GrazeOn); g.drunk = raw (Drunk); g.stoned = raw (Stoned); g.spaced = raw (Spaced); g.rate = pick (RateK); g.shape = pick (ShapeK); g.fill = pick (FillK); g.every = pick (Every); g.openType = typeId (0); g.choke = choke->load() > .5f; g.held = hold->load() > .5f; return g; }

String HayProcessor::tell (int k) const
{
    const float x = raw (k); auto ms = [] (double s) { return s < 1 ? String (roundToInt (s * 1000)) + " MS" : String (s, 2) + " S"; };
    switch (k)
    {
        case OType: case CType: case AType: case BType: return kType[pick (k)].name; case OTune: case CTune: case ATune: case BTune: { const double q = roundToInt ((x - .5) * 240) / 10.0; return (q > 0 ? "+" : "") + String (q, 1) + " SEMI"; } case ODecay: return ms (lengthOf (0, typeId (0), x)); case CDecay: return ms (lengthOf (1, typeId (1), x)); case ADecay: return ms (layerSeconds (0)); case BDecay: return ms (layerSeconds (1)); case OPan: case CPan: case APan: case BPan: { const int q = roundToInt ((x - .5f) * 200); return std::abs (q) < 2 ? String ("CENTER") : (q < 0 ? "L " : "R ") + String (std::abs (q)); }
        case OCut: case CCut: case ACut: case BCut: return x > .995f ? String ("OFF") : String (cutHz (x) / 1000, 1) + " KHZ";
        case SwirlOn: case GrazeOn: return StringArray ("OPEN ONLY", "BOTH HATS", "CLOSED ONLY")[pick (k)];
        case OWide: case CWide: return x < .01f ? String ("MONO") : String (roundToInt (x * 100)) + "%"; case OColor: case CColor: case AColor: case BColor: return x < .02f ? String ("METAL") : x > .98f ? String ("NOISE") : String (roundToInt (x * 100)) + "% NOISE"; case Swing: return String (roundToInt (50 + 18 * x)) + "%";
        case RateK: return kRates[pick (k)].name; case ShapeK: return kShapes[pick (k)]; case FillK: return kFills[pick (k)]; case Every: { const int e = kEvery[pick (k)]; return e == 0 ? String ("OFF") : e == 1 ? String ("BAR") : String (e) + " BARS"; } case What: return StringArray ("BEAT", "BOTH", "SOUND")[pick (k)];
        case ALevel: case BLevel: if (x <= .01f) return "OFF"; [[fallthrough]]; case OLevel: case CLevel: case Level: { if (x < .001f) return "SILENT"; const double g = 48 * std::log10 (x / .75); return (g > .05 ? "+" : "") + String (std::abs (g) < .05 ? 0.0 : g, 1) + " DB"; } default: return x < .01f ? String ("OFF") : String (roundToInt (x * 100)) + "%";
    }
}

//==============================================================================
void HayProcessor::prepareToPlay (double sr, int) { rate = sr; engine.p = settings(); engine.prepare (sr); hoodSound.prepare (sr); lowCut.prepare (sr); hoodGain = hood.mode.load() == 2 ? 1.68f : 1.0f; queued = 0; mode = 0; preview = 0; previewSeen = 0; rolling = false; hosted = false; for (auto& p : peak) p = 0; const SpinLock::ScopedLockType l (lock); mine = beat; }
bool HayProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono(); }
void HayProcessor::fire (const Hit& h, int step) { engine.trigger (h); if (h.echo) return; int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b > 0) shows[(size_t) a] = { h.h, h.vel, step }; fifo.finishedWrite (b); }
// Einen halben Schritt voraus, damit DRUNK und HUMAN auch zu frueh kommen duerfen, ohne dass das Plugin Latenz braucht
void HayProcessor::schedule (double until)
{
    int guard = 0; for (; (double) nextStep < until + kEarly && guard < 64; ++nextStep, ++guard)
    {
        const int64 bar = nextStep >= 0 ? nextStep / 16 : -((15 - nextStep) / 16); Events e; events (mine, now, bar, (int) (nextStep - bar * 16), e);
        for (auto& x : e) if (queued < (int) queue.size()) { Due q; q.at = (double) (bar * 16) + x.p; q.src = nextStep; q.hit = { x.h, x.v, x.tune, x.dec, x.pan, x.mv, x.echo, true, x.lf }; queue[(size_t) queued++] = q; }
    }
}
void HayProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
    static constexpr double damp[2] = { 1.8477591, .7653669 }; float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? jmin (1.0f, mix + fade) : jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c) if (x[c] != nullptr) { double y = x[c][j]; for (int k = 0; k < 2; ++k) { double* z = s[c] + k * 2; const double hp = (y - (damp[k] + g) * z[0] - z[1]) / (1 + damp[k] * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; y = hp; } x[c][j] += ((float) y - x[c][j]) * mix; }
    }
}
void HayProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(), channels = audio.getNumChannels(); if (total == 0 || channels == 0) { midi.clear(); return; }
    double tempo = 120, song = 0; bool playing = false; if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) tempo = jlimit (10.0, 999.0, *b); if (auto t = q->getPpqPosition()) { song = *t * 4; playing = q->getIsPlaying(); } }
    bpmNow.store (tempo, std::memory_order_relaxed); engine.p = settings(); now = groove(); { const SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) mine = beat; } const double per = tempo / 15 / rate; const bool withSeq = seq->load() > .5f;   // per: Schritte je Sample

    // Laeuft der Song, spielt der Sequencer mit. Steht er, gibt es Kostproben, und GO laeuft, solange man drueckt
    int want = playing && withSeq ? 1 : 0; const int asked = preview.load(); if (asked != previewSeen) { previewSeen = asked; if (! playing) { if (mode == 2) mode = 0; previewEnd = 16; } } if (! playing && (now.held || (mode == 2 ? inner < previewEnd : previewEnd > 0))) want = 2; if (want != 2) previewEnd = 0;
    double pos = want == 1 ? song : inner;
    if (want != mode) { queued = 0; mode = want; if (want == 2) inner = pos = 0; if (want) nextStep = (int64) std::ceil (pos - 1e-6); }
    else if (want == 1 && std::abs (pos - expected) > .05)
    {
        // Sprung oder Loop: was schon unterwegs ist (Echos), klingt weiter, was hinter der Naht laege, faellt weg
        int keep = 0; const double shift = pos - expected; const auto edge = (int64) std::floor (expected + .02); for (int i = 0; i < queued; ++i) if (queue[(size_t) i].src < edge) { queue[(size_t) keep] = queue[(size_t) i]; queue[(size_t) keep++].at += shift; } queued = keep; nextStep = (int64) std::ceil (pos - 1e-6);
    }
    if (want) schedule (pos + total * per); rolling.store (want != 0, std::memory_order_relaxed); hosted.store (playing, std::memory_order_relaxed); songStep.store (want ? pos : 0, std::memory_order_relaxed);
    { int a, b, c, d; tapFifo.prepareToRead (tapFifo.getNumReady(), a, b, c, d); auto take = [&] (int from, int n) { for (int i = from; i < from + n; ++i) { Hit h; h.h = taps[(size_t) i].h; h.vel = taps[(size_t) i].v; fire (h, -1); } }; take (a, b); take (c, d); tapFifo.finishedRead (b + d); }

    float* l = audio.getWritePointer (0); float* r = channels > 1 ? audio.getWritePointer (1) : nullptr; std::array<float, 256> spare; int at = 0; bool alive = false;
    auto render = [&] (int to) { while (at < to) { const int n = jmin (256, to - at); alive |= engine.process (l + at, r ? r + at : spare.data(), n); if (! r) for (int i = 0; i < n; ++i) l[at + i] = .5f * (l[at + i] + spare[(size_t) i]); at += n; } };
    auto ev = midi.cbegin();
    for (;;)
    {
        int best = -1, when = total; if (want) for (int i = 0; i < queued; ++i) { const int k = jmax (at, (int) std::round ((queue[(size_t) i].at - pos) / per)); if (k < when) { when = k; best = i; } }
        if (ev != midi.cend() && jlimit (at, total - 1, (*ev).samplePosition) <= when)
        {
            // C, F# und G# sind die geschlossene, D und A# die offene, in jeder Oktave. So passen auch die ueblichen Drum-Noten
            const auto m = (*ev).getMessage(); render (jlimit (at, total - 1, (*ev).samplePosition)); ++ev; if (m.isNoteOn()) { const int k = m.getNoteNumber() % 12; if (k == 0 || k == 6 || k == 8 || k == 2 || k == 10) { Hit h; h.h = k == 2 || k == 10 ? Open : Closed; h.vel = m.getFloatVelocity(); fire (h, -1); } } else if (m.isAllSoundOff()) engine.stopAll(); continue;
        }
        if (best < 0) break; render (when); const auto q = queue[(size_t) best]; queue[(size_t) best] = queue[(size_t) --queued]; fire (q.hit, (int) (((q.src % 16) + 16) % 16));
    }
    render (total); for (int i = 0; i < total; i += 64) { const int n = jmin (64, total - i); hoodSound.begin (hood.mode.load (std::memory_order_relaxed), hood.noise.load (std::memory_order_relaxed), n); hoodSound.wobble (l + i, r ? r + i : nullptr, n); hoodSound.finish (l + i, r ? r + i : nullptr, n);
        // BARN FIND nimmt die Hoehen weg, und Hats bestehen fast nur daraus: 4.5 dB zurueck. Sonst genau 1
        const float to = hood.mode.load (std::memory_order_relaxed) == 2 ? 1.68f : 1.0f; if (hoodGain != to || to != 1.0f) { float next = hoodGain + (to - hoodGain) * jmin (1.0f, (float) (n / (.05 * rate))); if (std::abs (to - next) < .0005f) next = to; for (int j = 0; j < n; ++j) { const float g = hoodGain + (next - hoodGain) * (float) (j + 1) / (float) n; l[i + j] *= g; if (r) r[i + j] *= g; } hoodGain = next; }
        lowCut.run (l + i, r ? r + i : nullptr, n, hoodSound.active()); }   // Platine unter der Plakette
    midi.clear(); for (int c = 2; c < channels; ++c) audio.clear (c, 0, total); expected = pos + total * per; if (want == 2) inner = expected;
    if (alive) for (int c = 0; c < 2; ++c) { const float m = audio.getMagnitude (jmin (c, channels - 1), 0, total); if (m > peak[(size_t) c].load()) peak[(size_t) c] = m; }
}
void HayProcessor::taste() { if (hosted.load()) return; if (on ("seq")) { ++preview; return; } push ({ Closed, 1 }); push ({ Open, .8f }); }

//==============================================================================
// UNDO. Alles auf dem Nachrichten-Thread, nur forget kommt auch von woanders
HayProcessor::Snap HayProcessor::snap() const { Snap s; for (int k = 0; k < kKnobs; ++k) s.v[(size_t) k] = raw (k); s.choke = on ("choke"); s.seq = on ("seq"); s.dirty = dirty; s.beat = pattern(); s.style = style; s.seed = seed; s.busy = busy; s.name = presetName; s.index = presetIndex; return s; }
void HayProcessor::rest() { if (forget.exchange (false)) { past.clear(); future.clear(); } resting = snap(); }
void HayProcessor::settle() { if (forget.load()) { rest(); return; } auto now = snap(); if (now == resting) return; past.push_back (resting); if (past.size() > 100) past.erase (past.begin()); future.clear(); resting = std::move (now); }
bool HayProcessor::undo (bool redo)
{
    if (forget.load()) rest(); auto& from = redo ? future : past; auto& to = redo ? past : future; if (from.empty()) return false; to.push_back (snap()); const Snap s = from.back(); from.pop_back();
    for (int k = 0; k < kKnobs; ++k) if (! approximatelyEqual (s.v[(size_t) k], raw (k))) setKnob (k, s.v[(size_t) k]); setParam ("choke", s.choke ? 1.0f : 0.0f); setParam ("seq", s.seq ? 1.0f : 0.0f); style = s.style; seed = s.seed; busy = s.busy; edit ([&] (Pattern& p) { p = s.beat; }); presetName = s.name; presetIndex = s.index; dirty = s.dirty; resting = snap(); return true;
}

//==============================================================================
// Muster
void HayProcessor::run (int h, bool fresh) { if (fresh) seed[(size_t) h] = random.nextInt (1 << 20); const auto c = runCells (h, style[(size_t) h], busy[(size_t) h], seed[(size_t) h]); edit ([&] (Pattern& p) { p.c[(size_t) h] = c; }); }
File HayProcessor::writeMidi() const
{
    // So viele Takte, bis man hoert, was sich ueber die Takte bewegt
    const auto g = groove(); const auto p = pattern(); Groove still = g; still.held = false; const int bars = g.drunk > .01 || g.stoned > .01 || g.spaced > .01 || g.graze > .01 || g.every || g.human > .01 ? 4 : 1; MidiMessageSequence s; const double tick = 240;
    s.addEvent (MidiMessage::tempoMetaEvent (roundToInt (60.0e6 / bpmNow.load())).withTimeStamp (0)); s.addEvent (MidiMessage::timeSignatureMetaEvent (4, 4).withTimeStamp (0));
    for (int b = 0; b < bars; ++b) for (int k = 0; k < kSteps; ++k) { Events e; events (p, still, b, k, e); for (auto& x : e) { const double t = jmax (0.0, std::round ((b * 16 + x.p) * tick)); if (t >= bars * 16 * tick) continue; const int n = x.h ? 42 : 46; s.addEvent (MidiMessage::noteOn (1, n, jlimit (.01f, 1.0f, x.v)).withTimeStamp (t)); s.addEvent (MidiMessage::noteOff (1, n).withTimeStamp (jmin (t + 50, bars * 16 * tick))); } }
    s.addEvent (MidiMessage::endOfTrack().withTimeStamp (bars * 16 * tick)); s.sort(); s.updateMatchedPairs(); MidiFile f; f.setTicksPerQuarterNote (960); f.addTrack (s);
    const auto file = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("COPYCOW/HAY-HAT").getNonexistentChildFile (File::createLegalFileName (presetName), ".mid", false); if (file.getParentDirectory().createDirectory().failed()) return {}; FileOutputStream o (file); return o.openedOk() && f.writeTo (o) ? file : File();
}

//==============================================================================
int HayProcessor::numBanks() const { return numElementsInArray (kBanks); }
int HayProcessor::bankSize (int b) const { return kBanks[b].size; }
String HayProcessor::bankName (int b) const { return kBanks[b].name; }
String HayProcessor::presetTitle (int i) const { return kPresets[i].name; }
void HayProcessor::setParam (const String& id, float v) { if (auto* p = apvts.getParameter (id)) { const float x = p->convertTo0to1 (v); if (! approximatelyEqual (p->getValue(), x)) { p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture(); } } else jassertfalse; }
// MOVE, FILL EVERY, CHOKE, LEVEL und SEQ bleiben, wie sie sind
void HayProcessor::loadPreset (int i)
{
    presetIndex = (i % kNumPresets + kNumPresets) % kNumPresets; const auto& q = kPresets[presetIndex]; Pattern p; for (size_t s = 0; s < kSteps; ++s) { p.c[0][s] = cellOf (q.open[s]); p.c[1][s] = cellOf (q.closed[s]); } edit ([&] (Pattern& b) { b = p; });
    setKnob (OType, (float) q.ot); setKnob (CType, (float) q.ct); for (int k = 0; k < 4; ++k) { setKnob (OTune + k, q.o[k]); setKnob (CTune + k, q.c[k]); } setKnob (OWide, q.ow); setKnob (CWide, q.cw); setKnob (OLevel, .75f); setKnob (CLevel, .75f); for (int k = OCut; k <= BCut; ++k) setKnob (k, 1); setKnob (OPan, .5f); setKnob (CPan, .5f); setKnob (Swing, q.swing); setKnob (Human, q.human); setKnob (Drunk, q.drunk); setKnob (Stoned, q.stoned); setKnob (Spaced, q.spaced); setKnob (FillK, (float) q.fill); for (int i = 0; i < 2; ++i) { const auto& y = q.ly[i]; const int o = i * 6; setKnob (AType + o, y.l > 0 ? (float) y.type : (float) (i ? 7 : (q.ot + 5) % 9)); setKnob (ATune + o, y.l > 0 ? y.t : .5f); setKnob (ADecay + o, y.l > 0 ? y.d : .5f); setKnob (AColor + o, y.l > 0 ? y.c : .2f); setKnob (APan + o, y.l > 0 ? y.pan : i ? .65f : .35f); setKnob (ALevel + o, y.l); } presetName = q.name; dirty = false;
}
void HayProcessor::randomise()
{
    const int w = pick (What); auto maybe = [this] (float p) { return random.nextFloat() < p; };
    if (w < 2)
    {
        const float dens = in (.25f, .95f); const bool off = maybe (.6f); Pattern p; bool any = false;
        for (int s = 0; s < kSteps; ++s)
        {
            const bool o = maybe (off ? (s % 4 == 2 ? .8f : .05f) : s % 4 == 2 ? .3f : s % 2 ? .16f : .05f); any |= o; if (o) p.c[0][(size_t) s] = { maybe (.3f) ? kAccent : kNormal, 1, 1 };
            if (! o && maybe (s % 2 ? dens * .7f : dens)) p.c[1][(size_t) s] = { s % 4 == 0 && maybe (.5f) ? kAccent : kNormal, maybe (s % 4 == 3 ? .2f : .04f) ? 2 + (int) in (0, 2.4f) : 1, 1 };
        }
        if (! any) p.c[0][(size_t) (2 + 4 * random.nextInt (4))] = { kAccent, 1, 1 }; edit ([&] (Pattern& b) { b = p; }); setKnob (Swing, maybe (.5f) ? 0 : in (.15f, .9f)); setKnob (Human, in (0, .3f)); setKnob (FillK, (float) random.nextInt (5));
    }
    if (w > 0)
    {
        setKnob (OType, maybe (.12f) ? 8.0f : (float) random.nextInt (8)); setKnob (CType, (float) random.nextInt (8)); setKnob (OWide, in (0, .8f)); setKnob (CWide, maybe (.5f) ? 0 : in (.1f, .6f)); setKnob (OTune, in (.3f, .7f)); setKnob (ODecay, in (.3f, .8f)); setKnob (OColor, maybe (.7f) ? in (0, .35f) : in (.5f, 1)); setKnob (ODirt, in (.2f, .95f));
        for (int o = 0; o < 12; o += 6) { setKnob (AType + o, (float) random.nextInt (9)); setKnob (ATune + o, in (.35f, .75f)); setKnob (ADecay + o, in (.2f, .7f)); setKnob (AColor + o, in (0, .5f)); setKnob (APan + o, in (.1f, .9f)); setKnob (ALevel + o, maybe (.35f) ? in (.4f, .65f) : 0); }
        setKnob (CTune, in (.35f, .8f)); setKnob (CDecay, in (.1f, .45f)); setKnob (CColor, maybe (.7f) ? in (0, .4f) : in (.5f, 1)); setKnob (CTak, in (.3f, 1)); for (int k = OCut; k <= BCut; ++k) setKnob (k, maybe (.3f) ? in (.3f, .8f) : 1); { const float q = maybe (.3f) ? in (.08f, .25f) * (maybe (.5f) ? 1.0f : -1.0f) : 0; setKnob (OPan, .5f + q); setKnob (CPan, .5f - q); }
    }
    static const char* const a[] = { "DUSTY", "ITCHY", "GOLDEN", "STOLEN", "MIDNIGHT", "NERVOUS", "WET", "CRISPY", "LOUD", "SUNBURNT", "TIPSY", "BORROWED" }; static const char* const b[] = { "HAYSTACK", "PITCHFORK", "TIN ROOF", "MILK CAN", "COWBOY HAT", "STRAW", "BARN CAT", "CHAIN", "CRICKET", "SCARECROW", "FENCE POST", "WEATHERCOCK" }; presetName = String (a[random.nextInt (12)]) + " " + b[random.nextInt (12)]; dirty = false;
}

//==============================================================================
void HayProcessor::getStateInformation (MemoryBlock& data)
{
    auto s = apvts.copyState(); const auto p = pattern(); for (size_t h = 0; h < 2; ++h) { String t; for (auto& c : p.c[h]) t << String (c.v, 9) << "," << c.n << "," << String (c.dec, 9) << ";"; const String k = h ? "closed" : "open"; s.setProperty (k + "Beat", t, nullptr); s.setProperty (k + "Run", style[h], nullptr); s.setProperty (k + "Busy", busy[h], nullptr); s.setProperty (k + "Seed", seed[h], nullptr); }
    hood.save (s); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); if (cow >= 0) s.setProperty ("cow", cow, nullptr); s.setProperty ("size", sizePercent, nullptr); if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
}
void HayProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return; forget = true; auto s = ValueTree::fromXml (*xml); apvts.replaceState (s); for (int k = OCut; k < kKnobs; ++k) if (! s.getChildWithProperty ("id", knobId (k)).isValid()) setKnob (k, k >= OPan ? .5f : 1);   // aeltere Projekte kennen CUT, die Schieber und PAN noch nicht
    hood.load (s);
    Pattern p = pattern();
    for (size_t h = 0; h < 2; ++h) { const String k = h ? "closed" : "open"; const auto cells = StringArray::fromTokens (s[k + "Beat"].toString(), ";", ""); for (int i = 0; i < jmin (kSteps, cells.size()); ++i) { const auto f = StringArray::fromTokens (cells[i], ",", ""); if (f.size() == 3) p.c[h][(size_t) i] = { jlimit (0.0f, 1.0f, f[0].getFloatValue()), jlimit (1, 4, f[1].getIntValue()), jlimit (.1f, 4.0f, f[2].getFloatValue()) }; } style[h] = jlimit (0, kRuns - 1, (int) s.getProperty (k + "Run", 0)); busy[h] = jlimit (0.0f, 1.0f, (float) s.getProperty (k + "Busy", .6f)); seed[h] = s.getProperty (k + "Seed", 1234); }
    { const SpinLock::ScopedLockType l (lock); beat = p; } setParam ("go", 0);
    presetName = s.getProperty ("presetName", "HATS").toString(); presetIndex = 0; for (int i = 0; i < kNumPresets; ++i) if (presetName == kPresets[i].name) presetIndex = i;   // ueber den Namen, Nummern koennen sich aendern
    dirty = s.getProperty ("dirty", false); cow = jlimit (-1, 1, (int) s.getProperty ("cow", -1)); look = jlimit (0, 3, (int) s.getProperty ("look", 1)); sizePercent = jlimit (50, 150, (int) s.getProperty ("size", 90));
}
AudioProcessorEditor* HayProcessor::createEditor() { return new HayEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HayProcessor(); }
