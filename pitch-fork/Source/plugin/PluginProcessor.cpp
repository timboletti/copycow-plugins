#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;
using namespace pitchfork;

static int validLook (int n) { return n >= 1 && n <= PitchForkProcessor::numLooks ? n : 1; }
static File fieldsFile() { return userPresetFolder().getParentDirectory().getChildFile ("PITCHFORK Felder.txt"); }
static int validFields (int n) { return n >= 0 && n <= 2 ? n : 1; }
static File lookFile() { return userPresetFolder().getParentDirectory().getChildFile ("PITCHFORK Gehaeuse.txt"); }

PitchForkProcessor::PitchForkProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PITCHFORK", createLayout()), reader (state)
{
    const auto last = lookFile().loadFileAsString().trim(); look = last == "wood" ? 2 : validLook (last.getIntValue()); // "wood" schrieb 1.4.0
    if (const auto f = fieldsFile().loadFileAsString().trim(); f.isNotEmpty()) fields = validFields (f.getIntValue());
    storeCurve (curveFromString (factoryPresets()[0].curve));
    startTimerHz (20);
}
PitchForkProcessor::~PitchForkProcessor() { stopTimer(); }

CoreParams PitchForkProcessor::currentParams() const { return reader.read (beatsPerBar.load (std::memory_order_relaxed)); }

void PitchForkProcessor::prepareToPlay (double sr, int)
{
    core.prepare (sr, currentParams()); hoodSound.prepare (sr); rumble.prepare (sr);
    { const ScopedLock sl (curveLock); core.curveQueue.write (curve); }
    prepared = true;
    setLatencySamples (core.currentLatency());
}

void PitchForkProcessor::reset() { if (prepared) { core.reset(); hoodSound.prepare (getSampleRate()); rumble.prepare (getSampleRate()); } }   // gleich gross, holt keinen Speicher

bool PitchForkProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return (out == AudioChannelSet::stereo() && (in == out || in == AudioChannelSet::mono())) || (out == AudioChannelSet::mono() && in == out);
}

void PitchForkProcessor::timerCallback()
{
    // Latenzwechsel meldet der Nachrichten-Thread, nie der Audio-Thread
    if (prepared && core.currentLatency() != getLatencySamples()) setLatencySamples (core.currentLatency());
}

void PitchForkProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    if (n == 0 || outs == 0 || ! prepared) return;
    if (ins == 1 && outs > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    Transport t;
    t.ppq = freePpq; t.bpm = lastBpm;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            if (const auto b = pos->getBpm(); b && *b > 0) { t.bpm = lastBpm = *b; hostBpm.store (*b, std::memory_order_relaxed); }
            if (const auto s = pos->getTimeSignature(); s && s->numerator > 0 && s->denominator > 0) beatsPerBar.store (4.0 * s->numerator / s->denominator, std::memory_order_relaxed);
            if (const auto q = pos->getPpqPosition(); q && pos->getIsPlaying()) { t.playing = true; t.ppq = *q; }
        }
    auto peak = [&buffer, n] (std::atomic<float>& a, int chans) { float v = a.load (std::memory_order_relaxed); for (int c = 0; c < chans; ++c) v = jmax (v, buffer.getMagnitude (c, 0, n)); a.store (v, std::memory_order_relaxed); };
    peak (meterIn, jmin (2, outs));
    const auto params = currentParams(); core.process (buffer.getArrayOfWritePointers(), jmin (2, outs), n, params, t);
    // Platine: ganz am Ende und auf alles, weil das Plugin selbst die Tonhoehe bewegt. ON aus schaltet auch sie aus
    const int board = params.bypass ? 0 : hood.mode.load (std::memory_order_relaxed); const float hiss = params.bypass ? 0.0f : hood.noise.load (std::memory_order_relaxed);
    for (int pos = 0; pos < n; pos += 64)
    {
        const int m = jmin (64, n - pos); float* l = buffer.getWritePointer (0, pos); float* r = outs > 1 ? buffer.getWritePointer (1, pos) : nullptr;
        hoodSound.begin (board, hiss, m); hoodSound.wobble (l, r, m); hoodSound.finish (l, r, m); rumble.run (l, r, m, hoodSound.active());
    }
    peak (meterOut, jmin (2, outs));
    freePpq = t.ppq + n * t.bpm / 60.0 / getSampleRate();
}

AudioProcessorParameter* PitchForkProcessor::getBypassParameter() const { return state.getParameter (id::bypass); }
AudioProcessorEditor* PitchForkProcessor::createEditor() { return new PitchForkEditor (*this); }

//==============================================================================
Curve PitchForkProcessor::getCurve() const { const ScopedLock sl (curveLock); return curve; }

void PitchForkProcessor::storeCurve (Curve c)
{
    c.sanitise();
    const ScopedLock sl (curveLock);
    curve = c;
    core.curveQueue.write (curve);
}

void PitchForkProcessor::setCurve (Curve c, bool withUndo)
{
    if (withUndo) pushUndo();
    storeCurve (c);
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    sendChangeMessage();
}
void PitchForkProcessor::pushUndo() { undoStack.push_back (getCurve()); if (undoStack.size() > 100) undoStack.erase (undoStack.begin()); redoStack.clear(); }
void PitchForkProcessor::undo() { if (undoStack.empty()) return; redoStack.push_back (getCurve()); auto c = undoStack.back(); undoStack.pop_back(); setCurve (c, false); }
void PitchForkProcessor::redo() { if (redoStack.empty()) return; undoStack.push_back (getCurve()); auto c = redoStack.back(); redoStack.pop_back(); setCurve (c, false); }

void PitchForkProcessor::randomiseCurve()
{
    auto value = [this] (const char* pid) { return state.getRawParameterValue (pid)->load(); };
    if (value (id::seedLock) < .5f) setParam (id::seed, (float) (1 + Random::getSystemRandom().nextInt (9999)));
    setCurve (randomise (getCurve(), (uint32_t) roundToInt (value (id::seed)), value (id::randomAmount) * .01f, value (id::range)), true);
}

//==============================================================================
void PitchForkProcessor::chooseFields (int n) { fields = validFields (n); if (fieldsFile().getParentDirectory().createDirectory()) fieldsFile().replaceWithText (String (fields)); }
void PitchForkProcessor::chooseLook (int n) { look = validLook (n); if (lookFile().getParentDirectory().createDirectory()) lookFile().replaceWithText (String (look)); }

//==============================================================================
void PitchForkProcessor::clearShake()
{
    for (int m = 0; m < milkshake::kMods; ++m) clearMod (m);
}
void PitchForkProcessor::clearMod (int modulator)
{
    const int m = modulator + 1; setParam (id::mod (m, "Depth"), 0); setParam (id::mod (m, "Range"), 0); for (int t = 0; t < kAllTargets; ++t) setParam (id::modTo (m, t), 0);
}

bool PitchForkProcessor::mapTarget (int modulator, int target, bool add)
{
    milkshake::Settings all; readShake (all); const auto& s = all.slot[modulator]; const int m = modulator + 1;
    if (std::abs (milkshake::amount (s, target)) >= .004f) { if (s.target == target) setParam (id::mod (m, "Depth"), 0); setParam (id::modTo (m, target), 0); return false; }
    bool silent = true; for (int t = 0; t < kAllTargets; ++t) silent = silent && std::abs (milkshake::amount (s, t)) < .004f;
    if (add && ! silent)
    {
        setParam (s.target == target ? id::mod (m, "Depth") : id::modTo (m, target), .4f);
    }
    else
    {
        if (s.target != target) { setParam (id::modTo (m, target), 0); setParam (id::mod (m, "Target"), (float) target); } // sonst zaehlt das neue Hauptziel doppelt
        if (std::abs (s.depth) < .004f) setParam (id::mod (m, "Depth"), .4f);                                             // damit man sofort etwas hoert
    }
    setParam (id::mod (m, "On"), 1); return true;
}

void PitchForkProcessor::randomiseShake()
{
    using namespace milkshake;
    clearShake();
    auto& r = juce::Random::getSystemRandom();
    // Level und Rate bleiben aus dem Topf
    std::vector<int> pool { tPitch, tDepth, tSmooth, tMutate, tDrift, tPhase, tSpread, tFormant, tDrive, tMix, tHumanize, tSteps, tOffset, tLfoDepth, tDrunk, tStoned, tSpaced, tModRate + r.nextInt (kMods) };
    for (size_t i = pool.size(); --i > 0;) std::swap (pool[i], pool[(size_t) r.nextInt ((int) i + 1)]);
    const int active = 2 + r.nextInt (4);
    for (int i = 0; i < kMods; ++i)
    {
        int shape = r.nextInt (kNumShapes); const int target = pool[(size_t) i]; const bool sync = r.nextFloat() < .75f;
        if (target == tPitch && ! isStepped (shape) && r.nextFloat() < .7f) shape = milkshake::Random;
        float depth = .2f + .55f * r.nextFloat();
        if (target == tPitch && ! isStepped (shape)) depth *= .08f; // gleitende Tonhoehe nur ganz schwach
        if (target == tMix || target == tDrive) depth *= .6f;
        // Regler am Anschlag koennen nur in eine Richtung
        const float at = PitchForkCore::normalised ((ModTarget) jmin (target, kOwnTargets - 1), currentParams());
        if (target < kOwnTargets && target != tPitch && (at > .95f || at < .05f)) { if (at > .95f && isUnipolar (shape)) depth = -depth; }
        else if (r.nextFloat() < .35f) depth = -depth;
        const int m = i + 1; setParam (id::mod (m, "On"), 1);
        setParam (id::mod (m, "Shape"), (float) shape); setParam (id::mod (m, "Sync"), sync ? 1.0f : 0.0f);
        setParam (id::mod (m, "Rate"), sync ? rateForBeats (kNoteBeatsV1[2 + r.nextInt (12)]) : .25f + .45f * r.nextFloat());
        setParam (id::mod (m, "Target"), (float) target); setParam (id::mod (m, "Depth"), i < active ? depth : 0.0f);
    }
}

//==============================================================================
void PitchForkProcessor::setParam (const String& pid, float plain)
{
    if (auto* p = state.getParameter (pid))
        if (const float v = p->convertTo0to1 (plain); std::abs (v - p->getValue()) > 1.0e-7f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
}

void PitchForkProcessor::loadFactoryPreset (int index)
{
    if (! isPositiveAndBelow (index, (int) factoryPresets().size())) return;
    const auto& f = factoryPresets()[(size_t) index];
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p); r != nullptr && isPresetParameter (r->paramID))
        {
            float v = r->convertFrom0to1 (r->getDefaultValue());
            for (auto& [pid, value] : f.values) if (r->paramID == pid) v = value;
            setParam (r->paramID, v);
        }
    { const ScopedLock sl (curveLock); presetName = f.name; }
    setCurve (curveFromString (f.curve), true);
}

Array<File> PitchForkProcessor::userPresets()
{
    auto a = userPresetFolder().findChildFiles (File::findFiles, false, String ("*") + presetExtension);
    a.sort();
    return a;
}

bool PitchForkProcessor::saveUserPreset (const String& name)
{
    const auto legal = File::createLegalFileName (name.trim());
    if (legal.isEmpty() || ! userPresetFolder().createDirectory()) return false;
    XmlElement x ("PITCHFORK_PRESET");
    x.setAttribute ("version", 4);
    x.setAttribute ("curve", curveToString (getCurve()));
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p); r != nullptr && isPresetParameter (r->paramID))
        { auto* e = x.createNewChildElement ("P"); e->setAttribute ("id", r->paramID); e->setAttribute ("v", (double) r->convertFrom0to1 (r->getValue())); if (r->paramID.startsWith ("mod") && r->paramID.endsWith ("Target")) e->setAttribute ("name", r->getCurrentValueAsText()); }
    if (! x.writeTo (userPresetFolder().getChildFile (legal + presetExtension))) return false;
    { const ScopedLock sl (curveLock); presetName = legal; }
    sendChangeMessage();
    return true;
}

static int targetIndex (const String& n)
{
    for (int i = 0; i < kAllTargets; ++i) if (n == kTargetNames[i]) return i;
    return -1;
}

bool PitchForkProcessor::loadUserPreset (const File& f)
{
    const auto x = parseXML (f);
    if (x == nullptr || ! x->hasTagName ("PITCHFORK_PRESET")) return false;
    std::map<String, float> values;
    for (auto* e : x->getChildWithTagNameIterator ("P")) if (const auto v = (float) e->getDoubleAttribute ("v"); std::isfinite (v)) values[e->getStringAttribute ("id")] = v;
    const int version = x->getIntAttribute ("version", 1);
    if (version < 2) migrateFromV1 (values);
    for (auto* e : x->getChildWithTagNameIterator ("P")) if (e->hasAttribute ("name")) if (const int t = version < 4 ? oldTargetIndex (e->getStringAttribute ("name")) : targetIndex (e->getStringAttribute ("name")); t >= 0) values[e->getStringAttribute ("id")] = (float) t;
    if (version < 4) migrateToV4 (values);
    // Was im Preset fehlt (aeltere Version), bekommt den Standardwert: keine Reste der vorigen Einstellung
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p); r != nullptr && isPresetParameter (r->paramID))
            setParam (r->paramID, values.count (r->paramID) != 0 ? values[r->paramID] : r->convertFrom0to1 (r->getDefaultValue()));
    { const ScopedLock sl (curveLock); presetName = f.getFileNameWithoutExtension(); }
    setCurve (curveFromString (x->getStringAttribute ("curve")), true);
    return true;
}
String PitchForkProcessor::getPresetName() const { const ScopedLock sl (curveLock); return presetName; }

//==============================================================================
void PitchForkProcessor::getStateInformation (MemoryBlock& mb)
{
    auto t = state.copyState();
    t.setProperty ("curve", curveToString (getCurve()), nullptr);
    t.setProperty ("preset", getPresetName(), nullptr);
    t.setProperty ("version", 4, nullptr);
    t.setProperty ("shakeOpen", shakeOpen, nullptr); t.setProperty ("look", look, nullptr); t.setProperty ("fields", fields, nullptr); hood.save (t);
    for (int m = 1; m <= milkshake::kMods; ++m) t.setProperty ("target" + String (m), state.getParameter (id::mod (m, "Target"))->getCurrentValueAsText(), nullptr); // als Name, falls sich die Liste einmal aendert
    t.setProperty ("w", editorSize.x, nullptr); t.setProperty ("h", editorSize.y, nullptr); t.setProperty ("sizing", 2, nullptr);
    if (auto x = t.createXml()) copyXmlToBinary (*x, mb);
}

void PitchForkProcessor::setStateInformation (const void* data, int size)
{
    const auto x = getXmlFromBinary (data, size);
    if (x == nullptr || ! x->hasTagName (state.state.getType())) return;
    auto t = ValueTree::fromXml (*x);
    if (const int version = t.getProperty ("version", 1); version < 4)
    {
        std::map<String, float> values;
        for (auto c : t) if (c.hasProperty ("value")) values[c["id"].toString()] = (float) c["value"];
        if (version < 2) migrateFromV1 (values);
        for (int m = 1; m <= milkshake::kMods; ++m) { const auto key = "target" + String (m); if (const int i = oldTargetIndex (t[key].toString()); i >= 0) values[id::mod (m, "Target")] = (float) i; t.removeProperty (key, nullptr); }
        migrateToV4 (values);
        for (int i = t.getNumChildren(); --i >= 0;) if (t.getChild (i).hasProperty ("value")) t.removeChild (i, nullptr);
        for (auto& [pid, v] : values) { ValueTree c ("PARAM"); c.setProperty ("id", pid, nullptr); c.setProperty ("value", v, nullptr); t.appendChild (c, nullptr); }
    }
    if (t.hasProperty ("curve")) storeCurve (curveFromString (t["curve"].toString()));
    { const ScopedLock sl (curveLock); presetName = t.getProperty ("preset", "Init").toString(); }
    hood.load (t);
    editorSize = { jlimit (480, 1800, (int) t.getProperty ("w", 864)), jlimit (380, 2100, (int) t.getProperty ("h", 693)) };
    if ((int) t.getProperty ("sizing", 1) < 2 && (editorSize.x == 1080 || editorSize.x == 1200)) editorSize = { 864, 693 }; // bis 1.6.2 die Startgroesse, nicht selbst gewaehlt
    shakeOpen = t.getProperty ("shakeOpen", false); look = validLook (t.getProperty ("look", (bool) t.getProperty ("wood", false) ? 2 : 1)); fields = validFields (t.getProperty ("fields", 1));
    // Fehlende Parameter (Projekt aus einer aelteren Version) ausdruecklich auf Standard setzen
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p); r != nullptr && ! t.getChildWithProperty ("id", r->paramID).isValid())
        { ValueTree c ("PARAM"); c.setProperty ("id", r->paramID, nullptr); c.setProperty ("value", r->convertFrom0to1 (r->getDefaultValue()), nullptr); t.appendChild (c, nullptr); }
    for (int m = 1; m <= milkshake::kMods; ++m) if (const int i = targetIndex (t.getProperty ("target" + String (m)).toString()); i >= 0) t.getChildWithProperty ("id", id::mod (m, "Target")).setProperty ("value", i, nullptr);
    state.replaceState (t);
    sendChangeMessage();
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PitchForkProcessor(); }
