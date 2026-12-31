#include "Processor.h"
#include "Editor.h"
using namespace juce;
using namespace trimoo;

static const char* const knobNames[kPerCow] = { "Tune", "Harmo", "Timbre", "Morph", "Decay", "Aux", "Color", "Level" };
// Heisst am Geraet BLEND. Die Kennung bleibt "Aux", damit alte Projekte und Automationen weiterlaufen.
static String shown (int k) { return k == Aux ? String ("Blend") : String (knobNames[k]); }
const StringArray& TriProcessor::own()
{
    static const StringArray a = [] { StringArray s; for (auto* c : kCowNames) for (int k = 0; k < kPerCow; ++k) s.add (String (c) + " " + shown (k).toUpperCase()); s.add ("FILTER"); s.add ("DRIVE"); for (auto* c : kCowNames) s.add (String (c) + " PAN"); s.add ("WIDE"); for (auto* c : kCowNames) s.add (String (c) + " ATTACK"); s.add ("COW CHASE"); s.add ("CALF CHASE"); s.add ("MASTER"); for (auto* m : kMoodNames) s.add (m); for (auto* c : kCowNames) s.add (String (c) + " SOUND"); jassert (s.size() == kTargets); return s; }(); return a;
}

static CowProcessor::Layout makeLayout()
{
    using P = CowProcessor; P::Layout l; auto list = [] (auto& names) { StringArray a; for (auto* n : names) a.add (n); return a; };
    const auto sounds = list (kSoundNames), modes = list (kModeNames);
    const float def[kPerCow] = { 0, 0.5f, 0.5f, 0.5f, 0.4f, 0, 0.5f, 0.75f };
    for (int c = 0; c < kCows; ++c)
    {
        const String n = String (kCowNames[c]).substring (0, 1) + String (kCowNames[c]).substring (1).toLowerCase() + " "; auto id = [c] (const char* w) { return TriProcessor::cid (c, w); };
        for (int k = 0; k < kPerCow; ++k)
            if (k == Tune) l.add (std::make_unique<AudioParameterInt> (ParameterID { id ("Tune"), 1 }, n + "Tune", -24, 24, 0, AudioParameterIntAttributes().withLabel ("st")));
            else P::knob (l, id (knobNames[k]), n + shown (k), def[k]);
        P::knob (l, id ("Pan"), n + "Pan", kPanHome[c]); P::knob (l, id ("Attack"), n + "Attack", 0);
        P::choice (l, TriProcessor::soundId (c), n + "Sound", sounds, (c * 6) % kSounds);
        P::flag (l, id ("On"), n + "On", true); P::flag (l, id ("Lock"), n + "Lock", false);
    }
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "filter", 1 }, "Filter", NormalisableRange<float> (0, 1), 1.0f, AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (cutoffHz (v))); })));
    P::knob (l, "drive", "Drive", 0); P::knob (l, "chase", "Cow Chase", 0); P::knob (l, "chase2", "Calf Chase", 0);   // bis 1.4.1 galt "chase" fuer beide
    P::knob (l, "wide", "Wide", 0); P::knob (l, "master", "Master", 0.75f); P::knob (l, kMoodIds[0], "Drunk", 0); P::knob (l, kMoodIds[1], "Stoned", 0); P::knob (l, kMoodIds[2], "Spaced Out", 0);
    P::choice (l, "mode", "Mode", modes, Stack); P::flag (l, "on", "On", true);
    P::addMods (l, TriProcessor::own(), { Harmo, 8 + Timbre, Timbre, 16 + Morph, 8 + Morph, 24, 16 + Timbre, 16 + Harmo });
    return l;
}

TriProcessor::TriProcessor() : CowProcessor (makeLayout(), "TRIMOO", own(), 1u << Tune | 1u << (8 + Tune) | 1u << (16 + Tune))
{
    auto raw = [this] (const String& id) { auto* q = apvts.getRawParameterValue (id); jassert (q); return q; };
    for (int c = 0; c < 3; ++c)
    {
        auto& q = p[c]; q.sound = raw (soundId (c)); for (int k = 0; k < kPerCow; ++k) q.v[k] = raw (cid (c, knobNames[k]));
        pan[c] = raw (cid (c, "Pan")); attack[c] = raw (cid (c, "Attack")); q.on = raw (cid (c, "On")); q.lock = raw (cid (c, "Lock"));
    }
    filter = raw ("filter"); drive = raw ("drive"); chase[0] = nullptr; chase[1] = raw ("chase"); chase[2] = raw ("chase2"); wide = raw ("wide"); master = raw ("master"); mode = raw ("mode"); on = raw ("on"); for (int k = 0; k < 3; ++k) mood[k] = raw (kMoodIds[k]);
    // Eigene Presets: STACK, SPLIT, PASS, MASTER und ON fasst ein Preset nicht an, LOCK steht danach auf aus wie bei den mitgelieferten
    user.attach (*this, "TRI-MOO", { "mode", "master", "on", "c1Lock", "c2Lock", "c3Lock" }, [this] (const String& n) { presetName = n; dirty = false; },
        [this] (XmlElement& x) { x.setAttribute ("trim", (double) presetTrim); for (int b = 0; b < 3; ++b) if (bankText[(size_t) b].isNotEmpty()) x.setAttribute ("dx7_" + String (b + 1), bankText[(size_t) b]); },
        [this] (const XmlElement& x)
        {
            const double t = x.getDoubleAttribute ("trim", 1); setTrim (std::isfinite (t) ? (float) jlimit (0.1, 1.0, t) : 1.0f); for (int b = 0; b < 3; ++b) { setParam (cid (b, "Lock"), 0); useBank (b, x.getStringAttribute ("dx7_" + String (b + 1))); }
        });
    loadPreset (0);
    history.attach (*this, {}, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), bankText[0], bankText[1], bankText[2], presetTrim, user.take() }); }, [this] (const var& v)
    {
        auto* a = v.getArray(); if (a == nullptr || a->size() != 10) return; user.give ((*a)[9]); setTrim ((float) (*a)[8]); presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4];
        for (int b = 0; b < 3; ++b) useBank (b, (*a)[5 + b].toString());
    });
}

Settings TriProcessor::settings() const
{
    Settings s; auto at = [] (std::atomic<float>* v, int lo, int hi) { return jlimit (lo, hi, roundToInt (v->load())); }; auto yes = [] (std::atomic<float>* v) { return v->load() > 0.5f; };
    for (int c = 0; c < 3; ++c)
    {
        auto& q = p[c]; auto& d = s.cow[c]; d.sound = at (q.sound, 0, kSounds - 1);
        for (int k = 0; k < kPerCow; ++k) d.v[(size_t) k] = k == Tune ? q.v[k]->load() / 48.0f + 0.5f : q.v[k]->load();
        d.pan = pan[c]->load(); d.attack = attack[c]->load(); d.chase = c ? chase[c]->load() : 0.0f; d.on = yes (q.on); d.lock = yes (q.lock);
    }
    s.filter = filter->load(); s.drive = drive->load(); s.wide = wide->load(); s.master = master->load(); for (int k = 0; k < 3; ++k) s.mood[k] = mood[k]->load(); s.mode = at (mode, 0, 2); s.on = yes (on); return s;
}

void TriProcessor::prepareToPlay (double sr, int) { rate = sr; engineMod.prepare (numOwn, pitchMask); chunkPos = 0; modAt = 0; envelope = 0; current.fill (0); engine.prepare (sr); trimNow = -1; trimPace = (float) (1 - std::exp (-1 / (0.01 * sr))); setLatencySamples (engine.latency()); }

void TriProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(); if (total == 0 || audio.getNumChannels() == 0) { midi.clear(); return; }
    keyboard.processNextMidiBuffer (midi, 0, total, true);
    double bpm = 120, ppq = 0; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) bpm = jlimit (10.0, 999.0, *b); if (auto x = q->getPpqPosition()) { ppq = *x; playing = q->getIsPlaying(); } }
    auto s = settings(); s.bpm = bpm; const auto m = modSettings (true); const double perSample = bpm / 60.0 / rate; audio.clear(); auto next = midi.cbegin();
    if (wasPlaying && ! playing) engine.pedal (false, s); wasPlaying = playing;   // Stopp: ein Pedal aus dem Song soll nichts haengen lassen
    float l[trimoo::Engine::chunk], r[trimoo::Engine::chunk]; const bool stereo = audio.getNumChannels() > 1; const float fall = (float) std::exp (-trimoo::Engine::chunk / (0.08 * rate));
    for (int at = 0; at < total;)
    {
        const int n = jmin (trimoo::Engine::chunk - chunkPos, total - at);
        for (; next != midi.cend() && (*next).samplePosition < at + n; ++next) { const auto e = (*next).getMessage(); if (e.isPitchWheel()) engine.bend ((float) (e.getPitchWheelValue() - 8192) / 4096.0f); else if (e.isController() && e.getControllerNumber() == 1) engine.wheel ((float) e.getControllerValue() / 127.0f); else if (e.isController() && e.getControllerNumber() == 121) { engine.bend (0); engine.wheel (0); engine.pedal (false, s); } else if (e.isSustainPedalOn()) engine.pedal (true, s); else if (e.isSustainPedalOff()) engine.pedal (false, s); else if (e.isNoteOn()) engine.noteOn (e.getNoteNumber(), e.getFloatVelocity(), s); else if (e.isNoteOff()) engine.noteOff (e.getNoteNumber(), s); else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allNotesOff(); }
        if (chunkPos == 0 && (modAt ^= 1))
        {
            engineMod.process (2.0 * trimoo::Engine::chunk / rate, m, { playing, ppq + at * perSample, bpm }, jmin (1.0f, envelope));
            for (int t = 0; t < numOwn; ++t) offsets[(size_t) t].store (current[(size_t) t] = engineMod.offset (t), std::memory_order_relaxed);
        }
        engine.hood.begin (s.on ? hood.mode.load (std::memory_order_relaxed) : 0, s.on ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n); engine.process (l, r, n, s, current.data()); engine.hood.finish (l, r, n); engine.lowCut.run (l, r, n, engine.hood.active()); const float quiet = engine.out.load (std::memory_order_relaxed); if (trimNow < 0) trimNow = quiet; if (quiet != 1 || trimNow != 1) for (int j = 0; j < n; ++j) { trimNow += (quiet - trimNow) * trimPace; if (std::abs (quiet - trimNow) < 1.0e-5f) trimNow = quiet; l[j] *= trimNow; r[j] *= trimNow; } for (int c = 0; c < 3; ++c) if (engine.fresh[c]) engineMod.hit (c);
        envelope = jmax (engine.level(), envelope * fall);
        if (stereo) { audio.copyFrom (0, at, l, n); audio.copyFrom (1, at, r, n); } else for (int i = 0; i < n; ++i) audio.setSample (0, at + i, 0.7071f * (l[i] + r[i]));
        chunkPos = (chunkPos + n) % trimoo::Engine::chunk; at += n;
    }
    midi.clear();
}

//==============================================================================
void TriProcessor::setBank (int b, const uint8* data)
{
    auto copy = std::make_unique<std::array<uint8, 4096>>(); std::copy (data, data + 4096, copy->begin()); engine.bank[b].store (copy->data(), std::memory_order_release); bankStore.push_back (std::move (copy)); bankText[(size_t) b] = Base64::toBase64 (data, 4096);   // alte Baenke bleiben liegen, der Audio-Thread liest sie vielleicht noch
}
void TriProcessor::useBank (int b, const String& t)   // leer oder unbrauchbar: wieder die eingebaute
{
    if (t == bankText[(size_t) b]) return; MemoryOutputStream m; bool good = t.isNotEmpty() && t.length() < 6000 && Base64::convertFromBase64 (m, t) && m.getDataSize() == 4096; auto* d = static_cast<const uint8*> (m.getData());
    if (good) for (int k = 0; k < 4096; ++k) good &= d[k] < 128; if (good) setBank (b, d); else { engine.bank[b].store (nullptr); bankText[(size_t) b].clear(); }
}
bool TriProcessor::loadDx7 (int bank, const MemoryBlock& f)
{
    auto* d = static_cast<const uint8*> (f.getData()); const size_t n = f.getSize();
    for (size_t i = 0; i + 4102 <= n; ++i) if (d[i] == 0xf0 && d[i + 1] == 0x43 && (d[i + 2] & 0xf0) == 0 && d[i + 3] == 9 && d[i + 4] == 0x20 && d[i + 5] == 0) { for (size_t k = 0; k < 4096; ++k) if (d[i + 6 + k] > 127) return false; setBank (bank, d + i + 6); bankTouched(); return true; }
    if (n == 4096) { for (size_t k = 0; k < n; ++k) if (d[k] > 127) return false; setBank (bank, d); bankTouched(); return true; }   // ohne Kopf
    return false;
}
String TriProcessor::patchName (int bank, float harmo) const { const int i = jlimit (0, 31, (int) (harmo * 1.02f * 32)); const auto* q = patches (bank) + i * 128 + 118; String t; for (int k = 0; k < 10; ++k) t << String::charToString ((juce_wchar) jlimit (32, 126, (int) q[k])); return String (i + 1) + " " + t.trim().toUpperCase(); }

void TriProcessor::saveExtra (ValueTree& s) const
{
    if (moves >= 0) s.setProperty ("moves", moves, nullptr); s.setProperty ("format", 5, nullptr); s.setProperty ("trim", presetTrim, nullptr); hood.save (s); s.removeProperty ("pattern", nullptr);   // Schritte aus Projekten bis 1.4.1
    for (int c = 0; c < 3; ++c) { s.removeProperty ("slot" + String (c + 1), nullptr); if (bankText[(size_t) c].isNotEmpty()) s.setProperty ("dx7_" + String (c + 1), bankText[(size_t) c], nullptr); }
}
// Projekte bis 2.2.0: SOUND war noch kein Ziel. Projekte bis 2.1.0: die drei Stimmungen gab es noch nicht. Projekte bis 2.0.1: 16 statt 30 Notenwerte, NEXT RATE und NEXT DEPTH statt aller acht, und AUX hiess bis 1.4.0 so
void TriProcessor::convert (ValueTree& s)
{
    const int format = s.getProperty ("format", 1); if (! s.getChildWithProperty ("id", "mode").isValid()) { ValueTree c ("PARAM"); c.setProperty ("id", "mode", nullptr); c.setProperty ("value", (float) Split, nullptr); s.appendChild (c, nullptr); }   // SPLIT war bis 2.3.1 der Anfang
    if (format >= 5) return; constexpr int oldOwn = 30, own210 = 36, own220 = 39;
    auto at = [&s] (const String& id) { return s.getChildWithProperty ("id", id); }; auto put = [&] (const String& id, float v) { auto c = at (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    if (format < 4) for (auto* id : kMoodIds) put (id, 0);
    if (const int was = format == 4 ? own220 : own210; format >= 3) { for (int k = 0; k < 8; ++k) if (auto c = at ("mod" + String (k + 1) + "Target"); c.isValid()) if (const int t = roundToInt ((float) c["value"]); t >= was) c.setProperty ("value", (float) (t + numOwn - was), nullptr); return; }   // RATE und DEPTH rutschen hinter die neuen Ziele
    for (int k = 0; k < 8; ++k)
    {
        const String id = "mod" + String (k + 1); const int next = (k + 1) % 8;
        if (auto c = at (id + "Rate"); c.isValid()) if (auto y = at (id + "Sync"); ! y.isValid() || (float) y["value"] > 0.5f) c.setProperty ("value", milkshake::rateFromV1 ((float) c["value"]), nullptr);
        if (auto c = at (id + "Target"); c.isValid()) { const int t = roundToInt ((float) c["value"]); if (t >= oldOwn) c.setProperty ("value", (float) (numOwn + next + (t > oldOwn ? 8 : 0)), nullptr); }
        for (int c = 0; c < 3; ++c) if (auto q = at (id + "To" + String (kCowNames[c]) + "AUX"); q.isValid()) { put (cellId (k, c * kPerCow + Aux), (float) q["value"]); s.removeChild (q, nullptr); }
        for (int d = 0; d < 2; ++d) if (auto c = at (id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE")); c.isValid()) { put (cellId (k, numOwn + 8 * d + next), (float) c["value"]); s.removeChild (c, nullptr); }
        put (id + "Range", 0);
    }
}
void TriProcessor::loadExtra (const ValueTree& s)
{
    moves = jlimit (-1, 1, (int) s.getProperty ("moves", -1)); hood.load (s); setTrim (jlimit (0.1f, 1.0f, (float) s.getProperty ("trim", 1.0)));
    if (const auto one = s.getChildWithProperty ("id", "chase"); one.isValid() && (int) s.getProperty ("format", 1) < 2) { setParam ("chase2", (float) one.getProperty ("value")); for (int c = 0; c < 3; ++c) setParam (cid (c, "Attack"), 0); }   // Projekte bis 1.4.1
    for (int c = 0; c < 3; ++c)
    {
        if (const int old = jlimit (0, 3, (int) s.getProperty ("slot" + String (c + 1), 0)); old > 0)   // Projekte bis 1.1.3: vier Klaenge je Kuh, es zaehlt der gewaehlte
            if (const auto q = s.getChildWithProperty ("id", "c" + String (c + 1) + "Sound" + String (old + 1)); q.isValid()) setParam (soundId (c), (float) q.getProperty ("value"));
        useBank (c, s.getProperty ("dx7_" + String (c + 1)).toString());
    }
    history.reset();
}

//==============================================================================
// Rezepte: erstes Wort = Stimmung (10), zweites Wort = Herde (7 Baenke zu 6). Presets sind die Auswahl in kept. Eine Herde besteht aus drei Teilen, einem je Kuh.
namespace
{
enum S { Vcf, Saws, Phase, Fold, Wave, Chip, Fm, FmBass, FmKeys, FmBell, Harm, Terra, Strg, Chord, Swarm, Form, Moo, Fence, Bell, Kick, Snare, Hat, Hail, Wind };
// Klang, Tune, HARMO TIMBRE MORPH DECAY BLEND LEVEL
struct Part { int sound, tune; float h, t, m, d, a, l; };
const Part bulls[] = {
 { Kick,     -4, .30f, .35f, .30f, .45f, 0,    .86f },   // 0 gerade Kick
 { Kick,     -4, .45f, .45f, .35f, .42f, .15f, .86f },   // 1 gebrochene Kick
 { Vcf,     0, .50f, .32f, .30f, .28f, 0,    .82f },   // 2 rollender Bass
 { Vcf,       0, .55f, .28f, .35f, .34f, 0,    .84f },   // 3 Filterbass
 { FmBass,    0, .20f, .45f, .35f, .40f, 0,    .80f },   // 4 FM6-Bass
 { Fold,      0, .20f, .35f, .30f, .36f, .20f, .78f },   // 5 Falter
 { Fm,        0, .15f, .35f, .55f, .50f, .55f, .82f },   // 6 Dub-Bass
 { Phase,     0, .25f, .50f, .30f, .32f, 0,    .82f },   // 7 Offbeat-Roller
 { Kick,   -3, .35f, .40f, .35f, .44f, 0,    .84f },   // 8 Kick im halben Takt
 { Moo,       0, .60f, .35f, .30f, .55f, .10f, .73f },   // 9 brummt
 { Terra,     0, .30f, .40f, .40f, .58f, 0,    .80f },   // 10 Gelaende
 { Saws,      0, .52f, .30f, .40f, .60f, .20f, .80f },   // 11 lange Saegen
 { Bell,    0, .25f, .30f, .35f, .45f, 0,    .82f },   // 12 Holz und Fell
 { Chip,      0, .10f, .30f, .20f, .28f, .30f, .78f } };   // 13 Spielhalle
const Part cows[] = {
 { Chord,     0, .30f, .35f, .45f, .38f, 0,    .72f },   // 0 Offbeat-Akkorde
 { Chord,     0, .45f, .50f, .30f, .62f, .10f, .72f },   // 1 breite Akkorde
 { FmKeys,    0, .10f, .45f, .50f, .45f, 0,    .74f },   // 2 E-Piano
 { Fence,     0, .40f, .50f, .55f, .55f, 0,    .82f },   // 3 Zaundraht
 { Fence,    0, .35f, .45f, .60f, .50f, .15f, .82f },   // 4 Draht und Muh
 { Wave,      0, .40f, .45f, .35f, .34f, 0,    .74f },   // 5 Arpeggio
 { Strg,      0, .35f, .55f, .50f, .72f, 0,    .74f },   // 6 Flaeche
 { Form,      0, .40f, .45f, .55f, .36f, .20f, .74f },   // 7 Formanten
 { Harm,      0, .35f, .35f, .45f, .42f, .30f, .74f },   // 8 Orgel
 { Phase,   0, .35f, .55f, .45f, .30f, 0,    .72f },   // 9 Saeure
 { Swarm,     0, .35f, .45f, .60f, .66f, .20f, .72f },   // 10 Schwarm
 { Snare, 0, .45f, .45f, .40f, .34f, 0,   .74f },   // 11 Snare
 { Moo,     0, .75f, .50f, .40f, .42f, 0,    .68f },   // 12 Gespraech
 { Saws,     0, .56f, .45f, .35f, .32f, 0,    .72f },   // 13 Stab
 { Terra,   0, .55f, .40f, .60f, .48f, 0,    .72f },   // 14 Landschaft
 { Bell,    -12, .30f, .40f, .55f, .48f, 0,    .76f } };   // 15 Marimba
const Part calves[] = {
 { Hat,       0, .45f, .60f, .20f, .30f, 0,    .68f },   // 0 Offbeat-Hat
 { Hat,       0, .30f, .65f, .22f, .26f, .20f, .66f },   // 1 Shaker
 { Bell,   0, .35f, .60f, .35f, .30f, 0,    .70f },   // 2 Kalb auf Abwegen
 { FmBell,    0, .20f, .40f, .45f, .52f, 0,    .72f },   // 3 Glocken
 { Hail,      0, .55f, .60f, .45f, .40f, 0,    .72f },   // 4 Hagel
 { Wind,      0, .40f, .55f, .55f, .38f, 0,    .66f },   // 5 Wind als Clap
 { Chip,      0, .35f, .40f, .35f, .24f, 0,    .62f },   // 6 Pieptoene
 { Bell,      0, .60f, .45f, .30f, .36f, 0,    .72f },   // 7 Cowbell
 { Fence,     0, .55f, .60f, .45f, .40f, 0,    .78f },   // 8 Echo-Zupfer
 { Snare,   0, .50f, .50f, .30f, .30f, 0,    .70f },   // 9 Snare mit Nachschlag
 { Phase,     0, .50f, .55f, .60f, .28f, 0,    .66f },   // 10 Zwitschern
 { Moo,       0, .85f, .55f, .60f, .34f, 0,    .65f },   // 11 Kalb antwortet
 { Harm,  0, .25f, .55f, .30f, .46f, 0,    .70f },   // 12 Spieluhr
 { Hail,    0, .30f, .70f, .60f, .55f, .20f, .66f },   // 13 Wetter
 { Wave,      0, .60f, .55f, .55f, .30f, .10f, .66f },   // 14 Glitzer
 { Swarm,   0, .20f, .60f, .20f, .24f, .30f, .66f } };   // 15 Fliegen
struct Herd { const char* name; int bull, cow, calf; float filter, drive, chase; };
struct Bank { const char* name; Herd h[6]; };
const Bank banks[7] = {
 { "TECHNO",  { { "STAMPEDE", 0, 9, 1, .92f, .20f, .55f }, { "SILO", 2, 7, 0, .85f, .25f, .40f }, { "BUNKER", 0, 13, 5, .80f, .35f, .60f }, { "MILKTANK", 7, 5, 0, .88f, .20f, .30f }, { "TRACTOR", 5, 12, 9, .84f, .45f, .35f }, { "BARBED WIRE", 0, 3, 2, .95f, .25f, .50f } } },
 { "DUB",     { { "SWAMP", 6, 0, 13, .70f, .10f, .40f }, { "FOG", 6, 1, 4, .68f, .05f, .45f }, { "HAYLOFT", 0, 0, 8, .74f, .12f, .65f }, { "CELLAR", 9, 8, 7, .70f, .20f, .30f }, { "MOSS", 11, 0, 11, .66f, .15f, .35f }, { "NIGHT SHIFT", 6, 7, 5, .72f, .18f, .40f } } },
 { "HOUSE",   { { "BARN DANCE", 0, 0, 1, .95f, .10f, .60f }, { "PORCH", 3, 2, 0, .92f, .10f, .25f }, { "SUNDAY", 0, 2, 7, .94f, .08f, .50f }, { "COWBOY BOOTS", 8, 8, 1, .90f, .18f, .30f }, { "HAYSTACK", 4, 13, 9, .92f, .15f, .35f }, { "GRANDMA", 0, 15, 0, .90f, .10f, .55f } } },
 { "ELECTRO", { { "ROBOT HERD", 1, 9, 9, .92f, .28f, .35f }, { "ARCADE", 13, 5, 6, .96f, .15f, .20f }, { "DAIRY 2000", 8, 13, 1, .90f, .25f, .40f }, { "CATTLE GRID", 4, 7, 2, .94f, .30f, .25f }, { "SPARKPLUG", 5, 5, 6, .90f, .35f, .10f }, { "CHROME UDDER", 7, 12, 9, .88f, .32f, .30f } } },
 { "TRIBAL",  { { "CAMPFIRE", 12, 15, 4, .90f, .12f, .20f }, { "RIVERBED", 1, 3, 8, .92f, .10f, .30f }, { "BAREFOOT", 0, 15, 7, .88f, .10f, .45f }, { "WOODEN HOOF", 12, 11, 2, .94f, .18f, .20f }, { "DUST", 1, 4, 1, .90f, .15f, .35f }, { "PROCESSION", 12, 8, 7, .86f, .12f, .15f } } },
 { "DREAM",   { { "MILKY WAY", 11, 6, 3, .86f, 0, .10f }, { "MEADOW", 10, 1, 12, .88f, 0, .15f }, { "MORNING DEW", 6, 2, 3, .90f, 0, .10f }, { "CLOUDS", 11, 10, 13, .80f, .05f, .10f }, { "LULLABY", 9, 8, 12, .84f, 0, 0 }, { "AURORA", 10, 6, 14, .88f, 0, .10f } } },
 { "WEIRD",   { { "TALKING COW", 9, 12, 11, .95f, .10f, 0 }, { "THREE IDIOTS", 12, 4, 2, .95f, .15f, 0 }, { "FLY TRAP", 5, 14, 15, .92f, .25f, .30f }, { "MAD VET", 13, 12, 4, .90f, .40f, .25f }, { "MOONSHINE", 10, 14, 14, .88f, .20f, .20f }, { "UFO", 11, 10, 6, .85f, .15f, 0 } } } };
struct Mood { const char* name; float timbre, morph, decay, filter, drive, aux; };
const Mood moods[10] = { { "PLAIN", 0, 0, 1, 0, 0, 0 }, { "DARK", -.14f, 0, 1.05f, -.20f, .04f, .05f }, { "SHINY", .16f, .05f, .95f, .10f, 0, 0 }, { "TIPSY", 0, .04f, 1, 0, 0, 0 }, { "NERVOUS", .06f, 0, .72f, .04f, .05f, 0 },
 { "SLEEPY", -.06f, .08f, 1.45f, -.08f, 0, 0 }, { "RUDE", .08f, .05f, .95f, 0, .42f, 0 }, { "HOLLOW", 0, -.05f, 1, 0, 0, .55f }, { "HUNGRY", .03f, .03f, 1, 0, .03f, 0 }, { "POLITE", -.03f, 0, .9f, -.03f, 0, 0 } };
// Ohne Sequencer (2.0.0) sind elf weggefallen, die sich nur im Muster unterschieden.
// Rezeptnummer = Bank * 60 + Stimmung * 6 + Herde. Behalten ist, was sich beim Vergleich aller 420 klar unterschied, je Zeile eine Bank
constexpr int perBank = 60;
const int kept[] = {
    0, 8, 16, 19, 41, 57,
    64, 66, 91, 95, 98, 99, 105, 107,
    127, 129, 150, 155, 170, 178,
    185, 192, 206, 213, 219, 223, 232,
    240, 249, 254, 257, 271, 283, 286,
    314, 323, 325, 327, 330, 334, 344,
    367, 369, 376, 378, 404, 413 };
// Damit faengt jede neue Instanz an, zusammen mit STACK: drei Saegen im Oktavabstand, oben luftige STRINGS ohne Akkord (HARMO ganz links)
const char* const startName = "FRESH MILK"; const Part start[3] = { { Vcf, 0, .35f, .46f, .30f, .55f, 0, .80f }, { Saws, 0, .56f, .45f, .40f, .58f, 0, .70f }, { Strg, 0, 0, .50f, .50f, .68f, 0, .62f } };
// Bank MOOD: eine Herde, dazu DRUNK, STONED, SPACED OUT
struct Trip { const char* name; int recipe; float drunk, stoned, spaced; };
const Trip trips[] = { { "LAST ORDERS", 122, .55f, 0, 0 }, { "BARN SPINS", 184, .85f, 0, .30f }, { "COUCH COW", 92, 0, .70f, 0 }, { "LATE MILKING", 151, .20f, .85f, 0 },
    { "COW ON THE MOON", 301, 0, 0, .80f }, { "LOST CALF", 302, .15f, 0, .60f }, { "HAZY HERD", 60, 0, .45f, .65f }, { "HAY FEVER", 361, .60f, .40f, .50f } };
}

String TriProcessor::bankName (int b) const { return b < 7 ? banks[b].name : "MOOD"; }
int TriProcessor::numPresets() const { return 1 + numElementsInArray (kept) + numElementsInArray (trips); }
int TriProcessor::bankOf (int i) const { if (i < 1) return 0; --i; return i < numElementsInArray (kept) ? kept[i] / perBank : i < numPresets() - 1 ? 7 : numBanks(); }
String TriProcessor::presetTitle (int n) const { if (n < 1) return startName; --n; if (n >= numElementsInArray (kept)) return trips[n - numElementsInArray (kept)].name; const int i = kept[n]; return String (moods[i % perBank / 6].name) + " " + banks[i / perBank].h[i % 6].name; }
// Regel "Gleicher Pegel" (OFFEN.md, 31.12.2026): kein Preset ueber -3 dB. In dB, nachgemessen mit werkzeug/pegel/mess.h in STACK, SPLIT und PASS
struct Cut { const char* name; float db; };
const Cut cuts[] = { { "TIPSY AURORA", 2.9f }, { "SHINY BAREFOOT", 2.4f }, { "DARK THREE IDIOTS", 2.4f }, { "SHINY PROCESSION", 2.1f }, { "PLAIN CAMPFIRE", 2.0f }, { "SLEEPY LULLABY", 2.0f }, { "HAY FEVER", 2.0f },
    { "LOST CALF", 1.3f }, { "SLEEPY GRANDMA", 1.0f }, { "HUNGRY SUNDAY", 0.5f }, { "SHINY MOONSHINE", 0.3f } };
void TriProcessor::applyPreset (int n)
{
    float db = 0; const auto title = presetTitle (n); for (const auto& q : cuts) if (title == q.name) db = q.db; setTrim (Decibels::decibelsToGain (-db));
    if (n < 1)
    {
        applyRecipe (kept[0]); for (int c = 0; c < 3; ++c) { const auto& q = start[c]; setParam (soundId (c), (float) q.sound); const float v[] = { (float) q.tune, q.h, q.t, q.m, q.d, q.a, 0.5f, q.l }; for (int k = 0; k < kPerCow; ++k) setParam (cid (c, knobNames[k]), v[k]); }
        setParam (cid (1, "Pan"), 0.42f); setParam (cid (2, "Pan"), 0.58f); setParam ("wide", 0.35f); setParam ("filter", 0.95f); setParam ("drive", 0.08f); setParam ("chase", 0); setParam ("chase2", 0); return;
    }
    --n;
    if (n < numElementsInArray (kept)) { applyRecipe (kept[n]); return; } const auto& t = trips[n - numElementsInArray (kept)]; applyRecipe (t.recipe); setParam (kMoodIds[0], t.drunk); setParam (kMoodIds[1], t.stoned); setParam (kMoodIds[2], t.spaced);
}
void TriProcessor::applyRecipe (int i)
{
    const auto& h = banks[i / perBank].h[i % 6]; const auto& m = moods[i % perBank / 6]; const Part* parts[] = { &bulls[h.bull], &cows[h.cow], &calves[h.calf] }; auto lim = [] (float v) { return jlimit (0.0f, 1.0f, v); };
    for (int c = 0; c < 3; ++c)
    {
        const auto& q = *parts[c]; const bool drum = q.sound == Kick || q.sound == Snare || q.sound == Hat;
        setParam (soundId (c), (float) q.sound);
        const float v[] = { (float) q.tune, q.h, lim (q.t + m.timbre * (drum ? 0.6f : 1.0f)), lim (q.m + m.morph), jmin (0.9f, q.d * m.decay), lim (q.a + m.aux * (drum ? 0.5f : 1.0f)), 0.5f, q.l }; for (int k = 0; k < kPerCow; ++k) setParam (cid (c, knobNames[k]), v[k]);
        setParam (cid (c, "On"), 1); setParam (cid (c, "Lock"), 0); setParam (cid (c, "Attack"), 0);
    }
    // Breite je Bank: Techno schmal, Dream weit. BULL bleibt in der Mitte, COW und CALF tauschen von Herde zu Herde die Seite
    static const float spread[7] = { .10f, .16f, .14f, .20f, .22f, .20f, .30f }, width[7] = { .12f, .45f, .25f, .20f, .28f, .60f, .50f }; const int b = i / perBank; const float side = i % 2 ? spread[b] : -spread[b];
    setParam (cid (0, "Pan"), 0.5f); setParam (cid (1, "Pan"), 0.5f + side * 0.8f); setParam (cid (2, "Pan"), 0.5f - side); setParam ("wide", width[b]);
    setParam ("filter", lim (h.filter + m.filter)); setParam ("drive", lim (h.drive + m.drive)); setParam ("chase", h.chase); setParam ("chase2", h.chase); for (auto* id : kMoodIds) setParam (id, 0);
}

// Regel "Gleicher Pegel": RANDOM bleibt unter -3 dB, auch der in der Schublade. Der Wurf spielt sich dafuer in einem eigenen Klangkern selbst vor, zwei Noten in STACK, einen Akkord in SPLIT und PASS
float TriProcessor::loudest (bool shaken) const
{
    auto e = std::make_unique<Engine>(); milkshake::Engine shake; auto s = settings(); s.master = 0.75f; s.on = true; s.bpm = 120; const auto m = modSettings (true); constexpr double sr = 48000; constexpr int n = Engine::chunk; float top = 0, l[n], r[n]; std::array<float, milkshake::kMaxTargets> o {};
    for (int b = 0; b < 3; ++b) e->bank[b].store (engine.bank[b].load());
    for (int mode = 0; mode < 3; ++mode)
    {
        s.mode = mode; e->prepare (sr); shake.prepare (numOwn, pitchMask); o.fill (0); float level = 0; const int steps = (int) ((shaken ? 1.4 : 1.0) * sr / n);
        for (int k : { 48, 55, 60, 64 }) e->noteOn (k, 100.0f / 127, s);
        for (int i = 0; i < steps; ++i)
        {
            if (mode == Stack && i == steps / 2) e->noteOn (48, 100.0f / 127, s);
            if (shaken && i % 2 == 0) { shake.process (2.0 * n / sr, m, { false, 0, 120 }, jmin (1.0f, level)); for (int t = 0; t < numOwn; ++t) o[(size_t) t] = shake.offset (t); }
            e->hood.begin (hood.mode.load(), 0, n); e->process (l, r, n, s, o.data()); e->hood.finish (l, r, n); e->lowCut.run (l, r, n, e->hood.active()); for (int c = 0; c < 3; ++c) if (e->fresh[c]) shake.hit (c); level = e->level(); for (int k = 0; k < n; ++k) top = jmax (top, std::abs (l[k]), std::abs (r[k]));
        }
    }
    return top;
}
void TriProcessor::even() { bool shaken = false; for (int t = 0; t < numOwn && ! shaken; ++t) shaken = moved (t); setTrim (jlimit (0.1f, 1.0f, 0.66f / jmax (0.01f, loudest (shaken)))); }

void TriProcessor::randomise()
{
    static const StringArray a { "MUDDY", "TANGLED", "NOSY", "CURLY", "SILKY", "GRUMPY", "FUZZY", "WOBBLY", "LOOPY", "GREASY", "CROOKED", "SPICY" }, n { "TRIO", "BARNYARD", "HEIFER", "STEW", "GALLOP", "FLYSWATTER", "PASTURE", "MOOHAWK", "GOSSIP", "PICNIC", "HULLABALOO", "RODEO" };
    static const int pool[3][10] = { { Vcf, Phase, FmBass, Saws, Fold, Fm, Kick, Kick, Moo, Terra }, { FmKeys, Strg, Form, Harm, Wave, Chord, Moo, Swarm, Fence, Phase }, { FmBell, Chip, Wind, Hail, Fence, Bell, Snare, Hat, Hat, Harm } }; auto dice = [this] (int k) { return random.nextInt (k); }; auto chance = [this] (float q) { return random.nextFloat() < q; };
    for (int c = 0; c < 3; ++c)
    {
        if (value (cid (c, "Lock")) > 0.5f) continue; std::vector<int> pick (std::begin (pool[c]), std::end (pool[c])); for (int i = 9; i > 0; --i) std::swap (pick[(size_t) i], pick[(size_t) dice (i + 1)]);
        setParam (soundId (c), (float) pick[0]); const bool drum = pick[0] == Kick || pick[0] == Snare || pick[0] == Hat;
        setParam (cid (c, "Tune"), chance (0.8f) ? 0.0f : (float) (dice (2) ? 7 : -5)); setParam (cid (c, "Harmo"), in (0.05f, 0.95f)); setParam (cid (c, "Timbre"), in (0.2f, 0.85f)); setParam (cid (c, "Morph"), drum ? in (0.15f, 0.5f) : in (0.1f, 0.9f)); setParam (cid (c, "Decay"), in (0.22f, 0.62f)); setParam (cid (c, "Aux"), chance (0.35f) ? in (0.15f, 0.9f) : 0.0f); setParam (cid (c, "Color"), chance (0.7f) ? 0.5f : in (0.1f, 0.9f)); setParam (cid (c, "Level"), c == 0 ? 0.84f : c == 1 ? 0.74f : 0.70f);
        setParam (cid (c, "On"), 1); setParam (cid (c, "Attack"), ! drum && chance (0.25f) ? in (0.1f, 0.45f) : 0.0f);
        setParam (cid (c, "Pan"), c == 0 ? 0.5f : in (0.15f, 0.85f));
    }
    setParam ("filter", in (0.7f, 1)); setParam ("drive", chance (0.5f) ? in (0, 0.5f) : 0.05f); setParam ("chase", in (0, 0.7f)); setParam ("chase2", in (0, 0.7f)); setParam ("wide", in (0, 0.7f)); for (auto* id : kMoodIds) setParam (id, chance (0.2f) ? in (0.2f, 0.7f) : 0.0f);
    presetName = a[dice (a.size())] + " " + n[dice (n.size())]; dirty = false; user.leave(); even();
}

AudioProcessorEditor* TriProcessor::createEditor() { return new TriEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TriProcessor(); }
