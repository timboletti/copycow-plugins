#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace acid;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; const char* names[kTargets] = { "Cutoff", "Resonance", "Envelope", "Decay", "Sub", "Accent Punch", "Drive", "", "Notes", "Accents", "Slides", "Slide Time", "Swing", "Mutate", "Drunk", "Stoned", "Spaced Out", "Phaser", "Phaser Low Cut", "Echo", "Reverb", "Reverb Time", "", "", "Snap" };
    const float def[kTargets] = { .34f, .72f, .58f, .38f, .25f, .7f, .15f, 0, 13.0f / 16, 6.0f / 16, 5.0f / 16, 4.0f / 11, 0, 0, 0, 0, 0, .25f, .5624f, .25f, .2f, .4f, 0, 0, 0 }; const int steps[kTargets] = { 0, 0, 0, 0, 0, 0, 0, 0, 16, 16, 16, 11, 8, 8 };
    for (int k = 0; k < kTargets; ++k) if (*kIds[k]) l.add (std::make_unique<AudioParameterFloat> (ParameterID { kIds[k], 1 }, names[k], steps[k] ? NormalisableRange<float> (0, 1, 1.0f / (float) steps[k]) : NormalisableRange<float> (0, 1), def[k], P::percent()));
    P::knob (l, "vol", "Master", .75f); P::flag (l, "sq", "Square", false); P::flag (l, "subsq", "Sub Square", false); P::flag (l, "synth", "Synth", true);   // seit 1.6 ohne Schalter, bleibt fuer alte Automationen
    P::choice (l, "input", "Input", { "SEQ", "NOTES", "CHORD" }, 0);
    { StringArray starts; for (int i = 1; i <= kSteps; ++i) starts.add (String (i)); P::choice (l, "dir", "Direction", { "FORWARD", "BACKWARD", "BACK AND FORTH" }, 0); P::choice (l, "start", "Start Step", starts, 0); P::choice (l, "reset", "Reset", { "OFF", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS" }, 0); } P::flag (l, "chain", "Chain", false);
    P::flag (l, "kt", "Keep Tones", false); P::flag (l, "kr", "Keep Beat", false); P::flag (l, "hold", "Accent Hold", false); P::flag (l, "moo", "Moo", false);
    P::choice (l, "char", "Character", StringArray (kCharNames, 6), 0); P::choice (l, "ty", "Drive Type", StringArray (kTypeNames, 3), 0); P::choice (l, "style", "Style", StringArray (kStyleNames, kStyles), 0); P::choice (l, "pr", "Phaser Rate", StringArray (kSweepNames, kSweeps), place (kSweepSteps, 32)); P::choice (l, "et", "Echo Time", StringArray (kEchoNames, kEchos), place (kEchoSteps, 3));
    StringArray scales, units; for (auto& s : kScale) scales.add (s.name); for (auto& u : kUnit) units.add (u.date);
    P::choice (l, "key", "Key", StringArray (kKeyNames, 12), 9); P::choice (l, "scale", "Scale", scales, 0); P::choice (l, "pat", "Pattern", { "A", "B", "C", "D" }, 0); P::choice (l, "unit", "Best Before", units, 0); P::choice (l, "div", "Grid", StringArray (kDivNames, kDivs), 0);
    P::addMods (l, AcidProcessor::own(), { Cutoff, Reso, Decay, Pitch, Echo, Phaser, Punch, Cutoff }); return l;
}
static String pack (const Pattern& q) { String s; s << q.P << " " << q.R << " " << q.sh << " " << (int64) q.seed << " " << (q.hand ? 1 : 0); for (int i = 0; i < kSteps; ++i) { const auto& a = q.s[(size_t) i]; s << " " << q.t[(size_t) i] << " " << String (a.w, 5) << " " << String (a.wa, 5) << " " << String (a.ws, 5) << " " << (a.h ? 1 : 0); } return s; }
static bool unpack (const String& s, Pattern& q)
{
    auto t = StringArray::fromTokens (s, " ", ""); if (t.size() != 5 + kSteps * 5) return false; q.P = jlimit (1, kSteps, t[0].getIntValue()); q.R = jlimit (1, kSteps, t[1].getIntValue()); q.sh = jlimit (-12, 12, t[2].getIntValue()); q.seed = (uint32) t[3].getLargeIntValue(); q.hand = t[4] == "1";
    for (int i = 0; i < kSteps; ++i) { const int k = 5 + i * 5; q.t[(size_t) i] = jlimit (0, kTop, t[k].getIntValue()); q.s[(size_t) i] = { t[k + 1].getFloatValue(), t[k + 2].getFloatValue(), t[k + 3].getFloatValue(), t[k + 4] == "1" }; } return true;
}
AcidProcessor::AcidProcessor() : CowProcessor (makeLayout(), "LACTICACID", own(), Pitch)
{
    auto raw = [this] (const char* id) { auto* q = apvts.getRawParameterValue (id); jassert (q); return q; }; static std::atomic<float> none { 0 }; for (size_t k = 0; k < kTargets; ++k) knobs[k] = *kIds[k] ? raw (kIds[k]) : &none;
    p = { raw ("sq"), raw ("subsq"), raw ("synth"), raw ("input"), raw ("char"), raw ("ty"), raw ("style"), raw ("pr"), raw ("et"), raw ("key"), raw ("scale"), raw ("pat"), raw ("chain"), raw ("kt"), raw ("kr"), raw ("hold"), raw ("moo"), raw ("unit"), raw ("vol"), raw ("div"), raw ("dir"), raw ("start"), raw ("reset") };
    loadPreset (0); mine = bank;
    // UNDO: ausser den Parametern gehoeren die eigenen Lines A bis D dazu. Was MUTATE daraus gemacht hat, zaehlt nicht. HOLD, MOO und die Wahl von A bis D auch nicht
    history.attach (*this, { "hold", "moo", "pat" }, [this] { Array<var> a { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load() }; const SpinLock::ScopedLockType l (lock); for (auto& q : original) a.add (pack (q)); return var (a); },
        [this] (const var& v)
        {
            auto* a = v.getArray(); if (a == nullptr || a->size() != 5 + kPatterns) return; presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; int moved = -1, count = 0;
            for (int k = 0; k < kPatterns; ++k) { Pattern q; const String s = (*a)[5 + k].toString(); if (! unpack (s, q)) continue; const SpinLock::ScopedLockType l (lock); if (pack (original[(size_t) k]) != s) { bank[(size_t) k] = original[(size_t) k] = q; moved = k; ++count; } }
            if (count == 1) setParam ("pat", (float) moved);   // zeigen, wo sich etwas getan hat
            updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
        });
}
bool AcidProcessor::strayed (int k) const { const SpinLock::ScopedLockType l (lock); return pack (bank[(size_t) k]) != pack (original[(size_t) k]); }
Play AcidProcessor::play (const float* o) const
{
    auto on = [] (const std::atomic<float>* a) { return a->load() > .5f; }; auto num = [] (const std::atomic<float>* a) { return roundToInt (a->load()); }; auto v = [&] (int t) { return jlimit (0.0f, 1.0f, knobs[(size_t) t]->load() + (o ? o[t] : 0)); };
    Play q; q.notes = v (Notes); q.accs = v (Accents); q.slides = v (Slides); q.swing = v (Swing); q.mutate = v (Mutate); q.drunk = v (Drunk); q.stoned = v (Stoned); q.spaced = v (Spaced); q.scale = num (p.scale); q.key = num (p.key); q.allAccents = on (p.hold); q.chain = on (p.chain); q.cur = num (p.pat); q.bar = 4 * kDiv[num (p.div)]; q.dir = num (p.dir); q.start = num (p.start); if (const int r = num (p.reset)) q.reset = q.bar << (r - 1); if (num (p.input) == 2) { const int c = chord.load(); q.chord = c & 0xfff; q.root = c >> 12; } if (o && cutting.load()) { q.cut = true; q.tones = o[Tones]; q.steps = o[Steps]; } return q;
}
static double masterGain (float v) { return v < .01f ? 0 : std::pow (10, (v < .75f ? (v / .75 - 1) * 48 : (v - .75) * 24) / 20); }
Tone AcidProcessor::tone (const float* o, double bpm) const
{
    auto on = [] (const std::atomic<float>* a) { return a->load() > .5f; }; auto num = [] (const std::atomic<float>* a) { return roundToInt (a->load()); }; auto v = [&] (int t) { return jlimit (0.0f, 1.0f, knobs[(size_t) t]->load() + (o ? o[t] : 0)); };
    Tone t; t.cut = v (Cutoff); t.res = v (Reso); t.env = v (Env); t.dec = v (Decay); t.acc = v (Punch); t.drv = v (Drive); t.sub = v (Sub); t.snap = v (Snap); t.slide = v (SlideTime); t.square = on (p.square); t.subSquare = on (p.subSquare); t.moo = on (p.moo); t.character = num (p.character); t.type = num (p.type); t.unit = num (p.unit);
    t.phaser = v (Phaser); t.echo = v (Echo); t.reverb = v (acid::Reverb); t.room = v (RevTime); const float c = v (LowCut); t.lowCut = c < .01f ? 1 : 20 * std::pow (60, c); const double step = 15 / bpm; t.phaserHz = 1 / (kSweepSteps[num (p.sweep)] * step); t.echoSeconds = kEchoSteps[num (p.echo)] * step; t.master = masterGain (p.vol->load()); return t;
}

//==============================================================================
void AcidProcessor::prepareToPlay (double sr, int) { rate = sr; engineMod.prepare (numOwn, pitchTarget); chunkPos = 0; envelope = 0; engine.prepare (sr); queued = 0; sounding.fill (0); clock = 0; expected = -1e9; wasPlaying = false; heldKey = -1; played = -1; keys.clear(); keys.ensureStorageAllocated (128); in.ensureSize (4096); lastTotal = -1; sweepAt = 0; mutePeak = -1; squeeze = 0; chance = Rng (20261228); }

void AcidProcessor::silence (MidiBuffer& m, int at) { for (int n = 0; n < 128; ++n) if (sounding[(size_t) n] > 0) { m.addEvent (MidiMessage::noteOff (1, n), at); sounding[(size_t) n] = 0; } queued = 0; engine.voice.off(); }

void AcidProcessor::schedule (double ppq, double perSample, int n, const Play& q)
{
    const double end = (ppq + n * perSample) * div + kLookAhead; int guard = 0;
    for (; (double) nextStep < end - 1e-9 && guard < 64; ++nextStep, ++guard)
    {
        const auto w = locate (fit (mine, q), q, nextStep);
        // nach jeder Runde. MILK-SHAKE zaehlt mit seinem hoechsten Stand der Runde, sonst steht eine Welle im Takt genau hier immer auf null
        mutePeak = jmax (mutePeak, current[Mutate]); const float amount = w.i == 0 ? jlimit (0.0f, 1.0f, knobs[Mutate]->load() + mutePeak) : 0; if (w.i == 0) mutePeak = -1;
        if (amount > 0)
        {
            bool changed = false; for (int j = 0; j < (int) std::ceil (amount * 3); ++j) if (chance() < .25 + amount * .7) { mutate (mine[(size_t) w.pattern], chance, p.keepTones->load() > .5f, p.keepBeat->load() > .5f, q.octave()); changed = true; }
            if (changed) { const SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) bank[(size_t) w.pattern] = mine[(size_t) w.pattern]; Event e; e.kind = Event::Shown; e.at = clock; e.show.kind = Show::Changed; add (e); }
        }
        const auto h = runner.step (fit (mine, q), q, nextStep); auto sample = [&] (double step) { return clock + (int64) jmax (0.0, std::round ((step / div - ppq) / perSample)); };
        Event e; e.ahead = true; e.kind = Event::Shown; e.at = sample ((double) nextStep + h.shift); e.show = { Show::StepNow, h.at.pattern, h.at.i, h.at.ti, h.at.base, h.ghost, h.plays && ! h.echo, h.acc, h.slide }; add (e);
        if (! h.plays) continue; e.note = jlimit (0, 127, h.note); e.tone = h.tone; e.sh = mine[(size_t) h.at.pattern].sh; e.id = ++ids; e.acc = h.acc; e.slide = h.slide; e.kind = Event::On; add (e);
        e.kind = Event::Off; e.at = jmax (e.at + 1, sample ((double) nextStep + h.shift + h.len)); e.ahead = false; add (e);
    }
}
// Mindestens drei Tasten sind ein Akkord. Er bleibt, bis ein neuer kommt
void AcidProcessor::readChord()
{
    int mask = 0, bass = 127; for (int k : keys) { mask |= 1 << (k % 12); bass = jmin (bass, k); } heldKey = -1; settle = -1; chord.store (mask | chordRoot (mask, bass % 12) << 12);
}
void AcidProcessor::fire (const Event& event, MidiBuffer& m, int at)
{
    auto e = event; if (e.kind == Event::On && e.tone >= 0)   // Tonhoehe erst jetzt festlegen: ein Akkord oder eine Taste genau auf dem Schlag gilt schon fuer diesen Schritt
    {
        e.note = jlimit (0, 127, play().note (e.tone, e.sh) + (heldKey < 0 ? 0 : jlimit (-36, 36, heldKey - 60))); for (int i = 0; i < queued; ++i) if (auto& o = queue[(size_t) i]; o.kind == Event::Off && o.id == e.id) o.note = e.note;
    }
    if (e.kind == Event::Shown) { int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b > 0) shows[(size_t) a] = e.show; fifo.finishedWrite (b); return; }
    auto& now = sounding[(size_t) e.note];
    if (e.kind == Event::On)
    {
        if (now > 0) m.addEvent (MidiMessage::noteOff (1, e.note), at); m.addEvent (MidiMessage::noteOn (1, e.note, (uint8) (e.acc ? 127 : 84)), at); ++now; lastTotal = e.id; engineMod.hit(); envelope = e.acc ? 1.0f : .66f;
        if (p.synth->load() > .5f) engine.voice.on (440 * std::pow (2.0, (e.note - 69) / 12.0), e.acc, e.slide);
    }
    else { if (now > 0 && --now == 0) m.addEvent (MidiMessage::noteOff (1, e.note), at); if (e.id == lastTotal) engine.voice.off(); }
}

void AcidProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(); audio.clear(); in.clear(); in.swapWith (midi); if (total == 0 || audio.getNumChannels() == 0) return;
    double bpm = 120, ppq = 0; bool playing = false; if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) bpm = jlimit (10.0, 999.0, *b); if (auto t = q->getPpqPosition()) { ppq = *t; playing = q->getIsPlaying(); } }
    bpmNow.store (bpm, std::memory_order_relaxed); const double perSample = bpm / 60 / rate; { const SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) mine = bank; }
    const int mode = roundToInt (p.input->load()); const bool seq = playing && mode != 1;   // INPUT auf NOTES: der Sequencer ruht, Tasten spielen den Synth immer direkt
    if (seq != wasPlaying) { silence (midi, 0); expected = -1e9; heldKey = -1; keys.clear(); played = -1; settle = -1; }
    if (const int d = kDiv[roundToInt (p.div->load())]; d != div) { div = d; expected = -1e9; }   // anderes Raster: ab dem naechsten Schritt neu einteilen
    if (seq && std::abs (ppq - expected) > .02)   // Start, Sprung, Loop
    {
        int keep = 0; for (int i = 0; i < queued; ++i) { const auto& e = queue[(size_t) i]; bool drop = e.ahead; if (e.kind == Event::Off) { bool on = false; for (int j = 0; j < queued; ++j) if (queue[(size_t) j].kind == Event::On && queue[(size_t) j].id == e.id) on = true; drop = on; } if (! drop) queue[(size_t) keep++] = e; }
        queued = keep; nextStep = (int64) std::ceil (ppq * div - 1e-6); runner.reset();
    }
    wasPlaying = seq; running.store (seq, std::memory_order_relaxed); expected = ppq + total * perSample;

    engine.circuit = hood.mode.load (std::memory_order_relaxed); engine.noise = hood.noise.load (std::memory_order_relaxed); const auto m = modSettings (true); { bool c = false; for (auto& x : m.slot) for (int t : { (int) Tones, (int) Steps }) c = c || std::abs (milkshake::amount (x, t)) > .004f; cutting.store (c); } auto ev = in.cbegin(); std::array<float, 32> l {}, r {}; const float fall = (float) std::exp (-32.0 / (.25 * rate));
    for (int at = 0; at < total;)
    {
        const int n = jmin (32 - chunkPos, total - at); const double here = ppq + at * perSample;
        for (; ev != in.cend() && (*ev).samplePosition < at + n; ++ev)
        {
            // Der Sequencer spielt: Tasten verschieben die Line, C3 = unveraendert. Sonst spielen sie den Synth
            const auto msg = (*ev).getMessage(); const int k = msg.getNoteNumber();
            if (msg.isNoteOn())
            {
                keys.addIfNotAlreadyThere (k); lastOn = clock; if (mode == 2) { if (keys.size() >= 3) readChord(); else settle = clock + (int64) (.06 * rate); }   // einzelne Taste: kurz warten, vielleicht wird es ein Akkord
                if (seq) { if (mode != 2) heldKey = k; } else { Event e; e.at = clock; e.note = k; e.id = ++ids; e.acc = msg.getVelocity() > 100; e.slide = keys.size() > 1; fire (e, midi, at); } played = k;
            }
            else if (msg.isNoteOff())
            {
                keys.removeFirstMatchingValue (k); if (mode == 2) { if (keys.size() >= 3 && clock - lastOn < (int64) (.06 * rate)) readChord(); if (keys.isEmpty()) settle = -1; }   // gebundener Akkordwechsel: die alten Tasten gehen kurz nach den neuen
                if (seq) { if (keys.isEmpty()) heldKey = -1; else if (mode != 2 || heldKey >= 0) heldKey = keys.getLast(); }
                else { if (sounding[(size_t) k] > 0) { sounding[(size_t) k] = 0; midi.addEvent (MidiMessage::noteOff (1, k), at); } if (keys.isEmpty()) engine.voice.off(); else if (played == k && p.synth->load() > .5f) engine.voice.on (440 * std::pow (2.0, (keys.getLast() - 69) / 12.0), false, true); }
                played = keys.isEmpty() ? -1 : keys.getLast();
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { keys.clear(); heldKey = -1; played = -1; if (! seq) silence (midi, at); }
        }
        if (settle >= 0 && clock >= settle) { settle = -1; if (mode == 2 && ! keys.isEmpty() && keys.size() < 3) { chord.store (0); if (seq) heldKey = keys.getLast(); } }
        if (chunkPos == 0)
        {
            envelope *= fall; engineMod.process (32.0 / rate, m, { playing, here, bpm }, envelope); for (int t = 0; t < numOwn; ++t) offsets[(size_t) t].store (current[(size_t) t] = engineMod.offset (t), std::memory_order_relaxed);
        }
        if (seq) schedule (here, perSample, n, play (current.data()));
        // ACCENT gehalten: sofort halb da, nach einem Takt ganz. Losgelassen ist es gleich wieder weg
        if (p.hold->load() > .5f) squeeze = jmin (1.0f, jmax (squeeze, .4f) + (float) n * .6f / (float) (rate * 240 / bpm)); else squeeze *= (float) std::exp (-n / (.03 * rate)); if (squeeze < .001f) squeeze = 0;
        auto t = tone (current.data(), bpm); t.squeeze = squeeze; t.pitch = engineMod.semitones(); { const auto q = play(); t.mooHz = 440 * std::pow (2.0, (q.note (0, mine[(size_t) q.cur].sh) + (heldKey < 0 ? 0 : heldKey - 60) - 57) / 12.0); while (t.mooHz > 240) t.mooHz /= 2; while (t.mooHz < 85) t.mooHz *= 2; }
        if (playing) sweepAt = here * 4 / kSweepSteps[roundToInt (p.sweep->load())]; turnNow.store (sweepAt, std::memory_order_relaxed);
        for (int done = 0; done < n;)
        {
            // bis zum naechsten Ereignis rechnen. Gleichzeitig: erst Neues, dann Loslassen, damit Slides gebunden bleiben
            int best = -1; for (int i = 0; i < queued; ++i) { const auto& e = queue[(size_t) i]; if (e.at >= clock + (n - done)) continue; if (best < 0 || e.at < queue[(size_t) best].at || (e.at == queue[(size_t) best].at && e.kind == Event::Off && queue[(size_t) best].kind != Event::Off && e.id < queue[(size_t) best].id)) best = i; }
            const int until = best < 0 ? n - done : (int) jmax ((int64) 0, queue[(size_t) best].at - clock);
            if (until > 0) { engine.run (l.data(), r.data(), until, t, sweepAt); audio.copyFrom (0, at + done, l.data(), until); if (audio.getNumChannels() > 1) audio.copyFrom (1, at + done, r.data(), until); else audio.addFrom (0, at + done, r.data(), until); done += until; clock += until; sweepAt += until / rate * t.phaserHz; }
            if (best >= 0) { const auto e = queue[(size_t) best]; for (int i = best; i + 1 < queued; ++i) queue[(size_t) i] = queue[(size_t) i + 1]; --queued; fire (e, midi, at + jmin (done, n - 1)); }
        }
        chunkPos = (chunkPos + n) & 31; at += n;
    }
    if (audio.getNumChannels() == 1) audio.applyGain (.5f);
}

//==============================================================================
void AcidProcessor::roll (int k, uint32 seed)
{
    const int O = octave(), style = (int) value ("style"); const bool kt = value ("kt") > .5f, kr = value ("kr") > .5f; const auto b = cook (style, seed, O);
    { const SpinLock::ScopedLockType l (lock); auto& q = bank[(size_t) k]; q.seed = seed; if (! kt) { q.t = b.t; q.P = b.P; } if (! kr) { q.s = b.s; q.R = b.R; } q.hand = false; original[(size_t) k] = q; } touched();
}
void AcidProcessor::undo (int k) { { const SpinLock::ScopedLockType l (lock); bank[(size_t) k] = original[(size_t) k]; } touched(); }
// STYLE drehen kocht denselben Wurf neu, selbst gemalte Lines bleiben
void AcidProcessor::setStyle (int s) { setParam ("style", (float) s); const int k = (int) value ("pat"); const auto q = pattern (k); if (! q.hand && q.seed != 0) roll (k, q.seed); dirty = true; }
void AcidProcessor::randomise()
{
    static const StringArray a { "SOUR", "FIZZY", "CURDLED", "MELTED", "BUBBLING", "WARPED", "TANGY", "EXPIRED", "STICKY", "RUBBER" }, b { "UDDER", "BARN", "WHEY", "BUTTER", "SQUELCH", "DAIRY", "SMILEY", "CELLAR", "YOGHURT", "PASTURE" };
    roll ((int) value ("pat"), (uint32) random.nextInt (0x7ffffffe) + 1); presetName = a[random.nextInt (a.size())] + " " + b[random.nextInt (b.size())]; dirty = false;
}

//==============================================================================
int AcidProcessor::numBanks() const { return kBanks; } int AcidProcessor::bankSize (int b) const { return (int) presetBanks()[(size_t) b].r.size(); } String AcidProcessor::bankName (int b) const { return presetBanks()[(size_t) b].name; }
static const Recipe& recipe (int n) { for (auto& b : presetBanks()) { if (n < (int) b.r.size()) return b.r[(size_t) n]; n -= (int) b.r.size(); } return presetBanks()[0].r[0]; }
String AcidProcessor::presetTitle (int n) const { return recipe (n).name; }
// Tonart, MASTER, INPUT, Exemplar und Pattern A bis D bleiben, wie sie sind
void AcidProcessor::applyPreset (int n)
{
    const auto& r = recipe (n); auto pc = [] (int v) { return (float) v / 100; }; const char* ids[] = { "cut", "res", "env", "dec", "acc", "drv", "sub", "pa", "pl", "ea", "ra", "rt" }; for (int i = 0; i < 12; ++i) setParam (ids[i], pc (r.knob[i]));
    setParam ("char", (float) r.character); setParam ("ty", (float) r.type); setParam ("sq", (float) r.square); setParam ("subsq", (float) r.subSquare); setParam ("style", (float) r.style); setParam ("scale", (float) r.scale); setParam ("notes", (float) r.notes / 16); setParam ("accs", (float) r.accs / 16); setParam ("slides", (float) r.slides / 16); setParam ("st", (float) r.slide / 11); setParam ("swing", (float) r.swing / 8); setParam ("ferm", (float) r.mutate / 8);
    setParam ("pr", (float) place (kSweepSteps, kSweepV1[r.sweep])); setParam ("et", (float) place (kEchoSteps, kEchoV1[r.echo])); for (int i = 0; i < 3; ++i) setParam (kIds[Drunk + i], r.mood >> i & 1 ? pc (r.knob[12]) : 0.0f); setParam ("kt", 0); setParam ("kr", 0); setParam ("chain", 0); setParam ("snap", 0); setParam ("dir", 0); setParam ("start", 0); setParam ("reset", 0);
    const int O = kScale[r.scale].n; Bank b; for (int k = 0; k < kPatterns; ++k) { auto& q = b[(size_t) k]; q = cook (r.style, (uint32) (r.seed + k * 7919), O); if (r.steps) q.R = r.steps; if (r.tones) q.P = r.tones; }
    if (r.line)   // von Hand geschrieben: NOTES, ACCENTS und SLIDES stehen genau auf dieser Line und decken von dort weiter auf oder zu
    {
        int n, a, z; b[0] = fromLine (r.line, n, a, z); setParam ("notes", (float) n / 16); setParam ("accs", (float) a / 16); setParam ("slides", (float) z / 16);
    }
    { const SpinLock::ScopedLockType l (lock); bank = original = b; }
}

//==============================================================================
void AcidProcessor::saveExtra (ValueTree& s) const { const SpinLock::ScopedLockType l (lock); for (int k = 0; k < kPatterns; ++k) { s.setProperty ("line" + String (k), pack (bank[(size_t) k]), nullptr); s.setProperty ("undo" + String (k), pack (original[(size_t) k]), nullptr); } s.setProperty ("chord", chord.load(), nullptr); s.setProperty ("timings", 6, nullptr); hood.save (s); }
// Projekte bis 1.3: DRUNK, STONED und SPACED OUT waren Schalter mit gemeinsamer Staerke DOSE. Bis 1.2: MILK-SHAKE hatte 16 Notenwerte statt 30 und nur NEXT RATE und NEXT DEPTH statt aller acht
void AcidProcessor::convert (ValueTree& s)
{
    const int was = s.getProperty ("timings", 1); if (was >= 6) return; if (was < 5) convertOld (s, was);
    // SNAP kam in 1.8 ans Ende der eigenen Ziele: RATE und DEPTH der Modulatoren ruecken eins weiter
    for (int k = 0; k < 8; ++k) if (auto c = s.getChildWithProperty ("id", "mod" + String (k + 1) + "Target"); c.isValid()) if (const int t = roundToInt ((float) c["value"]); t >= 24) c.setProperty ("value", (float) (t + 1), nullptr);
}
void AcidProcessor::convertOld (ValueTree& s, int was)
{
    constexpr int oldOwn = 20, own13 = 22, dose13 = 14;
    auto at = [&s] (const String& id) { return s.getChildWithProperty ("id", id); }; auto put = [&] (const String& id, float v) { auto c = at (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    // Bis 1.5 machte ein Schalter den eigenen Klang stumm. Das uebernimmt jetzt MASTER, damit alte Projekte still bleiben
    if (auto c = at ("synth"); c.isValid() && (float) c["value"] < .5f) { c.setProperty ("value", 1.0f, nullptr); put ("vol", 0); }
    if (was >= 4) return;
    if (was < 3) for (int k = 0; k < 8; ++k)
    {
        const String id = "mod" + String (k + 1); const int next = (k + 1) % 8;
        if (auto c = at (id + "Rate"); c.isValid()) if (auto y = at (id + "Sync"); ! y.isValid() || (float) y["value"] > .5f) c.setProperty ("value", milkshake::rateFromV1 ((float) c["value"]), nullptr);
        if (auto c = at (id + "Target"); c.isValid()) { const int t = roundToInt ((float) c["value"]); if (t >= oldOwn) c.setProperty ("value", (float) (own13 + next + (t > oldOwn ? 8 : 0)), nullptr); }
        if (auto c = at (id + "ToPUNCH"); c.isValid()) { put (id + "ToACCENT", (float) c["value"]); s.removeChild (c, nullptr); }   // hiess bis 1.2 PUNCH
        for (int d = 0; d < 2; ++d) if (auto c = at (id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE")); c.isValid()) { put (cellId (k, numOwn + 8 * d + next), (float) c["value"]); s.removeChild (c, nullptr); }
    }
    // Aus den Schaltern werden Regler. Was DOSE bewegt hat, bewegt jetzt jede Stimmung, die an war
    auto old = [&] (const String& id, float d) { auto c = at (id); return c.isValid() ? (float) c["value"] : d; }; const float dose = old ("dose", .5f); int first = -1; bool on[3];
    for (int i = 0; i < 3; ++i) { on[i] = old (kIds[Drunk + i], 0) > .5f; put (kIds[Drunk + i], on[i] ? dose : 0.0f); if (on[i] && first < 0) first = i; }
    for (int k = 0; k < 8; ++k)
    {
        const String id = "mod" + String (k + 1); const float cell = old (id + "ToDOSE", 0); for (int i = 0; i < 3; ++i) if (on[i] && cell != 0) put (cellId (k, Drunk + i), cell);
        if (auto c = at (id + "Target"); c.isValid()) if (const int t = roundToInt ((float) c["value"]); t >= dose13) { if (t == dose13 && first < 0) put (id + "Depth", 0); c.setProperty ("value", (float) (t == dose13 ? Drunk + jmax (0, first) : t + 2), nullptr); }   // alles hinter DOSE rueckt zwei weiter
    }
}
void AcidProcessor::loadExtra (const ValueTree& s)
{
    { const SpinLock::ScopedLockType l (lock); for (int k = 0; k < kPatterns; ++k) if (unpack (s["line" + String (k)].toString(), bank[(size_t) k])) if (! unpack (s["undo" + String (k)].toString(), original[(size_t) k])) original[(size_t) k] = bank[(size_t) k]; }
    if (const int was = s.getProperty ("timings", 1); was < 3)   // Projekt mit den alten Listen: gleiche Zeiten an neuer Stelle
    {
        const int pr = (int) value ("pr"), et = (int) value ("et"); setParam ("pr", (float) place (kSweepSteps, was < 2 ? kSweepV1[jlimit (0, 5, pr)] : kSweepV2[jlimit (0, 12, pr)])); setParam ("et", (float) place (kEchoSteps, was < 2 ? kEchoV1[jlimit (0, 5, et)] : kEchoV2[jlimit (0, 10, et)]));
    }
    { const int c = (int) s.getProperty ("chord", 0); chord.store ((c & 0xfff) && (c >> 12) >= 0 && (c >> 12) < 12 ? c : 0); }
    setParam ("hold", 0); setParam ("moo", 0); hood.load (s); history.reset();
}

// Die Line als MIDI-Datei: so lang, bis sich STEPS und TONES wieder treffen, hoechstens 16 Takte
File AcidProcessor::writeMidiClip() const
{
    const auto b = patterns(); const auto q = play(); int steps = 0; if (q.chain) for (auto& x : b) steps += x.R; else { const auto& x = b[(size_t) q.cur]; steps = x.R; while (steps % x.P && steps < 256) steps += x.R; } if (q.dir == 2) steps *= 2; if (q.reset) steps = q.reset; while (steps < 16) steps *= 2; steps = jmin (steps, 256);
    MidiMessageSequence seq; Runner run; const double tick = 960.0 / kDiv[(int) value ("div")]; struct Note { int n; bool acc, slide; double a, b; }; std::vector<Note> notes;
    for (int64 n = 0; n < steps; ++n) { const auto h = run.step (b, q, n); if (! h.plays) continue; const double at = jmax (0.0, (double) n + h.shift); notes.push_back ({ h.note, h.acc, h.slide, at, jmin ((double) steps, at + h.len) }); }
    for (size_t i = 0; i < notes.size(); ++i) { auto& x = notes[i]; if (i + 1 < notes.size() && notes[i + 1].n == x.n) x.b = jmin (x.b, notes[i + 1].a); if (x.b - x.a < .02) continue; seq.addEvent (MidiMessage::noteOn (1, x.n, (uint8) (x.acc ? 127 : 84)).withTimeStamp (std::round (x.a * tick))); seq.addEvent (MidiMessage::noteOff (1, x.n).withTimeStamp (std::round (x.b * tick))); }
    seq.addEvent (MidiMessage::endOfTrack().withTimeStamp (steps * tick)); seq.sort(); seq.updateMatchedPairs(); MidiFile f; f.setTicksPerQuarterNote (960); f.addTrack (seq);
    auto out = File::getSpecialLocation (File::tempDirectory).getChildFile ("LACTIC-ACID " + File::createLegalFileName (presetName) + ".mid"); out.deleteFile(); if (auto stream = out.createOutputStream()) { f.writeTo (*stream); return out; } return {};
}
AudioProcessorEditor* AcidProcessor::createEditor() { return new AcidEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AcidProcessor(); }
