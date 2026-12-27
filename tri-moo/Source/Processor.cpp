#include "Processor.h"
#include "Editor.h"
using namespace juce;
using namespace trimoo;

static const char* const knobNames[kPerCow] = { "Tune", "Harmo", "Timbre", "Morph", "Decay", "Aux", "Color", "Level" };
const StringArray& TriProcessor::own()
{
    static const StringArray a = [] { StringArray s; for (auto* c : kCowNames) for (auto* k : knobNames) s.add (String (c) + " " + String (k).toUpperCase()); s.add ("FILTER"); s.add ("DRIVE"); for (auto* c : kCowNames) s.add (String (c) + " PAN"); s.add ("WIDE"); return s; }(); return a;
}

static CowProcessor::Layout makeLayout()
{
    using P = CowProcessor; P::Layout l; auto list = [] (auto& names) { StringArray a; for (auto* n : names) a.add (n); return a; };
    const auto sounds = list (kSoundNames), dirs = list (kDirNames), speeds = list (kSpeedNames), ears = list (kEarNames), modes = list (kModeNames), roots = list (kRootNames); StringArray scales; for (auto& s : kScale) scales.add (s.name);
    const float def[kPerCow] = { 0, 0.5f, 0.5f, 0.5f, 0.4f, 0, 0.5f, 0.75f };
    for (int c = 0; c < kCows; ++c)
    {
        const String n = String (kCowNames[c]).substring (0, 1) + String (kCowNames[c]).substring (1).toLowerCase() + " "; auto id = [c] (const char* w) { return TriProcessor::cid (c, w); };
        for (int k = 0; k < kPerCow; ++k)
            if (k == Tune) l.add (std::make_unique<AudioParameterInt> (ParameterID { id ("Tune"), 1 }, n + "Tune", -24, 24, 0, AudioParameterIntAttributes().withLabel ("st")));
            else P::knob (l, id (knobNames[k]), n + knobNames[k], def[k]);
        P::knob (l, id ("Pan"), n + "Pan", kPanHome[c]);
        for (int s = 0; s < kSlots; ++s) P::choice (l, TriProcessor::slotId (c, s), n + "Sound " + String (s + 1), sounds, (c * 6 + s * 5) % kSounds);
        for (int s = 0; s < kSlots; ++s) P::flag (l, TriProcessor::activeId (c, s), n + "Slot " + String (s + 1), s == 0);
        P::flag (l, id ("On"), n + "On", true); P::flag (l, id ("Seq"), n + "Seq", true); P::flag (l, id ("Cud"), n + "Cud", false); P::flag (l, id ("Lock"), n + "Lock", false);
        P::choice (l, id ("Dir"), n + "Direction", dirs, 0); P::choice (l, id ("Speed"), n + "Speed", speeds, 1); P::choice (l, id ("Ear"), n + "Listen", ears, 0);
        l.add (std::make_unique<AudioParameterInt> (ParameterID { id ("Steps"), 1 }, n + "Steps", 1, kSteps, kSteps));
    }
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "filter", 1 }, "Filter", NormalisableRange<float> (0, 1), 1.0f, AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (cutoffHz (v))); })));
    P::knob (l, "drive", "Drive", 0); P::knob (l, "chase", "Chase", 0); P::knob (l, "swing", "Swing", 0); P::knob (l, "wide", "Wide", 0);
    P::choice (l, "mode", "Mode", modes, Split); P::choice (l, "scale", "Scale", scales, 0); P::choice (l, "root", "Root", roots, 0); P::flag (l, "run", "Run", false); P::flag (l, "on", "On", true);
    P::addMods (l, TriProcessor::own(), { Harmo, 8 + Timbre, Timbre, 16 + Morph, 8 + Morph, 24, 16 + Timbre, 16 + Harmo });
    return l;
}

TriProcessor::TriProcessor() : CowProcessor (makeLayout(), "TRIMOO", own(), 1u << Tune | 1u << (8 + Tune) | 1u << (16 + Tune))
{
    auto raw = [this] (const String& id) { auto* q = apvts.getRawParameterValue (id); jassert (q); return q; };
    for (int c = 0; c < 3; ++c)
    {
        auto& q = p[c]; for (int s = 0; s < 4; ++s) { q.sound[s] = raw (slotId (c, s)); q.active[s] = raw (activeId (c, s)); } for (int k = 0; k < kPerCow; ++k) q.v[k] = raw (cid (c, knobNames[k]));
        pan[c] = raw (cid (c, "Pan")); q.on = raw (cid (c, "On")); q.seq = raw (cid (c, "Seq")); q.cud = raw (cid (c, "Cud")); q.lock = raw (cid (c, "Lock")); q.dir = raw (cid (c, "Dir")); q.speed = raw (cid (c, "Speed")); q.ear = raw (cid (c, "Ear")); q.length = raw (cid (c, "Steps"));
    }
    filter = raw ("filter"); drive = raw ("drive"); chase = raw ("chase"); swing = raw ("swing"); wide = raw ("wide"); mode = raw ("mode"); scale = raw ("scale"); root = raw ("root"); run = raw ("run"); on = raw ("on");
    loadPreset (0);
}

Settings TriProcessor::settings() const
{
    Settings s; auto at = [] (std::atomic<float>* v, int lo, int hi) { return jlimit (lo, hi, roundToInt (v->load())); }; auto yes = [] (std::atomic<float>* v) { return v->load() > 0.5f; };
    for (int c = 0; c < 3; ++c)
    {
        auto& q = p[c]; auto& d = s.cow[c]; bool any = false; for (int k = 0; k < 4; ++k) { d.sound[k] = at (q.sound[k], 0, kSounds - 1); d.active[k] = yes (q.active[k]); any = any || d.active[k]; } if (! any) d.active[0] = true;
        for (int k = 0; k < kPerCow; ++k) d.v[(size_t) k] = k == Tune ? q.v[k]->load() / 48.0f + 0.5f : q.v[k]->load();
        d.pan = pan[c]->load(); d.slot = slot[(size_t) c].load(); d.on = yes (q.on); d.seq = yes (q.seq) && yes (run);   // RUN aus: alle Kuehe haengen an den Tasten
         d.cud = yes (q.cud); d.lock = yes (q.lock); d.dir = at (q.dir, 0, 3); d.speed = at (q.speed, 0, 3); d.ear = at (q.ear, 0, 2); d.length = at (q.length, 1, kSteps);
    }
    s.filter = filter->load(); s.drive = drive->load(); s.chase = chase->load(); s.swing = swing->load(); s.wide = wide->load(); s.mode = at (mode, 0, 2); s.scale = at (scale, 0, kScales - 1); s.root = at (root, 0, 11); s.run = yes (run); s.on = yes (on); return s;
}

void TriProcessor::prepareToPlay (double sr, int) { rate = sr; engineMod.prepare (numOwn, pitchMask); chunkPos = 0; modAt = 0; envelope = 0; current.fill (0); engine.prepare (sr); setLatencySamples (engine.latency()); }

void TriProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = audio.getNumSamples(); if (total == 0 || audio.getNumChannels() == 0) { midi.clear(); return; }
    keyboard.processNextMidiBuffer (midi, 0, total, true);
    double bpm = 120, ppq = 0; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) bpm = jlimit (10.0, 999.0, *b); if (auto x = q->getPpqPosition()) { ppq = *x; playing = q->getIsPlaying(); } }
    const auto s = settings(); const auto m = modSettings (true); const double perSample = bpm / 60.0 / rate; audio.clear(); auto next = midi.cbegin();
    float l[trimoo::Engine::chunk], r[trimoo::Engine::chunk]; const bool stereo = audio.getNumChannels() > 1; const float fall = (float) std::exp (-trimoo::Engine::chunk / (0.08 * rate));
    for (int at = 0; at < total;)
    {
        const int n = jmin (trimoo::Engine::chunk - chunkPos, total - at);
        for (; next != midi.cend() && (*next).samplePosition < at + n; ++next) { const auto e = (*next).getMessage(); if (e.isNoteOn()) engine.noteOn (e.getNoteNumber(), e.getFloatVelocity(), s); else if (e.isNoteOff()) engine.noteOff (e.getNoteNumber()); else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allNotesOff(); }
        if (chunkPos == 0 && (modAt ^= 1))
        {
            engineMod.process (2.0 * trimoo::Engine::chunk / rate, m, { playing, ppq + at * perSample, bpm }, jmin (1.0f, envelope));
            for (int t = 0; t < numOwn; ++t) offsets[(size_t) t].store (current[(size_t) t] = engineMod.offset (t), std::memory_order_relaxed);
        }
        engine.process (l, r, n, s, { playing, ppq + at * perSample, bpm }, current.data()); for (int c = 0; c < 3; ++c) if (engine.fresh[c]) engineMod.hit (c);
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
bool TriProcessor::loadDx7 (int bank, const MemoryBlock& f)
{
    auto* d = static_cast<const uint8*> (f.getData()); const size_t n = f.getSize();
    for (size_t i = 0; i + 4102 <= n; ++i) if (d[i] == 0xf0 && d[i + 1] == 0x43 && (d[i + 2] & 0xf0) == 0 && d[i + 3] == 9 && d[i + 4] == 0x20 && d[i + 5] == 0) { for (size_t k = 0; k < 4096; ++k) if (d[i + 6 + k] > 127) return false; setBank (bank, d + i + 6); patternTouched(); return true; }
    if (n == 4096) { for (size_t k = 0; k < n; ++k) if (d[k] > 127) return false; setBank (bank, d); patternTouched(); return true; }   // ohne Kopf
    return false;
}
String TriProcessor::patchName (int bank, float harmo) const { const int i = jlimit (0, 31, (int) (harmo * 1.02f * 32)); const auto* q = patches (bank) + i * 128 + 118; String t; for (int k = 0; k < 10; ++k) t << String::charToString ((juce_wchar) jlimit (32, 126, (int) q[k])); return String (i + 1) + " " + t.trim().toUpperCase(); }

void TriProcessor::saveExtra (ValueTree& s) const
{
    String t; for (int i = 0; i < Pattern::size; ++i) t << String::toHexString ((int) engine.pattern.raw (i, false)) << "," << String::toHexString ((int) engine.pattern.raw (i, true)) << ";"; s.setProperty ("pattern", t, nullptr);
    for (int c = 0; c < 3; ++c) { s.setProperty ("slot" + String (c + 1), slot[(size_t) c].load(), nullptr); if (bankText[(size_t) c].isNotEmpty()) s.setProperty ("dx7_" + String (c + 1), bankText[(size_t) c], nullptr); }
}
void TriProcessor::loadExtra (const ValueTree& s)
{
    StringArray a; a.addTokens (s.getProperty ("pattern").toString(), ";", ""); for (int i = 0; i < Pattern::size; ++i) engine.pattern.setRaw (i, (uint32) a[i].upToFirstOccurrenceOf (",", false, false).getHexValue32(), (uint32) a[i].fromFirstOccurrenceOf (",", false, false).getHexValue32());
    for (int c = 0; c < 3; ++c)
    {
        slot[(size_t) c] = jlimit (0, 3, (int) s.getProperty ("slot" + String (c + 1), 0)); MemoryOutputStream o; const auto t = s.getProperty ("dx7_" + String (c + 1)).toString();
        if (t.isNotEmpty() && Base64::convertFromBase64 (o, t) && o.getDataSize() == 4096) setBank (c, static_cast<const uint8*> (o.getData())); else { engine.bank[c] = nullptr; bankText[(size_t) c] = {}; }
    }
}

//==============================================================================
// 420 Presets: erstes Wort = Stimmung (10), zweites Wort = Herde (7 Baenke zu 6). Eine Herde besteht aus drei Teilen, einem je Kuh.
namespace
{
enum S { Vcf, Saws, Phase, Fold, Wave, Chip, Fm, FmBass, FmKeys, FmBell, Harm, Terra, Strg, Chord, Swarm, Form, Moo, Fence, Bell, Kick, Snare, Hat, Hail, Wind, No = -1 };
// Klaenge, Tune, HARMO TIMBRE MORPH DECAY AUX LEVEL, Schritte (X Akzent, x normal), Noten (hex), Slotwechsel, Laenge, Richtung, Tempo, Zuhoeren
struct Part { int s[3]; int tune; float h, t, m, d, a, l; const char *steps, *notes; int hop, len, dir, speed, ear; };
const Part bulls[] = {
 { { Kick, No, No },     -4, .30f, .35f, .30f, .45f, 0,    .86f, "X---x---X---x---", "0000000000000000", 0, 16, 0, 1, 0 },   // 0 gerade Kick
 { { Kick, No, No },     -4, .45f, .45f, .35f, .42f, .15f, .86f, "X--x--x-X--x-x--", "0000000000000000", 0, 16, 0, 1, 0 },   // 1 gebrochene Kick
 { { Kick, Vcf, No },    -4, .35f, .38f, .32f, .40f, 0,    .84f, "XxxxXxxxXxxxXxxx", "0000000100000020", 0xffff, 16, 0, 1, 0 },   // 2 Kick und Bass im Wechsel
 { { Vcf, No, No },       0, .55f, .28f, .35f, .34f, 0,    .84f, "X--x--x-X--x-xx-", "0000030000200530", 0, 16, 0, 1, 0 },   // 3 Filterbass
 { { FmBass, No, No },    0, .20f, .45f, .35f, .40f, 0,    .80f, "X--x--x-x--x-xx-", "0000300000200530", 0, 16, 0, 1, 0 },   // 4 FM6-Bass
 { { Fold, No, No },      0, .20f, .35f, .30f, .36f, .20f, .78f, "X-x--x-xX--x-x-x", "0000050000300020", 0, 16, 0, 1, 0 },   // 5 Falter
 { { Fm, No, No },        0, .15f, .35f, .55f, .50f, .55f, .82f, "X-----x---X-----", "0000002000000000", 0, 16, 0, 1, 0 },   // 6 Dub-Bass
 { { Phase, No, No },     0, .25f, .50f, .30f, .32f, 0,    .82f, "-xXx-xXx-xXx-xXx", "0000000000000305", 0, 16, 0, 1, 0 },   // 7 Offbeat-Roller
 { { Kick, Snare, No },  -3, .35f, .40f, .35f, .40f, 0,    .84f, "X---X--x--x-X---", "0000400000004000", 0x1210, 16, 0, 1, 0 },   // 8 Kick und Snare
 { { Moo, No, No },       0, .60f, .35f, .30f, .55f, .10f, .84f, "X-------x-----x-", "0000000030000020", 0, 16, 0, 1, 0 },   // 9 brummt
 { { Terra, No, No },     0, .30f, .40f, .40f, .58f, 0,    .80f, "X-----x-----x---", "0000003000005000", 0, 16, 0, 1, 0 },   // 10 Gelaende
 { { Saws, No, No },      0, .52f, .30f, .40f, .60f, .20f, .80f, "X-------X-------", "0000000030000000", 0, 16, 0, 1, 0 },   // 11 lange Saegen
 { { Bell, Kick, No },    0, .25f, .30f, .35f, .45f, 0,    .82f, "X--x-x--X-x--x--", "0002040003010500", 0x0101, 12, 0, 1, 0 },   // 12 Holz und Fell
 { { Chip, No, No },      0, .10f, .30f, .20f, .28f, .30f, .78f, "XxxxX-x-XxxxX-xx", "0707070705050303", 0, 16, 0, 1, 0 } };   // 13 Spielhalle
const Part cows[] = {
 { { Chord, No, No },     0, .30f, .35f, .45f, .38f, 0,    .72f, "--x---X---x---x-", "0000000000300000", 0, 16, 0, 1, 0 },   // 0 Offbeat-Akkorde
 { { Chord, No, No },     0, .45f, .50f, .30f, .62f, .10f, .72f, "X-------x-------", "0000000030000000", 0, 16, 0, 1, 0 },   // 1 breite Akkorde
 { { FmKeys, No, No },    0, .10f, .45f, .50f, .45f, 0,    .74f, "x-x-X--x-x--X-x-", "2045032014250310", 0, 16, 0, 1, 0 },   // 2 E-Piano
 { { Fence, No, No },     0, .40f, .50f, .55f, .55f, 0,    .82f, "X-xx-x-x-xx-x-x-", "0352073503572035", 0, 14, 0, 1, 0 },   // 3 Zaundraht
 { { Fence, Moo, No },    0, .35f, .45f, .60f, .50f, .15f, .82f, "x-X--xx-x--Xx-x-", "2053427135042531", 0x0820, 12, 0, 1, 0 },   // 4 Draht und Muh
 { { Wave, No, No },      0, .40f, .45f, .35f, .34f, 0,    .74f, "xxXxx-xxXxx-xxXx", "0357035702470247", 0, 16, 0, 1, 0 },   // 5 Arpeggio
 { { Strg, No, No },      0, .35f, .55f, .50f, .72f, 0,    .74f, "X---------------", "0000000000000000", 0, 16, 0, 0, 0 },   // 6 Flaeche
 { { Form, No, No },      0, .40f, .45f, .55f, .36f, .20f, .74f, "--Xx--x---Xx-x--", "0053002000350200", 0, 15, 0, 1, 0 },   // 7 Formanten
 { { Harm, No, No },      0, .35f, .35f, .45f, .42f, .30f, .74f, "x--x--X--x--x-x-", "0003005002003050", 0, 12, 0, 1, 0 },   // 8 Orgel
 { { Phase, Fold, No },   0, .35f, .55f, .45f, .30f, 0,    .72f, "x-xxX-x-xx-xX--x", "0235005320530027", 0x1010, 16, 0, 1, 0 },   // 9 Saeure
 { { Swarm, No, No },     0, .35f, .45f, .60f, .66f, .20f, .72f, "X-----------x---", "0000000000005000", 0, 16, 0, 1, 0 },   // 10 Schwarm
 { { Snare, Snare, Hail }, 0, .45f, .45f, .40f, .34f, 0,   .74f, "----X-------X--x", "2222222222222225", 0x8000, 16, 0, 1, 0 },   // 11 Snare
 { { Moo, Form, No },     0, .75f, .50f, .40f, .42f, 0,    .78f, "x---X--x--x---x-", "2003500200700030", 0x0480, 16, 0, 1, 0 },   // 12 Gespraech
 { { Saws, Vcf, No },     0, .56f, .45f, .35f, .32f, 0,    .72f, "X--x--x---x-x---", "7005003000207000", 0x0400, 16, 0, 1, 0 },   // 13 Stab
 { { Terra, Wave, No },   0, .55f, .40f, .60f, .48f, 0,    .72f, "x--X-x--x-X--x-x", "0050203005070302", 0x0408, 13, 0, 1, 0 },   // 14 Landschaft
 { { Bell, No, No },    -12, .30f, .40f, .55f, .48f, 0,    .76f, "x-xX-xx-x-Xx-x-x", "0425031405230415", 0, 11, 0, 1, 0 } };   // 15 Marimba
const Part calves[] = {
 { { Hat, No, No },       0, .45f, .60f, .20f, .30f, 0,    .68f, "--X---X---X---Xx", "3333333333333333", 0, 16, 0, 1, 0 },   // 0 Offbeat-Hat
 { { Hat, No, No },       0, .30f, .65f, .22f, .26f, .20f, .66f, "x-Xxx-X-x-Xxx-Xx", "3335333353333353", 0, 16, 0, 1, 0 },   // 1 Shaker
 { { Bell, Hat, Hail },   0, .35f, .60f, .35f, .30f, 0,    .70f, "-xX-xx-Xx-xxx-x-", "4576235746573465", 0x0248, 10, 3, 1, 1 },   // 2 Kalb auf Abwegen
 { { FmBell, No, No },    0, .20f, .40f, .45f, .52f, 0,    .72f, "x--x--X--x---x--", "7053042075030520", 0, 13, 0, 1, 0 },   // 3 Glocken
 { { Hail, No, No },      0, .55f, .60f, .45f, .40f, 0,    .72f, "x-x-xX--x-xx-x-X", "2436251734265137", 0, 11, 3, 1, 0 },   // 4 Hagel
 { { Wind, No, No },      0, .40f, .55f, .55f, .38f, 0,    .66f, "----X-------X---", "4444444454444444", 0, 16, 0, 1, 0 },   // 5 Wind als Clap
 { { Chip, No, No },      0, .35f, .40f, .35f, .24f, 0,    .62f, "x-xX-x-xx-X-xx-x", "0357924703572479", 0, 16, 0, 2, 0 },   // 6 Pieptoene
 { { Bell, No, No },      0, .60f, .45f, .30f, .36f, 0,    .72f, "x--x--x-X--x-x--", "5002007030050200", 0, 7, 0, 1, 0 },   // 7 Cowbell
 { { Fence, No, No },     0, .55f, .60f, .45f, .40f, 0,    .78f, "-x--X-x--x-X--x-", "0204050703020507", 0, 9, 2, 1, 2 },   // 8 Echo-Zupfer
 { { Snare, Hat, No },    0, .50f, .50f, .25f, .26f, 0,    .68f, "x-xXx-xxX-xxx-Xx", "3333533333335333", 0x1108, 16, 0, 1, 0 },   // 9 Snare und Hat
 { { Phase, No, No },     0, .50f, .55f, .60f, .28f, 0,    .66f, "x-x-X-x-x-x-X-xx", "9753975397539754", 0, 16, 2, 1, 1 },   // 10 Zwitschern
 { { Moo, No, No },       0, .85f, .55f, .60f, .34f, 0,    .74f, "----x-----X---x-", "0000300000500070", 0, 16, 0, 1, 2 },   // 11 Kalb antwortet
 { { Harm, FmBell, No },  0, .25f, .55f, .30f, .46f, 0,    .70f, "X-x-x-X-x-x-X-x-", "7050305070902050", 0x0040, 12, 0, 1, 0 },   // 12 Spieluhr
 { { Hail, Wind, No },    0, .30f, .70f, .60f, .55f, .20f, .66f, "x-----x---x-----", "5000007000300000", 0x0440, 15, 3, 0, 0 },   // 13 Wetter
 { { Wave, No, No },      0, .60f, .55f, .55f, .30f, .10f, .66f, "xx-Xx-xx-Xx-xx-x", "7593047259304725", 0, 11, 0, 1, 1 },   // 14 Glitzer
 { { Swarm, Hail, No },   0, .20f, .60f, .20f, .24f, .30f, .66f, "x--xX--x-x--X-x-", "7027035070250730", 0x0010, 10, 3, 1, 1 } };   // 15 Fliegen
struct Herd { const char* name; int bull, cow, calf, mode, scale, root; float filter, drive, chase, swing; };
struct Bank { const char* name; Herd h[6]; };
const Bank banks[7] = {
 { "TECHNO",  { { "STAMPEDE", 0, 9, 1, Split, 0, 0, .92f, .20f, .55f, 0 }, { "SILO", 2, 7, 0, Split, 5, 2, .85f, .25f, .40f, 0 }, { "BUNKER", 0, 13, 5, Split, 2, 9, .80f, .35f, .60f, 0 }, { "MILKTANK", 7, 5, 0, Split, 0, 5, .88f, .20f, .30f, 0 }, { "TRACTOR", 5, 12, 9, Split, 5, 0, .84f, .45f, .35f, .08f }, { "BARBED WIRE", 0, 3, 2, Split, 0, 7, .95f, .25f, .50f, 0 } } },
 { "DUB",     { { "SWAMP", 6, 0, 13, Split, 2, 9, .70f, .10f, .40f, .18f }, { "FOG", 6, 1, 4, Split, 2, 2, .68f, .05f, .45f, .10f }, { "HAYLOFT", 0, 0, 8, Split, 4, 5, .74f, .12f, .65f, .12f }, { "CELLAR", 9, 8, 7, Split, 2, 0, .70f, .20f, .30f, .20f }, { "MOSS", 11, 0, 11, Split, 0, 7, .66f, .15f, .35f, .15f }, { "NIGHT SHIFT", 6, 7, 5, Split, 5, 4, .72f, .18f, .40f, .08f } } },
 { "HOUSE",   { { "BARN DANCE", 0, 0, 1, Split, 4, 9, .95f, .10f, .60f, .22f }, { "PORCH", 3, 2, 0, Split, 4, 2, .92f, .10f, .25f, .25f }, { "SUNDAY", 0, 2, 7, Split, 3, 5, .94f, .08f, .50f, .28f }, { "COWBOY BOOTS", 8, 8, 1, Split, 7, 7, .90f, .18f, .30f, .20f }, { "HAYSTACK", 4, 13, 9, Split, 0, 0, .92f, .15f, .35f, .16f }, { "GRANDMA", 0, 15, 0, Split, 1, 10, .90f, .10f, .55f, .24f } } },
 { "ELECTRO", { { "ROBOT HERD", 1, 9, 9, Split, 5, 0, .92f, .28f, .35f, 0 }, { "ARCADE", 13, 5, 6, Split, 0, 9, .96f, .15f, .20f, 0 }, { "DAIRY 2000", 8, 13, 1, Split, 2, 4, .90f, .25f, .40f, 0 }, { "CATTLE GRID", 4, 7, 2, Split, 0, 2, .94f, .30f, .25f, .05f }, { "SPARKPLUG", 5, 5, 6, Pass, 0, 7, .90f, .35f, .10f, 0 }, { "CHROME UDDER", 7, 12, 9, Split, 5, 5, .88f, .32f, .30f, 0 } } },
 { "TRIBAL",  { { "CAMPFIRE", 12, 15, 4, Split, 0, 0, .90f, .12f, .20f, .15f }, { "RIVERBED", 1, 3, 8, Split, 0, 9, .92f, .10f, .30f, .12f }, { "BAREFOOT", 0, 15, 7, Split, 1, 5, .88f, .10f, .45f, .20f }, { "WOODEN HOOF", 12, 11, 2, Split, 0, 2, .94f, .18f, .20f, .10f }, { "DUST", 1, 4, 1, Split, 7, 4, .90f, .15f, .35f, .18f }, { "PROCESSION", 12, 8, 7, Split, 4, 7, .86f, .12f, .15f, .10f } } },
 { "DREAM",   { { "MILKY WAY", 11, 6, 3, Split, 2, 9, .86f, 0, .10f, 0 }, { "MEADOW", 10, 1, 12, Split, 3, 0, .88f, 0, .15f, .10f }, { "MORNING DEW", 6, 2, 3, Split, 1, 5, .90f, 0, .10f, .12f }, { "CLOUDS", 11, 10, 13, Split, 4, 2, .80f, .05f, .10f, 0 }, { "LULLABY", 9, 8, 12, Pass, 3, 7, .84f, 0, 0, .15f }, { "AURORA", 10, 6, 14, Split, 8, 4, .88f, 0, .10f, 0 } } },
 { "WEIRD",   { { "TALKING COW", 9, 12, 11, Pass, 0, 0, .95f, .10f, 0, .10f }, { "THREE IDIOTS", 12, 4, 2, Pass, 0, 5, .95f, .15f, 0, .20f }, { "FLY TRAP", 5, 14, 15, Split, 8, 2, .92f, .25f, .30f, 0 }, { "MAD VET", 13, 12, 4, Split, 5, 9, .90f, .40f, .25f, 0 }, { "MOONSHINE", 10, 14, 14, Split, 6, 7, .88f, .20f, .20f, .25f }, { "UFO", 11, 10, 6, Stack, 8, 0, .85f, .15f, 0, 0 } } } };
struct Mood { const char* name; float timbre, morph, decay, filter, drive, swing, aux; int special; };
const Mood moods[10] = { { "PLAIN", 0, 0, 1, 0, 0, 0, 0, 0 }, { "DARK", -.14f, 0, 1.05f, -.20f, .04f, 0, .05f, 0 }, { "SHINY", .16f, .05f, .95f, .10f, 0, 0, 0, 0 }, { "TIPSY", 0, .04f, 1, 0, 0, .25f, 0, 1 }, { "NERVOUS", .06f, 0, .72f, .04f, .05f, 0, 0, 2 },
 { "SLEEPY", -.06f, .08f, 1.45f, -.08f, 0, .05f, 0, 3 }, { "RUDE", .08f, .05f, .95f, 0, .42f, 0, 0, 0 }, { "HOLLOW", 0, -.05f, 1, 0, 0, 0, .55f, 0 }, { "HUNGRY", .03f, .03f, 1, 0, .03f, .08f, 0, 4 }, { "POLITE", -.03f, 0, .9f, -.03f, 0, .04f, 0, 5 } };
}

String TriProcessor::bankName (int b) const { return banks[b].name; }
String TriProcessor::presetTitle (int i) const { return String (moods[i % perBank / 6].name) + " " + banks[i / perBank].h[i % 6].name; }
void TriProcessor::applyPreset (int i)
{
    const auto& h = banks[i / perBank].h[i % 6]; const auto& m = moods[i % perBank / 6]; const Part* parts[] = { &bulls[h.bull], &cows[h.cow], &calves[h.calf] }; auto lim = [] (float v) { return jlimit (0.0f, 1.0f, v); };
    for (int c = 0; c < 3; ++c)
    {
        const auto& q = *parts[c]; const bool drum = q.s[0] == Kick || q.s[0] == Snare || q.s[0] == Hat; int used = 0; for (int s = 0; s < 3; ++s) used += q.s[s] >= 0;
        for (int s = 0; s < 4; ++s) { setParam (slotId (c, s), (float) (s < used ? q.s[s] : (q.s[0] + 5 + 6 * s) % kSounds)); setParam (activeId (c, s), s < used ? 1.0f : 0.0f); }
        const float v[] = { (float) q.tune, q.h, lim (q.t + m.timbre * (drum ? 0.6f : 1.0f)), lim (q.m + m.morph), jmin (0.9f, q.d * m.decay), lim (q.a + m.aux * (drum ? 0.5f : 1.0f)), 0.5f, q.l }; for (int k = 0; k < kPerCow; ++k) setParam (cid (c, knobNames[k]), v[k]);
        int dir = q.dir, speed = q.speed, ear = q.ear; if (m.special == 1 && c == 2) dir = 3; if (m.special == 2 && c == 2) speed = 2; if (m.special == 3 && c > 0) speed = 0; if (m.special == 5 && c > 0) ear = c == 1 ? 2 : 1;
        setParam (cid (c, "On"), 1); setParam (cid (c, "Cud"), m.special == 4 && c > 0 ? 1.0f : 0.0f); setParam (cid (c, "Lock"), 0); setParam (cid (c, "Dir"), (float) dir); setParam (cid (c, "Speed"), (float) speed); setParam (cid (c, "Ear"), (float) ear); setParam (cid (c, "Steps"), (float) q.len); slot[(size_t) c] = 0;
        for (int s = 0; s < kSteps; ++s) { Cell a; a.on = q.steps[s] != '-'; a.accent = q.steps[s] == 'X'; a.hop = q.hop >> s & 1; a.note = CharacterFunctions::getHexDigitValue ((juce_wchar) (uint8) q.notes[s]); engine.pattern.set (c, s, a); }
    }
    // Breite je Bank: Techno schmal, Dream weit. BULL bleibt in der Mitte, COW und CALF tauschen von Herde zu Herde die Seite
    static const float spread[7] = { .10f, .16f, .14f, .20f, .22f, .20f, .30f }, width[7] = { .12f, .45f, .25f, .20f, .28f, .60f, .50f }; const int b = i / perBank; const float side = i % 2 ? spread[b] : -spread[b];
    setParam (cid (0, "Pan"), 0.5f); setParam (cid (1, "Pan"), 0.5f + side * 0.8f); setParam (cid (2, "Pan"), 0.5f - side); setParam ("wide", width[b]);
    setParam ("filter", lim (h.filter + m.filter)); setParam ("drive", lim (h.drive + m.drive)); setParam ("chase", h.chase); setParam ("swing", lim (h.swing + m.swing)); setParam ("mode", (float) (m.special == 5 ? (int) Split : h.mode)); setParam ("scale", (float) h.scale); setParam ("root", (float) h.root);
}

void TriProcessor::randomise()
{
    static const StringArray a { "MUDDY", "TANGLED", "NOSY", "CURLY", "SILKY", "GRUMPY", "FUZZY", "WOBBLY", "LOOPY", "GREASY", "CROOKED", "SPICY" }, n { "TRIO", "BARNYARD", "HEIFER", "STEW", "GALLOP", "FLYSWATTER", "PASTURE", "MOOHAWK", "GOSSIP", "PICNIC", "HULLABALOO", "RODEO" };
    static const int pool[3][10] = { { Vcf, Phase, FmBass, Saws, Fold, Fm, Kick, Kick, Moo, Terra }, { FmKeys, Strg, Form, Harm, Wave, Chord, Moo, Swarm, Fence, Phase }, { FmBell, Chip, Wind, Hail, Fence, Bell, Snare, Hat, Hat, Harm } }; auto dice = [this] (int k) { return random.nextInt (k); }; auto chance = [this] (float q) { return random.nextFloat() < q; };
    for (int c = 0; c < 3; ++c)
    {
        if (value (cid (c, "Lock")) > 0.5f) continue; std::vector<int> pick (std::begin (pool[c]), std::end (pool[c])); for (int i = 9; i > 0; --i) std::swap (pick[(size_t) i], pick[(size_t) dice (i + 1)]);
        const int used = chance (0.5f) ? 1 : 2 + dice (2); for (int s = 0; s < 4; ++s) { setParam (slotId (c, s), (float) pick[(size_t) s]); setParam (activeId (c, s), s < used ? 1.0f : 0.0f); } slot[(size_t) c] = 0; const bool drum = pick[0] == Kick || pick[0] == Snare || pick[0] == Hat;
        setParam (cid (c, "Tune"), chance (0.8f) ? 0.0f : (float) (dice (2) ? 7 : -5)); setParam (cid (c, "Harmo"), in (0.05f, 0.95f)); setParam (cid (c, "Timbre"), in (0.2f, 0.85f)); setParam (cid (c, "Morph"), drum ? in (0.15f, 0.5f) : in (0.1f, 0.9f)); setParam (cid (c, "Decay"), in (0.22f, 0.62f)); setParam (cid (c, "Aux"), chance (0.35f) ? in (0.15f, 0.9f) : 0.0f); setParam (cid (c, "Color"), chance (0.7f) ? 0.5f : in (0.1f, 0.9f)); setParam (cid (c, "Level"), c == 0 ? 0.84f : c == 1 ? 0.74f : 0.70f);
        const int dirs[] = { 0, 0, 0, 0, 2, 3 }, speeds[] = { 1, 1, 1, 1, 0, 2, 3 }, ears[] = { 0, 0, 1, 2 }, lens[] = { 16, 16, 12, 10, 9, 7, 14, 5 }; setParam (cid (c, "On"), 1); setParam (cid (c, "Dir"), (float) dirs[dice (6)]); setParam (cid (c, "Speed"), (float) (c ? speeds[dice (7)] : 1)); setParam (cid (c, "Ear"), (float) (c ? ears[dice (4)] : 0)); setParam (cid (c, "Steps"), (float) (c ? lens[dice (8)] : dice (4) ? 16 : 12));
        setParam (cid (c, "Pan"), c == 0 ? 0.5f : in (0.15f, 0.85f)); const float dense = in (0.35f, 0.65f), hop = used > 1 ? in (0.1f, 0.35f) : 0.0f; static const int low[] = { 0, 0, 0, 0, 1, 2, 3, 5 };
        for (int s = 0; s < kSteps; ++s) { Cell q; q.on = s == 0 || chance (dense + (s % 4 ? 0.0f : 0.2f)); q.accent = q.on && chance (s % 4 ? 0.15f : 0.55f); q.hop = chance (hop); q.note = c == 0 || drum ? low[dice (8)] : dice (8); if (q.on && chance (0.14f)) { const int k = dice (3); q.lock = 1 << k; q.value[(size_t) k] = random.nextFloat(); } engine.pattern.set (c, s, q); }
    }
    static const int modes[] = { Split, Split, Split, Split, Pass, Stack }; setParam ("mode", (float) modes[dice (6)]); setParam ("filter", in (0.7f, 1)); setParam ("drive", chance (0.5f) ? in (0, 0.5f) : 0.05f); setParam ("chase", in (0, 0.7f)); setParam ("swing", in (0, 0.35f)); setParam ("wide", in (0, 0.7f));
    presetName = a[dice (a.size())] + " " + n[dice (n.size())]; dirty = false;
}

// SEQ und RUN stellen Presets und RANDOM nicht um: wer mit Tasten spielt, bleibt bei den Tasten
void TriProcessor::leavePass() { if (value ("mode") > 1.5f) setParam ("mode", Split); }   // PASS war fuer die Tasten gewaehlt, der Sequencer beginnt mit SPLIT
void TriProcessor::switchSeq (int cow)
{
    const bool was = seqOn (cow); if (! was) leavePass(); if (! was && value ("run") < 0.5f) { for (int c = 0; c < 3; ++c) setParam (cid (c, "Seq"), c == cow ? 1.0f : 0.0f); setParam ("run", 1); } else setParam (cid (cow, "Seq"), was ? 0.0f : 1.0f); dirty = true;
}
void TriProcessor::switchRun()
{
    const bool was = value ("run") > 0.5f; if (! was) leavePass(); bool any = false; for (int c = 0; c < 3; ++c) any = any || value (cid (c, "Seq")) > 0.5f; if (! was && ! any) for (int c = 0; c < 3; ++c) setParam (cid (c, "Seq"), 1); setParam ("run", was ? 0.0f : 1.0f); dirty = true;
}

AudioProcessorEditor* TriProcessor::createEditor() { return new TriEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TriProcessor(); }
