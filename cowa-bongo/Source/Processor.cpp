#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace cowa;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; const char* names[kSounds] = { "Tune", "Hard", "Bend", "Decay", "Froth", "Milk" }; const StringArray fills (kFillNames, kFills);
    for (int c = 0; c < kCans; ++c) { const String n = "Can " + String (c + 1) + " "; P::choice (l, "d" + String (c + 1) + "fill", n + "Filling", fills, 0); P::flag (l, "mute" + String (c + 1), n + "Mute", false); for (int s = 0; s < 2; ++s) for (int k = 0; k < kSounds; ++k) P::knob (l, CowaProcessor::soundId (s == 1, c, k), n + (s ? "Sour " : "") + names[k], .5f); }
    P::knob (l, "sour", "Fresh/Sour", 0); P::knob (l, "drips", "Drips", 0); P::knob (l, "drunk", "Drunk", 0); P::knob (l, "stoned", "Stoned", 0); P::knob (l, "spaced", "Spaced Out", 0); P::knob (l, "swing", "Swing", 0); P::knob (l, "punch", "Punch", .3f); P::knob (l, "room", "Room", .25f); P::knob (l, "vol", "Level", .75f); P::flag (l, "spill", "Spill", false);
    StringArray scales; for (auto& s : kScale) scales.add (s.name); P::choice (l, "scale", "Scale", scales, 0); P::choice (l, "key", "Key", StringArray (kKeyNames, 12), 7); P::choice (l, "beat", "Beat", { "A", "B", "C", "D" }, 0); P::choice (l, "chain", "Chain", { "1", "2", "3", "4" }, 0);
    P::addMods (l, CowaProcessor::own(), { TTune, TDecay, THard, TFroth, TMilk, TDrips, TSour, TBend }); return l;
}
CowaProcessor::CowaProcessor() : CowProcessor (makeLayout(), "COWABONGO", own(), -1)
{
    auto raw = [this] (const String& id) { auto* q = apvts.getRawParameterValue (id); jassert (q); return q; }; static std::atomic<float> none { 0 };
    for (int c = 0; c < kCans; ++c) { auto& a = sound[(size_t) c]; a.fill = raw ("d" + String (c + 1) + "fill"); a.mute = raw ("mute" + String (c + 1)); for (int k = 0; k < kSounds; ++k) { a.d[(size_t) k] = raw (soundId (false, c, k)); a.s[(size_t) k] = raw (soundId (true, c, k)); } }
    for (size_t t = 0; t < kTargets; ++t) knobs[t] = *kGlobalIds[t] ? raw (kGlobalIds[t]) : &none; p = { raw ("scale"), raw ("key"), raw ("beat"), raw ("chain"), raw ("spill") };
    loadPreset (0); mine = bank;
}

//==============================================================================
// Regler je Kanne
float CowaProcessor::shown (int k) const { const int s = sel.load(); if (s >= 0) return side (s, k, sour()); float a = 0; for (int c = 0; c < kCans; ++c) a += side (c, k, sour()); return a / kCans; }
void CowaProcessor::grab (int k) { grabCan (sel.load(), k); }
void CowaProcessor::grabCan (int can, int k)
{
    release(); heldKnob = k; heldCan = can; heldSour = sour() >= .5f; for (int c = 0; c < kCans; ++c) { snap[(size_t) c] = { sound[(size_t) c].d[(size_t) k]->load(), sound[(size_t) c].s[(size_t) k]->load() }; if (can < 0 || can == c) held.push_back ({ apvts.getParameter (soundId (heldSour, c, k)), c }); } for (auto& h : held) h.param->beginChangeGesture();
}
void CowaProcessor::release() { for (auto& h : held) h.param->endChangeGesture(); held.clear(); heldKnob = -1; }
void CowaProcessor::turn (int k, float v)
{
    const bool single = heldKnob != k; if (single) grab (k); const float w = sour(); float mean = 0; for (auto& h : held) mean += mix (snap[(size_t) h.can][0], snap[(size_t) h.can][1], w); mean /= (float) held.size(); const float move = v - mean;   // bei ALL verschieben sich alle um denselben Weg, die Unterschiede bleiben
    for (auto& h : held) { const auto& q = snap[(size_t) h.can]; const float x = jlimit (0.0f, 1.0f, mix (q[0], q[1], w) + move), y = heldSour ? (x - (1 - w) * q[0]) / jmax (.01f, w) : (x - w * q[1]) / jmax (.01f, 1 - w); h.param->setValueNotifyingHost (jlimit (0.0f, 1.0f, y)); }
    dirty = true; if (single) release();
}
void CowaProcessor::resetSound (int k) { release(); const int s = sel.load(); const bool sr = sour() >= .5f; for (int c = 0; c < kCans; ++c) if (s < 0 || s == c) setParam (soundId (sr, c, k), kDrum[(kit[(size_t) c] + (sr ? 5 + c * 4 : 0)) % kDrums].v[k]); dirty = true; }
void CowaProcessor::setFill (int f) { const int s = sel.load(); for (int c = 0; c < kCans; ++c) if (s < 0 || s == c) setParam ("d" + String (c + 1) + "fill", (float) f); dirty = true; }
// Die saure Seite ist immer eine andere Drum, so hat FRESH/SOUR von Anfang an etwas zu tun
void CowaProcessor::loadDrum (int can, int n, int offset)
{
    n = (n + kDrums) % kDrums; kit[(size_t) can] = n; const auto& a = kDrum[n]; const auto& b = kDrum[(n + 5 + offset * 4) % kDrums]; setParam ("d" + String (can + 1) + "fill", (float) a.fill); for (int k = 0; k < 5; ++k) { setParam (soundId (false, can, k), a.v[k]); setParam (soundId (true, can, k), b.v[k]); }
}
void CowaProcessor::nextDrum (int dir) { const int s = sel.load(); if (s < 0) return; loadDrum (s, kit[(size_t) s] + dir, s); touched(); audition (s, 1); }
int CowaProcessor::note (int can) const { const int k = roundToInt (p.key->load()); return rootOf (k) + roundToInt (semitones (liveSound (can, Milk), liveSound (can, Tune), scale())); }

//==============================================================================
void CowaProcessor::prepareToPlay (double sr, int)
{
    rate = sr; rateNow.store (sr); engineMod.prepare (numOwn, pitchTarget); chunkPos = 0; envelope = 0; engine.prepare (sr); queued = 0; order = 0; clock = 0; expected = -1e9; wasPlaying = false; tip = 0; glugs = 0; glugAt = 0; wasSpilling = false; chance = Rng (20261229); seeds = 1; current.fill (0); spilled.store (0);
    { const SpinLock::ScopedLockType l (lock); mine = bank; }
}
void CowaProcessor::push (Tap t) { int a, b, c, d; tapFifo.prepareToWrite (1, a, b, c, d); if (b > 0) taps[(size_t) a] = t; tapFifo.finishedWrite (b); }
void CowaProcessor::taste() { if (running.load()) return; const int who[5] = { 0, 2, 1, 3, 4 }; for (int k = 0; k < 5; ++k) { Tap t; t.can = who[k]; t.vel = k ? .6f : 1.0f; t.plain = true; t.wait = roundToInt (k * .2 * rate); push (t); } }

void CowaProcessor::strike (int64 at, int can, float vel, bool byHand, bool dry, bool fromBeat, float up)
{
    const double beatLen = rate * 60 / bpm; at += (int64) (now (TStoned) * beatLen * .07) + (byHand ? 0 : (int64) (chance() * now (TDrunk) * beatLen * .11)); Note n; n.can = can; n.vel = vel; n.fromBeat = fromBeat; n.up = up; add (at, n);
    const int drips = dry ? 0 : roundToInt (now (TDrips) * 8); double d = beatLen * .5, t = (double) at; for (int k = 1; k <= drips; ++k) { t += d; d *= .74; Note q = n; q.drip = true; q.vel = vel * .55f * std::pow (.83f, (float) k); q.up = up + 12 + (float) (k % 2) * 2; q.stretch = .4f; q.pan = k % 2 ? .3f : -.3f; add ((int64) t, q); }
    const float sp = now (TSpaced); if (sp > .02f) for (int k = 1; k < 5; ++k) { Note q = n; q.ghost = true; q.vel = vel * sp * .75f * std::pow (.62f, (float) k - 1); q.up = up + (sp > .5f ? 3.0f : 0.0f) * (float) k; q.pan = k % 2 ? .85f : -.85f; q.stretch = .8f; add (at + (int64) (k * beatLen * .75), q); }
}
void CowaProcessor::schedule (double ppq, double perSample, int n)
{
    const double end = (ppq + n * perSample) * 4; int guard = 0;
    for (; (double) nextStep < end - 1e-9 && guard < 64; ++nextStep, ++guard)
    {
        const int64 bar = nextStep >= 0 ? nextStep / 16 : -((15 - nextStep) / 16); const int s = (int) (nextStep - bar * 16);
        if (s == 0 || latch) { first = chainStart(); length = chainLength(); latch = false; }   // ein anderer Beat faengt mit dem naechsten Takt an
        const int k = first + (int) (((bar % length) + length) % length); shownBeat.store (k); shownStep.store (s);
        const double step = rate * 15 / bpm; const int64 at = clock + (int64) jmax (0.0, std::round (((double) nextStep / 4 - ppq) / perSample + (s % 2 ? now (TSwing) * .55 * step : 0)));
        if (tip < .5f) for (int c = 0; c < kCans; ++c) { const auto x = mine[(size_t) k].c[c][s]; if (x.v && ! muted (c)) for (int j = 0; j < x.n; ++j) strike (at + (int64) (j * step / x.n), c, (x.v > 1 ? 1.0f : s % 2 ? .5f : .6f) * (x.n > 1 ? .6f + .4f * (float) (j + 1) / (float) x.n : 1.0f), false, j > 0, true); }
    }
}
// Hier werden aus einem Schlag Klangwerte. Erst jetzt, damit MILK-SHAKE jeden Schlag einzeln trifft
void CowaProcessor::fire (const Note& n)
{
    const float w = now (TSour); auto v = [&] (int k) { return jlimit (0.0f, 1.0f, side (n.can, k, w) + current[(size_t) (k == Milk ? (int) TMilk : k)]); }; const float milk = v (Milk) * (1 - tip), tune = v (Tune), st = now (TStoned); const int key = roundToInt (p.key->load());
    Hit h; h.can = n.can; h.fill = fill (n.can); h.vel = n.vel; h.hard = v (Hard); h.bend = v (Bend); h.decay = v (Decay); h.froth = v (Froth); h.pan = (float) (n.can - 2) * .22f + n.pan; h.length = 1 + st; h.stretch = n.stretch; h.snap = now (TPunch); h.shade = tune - .5f + (milk - .5f) * .33f; h.seed = ++seeds;
    const float semi = semitones (milk, tune, tip > .02f ? kFree : scale()) + n.up - st * 5 + (chance() - .5f) * now (TDrunk) * 3; h.hz = 440 * std::pow (2.0, (rootOf (key) + semi - 69) / 12); engine.strike (h);
    if (! n.drip && ! n.ghost) { engineMod.hit(); envelope = jmax (envelope, n.vel); }
    int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b > 0) shows[(size_t) a] = n; fifo.finishedWrite (b);
}
// SPILL: die Kannen kippen, die Tonhoehe laeuft aus, es gluckert. Losgelassen laufen sie wieder voll
void CowaProcessor::spill (int n)
{
    const bool on = p.spill->load() > .5f; tip += ((on ? 1.0f : 0.0f) - tip) * (1 - (float) std::exp (-n / rate * (on ? 3.2 : 4.5))); if (! on && tip < .003f) tip = 0; spilled.store (tip, std::memory_order_relaxed);
    if (on != wasSpilling) { wasSpilling = on; glugs = 0; glugAt = 0; if (on) { int keep = 0; for (int i = 0; i < queued; ++i) if (! queue[(size_t) i].n.fromBeat) queue[(size_t) keep++] = queue[(size_t) i]; queued = keep; std::make_heap (queue.begin(), queue.begin() + queued); } else if (tip <= .02f) glugs = 99; }
    if (! on && tip <= 0) return; if (glugs >= (on ? 60 : 9) || (on && tip > .97f && glugs > 26)) return; glugAt -= n; if (glugAt > 0) return; glugAt += rate * (on ? .085 : .110); ++glugs;
    Note q; q.can = jmin (4, (int) (chance() * 5)); q.vel = .3f + chance() * .35f; q.stretch = .6f; q.up = on ? 6.0f : 0.0f; q.ghost = true; add (clock + (int64) (chance() * .04 * rate), q);
}

void CowaProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(); audio.clear(); if (total == 0 || audio.getNumChannels() == 0) { midi.clear(); return; }
    double tempo = 120, ppq = 0; bool playing = false; if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) tempo = jlimit (10.0, 999.0, *b); if (auto t = q->getPpqPosition()) { ppq = *t; playing = q->getIsPlaying(); } }
    bpm = tempo; bpmNow.store (bpm, std::memory_order_relaxed); const double perSample = bpm / 60 / rate; { const SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) mine = bank; }
    if (playing != wasPlaying) { expected = -1e9; if (! playing) { int keep = 0; for (int i = 0; i < queued; ++i) if (! queue[(size_t) i].n.fromBeat) queue[(size_t) keep++] = queue[(size_t) i]; queued = keep; std::make_heap (queue.begin(), queue.begin() + queued); shownStep.store (-1); } }
    if (playing && std::abs (ppq - expected) > .02) { nextStep = (int64) std::ceil (ppq * 4 - 1e-6); latch = true; }   // Start, Sprung, Loop
    wasPlaying = playing; running.store (playing, std::memory_order_relaxed); stepAt.store (playing ? (float) std::fmod (ppq * 4, 16.0) : -1, std::memory_order_relaxed);
    { int a, b, c, d; tapFifo.prepareToRead (tapFifo.getNumReady(), a, b, c, d); auto take = [&] (int from, int n) { for (int i = from; i < from + n; ++i) { const auto& t = taps[(size_t) i]; if (t.plain) { Note q; q.can = t.can; q.vel = t.vel; add (clock + t.wait, q); } else strike (clock + t.wait, t.can, t.vel, true, false, false); } }; take (a, b); take (c, d); tapFifo.finishedRead (b + d); }

    const auto m = modSettings (true); auto ev = midi.cbegin(); std::array<float, 32> l {}, r {}; const float fall = (float) std::exp (-32.0 / (.12 * rate));
    for (int at = 0; at < total;)
    {
        const int n = jmin (32 - chunkPos, total - at); const double here = ppq + at * perSample;
        for (; ev != midi.cend() && (*ev).samplePosition < at + n; ++ev)
        {
            // C1 bis E1: die fuenf Kannen. Ab C2: die gewaehlte Kanne chromatisch, C3 ist ihr eigener Ton
            const auto msg = (*ev).getMessage(); if (! msg.isNoteOn()) continue; const int k = msg.getNoteNumber(); const float vel = msg.getFloatVelocity(); const int64 when = clock + jmax (0, (*ev).samplePosition - at);
            if (k >= 36 && k < 36 + kCans) strike (when, k - 36, vel, true, false, false); else if (k >= 48) strike (when, jmax (0, sel.load()), vel, true, false, false, (float) (k - 60));
        }
        if (chunkPos == 0) { envelope *= fall; engineMod.process (32.0 / rate, m, { playing, here, bpm }, envelope); for (int t = 0; t < numOwn; ++t) offsets[(size_t) t].store (current[(size_t) t] = engineMod.offset (t), std::memory_order_relaxed); }
        spill (n); if (playing) { schedule (here, perSample, n); }
        cowa::Bus bus; bus.punch = now (TPunch); bus.room = now (TRoom); const float v = now (TLevel); bus.level = v < .01f ? 0 : v / .75f * (v / .75f);
        for (int done = 0; done < n;)
        {
            const int until = queued > 0 ? (int) jlimit ((int64) 0, (int64) (n - done), queue[0].at - clock) : n - done;
            if (until > 0) { engine.run (l.data(), r.data(), until, bus); audio.copyFrom (0, at + done, l.data(), until); if (audio.getNumChannels() > 1) audio.copyFrom (1, at + done, r.data(), until); else audio.addFrom (0, at + done, r.data(), until); done += until; clock += until; }
            while (queued > 0 && queue[0].at <= clock && done < n) { const auto q = queue[0].n; std::pop_heap (queue.begin(), queue.begin() + queued); --queued; fire (q); }
        }
        chunkPos = (chunkPos + n) & 31; at += n;
    }
    expected = playing ? ppq + total * perSample : -1e9; if (audio.getNumChannels() == 1) audio.applyGain (.5f); midi.clear();
}

//==============================================================================
// Beat
void CowaProcessor::newBeat() { Beat b; do b = invent ([this] { return random.nextFloat(); }); while (b.count() < 5); calf = 0; const int k = shownBeat.load(); edit (k, [&] (Beat& q) { q = b; }); }
void CowaProcessor::breed()
{
    if (! calf) { mumAt = shownBeat.load(); mum = beat (mumAt); } Beat c; do c = mutate (mum, 3 + random.nextInt (3), [this] { return random.nextFloat(); }); while (c == mum); ++calf; edit (mumAt, [&] (Beat& q) { q = c; });
}
void CowaProcessor::wean (bool keep) { if (calf && ! keep) edit (mumAt, [&] (Beat& q) { q = mum; }); calf = 0; }

void CowaProcessor::applyKit (const std::array<int, kCans>& names) { for (int c = 0; c < kCans; ++c) loadDrum (c, names[(size_t) c], c); }
void CowaProcessor::randomise()
{
    release(); auto shake = [this] (int c) { loadDrum (c, random.nextInt (kDrums), random.nextInt (5)); for (int s = 0; s < 2; ++s) for (int k = 0; k < 5; ++k) { const String id = soundId (s == 1, c, k); const float v = value (id); if (k != Froth || v > .02f) setParam (id, jlimit (0.0f, 1.0f, v + in (-.13f, .13f))); } if (random.nextFloat() < .25f) setParam ("d" + String (c + 1) + "fill", (float) random.nextInt (kFills)); };
    if (const int s = sel.load(); s >= 0) { shake (s); setParam (soundId (false, s, Milk), in (.05f, 1)); touched(); audition (s, 1); return; }
    for (int c = 0; c < kCans; ++c) { shake (c); setParam (soundId (false, c, Milk), in (.05f, 1)); setParam (soundId (true, c, Milk), in (.05f, 1)); } newBeat(); { const SpinLock::ScopedLockType l (lock); auto rnd = [this] { return random.nextFloat(); }; const auto a = bank[(size_t) shownBeat.load()]; for (int k = 0; k < kPatterns; ++k) if (k != shownBeat.load()) bank[(size_t) k] = mutate (a, 3 + 3 * k, rnd); }
    auto chanceOf = [this] (float often, float a, float b) { return random.nextFloat() < often ? in (a, b) : 0.0f; }; setParam ("drips", chanceOf (.35f, .2f, .7f)); setParam ("swing", chanceOf (.5f, .2f, .7f)); for (auto* id : { "drunk", "stoned", "spaced" }) setParam (id, chanceOf (.28f, .2f, .75f)); setParam ("room", in (0, .6f)); setParam ("punch", in (.1f, .7f)); setParam ("scale", (float) random.nextInt (5));
    static const char* const a[] = { "SOUR", "HOLY", "WOBBLY", "STOLEN", "MIDNIGHT", "CURDLED", "LUKEWARM", "LUCKY", "RUSTY", "FOAMY", "SLEEPY", "ILLEGAL" }; static const char* const b[] = { "BUCKET", "CHURN", "YOGHURT", "PUDDLE", "MILKMAN", "MOUSTACHE", "TEASPOON", "FRIDGE", "BATHTUB", "CEREAL", "UDDER", "KETTLE" }; presetName = String (a[random.nextInt (12)]) + " " + b[random.nextInt (12)]; touched(); taste();
}

int CowaProcessor::numBanks() const { return numElementsInArray (kPresetBanks); }
int CowaProcessor::bankSize (int b) const { return kPresetBanks[b].size; }
String CowaProcessor::bankName (int b) const { return kPresetBanks[b].name; }
String CowaProcessor::presetTitle (int i) const { return kPresets[i].name; }
void CowaProcessor::applyPreset (int i)
{
    release(); const auto& q = kPresets[i]; sel.store (-1); calf = 0; std::array<int, kCans> names {}; for (int c = 0; c < kCans; ++c) names[(size_t) c] = drumOf (q.drum[c]); applyKit (names); Rng rnd ((uint32_t) i * 77 + 5);
    for (int c = 0; c < kCans; ++c) { const float shift[5] = { 0, q.hard, q.bend, q.decay, q.froth }; for (int s = 0; s < 2; ++s) for (int k = 1; k < 5; ++k) if (! approximatelyEqual (shift[k], 0.0f)) { const String id = soundId (s == 1, c, k); setParam (id, jlimit (0.0f, 1.0f, value (id) + shift[k])); } setParam (soundId (false, c, Milk), q.milk[c]); setParam (soundId (true, c, Milk), jlimit (0.0f, 1.0f, q.milk[4 - c] * .7f + rnd() * .3f)); setParam ("mute" + String (c + 1), 0); }
    setParam ("sour", 0); setParam ("drips", q.drips); setParam ("swing", q.swing); setParam ("drunk", q.drunk); setParam ("stoned", q.stoned); setParam ("spaced", q.spaced); setParam ("room", q.room); setParam ("punch", q.punch); setParam ("scale", (float) q.scale); setParam ("key", (float) q.key); setParam ("beat", 0); setParam ("chain", 0); setParam ("spill", 0);
    Beat a; for (int c = 0; c < kCans; ++c) for (int s = 0; s < kSteps; ++s) a.c[c][s] = cellOf (q.row[c][s]); { const SpinLock::ScopedLockType l (lock); bank[0] = a; bank[1] = mutate (a, 4, rnd); bank[2] = mutate (a, 8, rnd); bank[3] = mutate (bank[1], 10, rnd); } if (! running.load()) shownBeat.store (0);
}

//==============================================================================
void CowaProcessor::saveExtra (ValueTree& s) const
{
    const SpinLock::ScopedLockType l (lock); for (int k = 0; k < kPatterns; ++k) { String t; for (auto& row : bank[(size_t) k].c) for (auto& x : row) t << String::charToString ((juce_wchar) charOf (x)); s.setProperty ("beat" + String::charToString ((juce_wchar) ('A' + k)), t, nullptr); }
    for (int c = 0; c < kCans; ++c) s.setProperty ("drum" + String (c + 1), kDrum[kit[(size_t) c]].name, nullptr); s.setProperty ("selected", sel.load(), nullptr);
}
void CowaProcessor::loadExtra (const ValueTree& s)
{
    release(); calf = 0; { const SpinLock::ScopedLockType l (lock); for (int k = 0; k < kPatterns; ++k) { const String t = s["beat" + String::charToString ((juce_wchar) ('A' + k))].toString(); if (t.length() == kCans * kSteps) for (int i = 0; i < kCans * kSteps; ++i) bank[(size_t) k].c[i / kSteps][i % kSteps] = cellOf ((char) t[i]); } }
    for (int c = 0; c < kCans; ++c) kit[(size_t) c] = drumOf (s["drum" + String (c + 1)].toString().toRawUTF8()); sel.store (jlimit (-1, kCans - 1, (int) s.getProperty ("selected", -1))); setParam ("spill", 0); if (! running.load()) shownBeat.store (chainStart());
}

//==============================================================================
// DRAG WAV: ein zweites Exemplar spielt den Beat zweimal, genommen wird der zweite Durchgang. So klingt alles vom Ende vorn weiter
AudioBuffer<float> CowaProcessor::renderLoop (double sr, double tempo)
{
    struct Head : AudioPlayHead { double ppq = 0, bpm = 120; Optional<PositionInfo> getPosition() const override { PositionInfo q; q.setBpm (bpm); q.setPpqPosition (ppq); q.setIsPlaying (true); return q; } } head; head.bpm = tempo;
    MemoryBlock state; getStateInformation (state); CowaProcessor twin; twin.setStateInformation (state.getData(), (int) state.getSize()); twin.setPlayHead (&head); twin.prepareToPlay (sr, 512); const int bars = chainLength(), size = roundToInt (bars * 240 / tempo * sr); AudioBuffer<float> out (2, size), part (2, 512); MidiBuffer none;
    for (int pass = 0; pass < 2; ++pass) for (int at = 0; at < size; at += 512) { const int n = jmin (512, size - at); AudioBuffer<float> b (part.getArrayOfWritePointers(), 2, n); head.ppq = (pass * size + at) * tempo / 60 / sr; twin.processBlock (b, none); if (pass) for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, n); }
    twin.setPlayHead (nullptr); return out;
}
File CowaProcessor::writeWav()
{
    const double sr = rateNow.load(), tempo = bpmNow.load(); const auto x = renderLoop (sr, tempo); const String name = File::createLegalFileName (presetName + " " + String (roundToInt (tempo)) + " BPM"); const auto f = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("COPYCOW/COWA-BONGO").getNonexistentChildFile (name, ".wav", false);   // im Musikordner, damit Projekte die Datei auch morgen noch finden
    if (f.getParentDirectory().createDirectory().failed()) return {}; auto os = f.createOutputStream(); if (os == nullptr) return {}; WavAudioFormat w; std::unique_ptr<AudioFormatWriter> wr (w.createWriterFor (os.get(), sr, 2, 24, {}, 0)); if (wr == nullptr) return {}; os.release(); return wr->writeFromAudioSampleBuffer (x, 0, x.getNumSamples()) ? f : File();
}
AudioProcessorEditor* CowaProcessor::createEditor() { return new CowaEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CowaProcessor(); }
