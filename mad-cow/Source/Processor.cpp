#include "Processor.h"
#include "Editor.h"
using namespace juce;

const StringArray& MadProcessor::own() { static const StringArray a = [] { StringArray s; for (int i = 1; i < 7; ++i) s.add ("AMT " + String (i)); for (int i = 1; i < 7; ++i) s.add ("CHR " + String (i)); s.addArray (StringArray { "MAD", "DIRT", "MIX", "OUT", "SUB KEEP" }); return s; }(); return a; }

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; StringArray types; for (auto* n : mad::kTypeNames) types.add (n);
    for (int i = 0; i < 6; ++i) { const String n = "Pedal " + String (i + 1) + " "; auto id = [i] (const char* w) { return MadProcessor::slotId (w, i); }; P::choice (l, id ("type"), n + "Type", types, i % 5); P::knob (l, id ("amt"), n + "Amount", 0.5f); P::knob (l, id ("chr"), n + "Character", 0.5f); P::flag (l, id ("on"), n + "On", i < 3); }
    P::knob (l, "mad", "Mad", 0.5f); P::knob (l, "dirt", "Dirt", 0.3f);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sub", 1 }, "Sub Keep", NormalisableRange<float> (0, 1), 0.35f, AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return v < 0.03f ? String ("Off") : String (roundToInt (mad::subHz (v))); })));
    P::knob (l, "mix", "Mix", 1);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Out", NormalisableRange<float> (0, 1), 0.5f, AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return String ((v - 0.5f) * 24, 1); })));
    P::flag (l, "on", "On", true); P::flag (l, "hq", "HQ", false); P::addMods (l, MadProcessor::own(), { 6, 7, 0, 8, 1, 12, 2, 9 }); return l;
}

MadProcessor::MadProcessor() : CowProcessor (makeLayout(), "MADCOW", own())
{
    auto raw = [this] (const String& id) { return apvts.getRawParameterValue (id); };
    for (int i = 0; i < 6; ++i) { p.type[i] = raw (slotId ("type", i)); p.amount[i] = raw (slotId ("amt", i)); p.character[i] = raw (slotId ("chr", i)); p.on[i] = raw (slotId ("on", i)); }
    p.mad = raw ("mad"); p.dirt = raw ("dirt"); p.sub = raw ("sub"); p.total = raw ("mix"); p.out = raw ("out"); p.power = raw ("on"); p.hq = raw ("hq"); loadPreset (0); startHistory();   // RABID PASTURE
}

mad::Settings MadProcessor::settings (const float* o) const
{
    mad::Settings s; auto add = [o] (std::atomic<float>* v, int t) { return jlimit (0.0f, 1.0f, v->load() + (o ? o[t] : 0.0f)); };
    for (int i = 0; i < 6; ++i) s.pedal[i] = { typeOf (i), add (p.amount[i], i), add (p.character[i], 6 + i), p.on[i]->load() > 0.5f };
    s.mad = add (p.mad, kMad); s.dirt = add (p.dirt, kDirt); s.sub = add (p.sub, kSub); s.mix = add (p.total, kMix); s.out = add (p.out, kOut); s.on = p.power->load() > 0.5f; s.hq = p.hq->load() > 0.5f; return s;
}

void MadProcessor::move (int from, int to)
{
    if (from == to) return; int order[6]; { int n = 0; for (int i = 0; i < 6; ++i) if (i != from) order[n++] = i; for (int i = 5; i > to; --i) order[i] = order[i - 1]; order[to] = from; }   // order[neu] = alt
    static const char* parts[] = { "type", "amt", "chr", "on" };
    for (auto* w : parts) { float v[6]; for (int i = 0; i < 6; ++i) v[i] = value (slotId (w, i)); for (int i = 0; i < 6; ++i) setParam (slotId (w, i), v[order[i]]); }
    bool l[6]; for (int i = 0; i < 6; ++i) l[i] = locked[i]; for (int i = 0; i < 6; ++i) locked[i] = l[order[i]];
    int place[6]; for (int i = 0; i < 6; ++i) place[order[i]] = i;
    for (int s = 0; s < 8; ++s)
    {
        const String id = "mod" + String (s + 1) + "Target"; const int t = roundToInt (value (id)); if (t < 12) setParam (id, (float) (place[t % 6] + t / 6 * 6));
        for (int row = 0; row < 2; ++row) { float v[6]; for (int i = 0; i < 6; ++i) v[i] = value (cellId (s, row * 6 + i)); for (int i = 0; i < 6; ++i) setParam (cellId (s, row * 6 + i), v[order[i]]); }
    }
    dirty = true;
}

//==============================================================================
// Presets: erstes Wort = Stimmung (10), zweites Wort = Kette (7 Baenke zu 6)
namespace
{
struct Step { int type; float amount, character, mix; bool on; };
struct Chain { const char* name; Step step[6]; float mad, dirt, sub, mix; };
struct Bank { const char* name; Chain c[6]; };
using namespace mad; constexpr bool x = false, o = true;
const Bank banks[7] = {
 { "WOBBLE", {
  { "PASTURE",  { { Smear, .5f, .45f, 1, o }, { Ring, .3f, .22f, .6f, o }, { Moo, .5f, .45f, .8f, o }, { Crush, .3f, .2f, .6f, x }, { Zap, .4f, .5f, .5f, x }, { Smear, .5f, .7f, 1, x } }, .5f, .35f, .35f, 1 },
  { "MARSH",    { { Moo, .6f, .3f, .9f, o }, { Smear, .7f, .3f, 1, o }, { Zap, .3f, .35f, .5f, x }, { Ring, .3f, .1f, .5f, x }, { Crush, .3f, .3f, .5f, x }, { Moo, .5f, .7f, .7f, x } }, .5f, .4f, .4f, 1 },
  { "PUDDLE",   { { Ring, .6f, .05f, .7f, o }, { Moo, .45f, .6f, .8f, o }, { Smear, .4f, .5f, 1, o }, { Zap, .4f, .3f, .4f, x }, { Crush, .4f, .2f, .5f, x }, { Ring, .4f, .4f, .4f, x } }, .5f, .3f, .35f, 1 },
  { "SWAMP",    { { Zap, .45f, .3f, .6f, o }, { Moo, .5f, .5f, .8f, o }, { Smear, .55f, .35f, 1, o }, { Crush, .3f, .25f, .5f, x }, { Ring, .3f, .3f, .4f, x }, { Moo, .4f, .2f, .6f, x } }, .5f, .35f, .4f, 1 },
  { "BOG",      { { Smear, .8f, .25f, 1, o }, { Crush, .3f, .25f, .6f, o }, { Moo, .4f, .55f, .7f, x }, { Ring, .4f, .12f, .5f, x }, { Zap, .3f, .4f, .4f, x }, { Smear, .4f, .6f, 1, x } }, .5f, .45f, .4f, .9f },
  { "TIDE",     { { Moo, .7f, .15f, .9f, o }, { Ring, .35f, .18f, .5f, o }, { Zap, .35f, .45f, .5f, o }, { Smear, .5f, .5f, 1, x }, { Crush, .3f, .3f, .4f, x }, { Moo, .5f, .85f, .7f, x } }, .5f, .3f, .35f, 1 } } },
 { "GROWL", {
  { "BULLFROG", { { Moo, .7f, .4f, 1, o }, { Smear, .5f, .4f, 1, o }, { Moo, .5f, .7f, .7f, o }, { Crush, .3f, .2f, .5f, x }, { Ring, .3f, .45f, .4f, x }, { Zap, .3f, .4f, .4f, x } }, .5f, .55f, .4f, 1 },
  { "BADGER",   { { Ring, .4f, .42f, .6f, o }, { Moo, .65f, .55f, .9f, o }, { Zap, .4f, .3f, .5f, o }, { Smear, .5f, .3f, 1, x }, { Crush, .4f, .3f, .5f, x }, { Moo, .5f, .2f, .6f, x } }, .5f, .6f, .45f, 1 },
  { "HOG",      { { Crush, .35f, .35f, .7f, o }, { Moo, .75f, .5f, 1, o }, { Smear, .6f, .35f, 1, o }, { Ring, .3f, .5f, .4f, x }, { Zap, .4f, .55f, .4f, x }, { Moo, .5f, .8f, .5f, x } }, .5f, .6f, .4f, 1 },
  { "WALRUS",   { { Moo, .6f, .2f, .9f, o }, { Moo, .6f, .65f, .9f, o }, { Zap, .45f, .25f, .5f, o }, { Crush, .3f, .25f, .5f, x }, { Smear, .6f, .4f, 1, x }, { Ring, .3f, .35f, .4f, x } }, .5f, .5f, .4f, 1 },
  { "RACCOON",  { { Smear, .6f, .55f, 1, o }, { Ring, .45f, .55f, .5f, o }, { Moo, .6f, .45f, .9f, o }, { Zap, .3f, .6f, .4f, x }, { Crush, .4f, .4f, .4f, x }, { Smear, .5f, .25f, 1, x } }, .5f, .55f, .4f, 1 },
  { "GOBLIN",   { { Zap, .55f, .4f, .7f, o }, { Moo, .7f, .75f, .9f, o }, { Crush, .4f, .3f, .6f, o }, { Smear, .5f, .5f, 1, x }, { Ring, .4f, .6f, .4f, x }, { Moo, .5f, .3f, .6f, x } }, .5f, .6f, .45f, 1 } } },
 { "LASER", {
  { "COMET",    { { Smear, .9f, .55f, 1, o }, { Smear, .7f, .7f, 1, o }, { Zap, .3f, .6f, .4f, x }, { Ring, .3f, .6f, .4f, x }, { Crush, .3f, .2f, .4f, x }, { Moo, .4f, .8f, .5f, x } }, .5f, .25f, .2f, 1 },
  { "SATELLITE", { { Smear, 1.0f, .35f, 1, o }, { Ring, .4f, .7f, .5f, o }, { Zap, .35f, .7f, .4f, o }, { Smear, .6f, .6f, 1, x }, { Moo, .4f, .5f, .5f, x }, { Crush, .3f, .3f, .4f, x } }, .5f, .3f, .25f, 1 },
  { "SPARK",    { { Ring, .55f, .75f, .6f, o }, { Smear, .8f, .75f, 1, o }, { Crush, .25f, .2f, .5f, x }, { Zap, .4f, .8f, .4f, x }, { Moo, .4f, .7f, .5f, x }, { Smear, .5f, .4f, 1, x } }, .5f, .25f, .3f, .9f },
  { "PLASMA",   { { Zap, .6f, .65f, .7f, o }, { Smear, .85f, .5f, 1, o }, { Ring, .35f, .5f, .5f, o }, { Moo, .5f, .6f, .5f, x }, { Crush, .3f, .3f, .5f, x }, { Zap, .4f, .3f, .4f, x } }, .5f, .35f, .3f, 1 },
  { "BEAM",     { { Smear, .75f, .8f, 1, o }, { Smear, .75f, .45f, 1, o }, { Smear, .75f, .2f, 1, o }, { Ring, .3f, .65f, .4f, x }, { Zap, .3f, .5f, .4f, x }, { Crush, .3f, .2f, .4f, x } }, .5f, .2f, .2f, 1 },
  { "ROCKET",   { { Smear, .95f, .6f, 1, o }, { Crush, .45f, .3f, .6f, o }, { Moo, .5f, .85f, .7f, o }, { Zap, .4f, .7f, .4f, x }, { Ring, .4f, .8f, .4f, x }, { Smear, .5f, .3f, 1, x } }, .5f, .4f, .3f, 1 } } },
 { "METAL", {
  { "ANVIL",    { { Zap, .75f, .45f, .9f, o }, { Ring, .4f, .62f, .5f, o }, { Smear, .4f, .5f, 1, x }, { Crush, .3f, .2f, .5f, x }, { Moo, .4f, .5f, .5f, x }, { Zap, .5f, .7f, .5f, x } }, .5f, .4f, .4f, 1 },
  { "CHAIN",    { { Ring, .6f, .68f, .7f, o }, { Zap, .55f, .35f, .7f, o }, { Zap, .45f, .6f, .5f, o }, { Moo, .4f, .4f, .5f, x }, { Crush, .3f, .3f, .4f, x }, { Smear, .5f, .5f, 1, x } }, .5f, .45f, .4f, .95f },
  { "PIPE",     { { Zap, .85f, .3f, 1, o }, { Smear, .3f, .5f, 1, o }, { Ring, .3f, .5f, .4f, x }, { Moo, .5f, .3f, .5f, x }, { Crush, .3f, .2f, .4f, x }, { Zap, .4f, .55f, .4f, x } }, .5f, .3f, .35f, 1 },
  { "BELL",     { { Ring, .75f, .8f, .8f, o }, { Zap, .5f, .65f, .5f, o }, { Smear, .5f, .65f, 1, o }, { Crush, .3f, .2f, .4f, x }, { Moo, .4f, .7f, .5f, x }, { Ring, .4f, .5f, .4f, x } }, .5f, .2f, .3f, .85f },
  { "GRINDER",  { { Zap, .7f, .55f, .8f, o }, { Crush, .4f, .35f, .6f, o }, { Ring, .4f, .58f, .5f, o }, { Moo, .5f, .5f, .5f, x }, { Smear, .5f, .4f, 1, x }, { Zap, .5f, .25f, .5f, x } }, .5f, .6f, .4f, 1 },
  { "SPRING",   { { Smear, .7f, .4f, 1, o }, { Zap, .7f, .4f, .7f, o }, { Zap, .5f, .75f, .4f, x }, { Ring, .3f, .7f, .4f, x }, { Crush, .3f, .2f, .4f, x }, { Moo, .4f, .6f, .5f, x } }, .5f, .25f, .3f, 1 } } },
 { "LOFI", {
  { "TAPEWORM", { { Crush, .4f, .4f, .9f, o }, { Moo, .3f, .35f, .5f, o }, { Smear, .3f, .4f, 1, x }, { Ring, .3f, .05f, .3f, x }, { Zap, .3f, .3f, .3f, x }, { Crush, .3f, .6f, .5f, x } }, .5f, .35f, .3f, 1 },
  { "ARCADE",   { { Crush, .55f, .65f, 1, o }, { Ring, .3f, .5f, .3f, o }, { Zap, .3f, .6f, .3f, x }, { Moo, .4f, .6f, .5f, x }, { Smear, .5f, .6f, 1, x }, { Crush, .4f, .3f, .5f, x } }, .5f, .2f, .3f, 1 },
  { "PAGER",    { { Moo, .5f, .8f, .8f, o }, { Crush, .6f, .45f, .9f, o }, { Smear, .3f, .6f, 1, x }, { Zap, .3f, .5f, .3f, x }, { Ring, .3f, .4f, .3f, x }, { Moo, .4f, .3f, .5f, x } }, .5f, .3f, .3f, 1 },
  { "CASSETTE", { { Ring, .3f, .03f, .3f, o }, { Crush, .3f, .45f, .8f, o }, { Moo, .3f, .5f, .4f, o }, { Zap, .2f, .3f, .3f, x }, { Smear, .4f, .4f, 1, x }, { Crush, .3f, .5f, .4f, x } }, .5f, .4f, .25f, .9f },
  { "MODEM",    { { Crush, .7f, .55f, 1, o }, { Smear, .7f, .6f, 1, o }, { Ring, .4f, .72f, .4f, o }, { Moo, .5f, .5f, .5f, x }, { Zap, .4f, .5f, .4f, x }, { Crush, .3f, .3f, .4f, x } }, .5f, .3f, .35f, 1 },
  { "TOASTER",  { { Crush, .5f, .75f, .8f, o }, { Zap, .4f, .35f, .5f, o }, { Moo, .4f, .3f, .6f, o }, { Ring, .3f, .4f, .3f, x }, { Smear, .4f, .5f, 1, x }, { Crush, .5f, .3f, .4f, x } }, .5f, .5f, .4f, 1 } } },
 { "DRUMS", {
  { "STAMPEDE", { { Smear, .45f, .6f, 1, o }, { Crush, .3f, .25f, .5f, o }, { Zap, .3f, .4f, .3f, x }, { Ring, .3f, .5f, .3f, x }, { Moo, .3f, .5f, .4f, x }, { Smear, .3f, .3f, 1, x } }, .5f, .4f, .2f, .9f },
  { "TAMBOURINE", { { Ring, .4f, .85f, .4f, o }, { Smear, .4f, .8f, 1, o }, { Crush, .3f, .2f, .4f, x }, { Zap, .3f, .8f, .3f, x }, { Moo, .3f, .8f, .4f, x }, { Ring, .3f, .6f, .3f, x } }, .5f, .25f, .25f, .7f },
  { "BUCKET",   { { Zap, .5f, .5f, .5f, o }, { Moo, .4f, .5f, .5f, o }, { Smear, .4f, .5f, 1, x }, { Crush, .3f, .3f, .4f, x }, { Ring, .3f, .5f, .3f, x }, { Zap, .4f, .7f, .3f, x } }, .5f, .35f, .25f, .75f },
  { "GRAVEL",   { { Crush, .5f, .5f, .7f, o }, { Zap, .3f, .25f, .4f, o }, { Smear, .3f, .4f, 1, o }, { Moo, .3f, .3f, .4f, x }, { Ring, .3f, .4f, .3f, x }, { Crush, .4f, .3f, .4f, x } }, .5f, .55f, .25f, .7f },
  { "SHUTTER",  { { Smear, .75f, .5f, 1, o }, { Moo, .35f, .7f, .5f, o }, { Zap, .3f, .6f, .3f, o }, { Crush, .3f, .2f, .4f, x }, { Ring, .3f, .7f, .3f, x }, { Smear, .4f, .3f, 1, x } }, .5f, .3f, .2f, .8f },
  { "HAMMER",   { { Ring, .3f, .35f, .4f, o }, { Crush, .4f, .4f, .5f, o }, { Zap, .4f, .3f, .4f, o }, { Smear, .3f, .5f, 1, x }, { Moo, .3f, .4f, .4f, x }, { Ring, .3f, .7f, .3f, x } }, .5f, .6f, .3f, .8f } } },
 { "MAYHEM", {
  { "TORNADO",  { { Smear, .8f, .5f, 1, o }, { Ring, .6f, .5f, .8f, o }, { Moo, .8f, .5f, 1, o }, { Crush, .5f, .4f, .8f, o }, { Zap, .6f, .4f, .7f, o }, { Smear, .7f, .3f, 1, o } }, .55f, .6f, .45f, 1 },
  { "CIRCUS",   { { Ring, .8f, .45f, .9f, o }, { Zap, .7f, .55f, .8f, o }, { Moo, .7f, .8f, .9f, o }, { Ring, .5f, .7f, .6f, o }, { Smear, .6f, .6f, 1, x }, { Crush, .4f, .3f, .5f, x } }, .55f, .5f, .4f, 1 },
  { "VOLCANO",  { { Crush, .7f, .6f, 1, o }, { Moo, .8f, .35f, 1, o }, { Zap, .75f, .3f, .8f, o }, { Smear, .7f, .4f, 1, o }, { Ring, .5f, .6f, .5f, x }, { Moo, .6f, .7f, .7f, o } }, .6f, .75f, .45f, 1 },
  { "ASYLUM",   { { Moo, .8f, .6f, 1, o }, { Ring, .7f, .57f, .8f, o }, { Crush, .6f, .5f, .8f, o }, { Moo, .7f, .25f, .9f, o }, { Zap, .5f, .6f, .6f, o }, { Smear, .6f, .5f, 1, x } }, .55f, .65f, .45f, 1 },
  { "RIOT",     { { Zap, .85f, .5f, .9f, o }, { Crush, .6f, .55f, .9f, o }, { Smear, .9f, .55f, 1, o }, { Ring, .6f, .65f, .6f, o }, { Moo, .6f, .5f, .7f, o }, { Zap, .5f, .25f, .5f, x } }, .6f, .7f, .4f, 1 },
  { "BLACKOUT", { { Smear, 1.0f, .3f, 1, o }, { Crush, .8f, .7f, 1, o }, { Ring, .7f, .4f, .8f, o }, { Zap, .8f, .2f, .8f, o }, { Moo, .7f, .45f, .8f, o }, { Crush, .5f, .4f, .6f, o } }, .55f, .8f, .5f, 1 } } } };
struct Mood { const char* name; float mad, dirt, character, mix, wake; };   // wake: 1 = ein schlafendes Pedal aufwecken
const Mood moods[10] = { { "SLEEPY", -.22f, -.12f, 0, 1, 0 }, { "RABID", 0, 0, 0, 1, 0 }, { "DIZZY", .04f, 0, .12f, 1, 0 }, { "GLOOMY", 0, .05f, -.14f, 1, 0 }, { "TOXIC", .1f, .18f, .05f, 1, 0 }, { "GHOSTLY", 0, -.08f, .06f, .5f, 0 }, { "FERAL", .18f, .1f, 0, 1, 0 }, { "CURSED", .05f, .05f, -.08f, 1, 1 }, { "MUTANT", .08f, 0, .2f, 1, 1 }, { "RADIOACTIVE", .28f, .22f, .08f, 1, 1 } };
}

// Diese Presets stehen in der Liste, eine Zeile je Bank. Ausgesucht nach Klang: keine zwei davon sind sich aehnlich
const std::vector<int>& MadProcessor::keep() const
{
    static const std::vector<int> k {
        6, 8, 11, 20, 28, 34, 45, 48, 54, 57,
        66, 68, 71, 89, 105, 108, 110, 111, 113, 114, 116, 119,
        127, 130, 131, 165, 170, 173, 176, 179,
        186, 188, 189, 190, 229, 231, 236, 237, 238,
        246, 247, 248, 249, 250, 251, 254, 257, 284, 289, 293, 296, 298,
        306, 309, 313, 333, 347, 352, 355, 358,
        366, 367, 368, 369, 370, 371, 372, 383, 384, 413, 414, 416, 418, 419,
    };
    return k;
}
String MadProcessor::bankName (int b) const { return banks[b].name; }
String MadProcessor::presetTitle (int i) const { i = keep()[(size_t) i]; return String (moods[i % perBank / 6].name) + " " + banks[i / perBank].c[i % 6].name; }
void MadProcessor::applyPreset (int i)
{
    i = keep()[(size_t) i];
    const auto& c = banks[i / perBank].c[i % 6]; const auto& m = moods[i % perBank / 6]; bool wake = m.wake > 0; auto unit = [] (float v) { return jlimit (0.0f, 1.0f, v); };
    for (int s = 0; s < 6; ++s)
    {
        const auto& q = c.step[s]; const bool woken = wake && ! q.on; if (woken) wake = false; setParam (slotId ("type", s), (float) q.type); setParam (slotId ("amt", s), q.amount * (0.55f + 0.45f * q.mix));   // mix im Rezept = wie sehr das Pedal zurueckhaelt
        setParam (slotId ("chr", s), unit (q.character + m.character * (s % 2 ? -0.7f : 1.0f))); setParam (slotId ("on", s), q.on || woken ? 1.0f : 0.0f);
    }
    setParam ("mad", unit (c.mad + m.mad)); setParam ("dirt", unit (c.dirt + m.dirt)); setParam ("sub", c.sub); setParam ("mix", c.mix * m.mix); setParam ("out", 0.5f);
}

void MadProcessor::randomise()
{
    static const StringArray a { "RABID", "DIZZY", "FERAL", "TOXIC", "POSSESSED", "WOBBLY", "CURSED", "HAUNTED", "SLEEPLESS", "BROKEN", "ELECTRIC", "TWISTED" }, n { "STAMPEDE", "UDDER", "MOOSTER", "HEIFER", "MILK RUN", "BULLFIGHT", "CATTLE GRID", "HOOF", "BARN FIRE", "MOONSHINE", "COWBOY", "SCARECROW" };
    bool any = false; int free = -1; for (int i = 0; i < 6; ++i)
    {
        if (locked[i]) { any = any || p.on[i]->load() > 0.5f; continue; } free = i; const bool on = random.nextFloat() < 0.62f; any = any || on;
        setParam (slotId ("type", i), (float) random.nextInt (5)); setParam (slotId ("amt", i), in (0.25f, 0.9f)); setParam (slotId ("chr", i), in (0.05f, 0.95f)); setParam (slotId ("on", i), on ? 1.0f : 0.0f);
    }
    if (! any && free >= 0) setParam (slotId ("on", free), 1);
    setParam ("mad", in (0.35f, 0.65f)); setParam ("dirt", in (0.1f, 0.7f)); setParam ("sub", in (0.25f, 0.55f)); presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* MadProcessor::createEditor() { return new MadEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MadProcessor(); }
