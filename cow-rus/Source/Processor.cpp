#include "Processor.h"
#include "Editor.h"
using namespace juce;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor;
    auto shown = [&l] (const char* id, const char* name, float def, const char* unit, String (*f) (float)) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0, 1), def, AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([f] (float v, int) { return f (v); }))); };
    shown ("width", "Stretch (Width)", 0.55f, "%", [] (float v) { return String (roundToInt (v * 200)); });
    P::knob (l, "sway", "Sway (Depth)", 0.5f);
    shown ("detune", "Tug (Detune)", 0.36f, "ct", [] (float v) { return String (rus::centsOf (v), 1); });
    P::knob (l, "mix", "Cream (Mix)", 0.5f);
    shown ("rate", "Trot (Rate)", 0.5f, "x", [] (float v) { return String (rus::rateOf (v), 2); });
    shown ("delay", "Dawdle (Delay)", 0.35f, "ms", [] (float v) { return String (rus::delayMs (v), 1); });
    P::knob (l, "drunk", "Drunk", 0.0f);
    shown ("sub", "Mono Sub", 0.55f, "Hz", [] (float v) { return v < 0.02f ? String ("Off") : String (roundToInt (rus::subHz (v))); });
    P::knob (l, "dust", "Dust", 0.1f); P::knob (l, "punch", "Kick (Punch)", 0.0f);
    P::flag (l, "one", "I", true); P::flag (l, "two", "II", false); P::flag (l, "twins", "Twins", false);
    P::flag (l, "mono", "Mono Check", false); P::flag (l, "safe", "Safe", false); P::flag (l, "on", "On", true); P::flag (l, "hq", "HQ", false); P::flag (l, "boing", "Boing", false);
    P::addMods (l, RusProcessor::own(), { 0, 1, 6, 2, 5, 3, 9, 4 });
    return l;
}

RusProcessor::RusProcessor() : CowProcessor (makeLayout(), "COWRUS", own())
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    for (int i = 0; i < count; ++i) knobs[i] = raw (ids[i]);
    one = raw ("one"); two = raw ("two"); twins = raw ("twins"); mono = raw ("mono"); safe = raw ("safe"); on = raw ("on"); hq = raw ("hq"); boing = raw ("boing"); loadPreset (6);
}

rus::Settings RusProcessor::settings (const float* o) const
{
    float v[count]; for (int i = 0; i < count; ++i) v[i] = jlimit (0.0f, 1.0f, knobs[i]->load() + (o ? o[i] : 0.0f)); if (knobs[Sub]->load() < 0.02f) v[Sub] = 0;
    rus::Settings s; s.width = v[Width]; s.sway = v[Sway]; s.detune = v[Detune]; s.mix = v[Mix]; s.rate = v[Rate]; s.delay = v[Delay]; s.drunk = v[Drunk]; s.sub = v[Sub]; s.dust = v[Dust]; s.punch = v[Punch];
    auto b = [] (std::atomic<float>* p) { return p->load() > 0.5f; }; s.one = b (one); s.two = b (two); s.twins = b (twins); s.mono = b (mono); s.safe = b (safe); s.on = b (on); s.hq = b (hq); s.boing = b (boing); return s;
}

//==============================================================================
// 420 Presets: erstes Wort = Charakter (10), zweites Wort = Rezept fuer ein Instrument (7 Baenke zu 6)
namespace
{
enum { I = 1, II = 2, T = 4 };
struct Recipe { const char* name; int mode; float v[RusProcessor::count]; };   // WIDTH SWAY DETUNE MIX RATE DELAY DRUNK SUB DUST PUNCH
struct Bank { const char* name; Recipe r[6]; };
const Bank banks[7] = {
 { "POLY", {
  { "PASTURE",  I,          { .55f, .50f, .36f, .50f, .50f, .35f, 0,    .50f, .15f, 0 } },
  { "MEADOW",   II,         { .55f, .50f, .36f, .50f, .50f, .35f, 0,    .50f, .18f, 0 } },
  { "GAMESHOW", I | II,     { .55f, .55f, .36f, .50f, .50f, .30f, 0,    .50f, .12f, 0 } },
  { "HORIZON",  I | T,      { .66f, .45f, .40f, .50f, .40f, .45f, .10f, .55f, .10f, 0 } },
  { "CASSETTE", II,         { .55f, .62f, .30f, .55f, .38f, .35f, .45f, .50f, .55f, 0 } },
  { "BIG SKY",  II | T,     { .72f, .55f, .52f, .56f, .30f, .62f, .12f, .60f, .08f, 0 } } } },
 { "KEYS", {
  { "PARLOUR",  T,          { .50f, .30f, .26f, .38f, .50f, .28f, .08f, .55f, 0,    .20f } },
  { "RHODEO",   I,          { .55f, .60f, .30f, .46f, .62f, .30f, .05f, .55f, .20f, .10f } },
  { "CHAPEL",   II,         { .58f, .42f, .30f, .42f, .30f, .40f, .10f, .52f, .10f, 0 } },
  { "MILK BAR", I | II,     { .50f, .70f, .30f, .40f, .44f, .30f, 0,    .55f, .22f, 0 } },
  { "ATTIC",    I | T,      { .58f, .50f, .32f, .46f, .35f, .35f, .50f, .55f, .60f, 0 } },
  { "GLASSHOUSE", T,        { .62f, .30f, .44f, .46f, .50f, .50f, 0,    .60f, 0,    .15f } } } },
 { "STRINGS", {
  { "FENCE",    T,          { .60f, .30f, .32f, .46f, .50f, .42f, .10f, .60f, 0,    .20f } },
  { "PRAIRIE",  I,          { .60f, .55f, .30f, .48f, .45f, .35f, .05f, .58f, .12f, .15f } },
  { "CREEK",    II | T,     { .62f, .48f, .36f, .48f, .42f, .45f, .15f, .60f, .10f, .10f } },
  { "HARVEST",  II,         { .56f, .66f, .30f, .52f, .55f, .35f, .08f, .58f, .20f, 0 } },
  { "LASSO",    I | II,     { .54f, .48f, .30f, .38f, .56f, .30f, .05f, .60f, .08f, .20f } },
  { "RANCH",    T,          { .74f, .30f, .20f, .50f, .50f, .72f, .05f, .62f, .05f, .25f } } } },
 { "VOICE", {
  { "CHOIR",    T,          { .58f, .30f, .34f, .40f, .50f, .38f, .06f, .66f, 0,    .15f } },
  { "WHISPER",  T,          { .46f, .30f, .18f, .28f, .50f, .22f, 0,    .68f, 0,    .20f } },
  { "RADIO",    I,          { .52f, .45f, .30f, .36f, .42f, .30f, .05f, .66f, .40f, .10f } },
  { "GOSPEL",   II | T,     { .68f, .40f, .46f, .48f, .36f, .56f, .10f, .68f, .05f, 0 } },
  { "YODEL",    I | T,      { .60f, .72f, .60f, .50f, .55f, .48f, .20f, .66f, 0,    0 } },
  { "CAMPFIRE", II,         { .52f, .44f, .30f, .38f, .34f, .30f, .25f, .64f, .35f, .10f } } } },
 { "DRUMS", {
  { "HOOF",     T,          { .54f, .30f, .16f, .32f, .50f, .18f, 0,    .72f, 0,    .85f } },
  { "STABLE",   T,          { .60f, .30f, .24f, .38f, .50f, .40f, .05f, .74f, 0,    .75f } },
  { "GALLOP",   I,          { .56f, .40f, .30f, .32f, .60f, .30f, 0,    .74f, .10f, .80f } },
  { "SHAKER",   II,         { .62f, .42f, .30f, .36f, .66f, .30f, .05f, .80f, .05f, .60f } },
  { "BARN DOOR", II | T,    { .70f, .46f, .40f, .46f, .45f, .62f, .10f, .76f, .12f, .90f } },
  { "GRAVEL",   I | II,     { .54f, .60f, .30f, .38f, .50f, .30f, .20f, .74f, .65f, .70f } } } },
 { "BASS", {
  { "CELLAR",   I,          { .50f, .40f, .30f, .34f, .45f, .30f, 0,    .72f, .12f, .30f } },
  { "SILO",     II,         { .54f, .46f, .30f, .38f, .50f, .30f, 0,    .74f, .15f, .25f } },
  { "TRACTOR",  I | T,      { .60f, .50f, .40f, .44f, .50f, .40f, .05f, .78f, .20f, .30f } },
  { "UDDER",    T,          { .56f, .30f, .30f, .40f, .50f, .24f, 0,    .74f, 0,    .35f } },
  { "MUDDY",    II | T,     { .62f, .60f, .44f, .46f, .36f, .45f, .30f, .80f, .50f, .20f } },
  { "NEON",     I | II,     { .54f, .60f, .30f, .40f, .54f, .30f, 0,    .76f, .10f, .20f } } } },
 { "WOBBLE", {
  { "SAILOR",   II,         { .62f, .90f, .36f, .62f, .60f, .40f, .60f, .50f, .10f, 0 } },
  { "CAROUSEL", I | II,     { .60f, 1.0f, .36f, .58f, .34f, .30f, .30f, .50f, .10f, 0 } },
  { "TIPSY",    I | T,      { .64f, .70f, .55f, .58f, .40f, .50f, .85f, .52f, .15f, 0 } },
  { "MELTED",   II,         { .60f, .95f, .36f, .70f, .22f, .40f, .75f, .50f, .70f, 0 } },
  { "TWISTER",  II | T,     { .76f, .85f, .90f, .62f, .78f, .60f, .35f, .56f, 0,    0 } },
  { "DAYDREAM", T,          { .72f, .30f, .80f, .66f, .50f, .90f, .55f, .54f, .20f, 0 } } } } };
// Verschiebung: WIDTH SWAY DETUNE MIX RATE DELAY DRUNK SUB DUST PUNCH
struct Mood { const char* name; float d[RusProcessor::count]; };
const Mood moods[10] = {
 { "SLIM",     { -.14f, -.10f, -.08f, -.08f, 0,     -.08f, 0,    0,    0,    0 } }, { "FRESH",   { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
 { "WIDE",     { .13f,  0,     .04f,  .02f,  0,     .05f,  0,    .04f, 0,    0 } }, { "SILKY",   { .03f, -.14f, -.10f, .06f, -.10f, .04f, 0, 0, .06f, 0 } },
 { "DUSTY",    { -.02f, .04f,  0,     .04f,  -.04f, 0,     .12f, 0,    .30f, 0 } }, { "TIPSY",   { .02f, .06f, .03f, .03f, -.03f, .03f, .32f, 0, .04f, 0 } },
 { "LAZY",     { .02f,  .12f,  0,     .02f,  -.24f, .06f,  .06f, 0,    .02f, 0 } }, { "BUSY",    { 0, -.10f, .05f, 0, .20f, -.05f, 0, 0, 0, .05f } },
 { "DEEP",     { .05f,  .22f,  .14f,  .06f,  -.05f, .05f,  .03f, 0,    .03f, 0 } }, { "FARAWAY", { .08f, .04f, .06f, .16f, -.08f, .22f, .05f, .03f, .14f, -.05f } } };
}

String RusProcessor::bankName (int b) const { return banks[b].name; }
String RusProcessor::presetTitle (int i) const { return String (moods[i % perBank / 6].name) + " " + banks[i / perBank].r[i % 6].name; }
void RusProcessor::applyPreset (int i)
{
    const auto& r = banks[i / perBank].r[i % 6]; const auto& m = moods[i % perBank / 6];
    for (int k = 0; k < count; ++k) { const bool untouched = k == Punch && r.v[k] < 0.01f; setParam (ids[k], untouched ? 0.0f : jlimit (0.0f, 1.0f, r.v[k] + m.d[k])); }
    setParam ("one", r.mode & I ? 1.0f : 0.0f); setParam ("two", r.mode & II ? 1.0f : 0.0f); setParam ("twins", r.mode & T ? 1.0f : 0.0f);
}

void RusProcessor::randomise()
{
    static const StringArray a { "STRETCHED", "SUNNY", "VELVET", "DOUBLE", "FOGGY", "SEASICK", "GOLDEN", "WOBBLY", "SLEEPY", "FLUFFY", "SWAYING", "HONEST" }, n { "HEIFER", "BARN", "DACHSHUND COW", "TWINS", "HIPS", "TAPE DECK", "BOVINE", "CREAM", "PANORAMA", "LIMOUSINE", "HAMMOCK", "MOO" };
    const int m = 1 + random.nextInt (7); setParam ("one", m & I ? 1.0f : 0.0f); setParam ("two", m & II ? 1.0f : 0.0f); setParam ("twins", m & T ? 1.0f : 0.0f);
    const float v[count] = { in (.42f, .8f), in (.25f, .85f), in (.12f, .65f), in (.32f, .64f), in (.22f, .7f), in (.05f, .75f), random.nextFloat() < .4f ? in (.15f, .8f) : 0.0f, in (.45f, .72f), random.nextFloat() < .5f ? in (.05f, .6f) : 0.0f, random.nextFloat() < .35f ? in (.2f, .8f) : 0.0f };
    for (int k = 0; k < count; ++k) setParam (ids[k], v[k]); presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}

AudioProcessorEditor* RusProcessor::createEditor() { return new RusEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RusProcessor(); }
