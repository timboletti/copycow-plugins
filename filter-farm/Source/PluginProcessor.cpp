#include "PluginProcessor.h"
#include "UI/PluginEditor.h"

const char* const FilterFarmProcessor::ids[kCount] = {
    "run", "reset", "sync", "freeRate", "division", "feel", "swing", "length", "direction", "restart", "transition", "glide",
    "rest", "release", "skipMuted", "morph", "character", "cutoffOffset", "resOffset", "driveOffset",
    "envSens",
    "input", "output", "mix", "safety", "bypass", "hq", "stepLength" };

static int lookFromNumber (int n) { return n >= 1 && n <= 3 ? n - 1 : 0; }     // stored as 1, 2, 3; more may follow

/** Remembers the look for new instances. */
static juce::PropertiesFile::Options settingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "FILTER-FARM"; o.filenameSuffix = "settings"; o.folderName = "COPYCOW"; o.osxLibrarySubFolder = "Application Support";
    return o;
}

FilterFarmProcessor::FilterFarmProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout()),
      presets (*this)
{
    for (int i = 0; i < kCount; ++i)
    {
        raw[(size_t) i] = apvts.getRawParameterValue (ids[i]);
        jassert (raw[(size_t) i] != nullptr);
    }
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto get = [&] (const char* what) { return apvts.getRawParameterValue (modId (m, what)); };
        auto& q = rawMod[(size_t) m];
        q.shape = get ("Shape"); q.rate = get ("Rate"); q.depth = get ("Depth"); q.target = get ("Target"); q.sync = get ("Sync"); q.on = get ("On");
        for (int t = 0; t < fs::kNumTargets; ++t) q.cell[(size_t) t] = apvts.getRawParameterValue (cellId (m, t));
    }
    look = lookFromNumber (juce::PropertiesFile (settingsOptions()).getIntValue ("look", 1));
    milk = juce::PropertiesFile (settingsOptions()).getBoolValue ("milk", true);
    // Start patterns. They come without drive: a new instance should not colour the sound until you ask for it.
    const auto start = [] (fs::CharacterStyle style) { auto p = fs::generateCharacter (style, 1); for (auto& step : p) step.drive = 0.0f; return p; };
    patterns.set (0, start (fs::CharacterStyle::Groove));
    patterns.set (1, start (fs::CharacterStyle::Liquid));
    apvts.addParameterListener (ids[pHq], this);
    history.attach (*this, { "reset" }, [this] { return outsideParameters(); }, [this] (const juce::var& v) { bringBack (v); });
}

FilterFarmProcessor::~FilterFarmProcessor()
{
    apvts.removeParameterListener (ids[pHq], this);
    cancelPendingUpdate();
}

juce::AudioProcessorValueTreeState::ParameterLayout FilterFarmProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    const auto id = [] (Id i) { return ParameterID { ids[i], 1 }; };

    const auto toggle = [&] (Id i, const String& name, bool def) { l.add (std::make_unique<AudioParameterBool> (id (i), name, def)); };
    const auto choice = [&] (Id i, const String& name, const StringArray& c, int def) { l.add (std::make_unique<AudioParameterChoice> (id (i), name, c, def)); };
    const auto number = [&] (Id i, const String& name, NormalisableRange<float> r, float def, const String& unit, int decimals)
    {
        l.add (std::make_unique<AudioParameterFloat> (id (i), name, r, def, AudioParameterFloatAttributes()
            .withLabel (unit)
            .withStringFromValueFunction ([decimals] (float v, int) { return String (v, decimals); })
            .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); })));
    };
    const auto skewed = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };
    const auto percent = [&] (Id i, const String& name, float lo, float def) { number (i, name, { lo, 100.0f }, def, "%", 0); };

    toggle (pRun, "Run", true);
    toggle (pReset, "Reset", false);
    choice (pSync, "Clock", { "Host Sync", "Free" }, 0);
    number (pFreeRate, "Free Rate", skewed (0.1f, 40.0f, 5.0f), 4.0f, "Hz", 2);
    choice (pDivision, "Old Division", { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" }, 4);
    choice (pFeel, "Old Feel", { "Straight", "Triplet", "Dotted" }, 0);
    number (pSwing, "Swing", { 50.0f, 75.0f }, 50.0f, "%", 0);
    l.add (std::make_unique<AudioParameterInt> (id (pLength), "Length", 1, 16, 16));
    choice (pDirection, "Direction", { "Forward", "Reverse", "Ping Pong", "Random", "Drunk" }, 0);
    choice (pRestart, "Start From", { "Song Position", "Step 1 On Play" }, 0);
    choice (pTransition, "Transition", { "Instant", "Smooth", "Glide" }, 1);
    percent (pGlide, "Glide Time", 0.0f, 50.0f);
    choice (pRest, "Off Steps", { "Dry", "Silence", "Hold" }, 0);
    number (pRelease, "Gate Release", skewed (1.0f, 500.0f, 40.0f), 15.0f, "ms", 0);
    toggle (pSkip, "Skip Muted Steps", false);
    percent (pMorph, "Morph", 0.0f, 0.0f);
    choice (pCharacter, "Filter Character", { "Clean", "Warm", "Acid", "Grit" }, 1);
    number (pCutOff, "Cutoff Offset", { -60.0f, 60.0f }, 0.0f, "st", 1);
    percent (pResOff, "Resonance Offset", -100.0f, 0.0f);
    percent (pDrvOff, "Drive Offset", -100.0f, 0.0f);

    number (pFollowSens, "Follow Sensitivity", { -12.0f, 36.0f }, 6.0f, "dB", 1);     // keeps the ID of version 1.0

    number (pInput, "Input", { -24.0f, 24.0f }, 0.0f, "dB", 1);
    number (pOutput, "Output", { -24.0f, 24.0f }, 0.0f, "dB", 1);
    percent (pMix, "Mix", 0.0f, 100.0f);
    toggle (pSafety, "Safety", true);
    l.add (std::make_unique<AudioParameterBool> (id (pBypass), "Bypass", false));

    // MILKSHAKE: eight modulators, always listed after the original parameters
    const auto def = fs::defaultModulation();
    StringArray shapes, targets;
    for (auto* n : milkshake::kShapeNames) shapes.add (n);
    for (auto* n : fs::kTargetNames) targets.add (n);
    const auto amount = AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)); })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() * 0.01f; });
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto& d = def.slot[m];
        const auto pid = [m] (const char* w) { return ParameterID { modId (m, w), 1 }; };
        const String nm = "Mod " + String (m + 1) + " ";
        l.add (std::make_unique<AudioParameterChoice> (pid ("Shape"), nm + "Shape", shapes, d.shape));
        l.add (std::make_unique<AudioParameterFloat> (pid ("Rate"), nm + "Rate", NormalisableRange<float> (0.0f, 1.0f), d.rate, AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (milkshake::kNoteNames[milkshake::noteIndex (v)]) + " / " + String (milkshake::rateHz (v), 2) + " Hz"; })));
        l.add (std::make_unique<AudioParameterFloat> (pid ("Depth"), nm + "Depth", NormalisableRange<float> (-1.0f, 1.0f), 0.0f, amount));
        l.add (std::make_unique<AudioParameterChoice> (pid ("Target"), nm + "Target", targets, d.target));
        l.add (std::make_unique<AudioParameterBool> (pid ("Sync"), nm + "Sync", true));
        for (int t = 0; t < fs::kNumOldTargets; ++t)
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { cellId (m, t), 1 }, nm + "> " + fs::kTargetNames[t], NormalisableRange<float> (-1.0f, 1.0f), 0.0f, amount));
    }
    // New in 1.6: last in the list and with a higher version hint, so existing automation stays where it is.
    for (int m = 0; m < milkshake::kMods; ++m)
        l.add (std::make_unique<AudioParameterBool> (ParameterID { modId (m, "On"), 2 }, "Mod " + String (m + 1) + " On", true));
    // New in 1.9: sound quality. Not for automation, because it changes the latency.
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids[pHq], 3 }, "HQ", false, AudioParameterBoolAttributes().withAutomatable (false)));
    // New in 1.12: more targets, and every modulator reaches every other one.
    for (int m = 0; m < milkshake::kMods; ++m)
        for (int t = fs::kNumOldTargets; t < fs::kNumTargets; ++t)
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { cellId (m, t), 4 }, "Mod " + String (m + 1) + " > " + fs::kTargetNames[t], NormalisableRange<float> (-1.0f, 1.0f), 0.0f, amount));
    // New in 1.14: one list of 31 step lengths instead of DIVISION and FEEL. Those two stay for automation in older projects.
    StringArray lengths; for (auto* n : fs::kStepNames) lengths.add (n);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids[pStep], 5 }, "Step Length", lengths, fs::kDefaultStepNote));
    return l;
}

fs::EngineParams FilterFarmProcessor::snapshot() const noexcept
{
    const auto v = [this] (Id i) { return raw[(size_t) i]->load (std::memory_order_relaxed); };
    const auto n = [&] (Id i) { return juce::roundToInt (v (i)); };
    const auto on = [&] (Id i) { return v (i) > 0.5f; };
    const auto pc = [&] (Id i) { return v (i) * 0.01f; };
    const auto db = [&] (Id i) { return juce::Decibels::decibelsToGain (v (i)); };

    fs::EngineParams p;
    p.run = on (pRun);  p.freeRunning = n (pSync) == 1;  p.restartOnPlay = n (pRestart) == 1;
    p.skipMuted = on (pSkip);
    p.freeRateHz = v (pFreeRate);
    p.seq.swing = pc (pSwing);
    p.seq.length = n (pLength);
    p.seq.direction = (fs::Direction) n (pDirection);
    p.seq.seed = (uint64_t) seed.load (std::memory_order_relaxed);
    p.transition = (fs::Transition) n (pTransition);
    p.glide = pc (pGlide);
    p.rest = (fs::RestMode) n (pRest);
    p.releaseMs = v (pRelease);
    p.morph = pc (pMorph);
    p.character = n (pCharacter);
    p.cutoffOffsetSt = v (pCutOff); p.resonanceOffset = pc (pResOff); p.driveOffset = pc (pDrvOff);
    p.followGain = db (pFollowSens);
    p.inputGain = db (pInput); p.outputGain = db (pOutput); p.mix = pc (pMix);
    p.safety = on (pSafety); p.bypass = on (pBypass); p.hq = on (pHq);
    p.inputDb = v (pInput); p.outputDb = v (pOutput);
    p.mod = modulation();
    fs::silence (p.mod, modsOn());
    p.auditionStep = selectedStep.load (std::memory_order_relaxed);
    return p;
}

milkshake::Settings FilterFarmProcessor::modulation() const noexcept
{
    milkshake::Settings s;
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto& q = rawMod[(size_t) m];
        auto& d = s.slot[m];
        d.shape  = juce::jlimit (0, (int) milkshake::kNumShapes - 1, juce::roundToInt (q.shape->load (std::memory_order_relaxed)));
        d.target = juce::jlimit (0, fs::kNumTargets - 1, juce::roundToInt (q.target->load (std::memory_order_relaxed)));
        d.rate   = q.rate->load (std::memory_order_relaxed);
        d.depth  = q.depth->load (std::memory_order_relaxed);
        d.sync   = q.sync->load (std::memory_order_relaxed) > 0.5f;
        for (int t = 0; t < fs::kNumTargets; ++t) d.extra[t] = q.cell[(size_t) t]->load (std::memory_order_relaxed);
    }
    return s;
}

double FilterFarmProcessor::stepBeats() noexcept
{
    const auto n = [this] (Id i) { return juce::roundToInt (raw[(size_t) i]->load (std::memory_order_relaxed)); };
    const int step = juce::jlimit (0, fs::kNumStepNotes - 1, n (pStep)), division = n (pDivision), feel = n (pFeel);
    if (stepCounts.exchange (false) || step != lastStep) oldAutomation = false;
    else if (division != lastDivision || feel != lastFeel) oldAutomation = true;
    lastStep = step; lastDivision = division; lastFeel = feel;
    return oldAutomation ? fs::oldStepBeats (division, feel) : fs::kStepBeats[step];
}

std::array<bool, milkshake::kMods> FilterFarmProcessor::modsOn() const noexcept
{
    std::array<bool, milkshake::kMods> on {};
    for (size_t m = 0; m < on.size(); ++m) on[m] = rawMod[m].on->load (std::memory_order_relaxed) > 0.5f;
    return on;
}

static void putParameter (juce::AudioProcessorValueTreeState& state, const juce::String& id, float value)
{
    auto* q = state.getParameter (id);
    const float n = q->convertTo0to1 (value);
    if (std::abs (n - q->getValue()) > 1.0e-6f) { q->beginChangeGesture(); q->setValueNotifyingHost (n); q->endChangeGesture(); }
}

void FilterFarmProcessor::setModOn (int m, bool on) { putParameter (apvts, modId (m, "On"), on ? 1.0f : 0.0f); }

void FilterFarmProcessor::clickModOn (int m)
{
    if (fs::isActive (modulation().slot[m])) { setModOn (m, ! modsOn()[(size_t) m]); return; }
    putParameter (apvts, modId (m, "Depth"), 0.4f);
    setModOn (m, true);
}

void FilterFarmProcessor::assignTarget (int m, int t, bool add)
{
    const auto s = modulation().slot[m];
    if (! add || ! fs::isActive (s))
    {
        putParameter (apvts, cellId (m, t), 0.0f);           // the main target must not count twice
        putParameter (apvts, modId (m, "Target"), (float) t);
        if (std::abs (s.depth) < 0.004f) putParameter (apvts, modId (m, "Depth"), 0.4f);
    }
    else if (std::abs (milkshake::amount (s, t)) < 0.004f)
        putParameter (apvts, t == s.target ? modId (m, "Depth") : cellId (m, t), 0.4f);
    setModOn (m, true);
}

void FilterFarmProcessor::releaseTarget (int m, int t)
{
    if (t == modulation().slot[m].target) putParameter (apvts, modId (m, "Depth"), 0.0f);
    putParameter (apvts, cellId (m, t), 0.0f);
}

void FilterFarmProcessor::clearMod (int m)
{
    putParameter (apvts, modId (m, "Depth"), 0.0f);
    for (int t = 0; t < fs::kNumTargets; ++t) putParameter (apvts, cellId (m, t), 0.0f);
}

void FilterFarmProcessor::setModulation (const milkshake::Settings& s)
{
    const auto put = [this] (const juce::String& id, float value) { putParameter (apvts, id, value); };
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto& d = s.slot[m];
        put (modId (m, "Shape"), (float) d.shape);
        put (modId (m, "Sync"), d.sync ? 1.0f : 0.0f);
        put (modId (m, "Rate"), d.rate);
        put (modId (m, "Target"), (float) d.target);
        put (modId (m, "Depth"), d.depth);
        for (int t = 0; t < fs::kNumTargets; ++t) put (cellId (m, t), d.extra[t]);
    }
}

void FilterFarmProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const bool hq = raw[pHq]->load() > 0.5f;
    engine.prepare (sampleRate, samplesPerBlock, hq);
    hoodSound.prepare (sampleRate); lowCut.prepare (sampleRate);
    setLatencySamples (engine.latencySamples (hq));
}

bool FilterFarmProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono && out == mono) || (in == stereo && out == stereo) || (in == mono && out == stereo);
}

void FilterFarmProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)         { run (b, false); }
void FilterFarmProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, true); }

void FilterFarmProcessor::run (juce::AudioBuffer<float>& buffer, bool forceBypass)
{
    juce::ScopedNoDenormals noDenormals;
    const int ins = getMainBusNumInputChannels(), outs = getMainBusNumOutputChannels(), n = buffer.getNumSamples();

    auto p = snapshot();
    p.bypass = p.bypass || forceBypass;
    p.seq.stepBeats = stepBeats();

    const bool resetNow = raw[pReset]->load (std::memory_order_relaxed) > 0.5f;   // automatable: acts on the rising edge
    if (resetNow && ! lastResetParam) engine.requestReset();
    lastResetParam = resetNow;

    fs::Transport t;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
        {
            if (const auto bpm = pos->getBpm()) t.bpm = *bpm;
            if (const auto ppq = pos->getPpqPosition()) { t.available = true; t.ppq = *ppq; }
            t.playing = pos->getIsPlaying();
            if (const auto loop = pos->getLoopPoints())
            {
                t.looping = pos->getIsLooping();
                t.loopStart = loop->ppqStart;
                t.loopEnd = loop->ppqEnd;
            }
        }
    if (wrapperType == wrapperType_Standalone) t.available = false;               // the standalone app has no transport

    // Peaks for the level display. Only reads the signal.
    const auto keep = [] (std::atomic<float>& a, float v) { if (std::isfinite (v)) a.store (std::max (a.load (std::memory_order_relaxed), v), std::memory_order_relaxed); };
    float peak = 0; for (int ch = 0; ch < std::min (ins, outs); ++ch) peak = std::max (peak, buffer.getMagnitude (ch, 0, n));
    keep (meterIn, peak * juce::Decibels::decibelsToGain (raw[pInput]->load (std::memory_order_relaxed)));
    engine.process (buffer, std::min (ins, outs), p, t, patterns);
    if (ins == 1 && outs == 2 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    useBoard (buffer, std::min (outs, buffer.getNumChannels()), ! p.bypass);
    peak = 0; for (int ch = 0; ch < std::min (outs, buffer.getNumChannels()); ++ch) peak = std::max (peak, buffer.getMagnitude (ch, 0, n));
    keep (meterOut, peak);
    for (int ch = outs; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
}

/** The board under the plaque: the very last thing. With CLEAN and NOISE at 0 it leaves the signal alone, bit for bit. */
void FilterFarmProcessor::useBoard (juce::AudioBuffer<float>& buffer, int channels, bool on)
{
    if (channels < 1) return;
    for (int at = 0; at < buffer.getNumSamples(); at += 64)
    {
        const int n = std::min (64, buffer.getNumSamples() - at);
        float *l = buffer.getWritePointer (0, at), *r = channels > 1 ? buffer.getWritePointer (1, at) : nullptr;
        hoodSound.begin (on ? hood.mode.load (std::memory_order_relaxed) : 0, on ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n);
        hoodSound.wobble (l, r, n);
        hoodSound.finish (l, r, n);
        lowCut.run (l, r, n, hoodSound.active());
    }
}

void FilterFarmProcessor::LowCut::prepare (double sr) { *this = {}; g = std::tan (juce::MathConstants<double>::pi * 25.0 / sr); fade = (float) (1.0 / (0.03 * sr)); }
void FilterFarmProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }
    static constexpr double damp = 1.4142136;
    float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? juce::jmin (1.0f, mix + fade) : juce::jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c)
        {
            if (x[c] == nullptr) continue;
            double* z = s[c];
            const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1];
            z[0] = g * hp + b; z[1] = g * b + lo;
            x[c][j] += ((float) hp - x[c][j]) * mix;
        }
    }
}

//==============================================================================
std::unique_ptr<juce::XmlElement> FilterFarmProcessor::toXml (bool asPreset) const
{
    auto xml = std::make_unique<juce::XmlElement> ("FILTERFARM");
    xml->setAttribute ("version", 4);

    auto* params = xml->createNewChildElement ("PARAMS");
    for (int i = 0; i < kCount; ++i)
        if (i != pReset && ! (asPreset && (i == pBypass || i == pHq)))        // presets leave the quality as it is
            params->setAttribute (ids[i], (double) raw[(size_t) i]->load());

    // Shapes and targets are stored by name, so files stay readable if a list ever changes.
    auto* shake = xml->createNewChildElement ("MILKSHAKE");
    const auto mods = modulation();
    const auto on = modsOn();
    for (size_t m = 0; m < on.size(); ++m)
    {
        const auto& d = mods.slot[m];
        auto* e = shake->createNewChildElement ("MOD");
        e->setAttribute ("on", on[m] ? 1 : 0);
        e->setAttribute ("shape", milkshake::kShapeNames[d.shape]);
        e->setAttribute ("target", fs::kTargetNames[d.target]);
        e->setAttribute ("sync", d.sync ? 1 : 0);
        e->setAttribute ("rate", (double) d.rate);
        e->setAttribute ("depth", (double) d.depth);
        for (int t = 0; t < fs::kNumTargets; ++t)
            if (std::abs (d.extra[t]) > 1.0e-6f) e->setAttribute (juce::String ("to") + fs::kTargetIds[t], (double) d.extra[t]);
    }

    for (int pat = 0; pat < 2; ++pat)
    {
        auto* e = xml->createNewChildElement ("PATTERN");
        e->setAttribute ("id", pat == 0 ? "A" : "B");
        for (int i = 0; i < fs::kNumSteps; ++i)
        {
            const auto s = patterns.get (pat, i);
            auto* st = e->createNewChildElement ("STEP");
            st->setAttribute ("on", s.enabled ? 1 : 0);
            st->setAttribute ("cutoff", (double) s.cutoff);
            st->setAttribute ("reso", (double) s.resonance);
            st->setAttribute ("drive", (double) s.drive);
            st->setAttribute ("type", s.type);
            st->setAttribute ("prob", (double) s.probability);
            st->setAttribute ("gate", (double) s.gate);
        }
    }

    auto* ed = xml->createNewChildElement ("EDITOR");
    ed->setAttribute ("seed", seed.load());
    if (! asPreset)
    {
        ed->setAttribute ("pattern", editPattern.load());
        ed->setAttribute ("step", selectedStep.load());
        ed->setAttribute ("seedLocked", seedLocked.load() ? 1 : 0);
        ed->setAttribute ("style", randomStyle.load());
        ed->setAttribute ("randomAmount", (double) randomAmount.load());
        ed->setAttribute ("preset", presets.currentName());
        ed->setAttribute ("modOpen", modOpen.load() ? 1 : 0);
        ed->setAttribute ("look", look.load() + 1);
        ed->setAttribute ("milk", milk.load() ? 1 : 0);
        ed->setAttribute ("uiScale", (double) uiScale.load());
        ed->setAttribute ("hoodMode", hood.mode.load());
        ed->setAttribute ("hoodNoise", (double) hood.noise.load());
    }
    return xml;
}

bool FilterFarmProcessor::fromXml (const juce::XmlElement& xml, bool asPreset)
{
    if (! xml.hasTagName ("FILTERFARM")) return false;

    if (const auto* params = xml.getChildByName ("PARAMS"))
        for (int i = 0; i < kCount; ++i)
        {
            if (i == pReset || (asPreset && (i == pBypass || i == pHq || i == pDivision || i == pFeel))) continue;
            auto* p = apvts.getParameter (ids[i]);
            float fallback = p->convertFrom0to1 (p->getDefaultValue());
            if (i == pStep && ! params->hasAttribute (ids[i]))                       // before 1.14: DIVISION times FEEL
                fallback = (float) fs::stepNoteFor (fs::oldStepBeats (juce::roundToInt (params->getDoubleAttribute (ids[pDivision], 4)), juce::roundToInt (params->getDoubleAttribute (ids[pFeel], 0))));
            const auto value = (float) params->getDoubleAttribute (ids[i], fallback);
            const float norm = p->convertTo0to1 (std::isfinite (value) ? value : fallback);
            if (std::abs (norm - p->getValue()) <= 1.0e-6f) continue;
            if (asPreset) p->beginChangeGesture();                                   // a preset is a step for UNDO, a project is not
            p->setValueNotifyingHost (norm);
            if (asPreset) p->endChangeGesture();
        }
    stepCounts = true;

    // Files from before MILKSHAKE have no such section and load with all modulation off.
    auto mods = fs::defaultModulation();
    std::array<bool, milkshake::kMods> on; on.fill (true);       // missing before 1.6: on
    if (const auto* shake = xml.getChildByName ("MILKSHAKE"))
    {
        int m = 0;
        for (const auto* e : shake->getChildWithTagNameIterator ("MOD"))
        {
            if (m >= milkshake::kMods) break;
            on[(size_t) m] = e->getIntAttribute ("on", 1) != 0;
            auto& d = mods.slot[m++]; const int next = m % milkshake::kMods;
            const auto unit = [e] (const juce::String& n, float def, float lo) { const auto v = (float) e->getDoubleAttribute (n, def); return std::isfinite (v) ? juce::jlimit (lo, 1.0f, v) : def; };
            for (int i = 0; i < milkshake::kNumShapes; ++i) if (e->getStringAttribute ("shape") == milkshake::kShapeNames[i]) d.shape = i;
            for (int t = 0; t < fs::kNumTargets; ++t)
            {
                if (e->getStringAttribute ("target") == fs::kTargetNames[t]) d.target = t;
                d.extra[t] = unit (juce::String ("to") + fs::kTargetIds[t], 0.0f, -1.0f);
            }
            // Up to 1.11 a modulator only reached the next one
            if (e->getStringAttribute ("target") == "NEXT RATE")  d.target = fs::rateOf (next);
            if (e->getStringAttribute ("target") == "NEXT DEPTH") d.target = fs::depthOf (next);
            if (e->hasAttribute ("toNextRate"))  d.extra[fs::rateOf (next)]  = unit ("toNextRate", 0.0f, -1.0f);
            if (e->hasAttribute ("toNextDepth")) d.extra[fs::depthOf (next)] = unit ("toNextDepth", 0.0f, -1.0f);
            d.sync  = e->getIntAttribute ("sync", 1) != 0;
            d.rate  = unit ("rate", d.rate, 0.0f);
            if (d.sync && e->hasAttribute ("rate") && xml.getIntAttribute ("version", 1) < 3) d.rate = milkshake::rateFromV1 (d.rate);      // 16 note values became 30
            d.depth = unit ("depth", 0.0f, -1.0f);
        }
    }
    if (const auto* params = xml.getChildByName ("PARAMS")) fs::importOldModulation (*params, mods);
    setModulation (mods);
    for (int m = 0; m < milkshake::kMods; ++m) setModOn (m, on[(size_t) m]);

    for (const auto* e : xml.getChildWithTagNameIterator ("PATTERN"))
    {
        const int pat = e->getStringAttribute ("id") == "B" ? 1 : 0;
        int i = 0;
        for (const auto* st : e->getChildWithTagNameIterator ("STEP"))
        {
            if (i >= fs::kNumSteps) break;
            const fs::Step d;
            fs::Step s;
            s.enabled     = st->getIntAttribute ("on", 1) != 0;
            s.cutoff      = (float) st->getDoubleAttribute ("cutoff", d.cutoff);
            s.resonance   = (float) st->getDoubleAttribute ("reso", d.resonance);
            s.drive       = (float) st->getDoubleAttribute ("drive", d.drive);
            s.type        = st->getIntAttribute ("type", d.type);
            s.probability = (float) st->getDoubleAttribute ("prob", d.probability);
            s.gate        = (float) st->getDoubleAttribute ("gate", d.gate);
            patterns.set (pat, i++, s);
        }
    }

    if (const auto* ed = xml.getChildByName ("EDITOR"))
    {
        seed = juce::jlimit (1, 99999, ed->getIntAttribute ("seed", 1));
        if (! asPreset)
        {
            editPattern    = juce::jlimit (0, 1, ed->getIntAttribute ("pattern"));
            selectedStep   = juce::jlimit (0, 15, ed->getIntAttribute ("step"));
            seedLocked     = ed->getIntAttribute ("seedLocked") != 0;
            randomStyle    = juce::jlimit (0, fs::kNumStyles - 1, ed->getIntAttribute ("style"));
            randomAmount   = fs::clamp01 ((float) ed->getDoubleAttribute ("randomAmount", 1.0));
            presets.setCurrentName (ed->getStringAttribute ("preset"));
            modOpen = ed->getIntAttribute ("modOpen") != 0;
            // Unknown or missing: metal. 1.4 stored "housing" instead.
            look = ed->hasAttribute ("look") ? lookFromNumber (ed->getIntAttribute ("look")) : ed->getStringAttribute ("housing") == "wood" ? 1 : 0;
            milk = ed->getIntAttribute ("milk", 1) != 0;                                   // projects from before 1.11 show the bottles
            const auto size = (float) ed->getDoubleAttribute ("uiScale");
            uiScale = std::isfinite (size) && size > 0.0f ? juce::jlimit (0.5f, 2.0f, size) : 0.0f;
            hood.mode = juce::jlimit (0, 2, ed->getIntAttribute ("hoodMode"));             // projects from before 1.14: CLEAN
            const auto hiss = (float) ed->getDoubleAttribute ("hoodNoise");
            hood.noise = std::isfinite (hiss) ? juce::jlimit (0.0f, 1.0f, hiss) : 0.0f;
        }
    }
    return true;
}

void FilterFarmProcessor::getStateInformation (juce::MemoryBlock& dest) { copyXmlToBinary (*toXml (false), dest); }

void FilterFarmProcessor::setStateInformation (const void* data, int size)
{
    if (const auto xml = getXmlFromBinary (data, size)) fromXml (*xml, false);
    if (juce::MessageManager::existsAndIsCurrentThread()) history.reset();
    else { loadedElsewhere = true; triggerAsyncUpdate(); }
}

//==============================================================================
void FilterFarmProcessor::setLook (int l)
{
    look = l;
    juce::PropertiesFile f (settingsOptions());
    f.setValue ("look", l + 1);
    f.saveIfNeeded();
}

void FilterFarmProcessor::setMilk (bool b)
{
    milk = b;
    juce::PropertiesFile f (settingsOptions());
    f.setValue ("milk", b);
    f.saveIfNeeded();
    patternChanged();
}

void FilterFarmProcessor::patternChanged()
{
    history.poke();
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

juce::var FilterFarmProcessor::outsideParameters() const
{
    juce::MemoryOutputStream o;
    for (int pat = 0; pat < 2; ++pat)
        for (int i = 0; i < fs::kNumSteps; ++i)
        {
            const auto s = patterns.get (pat, i);
            o.writeBool (s.enabled); o.writeByte ((char) s.type);
            for (float v : { s.cutoff, s.resonance, s.drive, s.probability, s.gate }) o.writeFloat (v);
        }
    return juce::Array<juce::var> { juce::Base64::toBase64 (o.getData(), o.getDataSize()), presets.currentName(), seed.load(), seedLocked.load(), randomStyle.load(), (double) randomAmount.load(),
                                    hood.mode.load(), (double) hood.noise.load() };
}

void FilterFarmProcessor::bringBack (const juce::var& v)
{
    juce::MemoryOutputStream raw64;
    if (! v.isArray() || v.size() < 8 || ! juce::Base64::convertFromBase64 (raw64, v[0].toString())) return;
    juce::MemoryInputStream in (raw64.getData(), raw64.getDataSize(), false);
    for (int pat = 0; pat < 2; ++pat)
        for (int i = 0; i < fs::kNumSteps; ++i)
        {
            fs::Step s;
            s.enabled = in.readBool(); s.type = in.readByte();
            for (auto* f : { &s.cutoff, &s.resonance, &s.drive, &s.probability, &s.gate }) *f = in.readFloat();
            patterns.set (pat, i, s);
        }
    presets.setCurrentName (v[1].toString());
    seed = (int) v[2]; seedLocked = (bool) v[3]; randomStyle = (int) v[4]; randomAmount = (float) (double) v[5];
    hood.mode = (int) v[6]; hood.noise = (float) (double) v[7];
}

juce::String FilterFarmProcessor::turn (bool forward)
{
    const auto what = forward ? history.redo() : history.undo();
    if (what.isNotEmpty()) updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    return what == "SETTING" ? juce::String ("PATTERN") : what;
}

void FilterFarmProcessor::nextSeed()
{
    if (! seedLocked) seed = 1 + juce::Random::getSystemRandom().nextInt (99999);
}

void FilterFarmProcessor::randomizePattern()
{
    nextSeed();
    const auto s = (uint64_t) seed.load();
    patterns.set (editPattern, fs::grow (patterns.get (editPattern), randomStyle, randomAmount, s));
    presets.setCurrentName (juce::String (fs::funkyName (randomStyle, s)));
    patternChanged();
}

juce::AudioProcessorEditor* FilterFarmProcessor::createEditor() { return new FilterFarmEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FilterFarmProcessor(); }
