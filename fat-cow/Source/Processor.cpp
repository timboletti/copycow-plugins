#include "Processor.h"
#include "Editor.h"
using namespace juce;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; StringArray types, cows; for (auto* n : fat::kTypeNames) types.add (n); for (auto* n : fat::kCowNames) cows.add (n);
    P::knob (l, "fat", "Fat", 0.4f); P::choice (l, "cow", "Cow", cows, 1); P::choice (l, "type", "Type", types, 0);
    P::knob (l, "tilt", "Tilt", 0.5f); P::knob (l, "bias", "Bias", 0.5f); P::knob (l, "tone", "Tone", 0.5f);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sub", 1 }, "Sub Keep", NormalisableRange<float> (0, 1), 0.35f,
        AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return v < 0.03f ? String ("Off") : String (roundToInt (fat::subHz (v))); })));
    P::knob (l, "mix", "Mix", 1.0f);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Out", NormalisableRange<float> (0, 1), 0.5f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return String ((v - 0.5f) * 24, 1); })));
    P::flag (l, "auto", "Auto Gain", true); P::flag (l, "multi", "3 Bands", false); P::flag (l, "on", "On", true);
    P::knob (l, "fatLow", "Fat Low", 0.2f); P::choice (l, "cowLow", "Cow Low", cows, 0); P::choice (l, "typeLow", "Type Low", types, 2);
    P::knob (l, "fatHigh", "Fat High", 0.3f); P::choice (l, "cowHigh", "Cow High", cows, 1); P::choice (l, "typeHigh", "Type High", types, 1);
    NormalisableRange<float> a (60, 500), b (700, 8000); a.setSkewForCentre (170); b.setSkewForCentre (2200);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "splitLow", 1 }, "Split Low", a, 160.0f, AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "splitHigh", 1 }, "Split High", b, 1800.0f, AudioParameterFloatAttributes().withLabel ("Hz")));
    P::flag (l, "hq", "HQ", false);
    P::addMods (l, FatProcessor::own(), { 0, 2, 0, 1, 3, 5, 1, 2 });
    return l;
}

FatProcessor::FatProcessor() : CowProcessor (makeLayout(), "FATCOW", own())
{
    auto raw = [this] (const String& id) { return apvts.getRawParameterValue (id); };
    for (int b = 0; b < 3; ++b) { p.fat[b] = raw (bandId ("fat", b)); p.type[b] = raw (bandId ("type", b)); p.cow[b] = raw (bandId ("cow", b)); }
    p.tilt = raw ("tilt"); p.bias = raw ("bias"); p.tone = raw ("tone"); p.sub = raw ("sub"); p.mix = raw ("mix"); p.out = raw ("out"); p.splitLow = raw ("splitLow"); p.splitHigh = raw ("splitHigh"); p.automatic = raw ("auto"); p.multi = raw ("multi"); p.on = raw ("on"); p.hq = raw ("hq");
    loadPreset (11); startHistory();   // PRIME BRISKET
}

fat::Settings FatProcessor::settings (const float* o) const
{
    fat::Settings s; auto add = [o] (std::atomic<float>* v, int t) { return jlimit (0.0f, 1.0f, v->load() + (o ? o[t] : 0.0f)); };
    for (int b = 0; b < 3; ++b) s.band[b] = { add (p.fat[b], 0), jlimit (0, 4, roundToInt (p.type[b]->load())), jlimit (0, 2, roundToInt (p.cow[b]->load())) };
    s.tilt = add (p.tilt, 1); s.bias = add (p.bias, 2); s.tone = add (p.tone, 3); s.sub = add (p.sub, 4); if (p.sub->load() < 0.03f) s.sub = 0; s.mix = add (p.mix, 5); s.out = add (p.out, 6);
    s.splitLow = p.splitLow->load(); s.splitHigh = p.splitHigh->load(); s.automatic = p.automatic->load() > 0.5f; s.multi = p.multi->load() > 0.5f; s.on = p.on->load() > 0.5f; s.hq = p.hq->load() > 0.5f; return s;
}

//==============================================================================
// Presets: erstes Wort = Charakter (10), zweites Wort = Rezept fuer ein Instrument (7 Baenke zu 6)
namespace
{
using namespace fat;
struct Recipe { const char* name; bool multi; Band low, mid, high; float sub, tilt, bias, tone, mix; };
struct Bank { const char* name; Recipe r[6]; };
const Bank banks[7] = {
 { "SUB", {
  { "CELLAR",   false, { .15f, Tape, 0 }, { .35f, Tape, 0 },   { .2f, Tape, 0 },   0.0f, .42f, .56f, .47f, 1 },
  { "BASEMENT", false, { .2f, Glue, 0 },  { .42f, Glue, 0 },   { .2f, Tape, 0 },   0.0f, .55f, .5f,  .5f,  1 },
  { "TROUGH",   false, { .2f, Tape, 1 },  { .45f, Tape, 1 },   { .2f, Diode, 0 },  .05f, .5f,  .58f, .46f, .8f },
  { "BOOTS",    true,  { .3f, Tape, 1 },  { .45f, Diode, 0 },  { .25f, Tape, 0 },  0.0f, .5f,  .55f, .5f,  1 },
  { "SILO",     false, { .2f, Diode, 0 }, { .38f, Octave, 0 }, { .2f, Tape, 0 },   .1f,  .45f, .5f,  .42f, .55f },
  { "TRACTOR",  true,  { .4f, Diode, 0 }, { .55f, Diode, 1 },  { .3f, Diode, 0 },  0.0f, .52f, .6f,  .48f, .9f } } },
 { "REESE", {
  { "BRISKET",  false, { .2f, Tape, 0 },  { .4f, Fold, 1 },    { .3f, Diode, 1 },  .35f, .5f,  .5f,  .5f,  1 },
  { "RIBEYE",   false, { .2f, Tape, 0 },  { .5f, Diode, 1 },   { .3f, Diode, 1 },  .35f, .58f, .55f, .5f,  1 },
  { "SIRLOIN",  true,  { .2f, Tape, 0 },  { .5f, Tape, 2 },    { .4f, Diode, 0 },  .3f,  .5f,  .5f,  .53f, 1 },
  { "FLANK",    true,  { .15f, Tape, 0 }, { .45f, Fold, 0 },   { .5f, Fold, 1 },   .35f, .46f, .54f, .5f,  1 },
  { "CHUCK",    false, { .2f, Glue, 0 },  { .5f, Diode, 2 },   { .3f, Diode, 1 },  .4f,  .5f,  .5f,  .47f, .85f },
  { "SHANK",    true,  { .25f, Glue, 0 }, { .5f, Diode, 0 },   { .45f, Octave, 0 }, .35f, .55f, .5f, .5f,  .9f } } },
 { "GROWL", {
  { "BULLDOG",  false, { .2f, Tape, 0 },  { .6f, Fold, 2 },    { .4f, Diode, 1 },  .4f,  .5f,  .56f, .47f, 1 },
  { "MASTIFF",  true,  { .2f, Tape, 0 },  { .7f, Fold, 1 },    { .5f, Diode, 2 },  .4f,  .55f, .6f,  .48f, 1 },
  { "BUFFALO",  false, { .2f, Tape, 0 },  { .75f, Diode, 2 },  { .5f, Diode, 1 },  .45f, .6f,  .66f, .46f, 1 },
  { "GRIZZLY",  true,  { .2f, Glue, 0 },  { .65f, Octave, 2 }, { .45f, Fold, 0 },  .4f,  .5f,  .5f,  .46f, .9f },
  { "MOOSE",    false, { .2f, Tape, 0 },  { .7f, Octave, 1 },  { .4f, Diode, 1 },  .45f, .42f, .5f,  .45f, .8f },
  { "WARTHOG",  true,  { .25f, Diode, 0 }, { .8f, Fold, 2 },   { .6f, Fold, 1 },   .4f,  .48f, .62f, .44f, .95f } } },
 { "DRUMS", {
  { "HOOF",     false, { .2f, Glue, 0 },  { .4f, Glue, 1 },    { .3f, Glue, 1 },   .1f,  .5f,  .5f,  .5f,  1 },
  { "STABLE",   true,  { .25f, Glue, 1 }, { .35f, Tape, 1 },   { .25f, Tape, 0 },  0.0f, .5f,  .5f,  .52f, 1 },
  { "FENCE",    false, { .2f, Glue, 0 },  { .5f, Glue, 2 },    { .3f, Glue, 2 },   .15f, .5f,  .5f,  .5f,  .8f },
  { "GRAVEL",   true,  { .2f, Glue, 0 },  { .5f, Diode, 1 },   { .4f, Diode, 0 },  .2f,  .55f, .53f, .5f,  .6f },
  { "STAMPEDE", false, { .3f, Tape, 1 },  { .6f, Tape, 2 },    { .3f, Tape, 1 },   .1f,  .47f, .55f, .52f, .75f },
  { "GATE",     true,  { .3f, Glue, 1 },  { .45f, Glue, 1 },   { .35f, Fold, 0 },  .05f, .5f,  .5f,  .5f,  .7f } } },
 { "SYNTH", {
  { "MEADOW",   false, { .2f, Tape, 0 },  { .4f, Tape, 0 },    { .3f, Tape, 0 },   .2f,  .55f, .55f, .52f, 1 },
  { "CLOVER",   false, { .2f, Tape, 0 },  { .35f, Fold, 0 },   { .3f, Fold, 0 },   .25f, .5f,  .5f,  .5f,  .9f },
  { "CREAM",    true,  { .2f, Tape, 0 },  { .4f, Tape, 1 },    { .35f, Tape, 0 },  .2f,  .52f, .57f, .54f, 1 },
  { "BUTTER",   false, { .2f, Glue, 0 },  { .45f, Diode, 0 },  { .3f, Tape, 0 },   .2f,  .45f, .5f,  .5f,  .85f },
  { "FONDUE",   true,  { .25f, Tape, 1 }, { .45f, Octave, 0 }, { .4f, Tape, 0 },   .3f,  .5f,  .5f,  .48f, .7f },
  { "CHEDDAR",  true,  { .2f, Diode, 0 }, { .5f, Diode, 0 },   { .45f, Fold, 0 },  .25f, .6f,  .52f, .5f,  .8f } } },
 { "BUS", {
  { "HERD",     true,  { .15f, Glue, 0 }, { .2f, Glue, 0 },    { .15f, Tape, 0 },  0.0f, .5f,  .5f,  .5f,  1 },
  { "BARN",     false, { .15f, Glue, 0 }, { .25f, Glue, 0 },   { .15f, Glue, 0 },  0.0f, .5f,  .5f,  .5f,  1 },
  { "PASTURE",  true,  { .18f, Tape, 1 }, { .2f, Tape, 0 },    { .2f, Tape, 0 },   0.0f, .52f, .53f, .51f, 1 },
  { "RANCH",    false, { .15f, Tape, 0 }, { .24f, Tape, 1 },   { .15f, Tape, 0 },  0.0f, .5f,  .54f, .5f,  1 },
  { "MARKET",   true,  { .2f, Glue, 1 },  { .22f, Tape, 0 },   { .2f, Glue, 0 },   0.0f, .5f,  .5f,  .52f, .9f },
  { "DAIRY",    false, { .15f, Tape, 0 }, { .28f, Diode, 0 },  { .15f, Tape, 0 },  .1f,  .55f, .5f,  .5f,  .5f } } },
 { "WRECK", {
  { "GRINDER",  false, { .3f, Diode, 0 }, { .9f, Diode, 2 },   { .8f, Diode, 2 },  .35f, .62f, .6f,  .42f, 1 },
  { "SLAUGHTER", true, { .4f, Diode, 1 }, { .9f, Fold, 2 },    { .8f, Fold, 2 },   .35f, .5f,  .62f, .4f,  1 },
  { "BLENDER",  false, { .3f, Tape, 0 },  { .95f, Fold, 1 },   { .7f, Fold, 1 },   .4f,  .4f,  .5f,  .42f, 1 },
  { "CHAINSAW", true,  { .3f, Tape, 0 },  { 1.0f, Diode, 2 },  { .7f, Diode, 1 },  .4f,  .7f,  .7f,  .4f,  1 },
  { "MINCER",   false, { .3f, Tape, 0 },  { .85f, Octave, 2 }, { .7f, Octave, 1 }, .4f,  .5f,  .5f,  .42f, .95f },
  { "METEOR",   true,  { .5f, Glue, 2 },  { .8f, Octave, 1 },  { .9f, Fold, 2 },   .3f,  .35f, .58f, .43f, 1 } } } };
struct Mood { const char* name; float mul, add; int cow; float tilt, bias, tone, mix; };
const Mood moods[10] = { { "LEAN", .55f, 0, 0, 0, 0, 0, 1 }, { "PRIME", 1, 0, 0, 0, 0, 0, 1 }, { "JUICY", 1.1f, .06f, 0, -.05f, .04f, .03f, 1 }, { "SMOKED", 1.05f, .04f, 0, -.12f, .08f, -.09f, 1 }, { "CRISPY", 1.05f, .03f, 0, .14f, 0, .07f, 1 },
 { "TENDER", .9f, .05f, -1, -.06f, .03f, 0, 1 }, { "SALTY", 1.1f, .05f, 1, .06f, 0, .02f, .85f }, { "CROOKED", 1.05f, .05f, 0, .02f, .22f, 0, 1 }, { "DILUTED", 1.35f, .12f, 0, 0, 0, 0, .45f }, { "LOADED", 1.45f, .14f, 1, .03f, .05f, -.03f, 1 } };
}

// Diese Presets stehen in der Liste, eine Zeile je Bank. Ausgesucht nach Klang: keine zwei davon sind sich aehnlich
const std::vector<int>& FatProcessor::keep() const
{
    static const std::vector<int> k {
        7, 8, 10, 11, 40, 44, 47, 54, 55, 57, 59,
        66, 68, 69, 70, 71, 82, 102, 103, 104, 114, 117,
        126, 127, 128, 129, 130, 131, 139, 164, 168, 173, 175,
        188, 190, 191, 202, 222, 226, 236, 237, 238,
        250, 280, 284, 295, 296, 299,
        320, 345, 346, 354, 355, 357,
        366, 367, 368, 369, 370, 371, 393, 402, 405, 407, 416,
    };
    return k;
}
String FatProcessor::bankName (int b) const { return banks[b].name; }
String FatProcessor::presetTitle (int i) const { i = keep()[(size_t) i]; return String (moods[i % perBank / 6].name) + " " + banks[i / perBank].r[i % 6].name; }
void FatProcessor::applyPreset (int i)
{
    i = keep()[(size_t) i];
    const auto& r = banks[i / perBank].r[i % 6]; const auto& m = moods[i % perBank / 6]; const Band* src[] = { &r.low, &r.mid, &r.high };
    for (int b = 0; b < 3; ++b) { const float amount = b == 1 ? 1.0f : 0.6f; setParam (bandId ("fat", b), jlimit (0.04f, 1.0f, src[b]->fat * (1 + (m.mul - 1) * amount) + m.add * amount)); setParam (bandId ("type", b), (float) src[b]->type); setParam (bandId ("cow", b), (float) jlimit (0, 2, src[b]->cow + (b == 1 ? m.cow : 0))); }
    setParam ("tilt", jlimit (0.0f, 1.0f, r.tilt + m.tilt)); setParam ("bias", jlimit (0.0f, 1.0f, r.bias + m.bias)); setParam ("tone", jlimit (0.0f, 1.0f, r.tone + m.tone)); setParam ("mix", r.mix * m.mix); setParam ("sub", r.sub);
    setParam ("out", 0.5f); setParam ("multi", r.multi ? 1.0f : 0.0f); setParam ("auto", 1); setParam ("splitLow", 160); setParam ("splitHigh", 1800);
}

void FatProcessor::randomise()
{
    static const StringArray a { "CHUBBY", "GREASY", "BUTTERY", "CHEESY", "HEAVY", "ROUND", "CREAMY", "BEEFY", "SAUCY", "DOUBLE", "STICKY", "SIZZLING" }, n { "BURGER", "UDDER", "NACHO", "HEIFER", "GRAVY", "MILKTANK", "RUMP", "BARN DOOR", "MEATBALL", "PANCAKE", "BUTCHER", "MOO" };
    for (int b = 0; b < 3; ++b) { setParam (bandId ("fat", b), b ? in (0.2f, 0.95f) : in (0.05f, 0.4f)); setParam (bandId ("type", b), (float) random.nextInt (5)); setParam (bandId ("cow", b), b ? (float) random.nextInt (3) : 0.0f); }
    setParam ("tilt", in (0.25f, 0.75f)); setParam ("bias", in (0.25f, 0.75f)); setParam ("tone", in (0.38f, 0.6f)); setParam ("sub", in (0.2f, 0.6f)); setParam ("mix", random.nextFloat() < 0.6f ? 1.0f : in (0.5f, 1));
    presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}

AudioProcessorEditor* FatProcessor::createEditor() { return new FatEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FatProcessor(); }
