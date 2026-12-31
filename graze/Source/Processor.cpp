#include "Processor.h"
#include "Editor.h"

using namespace juce;
const StringArray GrazeProcessor::knobIds { "kick", "snare", "ltom", "mtom", "htom", "rim", "clap", "hats", "ohat", "crash", "ride",
                                                   "swing", "steps", "range", "speed", "loop", "sway", "leap", "tipsy", "stoned", "spaced",
                                                   "level1", "level2", "level3", "level4", "level5", "level6", "level7", "level8", "level9", "level10", "level11" };

String GrazeProcessor::levelText (float v) { const float d = 20.0f * std::log10 (jmax (1.0e-4f, 2.0f * v)); return v < 0.004f ? String ("OFF") : std::abs (d) < 0.05f ? String ("0 DB") : (d > 0 ? "+" : "") + String (d, 1) + " DB"; }

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    const char* names[] = { "Kick", "Snare", "Low Tom", "Mid Tom", "High Tom", "Rim", "Clap", "Closed Hat", "Open Hat", "Crash", "Ride", "Chaos (old)", "Swing", "Drunk (old)", "Steps", "Human (old)" };
    const char* ids[] = { "kick", "snare", "ltom", "mtom", "htom", "rim", "clap", "hats", "ohat", "crash", "ride", "chaos", "swing", "roam", "steps", "human" };   // (old): ohne Regler, damit alte Projekte klingen wie vorher
    const auto percent = AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)); })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100.0f; });
    for (int i = 0; i < 16; ++i)
    {
        const ParameterID id { ids[i], 1 };
        if (i == 14) layout.add (std::make_unique<AudioParameterInt> (id, names[i], 5, 16, 16));
        else        layout.add (std::make_unique<AudioParameterFloat> (id, names[i], NormalisableRange<float> (0, 1), i < 11 ? 0.5f : i == 12 ? 0.1f : 0.0f, percent));
    }
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "x", 1 }, "Cow X", NormalisableRange<float> (0, 1), 0.0f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "y", 1 }, "Cow Y", NormalisableRange<float> (0, 1), 1.0f, percent));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "drunk", 1 }, "Wander", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "euclid", 1 }, "Euclid", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "fill", 1 }, "Fill", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "on", 1 }, "On", true));
    StringArray genres; for (auto* n : graze::kGenreNames) genres.add (n);
    const char* where[] = { "Top Left", "Top Right", "Bottom Left", "Bottom Right" }; const int corner[] = { 0, 7, 1, 6 };
    for (int i = 0; i < 4; ++i) layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "corner" + String (i + 1), 1 }, String ("Genre ") + where[i], genres, corner[i]));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "out", 1 }, "Output", StringArray { "Sound", "MIDI", "TR-8S" }, 0));
    for (int i = 0; i < graze::kLanes; ++i)
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { "note" + String (i + 1), 1 }, String (names[i]) + " Note", 0, 127, graze::kLaneNotes[i],
            AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return MidiMessage::getMidiNoteName (v, true, true, 3); })));
    for (int i = 0; i < graze::kLanes; ++i)
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { "lane" + String (i + 1), 1 }, String (names[i]) + " On", true));
    for (int i = 0; i < graze::kLanes; ++i)
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "kit" + String (i + 1), 1 }, String (names[i]) + " Kit", StringArray { "808", "909" }, 0));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "range", 2 }, "Range", NormalisableRange<float> (0, 1), 0.4f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "speed", 2 }, "Speed", NormalisableRange<float> (0, 1), 0.6f, percent));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "loop", 2 }, "Loop", StringArray { "Off", "1 Bar", "2 Bars", "4 Bars", "8 Bars", "16 Bars" }, 0));
    for (int i = 0; i < graze::kLanes; ++i)
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { "shift" + String (i + 1), 3 }, String (names[i]) + " Shift", -8, 8, 0));

    // MILKSHAKE
    StringArray shapes, targets; for (auto* n : milkshake::kShapeNames) shapes.add (n); for (auto* n : graze::kTargetNames) targets.add (n);
    const int shape[] = { 0, 6, 8, 5, 6, 0, 8, 9 }, target[] = { graze::kCowX, graze::kCowY, 1, 7, 5, graze::kStoned, 10, graze::kSwing };
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1), name = "Mod " + String (s + 1) + " ";
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "Shape", 1 }, name + "Shape", shapes, shape[s]));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Rate", 1 }, name + "Rate", NormalisableRange<float> (0, 1), milkshake::rateForBeats (1), percent));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "Depth", 1 }, name + "Depth", NormalisableRange<float> (-1, 1), 0.0f, percent));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "Target", 1 }, name + "Target", targets, target[s]));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id + "Sync", 1 }, name + "Sync", true));
        for (int t = 0; t < graze::kTargets; ++t)
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { GrazeProcessor::cellId (s, t), t <= graze::kCowY ? 1 : t == graze::kSway || t == graze::kLeap ? 7 : 6 }, name + "to " + targets[t], NormalisableRange<float> (-1, 1), 0.0f, percent));
    }
    for (int s = 0; s < 8; ++s) layout.add (std::make_unique<AudioParameterBool> (ParameterID { "mod" + String (s + 1) + "On", 2 }, "Mod " + String (s + 1) + " On", true));
    for (int i = 0; i < graze::kLanes; ++i)
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "level" + String (i + 1), 4 }, String (names[i]) + " Level", NormalisableRange<float> (0, 1), 0.5f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return GrazeProcessor::levelText (v); })
                .withValueFromStringFunction ([] (const String& t) { return t.containsIgnoreCase ("off") ? 0.0f : jlimit (0.0f, 1.0f, 0.5f * std::pow (10.0f, t.getFloatValue() / 20.0f)); })));
    for (int s = 0; s < 8; ++s) layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mod" + String (s + 1) + "Range", 6 }, "Mod " + String (s + 1) + " Range", StringArray { "100%", "200%", "300%", "400%" }, 0));
    const char* moods[] = { "tipsy", "Drunk", "stoned", "Stoned", "spaced", "Spaced Out" };
    for (int i = 0; i < 3; ++i) layout.add (std::make_unique<AudioParameterFloat> (ParameterID { moods[2 * i], 5 }, moods[2 * i + 1], NormalisableRange<float> (0, 1), 0.0f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "sway", 7 }, "Sway", NormalisableRange<float> (0, 1), 0.0f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "leap", 7 }, "Leap", NormalisableRange<float> (0, 1), 0.0f, percent));
    return layout;
}

GrazeProcessor::GrazeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GRAZE", makeLayout())
{
    auto raw = [this] (const String& id) { return apvts.getRawParameterValue (id); };
    x = raw ("x"); y = raw ("y"); chaos = raw ("chaos"); swing = raw ("swing"); roam = raw ("roam"); steps = raw ("steps"); human = raw ("human"); outMode = raw ("out");
    drunk = raw ("drunk"); euclid = raw ("euclid"); fill = raw ("fill"); on = raw ("on"); range = raw ("range"); speed = raw ("speed"); loop = raw ("loop"); tipsy = raw ("tipsy"); stoned = raw ("stoned"); spaced = raw ("spaced"); sway = raw ("sway"); leap = raw ("leap"); early.fill (std::numeric_limits<int64>::min());
    for (int i = 0; i < graze::kLanes; ++i)
    {
        const String n (i + 1); const auto k = (size_t) i;
        dens[k] = raw (knobIds[i]); notes[k] = raw ("note" + n); laneOn[k] = raw ("lane" + n); shifts[k] = raw ("shift" + n); kits[k] = raw ("kit" + n); levels[k] = raw ("level" + n);
    }
    for (int i = 0; i < 4; ++i) corners[(size_t) i] = raw ("corner" + String (i + 1));
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1); auto& m = modParams[(size_t) s];
        m.shape = raw (id + "Shape"); m.rate = raw (id + "Rate"); m.depth = raw (id + "Depth"); m.target = raw (id + "Target"); m.sync = raw (id + "Sync"); m.on = raw (id + "On"); m.span = raw (id + "Range");
        for (int t = 0; t < graze::kTargets; ++t) m.extra[t] = raw (cellId (s, t));
    }
    modulator.prepare();
    loadPreset (graze::kStartPreset);   // STEADY BARN
    auto lockText = [this] { String l; for (auto& c : locks) l << (int) c.load(); return l; };
    history.attach (*this, { "fill" }, [this, lockText] { return var (Array<var> { presetName, presetIndex, dirty, lockText(), hood.mode.load(), hood.noise.load() }); },
                    [this] (const var& v)
                    {
                        auto* a = v.getArray(); if (a == nullptr || a->size() != 6) return; presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[4]; hood.noise = (float) (*a)[5];
                        const auto l = (*a)[3].toString(); for (int i = 0; i < jmin (l.length(), graze::kLanes * 16); ++i) locks[(size_t) i] = (int8_t) jlimit (0, 2, (int) (l[i] - '0')); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
                    });
}

bool GrazeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() || l.getMainOutputChannelSet() == AudioChannelSet::mono();
}

graze::Settings GrazeProcessor::currentSettings() const
{
    graze::Settings s;
    for (size_t i = 0; i < graze::kLanes; ++i) { s.level[i] = levels[i]->load(); s.density[i] = dens[i]->load(); s.lane[i] = laneOn[i]->load() > 0.5f; s.shift[i] = jlimit (-8, 8, roundToInt (shifts[i]->load())); }
    for (size_t i = 0; i < 4; ++i) s.corner[i] = jlimit (0, graze::kGenres - 1, roundToInt (corners[i]->load()));
    s.chaos = chaos->load(); s.swing = swing->load(); s.roam = roam->load(); s.range = range->load(); s.speed = speed->load(); s.loop = jlimit (0, 5, roundToInt (loop->load()));
    s.steps = jlimit (5, 16, roundToInt (steps->load())); s.human = human->load(); s.tipsy = tipsy->load(); s.stoned = stoned->load(); s.spaced = spaced->load(); s.sway = sway->load(); s.leap = leap->load();
    s.x = x->load(); s.y = y->load();
    s.drunk = drunk->load() > 0.5f; s.euclid = euclid->load() > 0.5f; s.fill = fill->load() > 0.5f; s.on = on->load() > 0.5f;
    for (int l = 0; l < graze::kLanes; ++l) for (int t = 0; t < 16; ++t) s.lock[l][t] = locks[(size_t) (l * 16 + t)].load();
    return s;
}

String GrazeProcessor::cellId (int slot, int target)
{
    static const char* n[] = { "Kick", "Snare", "LowTom", "MidTom", "HighTom", "Rim", "Clap", "Hats", "OpenHat", "Crash", "Ride", "Chaos", "Swing", "CowX", "CowY", "Drunk", "Stoned", "SpacedOut", "Steps", "Range", "Speed" };
    static_assert (sizeof (n) / sizeof (n[0]) == graze::kLevels);
    const String id = "mod" + String (slot + 1) + "To"; const int mod = target - graze::kOwnTargets;
    return mod >= 0 ? id + "Mod" + String (mod % 8 + 1) + (mod < 8 ? "Rate" : "Depth") : target == graze::kSway ? id + "Sway" : target == graze::kLeap ? id + "Leap" : target >= graze::kLevels ? id + "Level" + String (target - graze::kLevels + 1) : id + n[target];
}

milkshake::Settings GrazeProcessor::modSettings (bool forAudio) const
{
    milkshake::Settings m;
    for (size_t s = 0; s < 8; ++s)
    {
        auto& p = modParams[s]; auto& q = m.slot[s];
        q.shape = jlimit (0, milkshake::kNumShapes - 1, roundToInt (p.shape->load())); q.rate = p.rate->load(); q.depth = p.depth->load(); q.sync = p.sync->load() > 0.5f; q.range = 1 + jlimit (0, 3, roundToInt (p.span->load()));
        q.target = jlimit (0, graze::kTargets - 1, roundToInt (p.target->load())); for (int t = 0; t < graze::kTargets; ++t) q.extra[t] = p.extra[t]->load();
        if (forAudio && p.on->load() < 0.5f) { q.depth = 0; for (auto& e : q.extra) e = 0; }
    }
    return m;
}

graze::Settings GrazeProcessor::liveSettings() const
{
    auto s = currentSettings(); float o[graze::kOwnTargets]; for (size_t i = 0; i < graze::kOwnTargets; ++i) o[i] = modOffsets[i].load();
    graze::addOffsets (s, o); s.barwise = graze::movesSteps (modSettings (true)); return s;
}

void GrazeProcessor::clearMods()
{
    for (int s = 0; s < 8; ++s) clearMod (s);
}

void GrazeProcessor::clearMod (int s)
{
    const String id = "mod" + String (s + 1); setParam (id + "Depth", 0); setParam (id + "Range", 0); if (modSettings().slot[s].target == graze::kChaos) setParam (id + "Target", (float) graze::kStoned); for (int t = 0; t < graze::kTargets; ++t) setParam (cellId (s, t), 0);
}

void GrazeProcessor::randomiseMods()
{
    clearMods(); std::vector<int> pool; for (int t = 0; t < graze::kOwnTargets; ++t) if (t != graze::kChaos && t != graze::kStepsMod && t != graze::kLevels) pool.push_back (t);   // Kick-Pegel und Laenge nur mit Absicht
    for (int i = (int) pool.size() - 1; i > 0; --i) std::swap (pool[(size_t) i], pool[(size_t) random.nextInt (i + 1)]);
    // meist gerade und Triolen, jeder vierte Wurf etwas Krummes
    static const double plain[] = { 32, 16, 8, 4, 3, 2, 1.5, 4.0 / 3, 1, 0.75, 2.0 / 3, 0.5 }, odd[] = { 12, 6, 5, 3.5, 2.5, 1.75, 1.25, 0.875 };
    const int active = 2 + random.nextInt (4);
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1); const int t = pool[(size_t) s]; float d = 0.2f + 0.55f * random.nextFloat();
        if (t == 0 || (t >= graze::kLevels && t < graze::kSway)) d *= 0.6f;                      // Kick soll tragen, Pegel nur sanft
        if (random.nextFloat() < 0.35f) d = -d; if (s >= active) d = 0;
        const bool sync = random.nextFloat() < 0.75f;
        setParam (id + "Shape", (float) random.nextInt (milkshake::kNumShapes)); setParam (id + "Sync", sync ? 1.0f : 0.0f);
        setParam (id + "Rate", sync ? milkshake::rateForBeats (random.nextInt (4) == 0 ? odd[random.nextInt (8)] : plain[random.nextInt (12)]) : 0.2f + 0.35f * random.nextFloat()); setParam (id + "Target", (float) t); setParam (id + "Depth", d); setParam (id + "On", 1);
    }
    dirty = true;
}

void GrazeProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr; queued = 0; held.fill (0); wasPlaying = false; expectedPpq = -1.0e9; for (int l = 0; l < graze::kLanes; ++l) drums.setLevel (l, levelOf (l));
    drums.prepare (sr); hoodSound.prepare (sr); lowCut.prepare (sr); gainNow = hood.mode.load() == 2 ? 1.3f : 1.0f; stepper.restart(); modulator.prepare(); idleSeconds = 0;
}

void GrazeProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
    static constexpr double damp = 1.4142136; float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? jmin (1.0f, mix + fade) : jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c) if (x[c] != nullptr) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
    }
}

void GrazeProcessor::barnGain (float* l, float* r, int n, float to)   // BARN FIND nimmt den Drums Hoehen weg und wird leiser, das hier gleicht es aus
{
    if (gainNow == to && to == 1.0f) return; const float k = 1.0f - std::exp (-1.0f / (0.03f * (float) getSampleRate()));
    for (int i = 0; i < n; ++i) { gainNow += (to - gainNow) * k; l[i] *= gainNow; if (r) r[i] *= gainNow; } if (std::abs (gainNow - to) < 1.0e-5f) gainNow = to;
}

void GrazeProcessor::push (Event e) { if (queued < (int) queue.size()) queue[(size_t) queued++] = e; }

void GrazeProcessor::allNotesOff (MidiBuffer& midi, int sample)
{
    for (int n = 0; n < 128; ++n) if (held[(size_t) n] > 0) { midi.addEvent (MidiMessage::noteOff (heldChannel[(size_t) n], n), sample); held[(size_t) n] = 0; }
    queued = 0;
}

void GrazeProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    midi.clear(); audio.clear();
    const int numSamples = audio.getNumSamples();

    double bpm = 120, ppq = 0, loopStart = 0, loopEnd = 0; bool isPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) bpm = jlimit (10.0, 999.0, *b);
            if (auto q = p->getPpqPosition()) { ppq = *q; isPlaying = p->getIsPlaying(); }
            if (p->getIsLooping()) if (auto q = p->getLoopPoints()) { loopStart = q->ppqStart; loopEnd = q->ppqEnd; }
        }

    const bool tr8s = output() == Tr8s; const int channel = tr8s ? 10 : 1;   // TR-8S: Kanal und Noten ab Werk
    const auto dry = currentSettings(); const auto mods = modSettings (true);
    const bool barwise = graze::movesSteps (mods); auto now = [&] { auto q = dry; graze::addOffsets (q, modulator.offsets); q.barwise = barwise; return q; };
    auto s = now();
    const double ppqPerSample = bpm / 60.0 / sampleRate, end = ppq + numSamples * ppqPerSample;

    if (! isPlaying)
    {
        if (wasPlaying) allNotesOff (midi, 0);
        for (idleSeconds += numSamples / sampleRate; idleSeconds > 0; idleSeconds -= 60.0 / bpm / graze::kTicksPerQuarter) modulator.run (0, false, bpm, mods);
        s = now();
        cowX = s.x; cowY = s.y; beatX = s.x; beatY = s.y; away = false; expectedPpq = -1.0e9;
    }
    else if (numSamples > 0)
    {
        if (! wasPlaying) { modulator.prepare(); early.fill (std::numeric_limits<int64>::min()); }
        if (std::abs (ppq - expectedPpq) > 0.02) { phase = ppq * graze::wanderRate (s); stepper.restart(); }   // Start, Sprung oder Loop
        double phasePpq = ppq;   // phase gilt hier. Wandert mit jedem 64tel weiter, damit SPEED moduliert werden kann
        // LOOP rechnet direkt aus der Songposition, sonst laeuft die Phase weiter, damit SPEED keinen Sprung macht
        auto phaseAt = [&] (double q) { return s.loop > 0 ? graze::loopPpq (s, q) * graze::wanderRate (s) : phase + (q - phasePpq) * graze::wanderRate (s); };

        auto play = [&] (const graze::Hit& h, int l, double base, bool ahead)
        {
            // zu frueh geht nur, wenn der Schlag schon einen Schritt vorher feststand, sonst kommt er genau aufs Raster
            const double off0 = graze::offGrid (h, bpm); const int at = jmax (0, roundToInt ((base - ppq + (ahead ? off0 : jmax (0.0, off0))) / ppqPerSample)), off = jmax (1, roundToInt (0.11 / ppqPerSample)), note = tr8s ? graze::kLaneNotes[l] : roundToInt (notes[(size_t) l]->load());
            const float gain = 2 * s.level[l]; push ({ at, note, h.velocity, l, channel, gain }); push ({ at + off, note, 0.0f, l, channel, gain });
            if (h.again) { const int q = at + roundToInt (0.125 / ppqPerSample); push ({ q, note, h.velocity * 0.5f, l, channel, gain }); push ({ q + off, note, 0.0f, l, channel, gain }); }
        };
        // Alle 64tel in diesem Block bewegen die Modulation, jedes vierte ist ein Schritt
        for (auto tick = (int64) std::ceil (ppq * graze::kTicksPerQuarter - 1.0e-6); (double) tick / graze::kTicksPerQuarter < end - 1.0e-7; ++tick)
        {
            const double here = (double) tick / graze::kTicksPerQuarter; phase += (here - phasePpq) * graze::wanderRate (s); phasePpq = here;
            modulator.run (tick, true, bpm, mods); s = now();
            if (graze::wrap (tick, 4) != 0) continue;
            const auto g = (int64) std::floor ((double) tick / 4.0);
            const double base = (double) g * 0.25;
            stepper.step (s, graze::cowAt (s, phaseAt (base)), g); const auto pos = stepper.held; beatX = pos.x; beatY = pos.y; away = stepper.away;
            for (int l = 0; l < graze::kLanes; ++l)
            {
                const auto h = graze::hitAt (s, stepper.pad, pos, l, g);
                if (! h.on) continue;
                modulator.played (l, h.velocity); if (early[(size_t) l] != g) play (h, l, base, false);
            }
            if (s.tipsy > 0)   // DRUNK ist manchmal zu frueh: solche Schlaege des naechsten Schritts jetzt schon einplanen
            {
                const bool turns = loopEnd > loopStart && base < loopEnd - 1.0e-6 && base + 0.25 >= loopEnd - 1.0e-6;   // danach geht es am Loop-Anfang weiter
                const int64 n = turns ? (int64) std::llround (loopStart * 4) : g + 1; auto ahead = stepper; if (turns) ahead.restart(); ahead.step (s, graze::cowAt (s, phaseAt ((double) n * 0.25)), n);
                for (int l = 0; l < graze::kLanes; ++l)
                    if (const auto h = graze::hitAt (s, ahead.pad, ahead.held, l, n); h.on && graze::offGrid (h, bpm) < 0) { play (h, l, base + 0.25, true); early[(size_t) l] = n; }
            }
            playStep = g;
        }
        const double shown = phaseAt (end); phase += (end - phasePpq) * graze::wanderRate (s);
        const auto pos = graze::cowAt (s, shown); cowPhase = shown; cowPpq = end;
        cowX = pos.x; cowY = pos.y; expectedPpq = end;
    }
    for (size_t i = 0; i < graze::kOwnTargets; ++i) modOffsets[i] = modulator.offsets[i];
    wasPlaying = isPlaying; playing = isPlaying;

    // Faellige Ereignisse ausgeben, Rest fuer spaetere Bloecke behalten. Erst Note aus, dann Note an.
    std::array<Event, 512> due; int numDue = 0, keep = 0;
    for (int i = 0; i < queued; ++i)
    {
        auto e = queue[(size_t) i];
        if (e.samples < numSamples) due[(size_t) numDue++] = e;
        else { e.samples -= numSamples; queue[(size_t) keep++] = e; }
    }
    queued = keep;
    std::sort (due.begin(), due.begin() + numDue, [] (const Event& a, const Event& b)
               { return a.samples != b.samples ? a.samples < b.samples : (a.velocity <= 0) > (b.velocity <= 0); });

    for (int l = 0; l < graze::kLanes; ++l) drums.setLevel (l, 2 * s.level[l]);
    int next = 0; const bool audible = output() == Sound; float loud = 0;
    auto fire = [&] (const Event& e)
    {
        auto& count = held[(size_t) e.note];
        if (e.velocity > 0)
        {
            const float gain = e.gain; const bool sounds = gain > 0.008f; if (! audible) loud = jmax (loud, jmin (1.0f, e.velocity * gain));   // LEVEL ganz links: auch keine MIDI-Note
            if (sounds && count > 0) midi.addEvent (MidiMessage::noteOff (heldChannel[(size_t) e.note], e.note), e.samples);   // gleiche Note neu anschlagen
            if (sounds) { midi.addEvent (MidiMessage::noteOn (e.channel, e.note, jlimit (1.0f / 127.0f, 1.0f, e.velocity * gain)), e.samples); ++count; heldChannel[(size_t) e.note] = e.channel; }
            flash[(size_t) e.lane] = e.velocity;
            if (audible) drums.trigger (e.lane, e.velocity, kit909 (e.lane));
        }
        else if (count > 0 && --count == 0) midi.addEvent (MidiMessage::noteOff (heldChannel[(size_t) e.note], e.note), e.samples);
    };
    const int channels = audio.getNumChannels(); auto* left = channels > 0 ? audio.getWritePointer (0) : nullptr; auto* right = channels > 1 ? audio.getWritePointer (1) : nullptr;
    for (int from = 0; from < numSamples; from += 64)   // Stuecke fuer die Platine unter der Plakette
    {
        const int n = jmin (64, numSamples - from); hoodSound.begin (s.on ? hood.mode.load (std::memory_order_relaxed) : 0, s.on ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n);
        for (int l = 0; l < graze::kLanes; ++l) drums.setBend (l, hoodSound.active() ? std::exp2 (hoodSound.cents (l) / 1200.0f) : 1.0f);   // ANALOG und BARN FIND verstimmen jede Trommel fuer sich, der Anschlag bleibt puenktlich
        for (int i = from; i < from + n; ++i)
        {
            while (next < numDue && due[(size_t) next].samples <= i) fire (due[(size_t) next++]);
            const float v = drums.next(); if (audible) loud = jmax (loud, std::abs (v)); if (left) left[i] = v; if (right) right[i] = v;
        }
        if (left) { hoodSound.finish (left + from, right ? right + from : nullptr, n); barnGain (left + from, right ? right + from : nullptr, n, s.on && hood.mode.load (std::memory_order_relaxed) == 2 ? 1.3f : 1.0f); lowCut.run (left + from, right ? right + from : nullptr, n, hoodSound.active()); }
    }
    while (next < numDue) fire (due[(size_t) next++]);
    if (loud > peak.load()) peak = loud;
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
    for (int i = 0; i < 4; ++i) setParam ("corner" + String (i + 1), (float) q.corner[i]);
    for (int i = 0; i < graze::kLanes; ++i) { const String n (i + 1); setParam (knobIds[i], q.density[i]); setParam ("shift" + n, 0); setParam ("kit" + n, q.kit909 ? 1.0f : 0.0f); }
    setParam ("swing", q.swing); setParam ("tipsy", q.tipsy); setParam ("stoned", q.stoned); setParam ("spaced", q.spaced); setParam ("sway", q.tipsy); setParam ("leap", q.spaced); for (auto* old : { "chaos", "roam", "human" }) setParam (old, 0); setParam ("steps", q.steps); setParam ("x", q.x); setParam ("y", q.y);
    setParam ("range", 0.4f); setParam ("speed", 0.6f); setParam ("loop", 0); setParam ("drunk", q.wander ? 1.0f : 0.0f); setParam ("euclid", q.euclid ? 1.0f : 0.0f);
    for (auto& l : locks) l = 0;
    clearMods(); for (int i = 1; i < 9; ++i) setParam ("mod" + String (i) + "On", 1);
    presetName = q.name; dirty = false;
}

void GrazeProcessor::randomise()
{
    static const StringArray first { "DIZZY", "HOLY", "SPACE", "FUNKY", "MUDDY", "WONKY", "COSMIC", "GRUMPY", "SECRET", "SPICY", "SLEEPY", "MOODY" },
                             second { "DAISY", "HOOF", "CLOVER", "UDDER", "HEIFER", "MEADOW", "CUD", "BARN DANCE", "HAYSTACK", "MILKMAN", "COWGIRL", "MOO" };
    auto in = [this] (float a, float b) { return a + random.nextFloat() * (b - a); };
    setParam ("x", random.nextFloat()); setParam ("y", random.nextFloat());
    const float low[graze::kLanes] = { 0.42f, 0.4f, 0.1f, 0.1f, 0.1f, 0.2f, 0.35f, 0.35f, 0.35f, 0.4f, 0.2f }, high[graze::kLanes] = { 0.6f, 0.6f, 0.62f, 0.62f, 0.62f, 0.68f, 0.58f, 0.75f, 0.62f, 0.6f, 0.7f };
    for (int i = 0; i < graze::kLanes; ++i) setParam (knobIds[i], in (low[i], high[i]));
    int g[graze::kGenres]; for (int i = 0; i < graze::kGenres; ++i) g[i] = i; for (int i = graze::kGenres - 1; i > 0; --i) std::swap (g[i], g[random.nextInt (i + 1)]);
    for (int i = 0; i < 4; ++i) setParam ("corner" + String (i + 1), (float) g[i]);
    setParam ("swing", in (0, 0.7f)); setParam ("range", in (0.15f, 0.7f)); setParam ("speed", in (0.35f, 0.85f)); for (auto* old : { "chaos", "roam", "human" }) setParam (old, 0);
    const char* moods[] = { "tipsy", "stoned", "spaced" }; const int mood = random.nextInt (5); for (int i = 0; i < 3; ++i) setParam (moods[i], i == mood ? in (0.15f, 0.55f) : 0.0f);   // oft nuechtern, sonst eine Laune
    setParam ("sway", random.nextInt (3) == 0 ? in (0.15f, 0.7f) : 0.0f); setParam ("leap", random.nextInt (4) == 0 ? in (0.2f, 0.7f) : 0.0f);
    for (auto& l : locks) l = 0;
    for (int i = 0; i < graze::kLanes; ++i) setParam ("shift" + String (i + 1), 0);
    presetName = first[random.nextInt (first.size())] + " " + second[random.nextInt (second.size())]; dirty = false;
}

void GrazeProcessor::cycleLock (int lane, int step)
{
    auto& l = locks[(size_t) (lane * 16 + step)]; l = (int8_t) ((l.load() + 1) % 3); dirty = true; history.poke();
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

String GrazeProcessor::noteName (int lane) const { return MidiMessage::getMidiNoteName (roundToInt (notes[(size_t) lane]->load()), true, true, 3); }

File GrazeProcessor::writeMidiClip() const
{
    const auto s = currentSettings(); const auto mods = modSettings (true);
    const double bpm = [this] { if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) if (auto b = p->getBpm()) return *b; return 120.0; }();
    const bool barwise = graze::movesSteps (mods); double phase = 0; const int64 start = playing.load() ? (int64) std::floor (playStep.load() / 16.0) * 16 : 0;
    constexpr double tpq = 960;
    MidiMessageSequence seq;
    graze::Stepper walk; graze::Modulator shaker; shaker.prepare(); shaker.engine.prepare (graze::kOwnTargets, -1);
    for (int64 k = start * 4 - 64; k < start * 4; ++k) shaker.run (k, true, bpm, mods);   // Vorlauf
    for (int i = 0; i < clipBars * 16; ++i)
    {
        const auto g = start + i;
        auto t = s; t.fill = false; t.on = true;
        shaker.run (g * 4, true, bpm, mods); graze::addOffsets (t, shaker.offsets); t.barwise = barwise; if (i == 0) phase = g * 0.25 * graze::wanderRate (t);
        walk.step (t, graze::cowAt (t, t.loop > 0 ? graze::loopPpq (t, g * 0.25) * graze::wanderRate (t) : phase), g); phase += 0.25 * graze::wanderRate (t); const auto pos = walk.held;
        for (int l = 0; l < graze::kLanes; ++l)
        {
            const auto h = graze::hitAt (t, walk.pad, pos, l, g);
            if (! h.on) continue;
            shaker.played (l, h.velocity);
            const double at = jmax (0.0, i * 0.25 + graze::offGrid (h, bpm)) * tpq;
            const int note = output() == Tr8s ? graze::kLaneNotes[l] : roundToInt (notes[(size_t) l]->load());
            const float gain = 2 * t.level[l]; if (gain < 0.008f) continue;
            seq.addEvent (MidiMessage::noteOn (1, note, jlimit (1.0f / 127.0f, 1.0f, h.velocity * gain)).withTimeStamp (std::round (at)));
            seq.addEvent (MidiMessage::noteOff (1, note).withTimeStamp (std::round (at + 0.11 * tpq)));
            if (h.again) { const double q = at + 0.125 * tpq; seq.addEvent (MidiMessage::noteOn (1, note, jlimit (1.0f / 127.0f, 1.0f, h.velocity * 0.5f * gain)).withTimeStamp (std::round (q))); seq.addEvent (MidiMessage::noteOff (1, note).withTimeStamp (std::round (q + 0.11 * tpq))); }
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
    state.setProperty ("locks", l, nullptr); state.setProperty ("v", 4, nullptr); state.setProperty ("modOpen", modOpen, nullptr); state.setProperty ("preset", presetIndex, nullptr); state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("dirty", dirty, nullptr); state.setProperty ("look", look, nullptr); state.setProperty ("size", sizePercent, nullptr); if (cows >= 0) state.setProperty ("cows", cows, nullptr); else state.removeProperty ("cows", nullptr); hood.save (state);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, data);
}

// GRAZE 1.x hatte fuenf Spuren und feste Genres: uebernehmen, was es noch gibt, der Rest startet neu
static void upgrade (ValueTree& state)
{
    for (int i = state.getNumChildren(); --i >= 0;)
    {
        auto c = state.getChild (i); const auto id = c["id"].toString();
        if (id == "perc") c.setProperty ("id", "rim", nullptr); else if (id == "bell") c.setProperty ("id", "ride", nullptr);
        else if (id.startsWith ("lane") || id.startsWith ("note") || id.startsWith ("shift") || id.startsWith ("mod")) state.removeChild (i, nullptr);
    }
}

// Bis 2.3 hatte MILK-SHAKE 16 Notenwerte und NEXT RATE / NEXT DEPTH. Jetzt sind es 30, und jeder Modulator erreicht jeden
static void upgradeMods (ValueTree& state)
{
    auto node = [&] (const String& id) { return state.getChildWithProperty ("id", id); };
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1); const int next = (s + 1) % 8; auto rate = node (id + "Rate"), sync = node (id + "Sync"), target = node (id + "Target");
        if (rate.isValid() && (! sync.isValid() || (float) sync["value"] > 0.5f)) rate.setProperty ("value", milkshake::rateFromV1 ((float) rate["value"]), nullptr);
        if (auto depth = node (id + "Depth"); target.isValid() && roundToInt ((float) target["value"]) == graze::kChaos && (! depth.isValid() || std::abs ((float) depth["value"]) < 0.004f)) target.setProperty ("value", (float) graze::kStoned, nullptr);   // unbenutzt: CHAOS nicht mehr zeigen
        if (target.isValid()) if (const int t = roundToInt ((float) target["value"]); t == 15 || t == 16) target.setProperty ("value", (float) (graze::kOwnTargets - 2 + next + (t == 16 ? 8 : 0)), nullptr);
        for (int k = 0; k < 2; ++k)
            if (auto old = node (id + (k ? "ToNextDepth" : "ToNextRate")); old.isValid())
            {
                ValueTree fresh (old.getType()); fresh.setProperty ("id", GrazeProcessor::cellId (s, graze::kOwnTargets + next + 8 * k), nullptr); fresh.setProperty ("value", old["value"], nullptr); state.removeChild (old, nullptr); state.appendChild (fresh, nullptr);
            }
    }
}

// Bis 3.0 haben DRUNK und SPACED OUT auch den Weg der Kuh bewegt. Jetzt machen das SWAY und LEAP: gleiche Werte, gleiche Modulatoren
static void splitWalk (ValueTree& state)
{
    auto node = [&] (const String& id) { return state.getChildWithProperty ("id", id); };
    auto value = [&] (const String& id, float otherwise) { auto c = node (id); return c.isValid() ? (float) c["value"] : otherwise; };
    auto put = [&] (const String& id, float v) { auto c = node (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); state.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    put ("sway", value ("tipsy", 0)); put ("leap", value ("spaced", 0));
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1); auto target = node (id + "Target"); const int t = target.isValid() ? roundToInt ((float) target["value"]) : -1; const float depth = value (id + "Depth", 0);
        for (int k = 0; k < 2; ++k)
        {
            const int from = k ? graze::kSpaced : graze::kTipsy; const float moved = value (GrazeProcessor::cellId (s, from), 0) + (t == from ? depth : 0.0f);
            if (std::abs (moved) > 0) put (GrazeProcessor::cellId (s, k ? graze::kLeap : graze::kSway), jlimit (-1.0f, 1.0f, moved));
        }
        if (t >= graze::kSway) target.setProperty ("value", t + 2, nullptr);   // RATE und DEPTH der Modulatoren sind zwei Plaetze weiter
    }
}

void GrazeProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = ValueTree::fromXml (*xml);
    const bool old = (int) state.getProperty ("v", 1) < 2;
    if (old) upgrade (state);   // Projekt aus GRAZE 1.x
    else if ((int) state.getProperty ("v", 1) < 3) upgradeMods (state);
    if ((int) state.getProperty ("v", 1) < 4) splitWalk (state);
    apvts.replaceState (state);
    const auto l = old ? String() : state["locks"].toString();
    for (int i = 0; i < graze::kLanes * 16; ++i) locks[(size_t) i] = (int8_t) (i < l.length() ? jlimit (0, 2, (int) (l[i] - '0')) : 0);
    presetName = state.getProperty ("presetName", "GRAZE").toString();
    presetIndex = 0; for (int i = 0; i < graze::kNumPresets; ++i) if (presetName == graze::kPresets[i].name) presetIndex = i;   // ueber den Namen, Nummern aendern sich. Fehlt er: vorn anfangen
    dirty = state.getProperty ("dirty", false);
    look = jlimit (0, 3, (int) state.getProperty ("look", 1));
    modOpen = state.getProperty ("modOpen", false);
    cows = state.hasProperty ("cows") && (int) state["cows"] >= 0 ? jlimit (0, 1, (int) state["cows"]) : -1;   // nie geoeffnet: letzte Wahl nehmen
    hood.load (state); history.reset();
    sizePercent = jlimit (50, 150, (int) state.getProperty ("size", 90));
}

AudioProcessorEditor* GrazeProcessor::createEditor() { return new GrazeEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GrazeProcessor(); }
