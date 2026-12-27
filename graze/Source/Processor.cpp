#include "Processor.h"
#include "Editor.h"

using namespace juce;
const StringArray GrazeProcessor::knobIds { "kick", "snare", "hats", "perc", "bell", "chaos", "swing", "roam", "steps", "human", "range", "speed", "loop" };

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    const char* names[] = { "Kick", "Snare", "Hats", "Perc", "Bell", "Chaos", "Swing", "Drunk", "Steps", "Human" };
    const auto percent = AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)); })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100.0f; });
    for (int i = 0; i < 10; ++i)
    {
        const ParameterID id { GrazeProcessor::knobIds[i], 1 };
        if (i == 8) layout.add (std::make_unique<AudioParameterInt> (id, names[i], 5, 16, 16));
        else        layout.add (std::make_unique<AudioParameterFloat> (id, names[i], NormalisableRange<float> (0, 1), 0.5f, percent));
    }
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "x", 1 }, "Cow X", NormalisableRange<float> (0, 1), 0.0f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "y", 1 }, "Cow Y", NormalisableRange<float> (0, 1), 1.0f, percent));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "drunk", 1 }, "Wander", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "euclid", 1 }, "Euclid", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "fill", 1 }, "Fill", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "on", 1 }, "On", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "sound", 1 }, "Sound", true));
    const int note[] = { 36, 38, 42, 37, 51 };
    for (int i = 0; i < 5; ++i)
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { "note" + String (i + 1), 1 }, String (names[i]) + " Note", 0, 127, note[i],
            AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return MidiMessage::getMidiNoteName (v, true, true, 3); })));
    for (int i = 0; i < 5; ++i)
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { "lane" + String (i + 1), 1 }, String (names[i]) + " On", true));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "range", 2 }, "Range", NormalisableRange<float> (0, 1), 0.4f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "speed", 2 }, "Speed", NormalisableRange<float> (0, 1), 0.6f, percent));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "loop", 2 }, "Loop", StringArray { "Off", "1 Bar", "2 Bars", "4 Bars", "8 Bars", "16 Bars" }, 0));
    for (int i = 0; i < 5; ++i)
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { "shift" + String (i + 1), 3 }, String (names[i]) + " Shift", -8, 8, 0));

    // MILKSHAKE
    StringArray shapes, targets; for (auto* n : milkshake::kShapeNames) shapes.add (n); for (auto* n : graze::kTargetNames) targets.add (n);
    const int shape[] = { 0, 6, 8, 5, 6, 0, 8, 9 }, target[] = { 7, 8, 1, 2, 3, 5, 4, 6 };
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1), name = "Mod " + String (s + 1) + " ";
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "Shape", 1 }, name + "Shape", shapes, shape[s]));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Rate", 1 }, name + "Rate", NormalisableRange<float> (0, 1), 8.0f / 15.0f, percent));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Depth", 1 }, name + "Depth", NormalisableRange<float> (-1, 1), 0.0f, percent));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "Target", 1 }, name + "Target", targets, target[s]));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id + "Sync", 1 }, name + "Sync", true));
        for (int t = 0; t < graze::kTargets; ++t)
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { GrazeProcessor::cellId (s, t), 1 }, name + "to " + targets[t], NormalisableRange<float> (-1, 1), 0.0f, percent));
    }
    for (int s = 0; s < 8; ++s) layout.add (std::make_unique<AudioParameterBool> (ParameterID { "mod" + String (s + 1) + "On", 2 }, "Mod " + String (s + 1) + " On", true));
    return layout;
}

GrazeProcessor::GrazeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GRAZE", makeLayout())
{
    auto raw = [this] (const String& id) { return apvts.getRawParameterValue (id); };
    for (int i = 0; i < 10; ++i) knobs[(size_t) i] = raw (knobIds[i]);
    x = raw ("x"); y = raw ("y"); drunk = raw ("drunk"); euclid = raw ("euclid"); fill = raw ("fill"); on = raw ("on"); sound = raw ("sound"); range = raw ("range"); speed = raw ("speed"); loop = raw ("loop");
    for (int i = 0; i < 5; ++i) { notes[(size_t) i] = raw ("note" + String (i + 1)); laneOn[(size_t) i] = raw ("lane" + String (i + 1)); shifts[(size_t) i] = raw ("shift" + String (i + 1)); }
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1); auto& m = modParams[(size_t) s];
        m.shape = raw (id + "Shape"); m.rate = raw (id + "Rate"); m.depth = raw (id + "Depth"); m.target = raw (id + "Target"); m.sync = raw (id + "Sync"); m.on = raw (id + "On");
        for (int t = 0; t < graze::kTargets; ++t) m.extra[t] = raw (cellId (s, t));
    }
    modulator.prepare();
    loadPreset (graze::kBankStart[3] + 5);   // STEADY BARN
}

bool GrazeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() || l.getMainOutputChannelSet() == AudioChannelSet::mono();
}

graze::Settings GrazeProcessor::currentSettings() const
{
    graze::Settings s;
    for (size_t i = 0; i < 5; ++i) { s.density[i] = knobs[i]->load(); s.lane[i] = laneOn[i]->load() > 0.5f; s.shift[i] = jlimit (-8, 8, roundToInt (shifts[i]->load())); }
    s.chaos = knobs[5]->load(); s.swing = knobs[6]->load(); s.roam = knobs[7]->load(); s.range = range->load(); s.speed = speed->load(); s.loop = jlimit (0, 5, roundToInt (loop->load()));
    s.steps = jlimit (5, 16, roundToInt (knobs[8]->load())); s.human = knobs[9]->load();
    s.x = x->load(); s.y = y->load();
    s.drunk = drunk->load() > 0.5f; s.euclid = euclid->load() > 0.5f; s.fill = fill->load() > 0.5f; s.on = on->load() > 0.5f;
    for (int l = 0; l < 5; ++l) for (int t = 0; t < 16; ++t) s.lock[l][t] = locks[(size_t) (l * 16 + t)].load();
    return s;
}

String GrazeProcessor::cellId (int slot, int target)
{
    static const char* n[] = { "Kick", "Snare", "Hats", "Perc", "Bell", "Chaos", "Swing", "CowX", "CowY", "NextRate", "NextDepth" };
    return "mod" + String (slot + 1) + "To" + n[target];
}

milkshake::Settings GrazeProcessor::modSettings (bool forAudio) const
{
    milkshake::Settings m;
    for (size_t s = 0; s < 8; ++s)
    {
        auto& p = modParams[s]; auto& q = m.slot[s];
        q.shape = jlimit (0, milkshake::kNumShapes - 1, roundToInt (p.shape->load())); q.rate = p.rate->load(); q.depth = p.depth->load(); q.sync = p.sync->load() > 0.5f;
        q.target = jlimit (0, graze::kTargets - 1, roundToInt (p.target->load())); for (int t = 0; t < graze::kTargets; ++t) q.extra[t] = p.extra[t]->load();
        if (forAudio && p.on->load() < 0.5f) { q.depth = 0; for (auto& e : q.extra) e = 0; }
    }
    return m;
}

graze::Settings GrazeProcessor::liveSettings() const
{
    auto s = currentSettings(); float o[graze::kOwnTargets]; for (size_t i = 0; i < graze::kOwnTargets; ++i) o[i] = modOffsets[i].load();
    graze::addOffsets (s, o); return s;
}

void GrazeProcessor::clearMods()
{
    for (int s = 0; s < 8; ++s) { setParam ("mod" + String (s + 1) + "Depth", 0); for (int t = 0; t < graze::kTargets; ++t) setParam (cellId (s, t), 0); }
}

void GrazeProcessor::randomiseMods()
{
    clearMods(); int pool[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 }; for (int i = 9; i > 0; --i) std::swap (pool[i], pool[random.nextInt (i + 1)]);
    const int active = 2 + random.nextInt (4);
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1); const int t = pool[s]; float d = 0.2f + 0.55f * random.nextFloat();
        if (t == 0 || t == 5) d *= 0.6f;                      // Kick soll tragen, Chaos nicht alles zerlegen
        if (random.nextFloat() < 0.35f) d = -d; if (s >= active) d = 0;
        const bool sync = random.nextFloat() < 0.75f;
        setParam (id + "Shape", (float) random.nextInt (milkshake::kNumShapes)); setParam (id + "Sync", sync ? 1.0f : 0.0f);
        setParam (id + "Rate", sync ? (float) random.nextInt (12) / 15.0f : 0.2f + 0.35f * random.nextFloat()); setParam (id + "Target", (float) t); setParam (id + "Depth", d); setParam (id + "On", 1);
    }
    dirty = true;
}

void GrazeProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr; queued = 0; held.fill (0); wasPlaying = false; expectedPpq = -1.0e9; drums.prepare (sr); modulator.prepare(); idleSeconds = 0;
}

void GrazeProcessor::push (Event e) { if (queued < (int) queue.size()) queue[(size_t) queued++] = e; }

void GrazeProcessor::allNotesOff (MidiBuffer& midi, int sample)
{
    for (int n = 0; n < 128; ++n) if (held[(size_t) n] > 0) { midi.addEvent (MidiMessage::noteOff (1, n), sample); held[(size_t) n] = 0; }
    queued = 0;
}

void GrazeProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    midi.clear(); audio.clear();
    const int numSamples = audio.getNumSamples();

    double bpm = 120, ppq = 0; bool isPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) bpm = jlimit (10.0, 999.0, *b);
            if (auto q = p->getPpqPosition()) { ppq = *q; isPlaying = p->getIsPlaying(); }
        }

    const auto dry = currentSettings(); const auto mods = modSettings (true);
    auto s = dry; graze::addOffsets (s, modulator.offsets);
    const double ppqPerSample = bpm / 60.0 / sampleRate, end = ppq + numSamples * ppqPerSample;

    if (! isPlaying)
    {
        if (wasPlaying) allNotesOff (midi, 0);
        for (idleSeconds += numSamples / sampleRate; idleSeconds > 0; idleSeconds -= 60.0 / bpm / graze::kTicksPerQuarter) modulator.run (0, false, bpm, mods);
        s = dry; graze::addOffsets (s, modulator.offsets);
        cowX = s.x; cowY = s.y; expectedPpq = -1.0e9;
    }
    else if (numSamples > 0)
    {
        if (! wasPlaying) modulator.prepare();
        if (std::abs (ppq - expectedPpq) > 0.02) phase = ppq * graze::wanderRate (s);   // Start, Sprung oder Loop
        // LOOP rechnet direkt aus der Songposition, sonst laeuft die Phase weiter, damit SPEED keinen Sprung macht
        auto phaseAt = [&] (double q) { return s.loop > 0 ? graze::loopPpq (s, q) * graze::wanderRate (s) : phase + (q - ppq) * graze::wanderRate (s); };

        // Alle 64tel in diesem Block bewegen die Modulation, jedes vierte ist ein Schritt
        for (auto tick = (int64) std::ceil (ppq * graze::kTicksPerQuarter - 1.0e-6); (double) tick / graze::kTicksPerQuarter < end - 1.0e-7; ++tick)
        {
            modulator.run (tick, true, bpm, mods); s = dry; graze::addOffsets (s, modulator.offsets);
            if (graze::wrap (tick, 4) != 0) continue;
            const auto g = (int64) std::floor ((double) tick / 4.0);
            const double base = (double) g * 0.25;
            const auto pos = graze::cowAt (s, phaseAt (base));
            for (int l = 0; l < graze::kLanes; ++l)
            {
                const auto h = graze::hitAt (s, pos, l, g);
                if (! h.on) continue;
                modulator.played (l, h.velocity);
                const int at = jmax (0, roundToInt ((base - ppq + h.delayPpq) / ppqPerSample + h.delaySeconds * sampleRate));
                const int note = roundToInt (notes[(size_t) l]->load());
                push ({ at, note, h.velocity, l });
                push ({ at + jmax (1, roundToInt (0.11 / ppqPerSample)), note, 0.0f, l });
            }
            playStep = g;
        }
        const double shown = phaseAt (end); phase += (end - ppq) * graze::wanderRate (s);
        const auto pos = graze::cowAt (s, shown); cowPhase = shown; cowPpq = end;
        cowX = pos.x; cowY = pos.y; expectedPpq = end;
    }
    for (size_t i = 0; i < graze::kOwnTargets; ++i) modOffsets[i] = modulator.offsets[i];
    wasPlaying = isPlaying; playing = isPlaying;

    // Faellige Ereignisse ausgeben, Rest fuer spaetere Bloecke behalten. Erst Note aus, dann Note an.
    std::array<Event, 256> due; int numDue = 0, keep = 0;
    for (int i = 0; i < queued; ++i)
    {
        auto e = queue[(size_t) i];
        if (e.samples < numSamples) due[(size_t) numDue++] = e;
        else { e.samples -= numSamples; queue[(size_t) keep++] = e; }
    }
    queued = keep;
    std::sort (due.begin(), due.begin() + numDue, [] (const Event& a, const Event& b)
               { return a.samples != b.samples ? a.samples < b.samples : (a.velocity <= 0) > (b.velocity <= 0); });

    int next = 0; const bool audible = sound->load() > 0.5f;
    auto fire = [&] (const Event& e)
    {
        auto& count = held[(size_t) e.note];
        if (e.velocity > 0)
        {
            if (count > 0) midi.addEvent (MidiMessage::noteOff (1, e.note), e.samples);   // gleiche Note neu anschlagen
            midi.addEvent (MidiMessage::noteOn (1, e.note, e.velocity), e.samples); ++count;
            flash[(size_t) e.lane] = e.velocity;
            if (audible) drums.trigger (e.lane, e.velocity);
        }
        else if (count > 0 && --count == 0) midi.addEvent (MidiMessage::noteOff (1, e.note), e.samples);
    };
    for (int n = 0; n < numSamples; ++n)
    {
        while (next < numDue && due[(size_t) next].samples <= n) fire (due[(size_t) next++]);
        const float v = drums.next();
        for (int c = 0; c < audio.getNumChannels(); ++c) audio.setSample (c, n, v);
    }
}

//==============================================================================
void GrazeProcessor::setParam (const String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        const float v = p->convertTo0to1 (value);
        if (! approximatelyEqual (p->getValue(), v)) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
    }
}

void GrazeProcessor::loadPreset (int index)
{
    presetIndex = (index % graze::kNumPresets + graze::kNumPresets) % graze::kNumPresets;
    const auto& q = graze::kPresets[presetIndex];
    for (int i = 0; i < 8; ++i) setParam (knobIds[i], q.knob[i]);
    setParam ("range", 0.4f); setParam ("speed", 0.6f); setParam ("loop", 0); setParam ("steps", q.steps); setParam ("human", q.human); setParam ("x", q.x); setParam ("y", q.y);
    setParam ("drunk", q.drunk ? 1.0f : 0.0f); setParam ("euclid", q.euclid ? 1.0f : 0.0f);
    for (auto& l : locks) l = 0;
    for (int i = 1; i < 6; ++i) setParam ("shift" + String (i), 0);
    for (int i = 0; i < q.nLocks; ++i) locks[(size_t) (q.lock[i][0] * 16 + q.lock[i][1])] = 1;
    clearMods(); for (int i = 1; i < 9; ++i) setParam ("mod" + String (i) + "On", 1);
    presetName = q.name; dirty = false;
}

void GrazeProcessor::randomise()
{
    static const StringArray first { "DIZZY", "HOLY", "SPACE", "FUNKY", "MUDDY", "WONKY", "COSMIC", "GRUMPY", "SECRET", "SPICY", "SLEEPY", "MOODY" },
                             second { "DAISY", "HOOF", "CLOVER", "UDDER", "HEIFER", "MEADOW", "CUD", "BARN DANCE", "HAYSTACK", "MILKMAN", "COWGIRL", "MOO" };
    auto in = [this] (float a, float b) { return a + random.nextFloat() * (b - a); };
    setParam ("x", random.nextFloat()); setParam ("y", random.nextFloat());
    setParam ("kick", in (0.5f, 0.75f)); setParam ("snare", in (0.4f, 0.7f)); setParam ("hats", in (0.35f, 0.85f)); setParam ("perc", in (0.2f, 0.75f)); setParam ("bell", in (0.05f, 0.7f));
    setParam ("chaos", random.nextFloat() < 0.5f ? 0.0f : in (0.05f, 0.35f)); setParam ("swing", in (0, 0.7f)); setParam ("roam", in (0, 0.8f)); setParam ("range", in (0.15f, 0.7f)); setParam ("speed", in (0.35f, 0.85f)); setParam ("human", in (0, 0.4f));
    for (auto& l : locks) l = 0;
    for (int i = 1; i < 6; ++i) setParam ("shift" + String (i), 0);
    presetName = first[random.nextInt (first.size())] + " " + second[random.nextInt (second.size())]; dirty = false;
}

void GrazeProcessor::cycleLock (int lane, int step)
{
    auto& l = locks[(size_t) (lane * 16 + step)]; l = (int8_t) ((l.load() + 1) % 3); dirty = true;
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

String GrazeProcessor::noteName (int lane) const { return MidiMessage::getMidiNoteName (roundToInt (notes[(size_t) lane]->load()), true, true, 3); }

File GrazeProcessor::writeMidiClip() const
{
    const auto s = currentSettings(); const auto mods = modSettings (true);
    const double bpm = [this] { if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) if (auto b = p->getBpm()) return *b; return 120.0; }();
    const int64 start = playing.load() ? (int64) std::floor (playStep.load() / 16.0) * 16 : 0;
    constexpr double tpq = 960;
    MidiMessageSequence seq;
    graze::Modulator shaker; shaker.prepare(); shaker.engine.prepare (graze::kOwnTargets, -1);
    for (int64 k = start * 4 - 64; k < start * 4; ++k) shaker.run (k, true, bpm, mods);   // Vorlauf
    for (int i = 0; i < clipBars * 16; ++i)
    {
        const auto g = start + i;
        auto t = s; t.fill = false; t.on = true;
        shaker.run (g * 4, true, bpm, mods); graze::addOffsets (t, shaker.offsets);
        const auto pos = graze::cowAt (t, graze::loopPpq (t, g * 0.25) * graze::wanderRate (t));
        for (int l = 0; l < 5; ++l)
        {
            const auto h = graze::hitAt (t, pos, l, g);
            if (! h.on) continue;
            shaker.played (l, h.velocity);
            const double at = (i * 0.25 + h.delayPpq + h.delaySeconds * bpm / 60.0) * tpq;
            const int note = roundToInt (notes[(size_t) l]->load());
            seq.addEvent (MidiMessage::noteOn (1, note, h.velocity).withTimeStamp (std::round (at)));
            seq.addEvent (MidiMessage::noteOff (1, note).withTimeStamp (std::round (at + 0.11 * tpq)));
        }
        for (int k = 1; k < 4; ++k) shaker.run (g * 4 + k, true, bpm, mods);
    }
    seq.addEvent (MidiMessage::endOfTrack().withTimeStamp (clipBars * 4 * tpq));
    seq.sort(); seq.updateMatchedPairs();
    MidiFile file; file.setTicksPerQuarterNote ((int) tpq); file.addTrack (seq);
    auto out = File::getSpecialLocation (File::tempDirectory).getChildFile ("GRAZE " + File::createLegalFileName (presetName) + ".mid");
    out.deleteFile();
    if (auto stream = out.createOutputStream()) { file.writeTo (*stream); return out; }
    return {};
}

//==============================================================================
void GrazeProcessor::getStateInformation (MemoryBlock& data)
{
    auto state = apvts.copyState();
    String l; for (auto& c : locks) l << (int) c.load();
    state.setProperty ("locks", l, nullptr); state.setProperty ("preset", presetIndex, nullptr); state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("dirty", dirty, nullptr); state.setProperty ("look", look, nullptr); state.setProperty ("modOpen", modOpen, nullptr); state.setProperty ("size", sizePercent, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, data);
}

void GrazeProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = ValueTree::fromXml (*xml);
    apvts.replaceState (state);
    const auto l = state["locks"].toString();
    for (int i = 0; i < 80; ++i) locks[(size_t) i] = (int8_t) (i < l.length() ? jlimit (0, 2, (int) (l[i] - '0')) : 0);
    presetIndex = jlimit (0, graze::kNumPresets - 1, (int) state.getProperty ("preset", 0));
    presetName = state.getProperty ("presetName", "GRAZE").toString(); dirty = state.getProperty ("dirty", false);
    look = jlimit (0, 3, (int) state.getProperty ("look", 1));
    modOpen = state.getProperty ("modOpen", false);
    sizePercent = jlimit (50, 150, (int) state.getProperty ("size", 90));
}

AudioProcessorEditor* GrazeProcessor::createEditor() { return new GrazeEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GrazeProcessor(); }
