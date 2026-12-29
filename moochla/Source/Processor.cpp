#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace moo;

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l; using P = MooProcessor; auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)); }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; });
    static const char* const name[P::kKnobs] = { "Tune", "Ratio", "Twist", "Fold", "Skew", "Attack", "Decay", "Tone", "Wood", "Speed", "Drunk", "Stoned", "Spaced Out", "Room", "Level", "Loop Amount", "Chaos Amount", "Keys Amount", "Pressure Amount" };
    static const float def[P::kKnobs] = { .5f, .18f, .15f, .42f, .5f, 0, .42f, .85f, .85f, .5f, 0, 0, 0, .25f, .75f, .5f, .3f, .5f, .7f };
    for (int k = 0; k < P::kKnobs; ++k) l.add (std::make_unique<AudioParameterFloat> (ParameterID { P::knobId (k), 1 }, name[k], NormalisableRange<float> (0, 1), def[k], percent));
    auto flag = [&] (const char* id, const char* n, bool v) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, n, v)); }; flag ("loop", "Loop", false); flag ("chew", "Chew", false); flag ("seq", "Sequencer", false); flag ("sync", "Sync", true); return l;
}
MooProcessor::MooProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "MOOCHLA", makeLayout())
{
    auto get = [this] (const char* id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; }; for (int k = 0; k < kKnobs; ++k) knob[(size_t) k] = get (knobId (k));
    pLoop = get ("loop"); pChew = get ("chew"); pSeq = get ("seq"); pSync = get ("sync"); for (auto& w : wire) w = -1; loadPreset (0); mine = seqRing; pool->addTimeSliceClient (&watch);
}
MooProcessor::~MooProcessor() { pool->removeTimeSliceClient (&watch); }

Sound MooProcessor::sound() const { Sound s; for (int k = 0; k < kFaders; ++k) s.v[(size_t) k] = raw (k); s.drunk = raw (KDrunk); s.stoned = raw (KStoned); s.spaced = raw (KSpaced); s.room = raw (KRoom); s.level = raw (KLevel); return s; }
double MooProcessor::speedBeats (double v, bool forRing) const { v = clamp (v, 0, 1); return pSync->load() > .5f ? kRate[(int) std::lround (v * 9)].beats * (forRing ? .5 : 1) : 2 * std::pow (1.0 / 80, v) * bpmNow.load() / 60; }

String MooProcessor::tell (int k) const
{
    const float x = raw (k); auto ms = [] (double s) { return s < 1 ? String (roundToInt (s * 1000)) + " MS" : String (s, 1) + " SEC"; }; auto percent = [x] { return String (roundToInt (x * 100)) + "%"; };
    switch (k)
    {
        case Tune: { const double q = roundToInt ((x - .5) * 240) / 10.0; return (q > 0 ? "+" : "") + String (q, 1) + " SEMI"; } case Ratio: return "X " + String (kRatio[roundToInt (x * 11)]); case Fold: return String (.5 + std::pow (x, 1.7) * 6, 1) + " X";
        case Skew: { const int q = roundToInt ((x - .5f) * 200); return std::abs (q) < 3 ? String ("EVEN") : (q > 0 ? "+" : "") + String (q) + "%"; } case Attack: return ms (.0012 + x * x * 1.1); case Decay: return ms (.04 * std::pow (75.0, x)); case Tone: case Wood: return percent();
        case Speed: { if (pSync->load() > .5f) { const auto& r = kRate[roundToInt (x * 9)]; return pSeq->load() > .5f ? r.seq : r.loop; } const double s = 2 * std::pow (1.0 / 80, x); return s >= 1 ? String (s, 1) + " SEC" : String (1 / s, 1) + " HZ"; }
        case KLevel: { if (x < .01f) return "SILENT"; const double g = 40 * std::log10 (x / .75); return (g > .05 ? "+" : "") + String (std::abs (g) < .05 ? 0.0 : g, 1) + " DB"; } default: return x < .01f ? String ("OFF") : percent();
    }
}

//==============================================================================
void MooProcessor::plug (int s, int t) { wire[(size_t) t] = s; if (raw (AmtLoop + s) < .3f) setKnob (AmtLoop + s, .6f); changed(); }
void MooProcessor::unplug (int t) { wire[(size_t) t] = -1; changed(); }

//==============================================================================
// Auto Gain. PRESSURE zaehlt nur bei gespielten Noten mit: Ring und festgehaltener LOOP haben keinen Finger. Rechnet im Hintergrund nach, beim Exportieren gleich im Audio-Thread, damit jeder Durchlauf gleich klingt
MooProcessor::Job MooProcessor::job() const
{
    Job j; j.p = sound(); j.p.level = .75; j.seq = pSeq->load() > .5f; j.loop = ! j.seq && pLoop->load() > .5f; for (size_t k = 0; k < kFaders; ++k) { const int w = wire[k].load(); if (w == SLoop || (w == SPress && ! j.seq && ! j.loop)) j.w[k] = roundToInt (raw (AmtLoop + w) * (w == SLoop ? 100 : 130) * reach ((int) k)); } if (j.seq) { j.r = ring(); j.r.shift = shiftNote.load(); } if (j.seq || j.loop) j.step = speedBeats (raw (Speed), j.seq) * 60 / bpmNow.load(); j.note = last.load(); return j;
}
void MooProcessor::measure (const Job& j)
{
    double lift[kFaders]; for (size_t k = 0; k < kFaders; ++k) lift[k] = j.w[k] / 200.0; const double d = scout.measure (j.p, j.seq ? &j.r : nullptr, j.loop, j.step, j.note, lift); comp = (float) clamp (std::pow (10.0, (kTarget - d) / 20), .06, 3); done = j; measured = true;
}
void MooProcessor::measureNow() { const ScopedLock l (scoutLock); const auto j = job(); if (! measured || ! (j == done)) measure (j); }
int MooProcessor::Watch::useTimeSlice() { if (! owner.ready.load() || owner.isNonRealtime()) return 200; owner.measureNow(); return 30; }

//==============================================================================
void MooProcessor::prepareToPlay (double sr, int)
{
    rate = sr; engine.prepare (sr); measureNow(); compNow = comp.load(); trim = 1; heldN = 0; pressure = 0; wasPlaying = false; wasSeq = wasLoop = false; previewLeft = 0; previewSeen = preview.load(); expected = 0; mod = {}; chew = 0; dice = chaos = .3; wobble = wheel = touch = bend = heldVel = 0; th = om = 0; down = false; loopSince = ringSince = 1e12; guardLp = guardSum = 0; guardN = 0; for (auto& p : peak) p = 0; { const SpinLock::ScopedLockType l (lock); mine = seqRing; } ready = true;
}
bool MooProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono(); }

void MooProcessor::modulate (double dt)
{
    chaos += (dice - chaos) * (1 - std::exp (-dt * 14)); const double finger = press.load(), hold = jmax (finger, heldN > 0 ? heldVel : -1.0, touch > 0 ? touch : -1.0, wheel > 0 ? wheel : -1.0); if (hold >= 0) pressure += (hold - pressure) * (1 - std::exp (-dt * 30)); else pressure *= std::exp (-dt / .35);
    // Rampe von LOOP: faellt je Runde von 1 auf 0, laeuft auch ohne LOOP weiter
    const double len = jmax (1.0e-3, speedBeats (now.v[Speed], false)), ph = wasLoop ? clamp (loopSince / jmax (1.0, loopLen * 60 / tempo * rate), 0, 1) : beat / len - std::floor (beat / len);
    const double sv[kSources] = { 1 - ph, chaos, clamp ((last.load() - 12) / 12.0, -1, 1), pressure }; mod = {}; for (size_t t = 0; t < kFaders; ++t) { const int s = wire[t].load (std::memory_order_relaxed); if (s >= 0) mod[t] += reach ((int) t) * sv[s] * raw (AmtLoop + s) * (s == SLoop || s == SPress ? 1 : .85); }
    if (pChew->load() > .5f) { mod[Fold] += chew * .07; mod[Decay] -= chew * .03; } else chew = 0;
    // Kuh schleudern: Feder mit Daempfung. Faellt sie um, bleibt der Klang kaputt, bis ihr jemand hilft
    om += kick.exchange (0); if (up.exchange (false)) { if (down) om = 1.5; down = false; } om += (-90 * th - 2.6 * om) * dt; th += om * dt; if (! down && std::abs (th) > 1) { down = true; th = om = 0; } if (std::abs (th) < 1.0e-5 && std::abs (om) < 1.0e-4) th = om = 0;
    mod[Fold] += th * .55; mod[Twist] += std::abs (th) * .5; if (down) { wobble += dt * 9; mod[Fold] += .3 + .1 * std::sin (wobble); mod[Skew] += .35; mod[Twist] += .3; }
    now = sound(); for (size_t t = 0; t < kFaders; ++t) { now.v[t] = clamp (now.v[t] + mod[t], 0, 1); live[t].store ((float) now.v[t], std::memory_order_relaxed); } for (size_t s = 0; s < kSources; ++s) source[s].store ((float) sv[s], std::memory_order_relaxed);
    theta.store ((float) th, std::memory_order_relaxed); fallen.store (down, std::memory_order_relaxed); loopPhase.store ((float) ph, std::memory_order_relaxed); chewed.store (chew, std::memory_order_relaxed);
}
void MooProcessor::hit (int s, double vel, bool loose)
{
    // CHAOS wuerfelt vor dem Ton. Was beim Anschlag feststeht (ATTACK, DECAY, RATIO), bekommt den neuen Wert sofort, der Rest gleitet hin
    dice = engine.rng.bi(); Sound p = now; for (size_t t : { (size_t) Attack, (size_t) Decay }) if (wire[t].load() == SChaos) p.v[t] = clamp (p.v[t] + (dice - chaos) * raw (AmtChaos) * .85 * reach ((int) t), 0, 1); engine.note (p, s, vel, loose, 60 / tempo);
}
void MooProcessor::finger (int s, double vel) { chew = 0; last = s; tapped = true; hit (s, vel, wasPlaying); if (wasLoop && ! (wasPlaying && pSync->load() > .5f)) loopSince = 0; }
void MooProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(), channels = audio.getNumChannels(); if (total == 0 || channels == 0) { midi.clear(); return; }
    double song = 0; bool playing = false; tempo = 120; if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) tempo = jlimit (10.0, 999.0, *b); if (auto t = q->getPpqPosition()) { song = *t; playing = q->getIsPlaying(); } }
    bpmNow.store (tempo, std::memory_order_relaxed); lastBlock.store (Time::getMillisecondCounter(), std::memory_order_relaxed); { const SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) mine = seqRing; } mine.shift = shiftNote.load();
    const double per = tempo / 60 / rate; const bool sync = pSync->load() > .5f, seqOn = pSeq->load() > .5f;
    if (isNonRealtime()) { sinceMeasure += total; if (sinceMeasure > 2048) { sinceMeasure = 0; measureNow(); compNow += (comp.load() - compNow) * .5; } }
    if (! playing && wasPlaying) { awake = false; engine.drop(); } const bool jump = playing && (! wasPlaying || std::abs (song - expected) > .02); if (playing) beat = song;
    if (const int asked = preview.load(); asked != previewSeen) { previewSeen = asked; if (! playing && seqOn) { previewLeft = mine.n; count = 0; ringSince = 1e12; engine.drop(); } else if (! playing) { static const int riff[3] = { 0, 12, 19 }; for (int i = 0; i < 3; ++i) engine.note (now = sound(), riff[i], .85, false, 60 / tempo, .01 + i * 30 / tempo); } } if (playing || ! seqOn) previewLeft = 0;
    { int a, b, c, d; tapFifo.prepareToRead (tapFifo.getNumReady(), a, b, c, d); auto take = [&] (int from, int n) { for (int i = from; i < from + n; ++i) { const auto t = taps[(size_t) i]; if (t.latch) { if (seqOn && playing) { shiftNote = mine.shift = t.s - 12; continue; } latch = true; awake = true; finger (t.s, t.v); } else { last = t.s; hit (t.s, t.v, false); } } }; take (a, b); take (c, d); tapFifo.finishedRead (b + d); }

    float* l = audio.getWritePointer (0); std::array<float, 64> spare; float* r = channels > 1 ? audio.getWritePointer (1) : nullptr; auto ev = midi.cbegin(); int at = 0; bool fresh = jump;
    while (at < total)
    {
        for (; ev != midi.cend() && (*ev).samplePosition <= at; ++ev)
        {
            const auto m = (*ev).getMessage(); const int s = m.getNoteNumber() - 36;
            if (m.isNoteOn()) { heldVel = m.getFloatVelocity(); if (heldN < (int) held.size()) held[(size_t) heldN++] = s; if (seqOn && playing) shiftNote = mine.shift = s - 12; else { latch = false; finger (s, .15 + .8 * heldVel); } }
            else if (m.isNoteOff()) { for (int i = heldN; --i >= 0;) if (held[(size_t) i] == s) { for (int k = i; k + 1 < heldN; ++k) held[(size_t) k] = held[(size_t) k + 1]; --heldN; break; } if (heldN == 0) touch = 0; else if (! (seqOn && playing)) last = held[(size_t) heldN - 1]; }
            else if (m.isChannelPressure()) touch = m.getChannelPressureValue() / 127.0; else if (m.isAftertouch()) touch = m.getAfterTouchValue() / 127.0; else if (m.isController() && m.getControllerNumber() == 1) wheel = m.getControllerValue() / 127.0; else if (m.isPitchWheel()) bend = (m.getPitchWheelValue() - 8192) / 8192.0 * 2; else if (m.isAllNotesOff() || m.isAllSoundOff()) { heldN = 0; touch = 0; if (m.isAllSoundOff()) engine.stop(); }
        }
        int n = jmin (32, total - at); if (ev != midi.cend()) n = jmin (n, jmax (1, (*ev).samplePosition - at)); const double pos = beat;
        // LOOP wiederholt den letzten Ton: solange eine Taste liegt, oder festgehalten aus der Oberflaeche
        const bool loopOn = pLoop->load() > .5f && (heldN > 0 || (latch.load() && (playing || awake.load()))) && ! (heldN > 0 && seqOn && playing), grid = playing && sync; wasPlaying = playing; const double ll = speedBeats (now.v[Speed], false), rl = speedBeats (now.v[Speed], true);
        if (loopOn)
        {
            if (! wasLoop) { wasLoop = true; loopLen = ll; loopSince = 0; loopNext = std::floor (pos / ll + 1.0e-6) * ll + ll; if ((latch.load() && ! tapped) || jump) { loopSince = 1e12; loopNext = std::ceil (pos / ll - 1.0e-6) * ll; } } else if (std::abs (ll - loopLen) > 1.0e-9 || fresh || wasSync != sync) { loopLen = ll; loopNext = std::ceil (pos / ll - 1.0e-6) * ll; if (fresh) loopSince = 1e12; }
            const double left = grid ? (loopNext - pos) / per : loopLen / per - loopSince; if (left < .5) { hit (last.load(), .45 + engine.rng.next() * .35, false); if (! seqOn && pChew->load() > .5f) chew = (chew + 1) % 9; loopSince = 0; loopNext = (std::round (pos / ll) + 1) * ll; n = jmin (n, jmax (1, (int) std::ceil (loopLen / per - .5))); } else n = jmin (n, jmax (1, (int) std::ceil (left - .5)));
        }
        else wasLoop = false;
        tapped = false;
        // Der Ring. Am Songanfang und nach Spruengen zaehlt er vom Song aus, sonst laeuft er weiter, auch wenn ein Kabel an SPEED zieht
        const bool ringOn = seqOn && (playing || previewLeft > 0);
        if (ringOn)
        {
            if (! wasSeq || fresh || wasSync != sync) { ringLen = rl; ringNext = std::ceil (pos / rl - 1.0e-6) * rl; ringSince = 1e12; if (playing) { const double base = speedBeats (raw (Speed), true); count = (int) std::ceil (pos / (grid ? base : rl) - 1.0e-6); } wasSeq = true; } else if (std::abs (rl - ringLen) > 1.0e-9) { ringNext = std::ceil (jmax (pos + 1.0e-6, ringNext - ringLen * .5) / rl) * rl; ringLen = rl; }
            const double left = grid ? (ringNext - pos) / per : ringLen / per - ringSince;
            if (left < .5)
            {
                const int i = ((count % mine.n) + mine.n) % mine.n; if (pChew->load() > .5f && i == 0 && count != 0) chew = (chew + 1) % 9; const auto q = mine.st[(size_t) i]; step.store (i, std::memory_order_relaxed); show ({ 0, 0, i, false });
                if (q.on) { last = mine.snap (q.s) + mine.shift; hit (last.load(), Ring::accent (i), true); } ++count; ringSince = 0; ringNext = (std::round (pos / ringLen) + 1) * ringLen; if (! playing && --previewLeft <= 0) previewLeft = 0; n = jmin (n, jmax (1, (int) std::ceil (ringLen / per - .5)));
            }
            else n = jmin (n, jmax (1, (int) std::ceil (left - .5)));
        }
        else wasSeq = false;
        fresh = false; wasSync = sync; ringing.store (ringOn, std::memory_order_relaxed); looping.store (loopOn, std::memory_order_relaxed);
        modulate (n / rate); engine.process (now, bend, l + at, r ? r + at : spare.data(), n, [this] (const Strike& h) { show ({ (int) h.s, (float) h.vel, -1, h.echo }); });

        // Auto Gain, Sicherung und weiche Grenze. Die Sicherung zieht nur runter, und Akkorde duerfen lauter sein als ein Ton
        const double want = comp.load() * trim, k = 1 - std::exp (-1 / (rate * (want < compNow ? .015 : .1)));
        for (int i = 0; i < n; ++i)
        {
            compNow += (want - compNow) * k; const double L = l[at + i] * compNow, R = (r ? r[at + i] : spare[(size_t) i]) * compNow, x = (L + R) * .5; guardLp += (x - guardLp) * (1300 / rate); const double y = x - guardLp * .75; guardSum += y * y; ++guardN;
            const double a = std::tanh (L * 1.25) * .95, b = std::tanh (R * 1.25) * .95; if (r) { l[at + i] = (float) a; r[at + i] = (float) b; } else l[at + i] = (float) ((a + b) * .5);
        }
        if (guardN >= (int) (rate * .04)) { const double lev = jmax (.05, clamp (raw (KLevel), 0, 1)), more = 6 * std::log10 ((double) jlimit (1, 6, heldN)), over = 10 * std::log10 (guardSum / guardN + 1.0e-9) - 40 * std::log10 (lev / .75) - kTarget - .5 - more; trim = over > 0 ? jmax (.1, trim * std::pow (10.0, -over * .6 / 20)) : jmin (1.0, trim * 1.0045); guardSum = 0; guardN = 0; }
        loopSince += n; ringSince += n; beat += n * per; at += n;
    }
    midi.clear(); for (int c = 2; c < channels; ++c) audio.clear (c, 0, total); expected = beat; hosted.store (playing, std::memory_order_relaxed); beatNow.store (beat, std::memory_order_relaxed); gain.store ((float) (compNow), std::memory_order_relaxed);
    for (int c = 0; c < 2; ++c) { const float m = audio.getMagnitude (jmin (c, channels - 1), 0, total); if (m > peak[(size_t) c].load()) peak[(size_t) c] = m; }
}
void MooProcessor::taste() { if (hosted.load() || (looping.load() && on ("loop"))) return; if (on ("seq")) { ++preview; return; } if (on ("loop")) { startLoop(); return; } ++preview; }

//==============================================================================
File MooProcessor::writeMidi() const
{
    // Vier Takte der Folge, transponiert und in der Tonleiter. Krumme Laengen laufen einfach weiter
    const auto q = ring(); const double len = speedBeats (raw (Speed), true) * 960, end = 16 * 960; MidiMessageSequence s; s.addEvent (MidiMessage::textMetaEvent (3, "MOOCHLA " + presetName).withTimeStamp (0)); s.addEvent (MidiMessage::tempoMetaEvent (roundToInt (60.0e6 / bpmNow.load())).withTimeStamp (0)); s.addEvent (MidiMessage::timeSignatureMetaEvent (4, 4).withTimeStamp (0));
    for (int k = 0; k * len < end - 1; ++k) { const int i = k % q.n; const auto& c = q.st[(size_t) i]; if (! c.on) continue; const int n = jlimit (0, 127, 36 + q.snap (c.s) + shiftNote.load()); s.addEvent (MidiMessage::noteOn (1, n, (uint8) (i % 4 ? 92 : 120)).withTimeStamp (std::round (k * len))); s.addEvent (MidiMessage::noteOff (1, n).withTimeStamp (jmin (end, std::round ((k + .9) * len)))); }
    s.addEvent (MidiMessage::endOfTrack().withTimeStamp (end)); s.sort(); s.updateMatchedPairs(); MidiFile f; f.setTicksPerQuarterNote (960); f.addTrack (s);
    const auto file = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("COPYCOW/MOOCHLA").getNonexistentChildFile (File::createLegalFileName (presetName), ".mid", false); if (file.getParentDirectory().createDirectory().failed()) return {}; FileOutputStream o (file); return o.openedOk() && f.writeTo (o) ? file : File();
}

//==============================================================================
int MooProcessor::numBanks() const { return numElementsInArray (kBanks); }
int MooProcessor::bankSize (int b) const { return kBanks[b].size; }
String MooProcessor::bankName (int b) const { return kBanks[b].name; }
String MooProcessor::presetTitle (int i) const { return kPresets[i].name; }
void MooProcessor::setParam (const String& id, float v) { if (auto* p = apvts.getParameter (id)) { const float x = p->convertTo0to1 (v); if (! approximatelyEqual (p->getValue(), x)) { p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture(); } } else jassertfalse; }
// LEVEL, SEQ und SYNC bleiben, wie sie sind
void MooProcessor::loadPreset (int i)
{
    presetIndex = (i % kNumPresets + kNumPresets) % kNumPresets; const auto& q = kPresets[presetIndex]; const float v[] = { q.tune, q.ratio, q.twist, q.fold, q.skew, q.attack, q.decay, q.tone, q.wood, q.speed, q.drunk, q.stoned, q.spaced, q.room }; for (int k = 0; k < 14; ++k) setKnob (k, v[k]);
    std::array<int, kFaders> w; w.fill (-1); float amt[kSources] = { .5f, .5f, .5f, .5f }; for (auto& t : StringArray::fromTokens (q.cables, " ", "")) { const int s = String ("lckp").indexOfChar (t[0]), k = String ("trwfsadobe").indexOfChar (t[1]); jassert (s >= 0 && k >= 0); w[(size_t) k] = s; amt[s] = (float) (t[2] - '0') / 10; } for (size_t k = 0; k < kFaders; ++k) wire[k] = w[k]; for (int s = 0; s < kSources; ++s) setKnob (AmtLoop + s, amt[s]);
    { const SpinLock::ScopedLockType l (lock); seqRing.read (q.ring); seqRing.scale = q.scale; } shiftNote = 0; const bool loop = q.loop && ! on ("seq"); setParam ("chew", 0); setParam ("loop", loop ? 1.0f : 0.0f); if (loop) { last = 12; startLoop(); } up = true; presetName = q.name; dirty = false; measureNow();
}
void MooProcessor::randomise()
{
    auto maybe = [this] (float p) { return random.nextFloat() < p; }; auto in = [this] (float a, float b) { return a + random.nextFloat() * (b - a); };
    setKnob (Tune, maybe (.6f) ? .5f : maybe (.5f) ? .25f : .75f); setKnob (Ratio, random.nextFloat()); setKnob (Twist, maybe (.7f) ? in (.05f, .5f) : in (.5f, 1)); setKnob (Fold, in (.05f, .9f)); setKnob (Skew, in (.15f, .85f)); setKnob (Decay, in (.12f, .8f)); setKnob (Wood, in (.35f, 1)); setKnob (Tone, in (.45f, 1)); setKnob (Speed, in (.3f, .9f)); setKnob (Attack, maybe (.75f) ? 0 : in (.1f, .5f)); for (int k : { KDrunk, KStoned, KSpaced }) setKnob (k, maybe (.65f) ? 0 : in (.2f, .8f)); setKnob (KRoom, in (0, .6f));
    std::array<int, kFaders> w; w.fill (-1); for (int n = 2 + random.nextInt (2), guard = 0; n > 0 && guard < 50; ++guard) { const auto t = (size_t) (1 + random.nextInt (kFaders - 1)); if (w[t] < 0) { w[t] = random.nextInt (kSources); --n; } } for (size_t k = 0; k < kFaders; ++k) wire[k] = w[k]; for (int s = 0; s < kSources; ++s) setKnob (AmtLoop + s, in (.2f, .8f));
    { Ring q; static const int len[6] = { 16, 16, 12, 8, 7, 5 }; q.n = len[random.nextInt (6)]; const int low = maybe (.3f) ? 12 : 0; for (int i = 0; i < kMaxSteps; ++i) q.st[(size_t) i] = { jmin (kTop, low + kScale[0].t[random.nextInt (5)] + (maybe (.4f) ? 12 : 0)), i % q.n == 0 || ! maybe (.42f) }; edit ([&] (Ring& b) { b = q; }); } shiftNote = 0; up = true;
    const bool loop = ! on ("seq") && maybe (.3f); setParam ("chew", 0); setParam ("loop", loop ? 1.0f : 0.0f); if (loop) { last = 12; startLoop(); }
    static const char* const a[] = { "SALTY", "WONKY", "GOLDEN", "PSYCHEDELIC", "FOGGY", "CREASED", "BAREFOOT", "SUNBURNT", "WOBBLY", "COSMIC" }; static const char* const b[] = { "SURFER", "ORIGAMI", "REDWOOD", "BONFIRE", "VOLTAGE", "CARAVAN", "NAPKIN", "PELICAN", "HAMMOCK", "BULL" }; presetName = String (a[random.nextInt (10)]) + " " + b[random.nextInt (10)]; dirty = false; measureNow();
}

//==============================================================================
void MooProcessor::getStateInformation (MemoryBlock& data)
{
    auto s = apvts.copyState(); const auto q = ring(); String st, w; for (auto& x : q.st) st << x.s << (x.on ? "" : "-") << ","; for (auto& x : wire) w << x.load() << ","; s.setProperty ("ring", st, nullptr); s.setProperty ("steps", q.n, nullptr); s.setProperty ("scale", q.scale, nullptr); s.setProperty ("cables", w, nullptr); s.setProperty ("shift", shiftNote.load(), nullptr); s.setProperty ("note", last.load(), nullptr); s.setProperty ("latch", latch.load(), nullptr);
    s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); if (cow >= 0) s.setProperty ("cow", cow, nullptr); s.setProperty ("size", sizePercent, nullptr); if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
}
void MooProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return; auto s = ValueTree::fromXml (*xml); apvts.replaceState (s);
    Ring q = ring(); const auto st = StringArray::fromTokens (s["ring"].toString(), ",", ""); for (int i = 0; i < jmin (kMaxSteps, st.size()); ++i) if (st[i].isNotEmpty()) q.st[(size_t) i] = { jlimit (0, kTop, st[i].upToFirstOccurrenceOf ("-", false, false).getIntValue()), ! st[i].endsWithChar ('-') }; q.n = jlimit (3, kMaxSteps, (int) s.getProperty ("steps", 16)); q.scale = jlimit (0, 3, (int) s.getProperty ("scale", 0)); { const SpinLock::ScopedLockType l (lock); seqRing = q; }
    const auto w = StringArray::fromTokens (s["cables"].toString(), ",", ""); for (int i = 0; i < jmin ((int) kFaders, w.size()); ++i) if (w[i].isNotEmpty()) wire[(size_t) i] = jlimit (-1, kSources - 1, w[i].getIntValue()); shiftNote = jlimit (-48, 91, (int) s.getProperty ("shift", 0)); last = jlimit (-36, 91, (int) s.getProperty ("note", 0)); latch = (bool) s.getProperty ("latch", false); awake = false;
    presetName = s.getProperty ("presetName", presetName).toString(); dirty = s.getProperty ("dirty", false); for (int i = 0; i < kNumPresets; ++i) if (presetName == kPresets[i].name) presetIndex = i; look = jlimit (0, 3, (int) s.getProperty ("look", look)); cow = jlimit (-1, 1, (int) s.getProperty ("cow", -1)); sizePercent = jlimit (50, 150, (int) s.getProperty ("size", sizePercent)); if (ready.load()) measureNow();
    if (auto* e = dynamic_cast<cowui::CowEditor*> (getActiveEditor())) { Component::SafePointer<cowui::CowEditor> safe (e); MessageManager::callAsync ([safe] { if (safe) { safe->applySize(); safe->redraw(); } }); }
}
AudioProcessorEditor* MooProcessor::createEditor() { return new MooEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MooProcessor(); }
