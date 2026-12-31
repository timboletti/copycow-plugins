#include "Processor.h"
#include "Editor.h"
#include "Trim.h"
#include <thread>
using namespace juce;
using namespace milky;

const StringArray& MilkProcessor::own() { static const StringArray a { "BOW", "BLOW", "STRIKE", "TEXTURE", "ATTACK", "RELEASE", "SHAPE", "LIGHT", "DAMP", "SPOT", "MOO", "STRAY", "HERD", "BULL", "SPACE", "LEVEL", "TUNE", "DRUNK", "STONED", "SPACED", "GLIDE" }; return a; }
// Seit 1.2 einfachere Namen. own() bleibt, denn daraus werden die Kennungen in den Projekten
const StringArray& MilkProcessor::labels() { static const StringArray a { "BOW", "AIR", "HIT", "TEXTURE", "ATTACK", "RELEASE", "SHAPE", "BRIGHT", "MUTE", "COLOR", "MOO", "DRIFT", "WIDE", "SUB", "REVERB", "MASTER", "TUNE", "DRUNK", "STONED", "SPACED OUT", "GLIDE" }; return a; }

static CowProcessor::Layout makeLayout()
{
    using P = CowProcessor; P::Layout l; const float def[kParams] = { .6f, .3f, .15f, .4f, .4f, .5f, .28f, .45f, .25f, .3f, .2f, .35f, .6f, .3f, .55f, .75f, 0, 0, 0, 0, 0 };
    for (int k = 0; k < kParams; ++k)
    {
        const String n = k == Level ? String ("LEVEL") : MilkProcessor::labels()[k], name = n.substring (0, 1) + n.substring (1).toLowerCase();
        if (k == Tune) l.add (std::make_unique<AudioParameterInt> (ParameterID { "tune", 1 }, name, -24, 24, 0, AudioParameterIntAttributes().withLabel ("st"))); else P::knob (l, MilkProcessor::pid (k), name, def[k]);
    }
    P::choice (l, "mode", "Mode", { "TONE", "STRING", "CHORD", "DARK" }, Body); P::flag (l, "hold", "Hold", false); P::flag (l, "say", "Say Moo", false); P::flag (l, "on", "On", true); P::flag (l, "auto", "Auto Gain", true); P::knob (l, "master", "Master", 0.75f);
    P::addMods (l, MilkProcessor::own(), { Moo, Light, Spot, Shape, Blow, Bow, Light, Texture }); return l;
}

MilkProcessor::MilkProcessor() : CowProcessor (makeLayout(), "MILKYWAY", own(), Tune)
{
    for (int k = 0; k < kParams; ++k) { raw[(size_t) k] = apvts.getRawParameterValue (pid (k)); jassert (raw[(size_t) k]); }
    mode = apvts.getRawParameterValue ("mode"); hold = apvts.getRawParameterValue ("hold"); say = apvts.getRawParameterValue ("say"); on = apvts.getRawParameterValue ("on"); autoGain = apvts.getRawParameterValue ("auto"); master = apvts.getRawParameterValue ("master"); loadPreset (0);
    history.attach (*this, { "say" }, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), quietSound.load(), quietMods.load() }); }, [this] (const var& v) { auto* a = v.getArray(); if (a == nullptr || a->size() != 7) return; presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; quietSound = (float) (*a)[5]; quietMods = (float) (*a)[6]; });
}

void MilkProcessor::prepareToPlay (double sr, int) { rate = sr; engineMod.prepare (numOwn, pitch); envelope = 0; blocks = 0; current.fill (0); core.prepare (sr); hoodSound.prepare (sr); lowCut.prepare (sr); quietNow = core.quiet = quiet(); heard = core.started(); setLatencySamples (MilkCore::latency (sr)); }

// Einmal je Block von 16 Samples bei 32 kHz, unabhaengig von der Blockgroesse des Hosts
Controls MilkProcessor::next()
{
    const double seconds = kBlock / kCoreRate;
    if (core.started() != heard) { heard = core.started(); engineMod.hit(); }
    if ((blocks++ & 1) == 0) { engineMod.process (2 * seconds, shake, { playing, songPpq, songBpm }, jmin (1.0f, envelope)); for (int t = 0; t < numOwn; ++t) offsets[(size_t) t].store (current[(size_t) t] = t == pitch ? engineMod.semitones() / 48 : engineMod.offset (t), std::memory_order_relaxed); }
    songPpq += seconds * songBpm / 60; Controls c = base; for (int k = 0; k < kParams; ++k) c.v[(size_t) k] = k == Tune ? base.v[k] + current[(size_t) k] : jlimit (0.0f, 1.0f, base.v[(size_t) k] + current[(size_t) k]); return c;
}

void MilkProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(); if (total == 0 || audio.getNumChannels() == 0) { midi.clear(); return; }
    keyboard.processNextMidiBuffer (midi, 0, total, true); double ppq = songPpq; songBpm = 120; playing = false;
    if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) songBpm = jlimit (10.0, 999.0, *b); if (auto x = q->getPpqPosition()) { playing = q->getIsPlaying(); if (playing) ppq = *x; } }
    if (playing && std::abs (ppq - songPpq) > 0.02) songPpq = ppq;
    for (int k = 0; k < kParams; ++k) base.v[(size_t) k] = normal (k); base.mode = jlimit (0, kModes - 1, roundToInt (mode->load())); base.hold = hold->load() > 0.5f; base.say = say->load() > 0.5f; base.on = on->load() > 0.5f; base.autoGain = autoGain->load() > 0.5f; base.master = masterGain (master->load()); base.set = base.v; shake = modSettings (true);

    audio.clear(); const bool stereo = audio.getNumChannels() > 1; float l[64], r[64]; const float fall = (float) std::exp (-64 / (0.08 * rate)); auto ev = midi.cbegin();
    for (int at = 0; at < total;)
    {
        for (; ev != midi.cend() && (*ev).samplePosition <= at; ++ev)
        {
            const auto e = (*ev).getMessage();
            if (e.isNoteOn()) core.noteOn (e.getNoteNumber(), e.getFloatVelocity()); else if (e.isNoteOff()) core.noteOff (e.getNoteNumber()); else if (e.isAllSoundOff()) core.allNotesOff (true); else if (e.isAllNotesOff()) core.allNotesOff (false);
            else if (e.isPitchWheel()) core.bend ((float) (e.getPitchWheelValue() - 8192) / 4096.0f); else if (e.isController() && e.getControllerNumber() == 1) core.wheel ((float) e.getControllerValue() / 127.0f); else if (e.isSustainPedalOn()) core.pedal (true); else if (e.isSustainPedalOff()) core.pedal (false);
        }
        int n = jmin (64, total - at); if (ev != midi.cend()) n = jmin (n, (*ev).samplePosition - at); hoodSound.begin (base.on ? hood.mode.load (std::memory_order_relaxed) : 0, base.on ? hood.noise.load (std::memory_order_relaxed) : 0.0f, n); for (int v = 0; v < kVoices; ++v) core.lean[v] = hoodSound.active() ? 0.01f * hoodSound.cents (v) : 0.0f; core.render (l, r, n, *this); hoodSound.finish (l, r, n); lowCut.run (l, r, n, hoodSound.active());
        // Ganz am Ausgang, hinter Saettigung, Platine und Tiefschnitt: nur leiser, der Klang bleibt gleich
        { const float to = quiet(), was = quietNow; quietNow = core.quiet = std::abs (to - was) < 1.0e-4f ? to : was + (to - was) * 0.08f; if (was < 1 || quietNow < 1) for (int i = 0; i < n; ++i) { const float q = was + (quietNow - was) * (float) (i + 1) / (float) n; l[i] *= q; r[i] *= q; } }
        float top = 0; for (int i = 0; i < n; ++i) top = jmax (top, std::abs (l[i]), std::abs (r[i])); envelope = jmax (top, envelope * std::pow (fall, (float) n / 64));
        if (stereo) { audio.copyFrom (0, at, l, n); audio.copyFrom (1, at, r, n); } else for (int i = 0; i < n; ++i) audio.setSample (0, at + i, 0.5f * (l[i] + r[i])); at += n;
    }
    midi.clear();
}

//==============================================================================
// Raster: erstes Wort = Stimmung (10), zweites Wort = Klang (7 Baenke zu 6). Welche davon Presets sind, steht in Trim.h
namespace
{
struct Sound { const char* name; int mode; float v[15]; };   // BOW BLOW STRIKE TEXTURE ATTACK RELEASE SHAPE LIGHT DAMP SPOT MOO STRAY HERD BULL SPACE
struct Bank { const char* name; Sound s[6]; };
const Bank banks[7] = {
 { "PADS",    { { "MILK", Body,     { .70f, .25f, .00f, .35f, .45f, .55f, .27f, .42f, .20f, .30f, .15f, .35f, .60f, .35f, .55f } },
                { "MEADOW", Body,   { .55f, .45f, .10f, .45f, .40f, .50f, .30f, .55f, .30f, .22f, .00f, .40f, .70f, .20f, .60f } },
                { "BLANKET", Wire,{ .65f, .30f, .00f, .30f, .50f, .60f, .20f, .38f, .22f, .40f, .00f, .30f, .75f, .40f, .50f } },
                { "SUNRISE", Chord, { .45f, .35f, .15f, .40f, .55f, .60f, .52f, .48f, .25f, .30f, .00f, .30f, .55f, .20f, .60f } },
                { "HAZE", Body,     { .30f, .65f, .00f, .60f, .55f, .60f, .25f, .40f, .35f, .45f, .10f, .55f, .80f, .25f, .70f } },
                { "CREAM", Omen,    { .35f, .60f, .45f, .20f, .50f, .55f, .15f, .42f, .30f, .40f, .00f, .30f, .60f, .30f, .50f } } } },
 { "CHOIR",   { { "MOO", Body,      { .70f, .20f, .00f, .30f, .40f, .50f, .26f, .50f, .22f, .30f, .85f, .35f, .55f, .30f, .55f } },
                { "HERD", Wire,   { .65f, .35f, .00f, .40f, .45f, .55f, .15f, .55f, .20f, .35f, .75f, .50f, .90f, .25f, .60f } },
                { "CATHEDRAL", Body,{ .55f, .35f, .00f, .35f, .55f, .70f, .27f, .60f, .20f, .25f, .60f, .30f, .75f, .30f, .85f } },
                { "CALVES", Body,   { .50f, .55f, .10f, .55f, .30f, .40f, .30f, .65f, .35f, .20f, .70f, .55f, .65f, .00f, .55f } },
                { "MONKS", Chord,   { .60f, .30f, .00f, .30f, .50f, .55f, .50f, .40f, .25f, .40f, .65f, .20f, .40f, .55f, .70f } },
                { "YAWN", Omen,     { .30f, .65f, .50f, .25f, .60f, .60f, .20f, .50f, .30f, .40f, .90f, .40f, .60f, .35f, .55f } } } },
 { "GLASS",   { { "BOTTLES", Body,  { .35f, .30f, .45f, .45f, .30f, .60f, .42f, .60f, .12f, .28f, .00f, .30f, .65f, .10f, .60f } },
                { "FROST", Body,    { .25f, .55f, .30f, .75f, .45f, .65f, .46f, .72f, .15f, .18f, .00f, .45f, .80f, .00f, .75f } },
                { "CHURCH BELL", Body, { .30f, .10f, .55f, .42f, .25f, .75f, .72f, .50f, .05f, .30f, .00f, .20f, .50f, .25f, .70f } },
                { "ICICLE", Body,   { .15f, .20f, .65f, .55f, .10f, .55f, .55f, .75f, .15f, .15f, .00f, .35f, .70f, .00f, .65f } },
                { "MOONLIGHT", Body,{ .60f, .20f, .20f, .40f, .55f, .70f, .40f, .48f, .12f, .35f, .00f, .30f, .65f, .20f, .70f } },
                { "GONG", Body,     { .40f, .25f, .50f, .30f, .40f, .80f, .84f, .35f, .08f, .40f, .00f, .30f, .60f, .30f, .75f } } } },
 { "STRINGS", { { "FENCE", Wire,  { .75f, .10f, .20f, .40f, .30f, .40f, .10f, .55f, .20f, .25f, .00f, .25f, .55f, .20f, .45f } },
                { "CELLO", Wire,  { .85f, .05f, .00f, .20f, .35f, .35f, .05f, .40f, .30f, .35f, .00f, .20f, .30f, .45f, .40f } },
                { "HARP", Wire,   { .00f, .10f, .80f, .55f, .05f, .60f, .10f, .60f, .10f, .20f, .00f, .20f, .60f, .10f, .65f } },
                { "ORCHESTRA", Chord, { .75f, .20f, .10f, .35f, .45f, .50f, .62f, .52f, .25f, .30f, .00f, .30f, .70f, .30f, .60f } },
                { "SITAR", Wire,  { .20f, .15f, .70f, .50f, .10f, .55f, .70f, .62f, .10f, .15f, .00f, .25f, .50f, .15f, .50f } },
                { "HAYWIRE", Wire,{ .55f, .45f, .25f, .65f, .35f, .45f, .85f, .50f, .22f, .30f, .00f, .50f, .70f, .20f, .55f } } } },
 { "DEEP",    { { "BULL", Body,     { .60f, .20f, .10f, .25f, .45f, .55f, .24f, .25f, .25f, .40f, .10f, .25f, .35f, .85f, .40f } },
                { "CELLAR", Wire, { .50f, .40f, .00f, .20f, .55f, .60f, .20f, .20f, .30f, .45f, .00f, .30f, .40f, .75f, .55f } },
                { "SWAMP", Body,    { .30f, .60f, .15f, .15f, .50f, .55f, .15f, .28f, .40f, .35f, .30f, .50f, .50f, .65f, .50f } },
                { "THUNDER", Omen,  { .50f, .70f, .60f, .15f, .50f, .60f, .10f, .20f, .30f, .50f, .00f, .30f, .45f, .80f, .60f } },
                { "TRACTOR", Omen,  { .85f, .60f, .70f, .60f, .20f, .40f, .30f, .35f, .30f, .40f, .20f, .20f, .30f, .70f, .30f } },
                { "NIGHT", Chord,   { .50f, .35f, .00f, .30f, .60f, .70f, .20f, .22f, .25f, .40f, .00f, .30f, .55f, .60f, .70f } } } },
 { "RAIN",    { { "DRIZZLE", Body,  { .20f, .20f, .75f, .92f, .35f, .55f, .34f, .60f, .20f, .22f, .00f, .40f, .75f, .10f, .65f } },
                { "HAIL", Body,     { .10f, .15f, .85f, .98f, .20f, .50f, .56f, .72f, .18f, .18f, .00f, .45f, .80f, .00f, .60f } },
                { "ROOF", Wire,   { .25f, .20f, .80f, .90f, .30f, .50f, .20f, .55f, .18f, .28f, .00f, .35f, .70f, .20f, .60f } },
                { "MONSOON", Chord, { .35f, .50f, .70f, .95f, .45f, .60f, .55f, .50f, .22f, .30f, .00f, .40f, .75f, .25f, .75f } },
                { "WIND", Body,     { .00f, .90f, .00f, .80f, .60f, .60f, .27f, .50f, .30f, .30f, .15f, .70f, .85f, .10f, .70f } },
                { "PUDDLE", Body,   { .30f, .30f, .60f, .85f, .40f, .55f, .28f, .38f, .28f, .40f, .25f, .45f, .60f, .35f, .55f } } } },
 { "WEIRD",   { { "UFO", Omen,      { .45f, .75f, .70f, .80f, .35f, .50f, .55f, .50f, .30f, .85f, .00f, .60f, .85f, .15f, .65f } },
                { "MAD VET", Body,  { .55f, .60f, .35f, .70f, .25f, .45f, .92f, .60f, .20f, .50f, .40f, .90f, .80f, .10f, .55f } },
                { "HICCUP", Wire, { .20f, .35f, .75f, .88f, .10f, .35f, .92f, .60f, .25f, .60f, .60f, .70f, .60f, .20f, .45f } },
                { "MOOTANT", Omen,  { .90f, .70f, .60f, .50f, .30f, .45f, .75f, .55f, .30f, .60f, .85f, .50f, .70f, .40f, .50f } },
                { "SPACE COW", Body,{ .50f, .50f, .20f, .60f, .50f, .70f, .12f, .55f, .15f, .50f, .70f, .85f, .95f, .30f, .90f } },
                { "MILKTANK", Body, { .65f, .35f, .30f, .35f, .30f, .60f, .66f, .40f, .10f, .45f, .20f, .60f, .55f, .50f, .80f } } } } };
struct Mood { const char* name; float d[15]; };
const Mood moods[10] = {
 { "PLAIN",   {} },
 { "DARK",    { 0, 0, 0, -.08f, 0, .05f, 0, -.18f, .05f, .06f, 0, 0, 0, .12f, 0 } },
 { "BRIGHT",  { 0, .05f, .05f, .08f, 0, 0, 0, .20f, -.04f, -.08f, 0, 0, .05f, -.08f, 0 } },
 { "BREATHY", { -.22f, .28f, 0, .12f, .04f, 0, 0, .05f, .08f, 0, 0, .08f, .05f, 0, 0 } },
 { "SLEEPY",  { 0, 0, -.15f, 0, .22f, .20f, 0, -.05f, -.05f, 0, 0, -.05f, 0, 0, .10f } },
 { "TIPSY",   { 0, 0, 0, 0, 0, 0, 0, 0, 0, .05f, .05f, .40f, .10f, 0, 0 } },
 { "HUNGRY",  { .12f, .05f, .28f, .05f, -.16f, -.12f, 0, .08f, 0, 0, 0, 0, -.10f, .05f, -.10f } },
 { "LOST",    { 0, 0, 0, .04f, .08f, .15f, 0, 0, -.06f, 0, 0, .15f, .25f, -.05f, .30f } },
 { "TALKING", { .05f, 0, 0, 0, -.05f, 0, 0, .06f, 0, 0, .45f, 0, 0, 0, -.05f } },
 { "HEAVY",   { .10f, 0, .05f, -.05f, -.05f, 0, 0, -.10f, .04f, 0, 0, -.10f, -.15f, .40f, -.08f } } };
}

String MilkProcessor::bankName (int b) const { return banks[b].name; }
int MilkProcessor::numPresets() const { return numKept; }
int MilkProcessor::bankOf (int i) const { return kept[i].grid / 60; }
String MilkProcessor::presetTitle (int i) const { const int q = kept[i].grid; return String (moods[q % 60 / 6].name) + " " + banks[q / 60].s[q % 6].name; }
void MilkProcessor::applyPreset (int i)
{
    const int q = kept[i].grid; const auto& s = banks[q / 60].s[q % 6]; const auto& m = moods[q % 60 / 6]; setParam ("mode", (float) s.mode);
    for (int k = 0; k < 15; ++k) setParam (pid (k), jlimit (0.0f, 1.0f, s.v[k] + m.d[k])); setParam ("level", (float) kept[i].level / 100.0f); setParam ("tune", 0);
    quietSound = Decibels::decibelsToGain (-kept[i].down); quietMods = 1.0f;
    // Einige Stimmungen und zwei schraege Klaenge bringen ihren Zustand mit
    const int mood = q % 60 / 6; const String name = s.name; setParam ("drunk", mood == 5 ? .5f : name == "MAD VET" ? .4f : 0); setParam ("stoned", mood == 4 ? .45f : name == "MILKTANK" ? .35f : 0); setParam ("spaced", mood == 7 ? .5f : name == "SPACE COW" ? .6f : 0);
}
static constexpr float loudest = 0.66f;   // -3,6 dB, etwas Luft bis -3
void MilkProcessor::randomise()
{
    static const StringArray a { "LAZY", "COSMIC", "FOGGY", "WEIGHTLESS", "LUNAR", "CREAMY", "DISTANT", "HOLLOW", "VELVET", "STARRY", "WANDERING", "OUTER" }, n { "PASTURE", "NEBULA", "BUTTERMILK", "HERD", "COMET", "BARN", "CLOVER", "ECLIPSE", "YOGURT", "MOONCALF", "ORBIT", "UDDER" };
    auto chance = [this] (float q) { return random.nextFloat() < q; }; static const int modes[] = { Body, Body, Body, Body, Wire, Wire, Chord, Chord, Omen }; const int m = modes[random.nextInt (9)]; setParam ("mode", (float) m); float v[15];
    v[Bow] = chance (0.8f) ? in (.3f, .85f) : 0; v[Blow] = chance (0.75f) ? in (.15f, .75f) : 0; v[Strike] = chance (0.5f) ? in (.15f, .8f) : 0; if (v[Bow] + v[Blow] < 0.3f) v[Bow] = 0.6f; v[Texture] = in (0, 1); v[Attack] = in (.1f, .6f); v[Release] = in (.35f, .75f);
    v[Shape] = m == Body ? (chance (0.55f) ? in (.22f, .36f) : in (.05f, .9f)) : in (0, .95f); v[Light] = in (.25f, .7f); v[Damp] = in (.08f, .45f); v[Spot] = in (.1f, .7f); v[Moo] = chance (0.45f) ? in (.2f, 1) : 0; v[Stray] = in (.1f, .75f); v[Herd] = in (.2f, .95f); v[Bull] = chance (0.6f) ? in (.1f, .7f) : 0; v[Space] = in (.35f, .9f);
    for (int k = 0; k < 15; ++k) setParam (pid (k), v[k]); for (auto* id : { "drunk", "stoned", "spaced" }) setParam (id, chance (0.3f) ? in (.2f, .7f) : 0); setParam ("level", .75f); presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
    quietMods = 1.0f; quietSound = jmin (1.0f, loudest / chordPeak());
}
// Neue Modulationen koennen lauter werden als der Klang darunter. CLEAR nimmt das wieder zurueck
void MilkProcessor::modsChanged (bool rolled) { quietMods = rolled ? jmin (1.0f, loudest / (chordPeak() * quietSound.load())) : 1.0f; }

// Die Teiltoene treffen sich bei jedem Anschlag anders, das macht bis zu 6 dB aus. Darum mehrere Anschlaege zugleich, der lauteste zaehlt
float MilkProcessor::chordPeak (int tries)
{
    std::vector<std::unique_ptr<MilkProcessor>> copies; std::vector<std::thread> work; std::vector<float> top ((size_t) tries, 1.0e-3f);
    for (int i = 0; i < tries; ++i)
    {
        copies.push_back (std::make_unique<MilkProcessor>()); auto& t = *copies.back(); for (auto* q : getParameters()) if (auto* w = dynamic_cast<AudioProcessorParameterWithID*> (q)) t.apvts.getParameter (w->paramID)->setValueNotifyingHost (q->getValue());
        for (auto* id : { "hold", "say", "glide", "tune" }) t.setParam (id, 0); t.setParam ("master", .75f); t.setParam ("on", 1); t.quietSound = 1.0f; t.quietMods = 1.0f; t.prepareToPlay (48000, 512);
    }
    for (int i = 0; i < tries; ++i) work.emplace_back ([&t = *copies[(size_t) i], &most = top[(size_t) i], start = 24 + 17 * i]
    {
        AudioBuffer<float> b (2, 512); for (int k = 0; k < start + 281; ++k) { MidiBuffer m; for (int note : { 48, 55, 60, 64 }) { if (k == start) m.addEvent (MidiMessage::noteOn (1, note, (uint8) 100), 0); if (k == start + 210) m.addEvent (MidiMessage::noteOff (1, note), 0); } b.clear(); t.processBlock (b, m); most = jmax (most, b.getMagnitude (0, 512)); }
    });
    for (auto& w : work) w.join(); return *std::max_element (top.begin(), top.end());
}

AudioProcessorEditor* MilkProcessor::createEditor() { return new MilkEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MilkProcessor(); }
