#include "Processor.h"
#include "Editor.h"
using namespace juce;
using namespace moo;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; using H = MooProcessor; const Settings def; const char* names[kKnobs] = { "Twist", "Speed", "Feedback", "Mix", "Wide", "Tune", "Echo", "Follow", "Amount" };
    for (int k = 0; k < kKnobs; ++k) P::knob (l, H::knobId (k), names[k], def.v[(size_t) k]);
    P::flag (l, "sync", "Sync", false); P::flag (l, "drunk", "Drunk", false); P::flag (l, "stoned", "Stoned", false); P::flag (l, "spaced", "Spaced Out", false); P::flag (l, "on", "On", true);
    P::addMods (l, H::own(), { Twist, Tune, Speed, Feedback, Wide, Echo, Tune, Twist });
    return l;
}
MooProcessor::MooProcessor() : CowProcessor (makeLayout(), "MOOBIUS", own())
{
    for (int k = 0; k < kKnobs; ++k) p.knob[(size_t) k] = apvts.getRawParameterValue (knobId (k)); auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    p.sync = raw ("sync"); p.on = raw ("on"); p.drunk = raw ("drunk"); p.stoned = raw ("stoned"); p.spaced = raw ("spaced"); loadPreset (0);
}
Settings MooProcessor::settings (const float* o) const
{
    Settings s; for (size_t k = 0; k < kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, p.knob[k]->load() + (o ? o[k] : 0.0f)); auto on = [] (const std::atomic<float>* a) { return a->load() > 0.5f; };
    s.sync = on (p.sync); s.on = on (p.on); s.drunk = on (p.drunk); s.stoned = on (p.stoned); s.spaced = on (p.spaced);
    if (const int k = playedNote(); k >= 0) { s.key = k; s.bend = bend.load() + (o ? o[Tune] * (kHighest - kLowest) : 0.0f); } return s;
}
void MooProcessor::midiEvent (const MidiMessage& m)
{
    if (m.isNoteOn()) { int n = m.getNoteNumber(); while (n < kLowest) n += 12; while (n > kHighest) n -= 12; key.store (n); playedAt.store (p.knob[Tune]->load()); }
    else if (m.isPitchWheel()) bend.store ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2);
}

//==============================================================================
// Name, SYNC, Laune (1 DRUNK, 2 STONED, 4 SPACED OUT), dann TWIST SPEED FEEDBACK MIX WIDE TUNE ECHO FOLLOW AMOUNT. Namen hoechstens 21 Zeichen.
// Projekte finden ihr Preset ueber den Namen: neue Zeilen dazu ist erlaubt, vorhandene nicht umbenennen
namespace
{
constexpr float F = 1.0f / 3, S = 2.0f / 3;
constexpr float N (int note) { return (float) (note - kLowest) / (float) (kHighest - kLowest); }   // MIDI-Note als Stellung von TUNE
struct Recipe { const char* name; bool sync; int mood; std::array<float, kKnobs> v; };
struct Bank { const char* name; std::vector<Recipe> r; };
const Bank banks[6] = {
 { "ENDLESS", {
  { "ENDLESS PASTURE",  0, 0, { 0, .62f, .40f, .50f, .15f, .42f, 0,    0,    .6f } },
  { "STAIRWAY TO HAY",  0, 0, { 0, .66f, .80f, .50f, .50f, .35f, 0,    0,    .6f } },
  { "FALLING LEAVES",   0, 0, { 0, .36f, .70f, .50f, .25f, .55f, 0,    0,    .6f } },
  { "EIGHT BAR CLIMB",  1, 0, { 0, .57f, .75f, .50f, .30f, .40f, 0,    0,    .6f } },
  { "ONE BAR WASH",     1, 0, { 0, .685f,.55f, .50f, .50f, .45f, 0,    0,    .6f } },
  { "NODDING COW",      1, 0, { 0, .80f, .60f, .50f, 0,    .30f, 0,    0,    .6f } },
  { "SLOW BREATH",      0, 0, { 0, .56f, .20f, .45f, 1,    .38f, 0,    0,    .6f } },
  { "CROSSED EYES",     0, 0, { .08f, .70f, .85f, .50f, 1, .50f, 0,    0,    .6f } },
  { "TOUCH AND GO",     0, 0, { 0, .54f, .65f, .52f, .20f, .30f, 0,    .70f, .6f } },
  { "PARKED PHASER",    0, 0, { 0, .50f, .88f, .50f, 0,    .52f, 0,    0,    .6f } } } },
 { "JET", {
  { "JET MILK",         0, 0, { F, .61f, .72f, .50f, 1,    N (57), 0,   0,    .6f } },
  { "FALLING BARN",     0, 2, { F, .36f, .80f, .50f, .30f, N (66), 0,   .20f, .5f } },
  { "TAKE OFF",         1, 0, { F, .63f, .85f, .50f, .50f, N (45), 0,   0,    .6f } },
  { "WIDE WINGS",       0, 0, { F, .57f, .35f, .48f, 1,    N (72), 0,   0,    .6f } },
  { "TIN SHED",         0, 0, { F, .55f, .70f, .45f, .40f, N (81), 0,   0,    .6f } },
  { "HALFWAY HEIFER",   0, 0, { .17f, .64f, .75f, .50f, .35f, .50f, 0,  0,    .6f } },
  { "HIT THE JET",      0, 0, { F, .53f, .78f, .52f, .60f, N (52), 0,   .85f, .6f } },
  { "UNDERPASS",        1, 0, { F, .33f, .62f, .50f, .25f, N (36), 0,   0,    .6f } } } },
 { "STRINGS", {
  { "SITTING BULL",     0, 0, { F, .50f, .97f, .55f, 0,    N (45), 0,   0,    .6f } },
  { "LOW FENCE",        0, 0, { F, .50f, .93f, .45f, .10f, N (33), 0,   0,    .6f } },
  { "BARBED WIRE",      0, 0, { S, .50f, .94f, .50f, 0,    N (57), 0,   0,    .6f } },
  { "GLASS FENCE",      0, 0, { F, .50f, .92f, .45f, .05f, N (76), 0,   0,    .6f } },
  { "BENDING WIRE",     0, 0, { F, .54f, .93f, .52f, .50f, N (50), 0,   0,    .6f } },
  { "DRUNK HARP",       0, 1, { F, .50f, .94f, .50f, 0,    N (62), 0,   0,    .35f } },
  { "PLUCKED COW",      0, 0, { S, .515f,.90f, .50f, .30f, N (52), 0,   0,    .6f } } } },
 { "SPIRAL", {
  { "SPIRAL COWS",      1, 0, { S, .66f, .82f, .50f, .40f, .50f, .40f, 0,    .6f } },
  { "ECHO UDDER",       1, 0, { 0, .64f, .70f, .50f, .60f, .40f, .58f, 0,    .6f } },
  { "DOWN THE WELL",    1, 0, { S, .32f, .85f, .50f, .30f, .40f, .58f, 0,    .6f } },
  { "OUT OF TUNA",      0, 1, { .60f, .57f, .30f, .55f, 1, .35f, .20f, 0,    .5f } },
  { "UP AND AWAY",      1, 0, { S, .74f, .78f, .48f, .15f, .45f, .72f, 0,    .6f } },
  { "SOFT DETUNE",      0, 0, { S, .58f, .10f, .45f, .80f, .45f, 0,    0,    .6f } },
  { "SHIFTING HOOVES",  1, 0, { S, .62f, .60f, .50f, .20f, .30f, .30f, 0,    .6f } },
  { "METAL STAIRS",     0, 0, { S, .60f, .90f, .48f, .35f, N (60), 0,  0,    .6f } },
  { "JET ECHO",         1, 0, { F, .60f, .74f, .48f, .50f, N (52), .65f, 0,  .6f } } } },
 { "ROBOT", {
  { "DALEK DAIRY",      0, 0, { 1, .50f, .15f, .65f, 0,    N (30), 0,   0,    .6f } },
  { "BULL BELL",        1, 0, { 1, .60f, .40f, .50f, .58f, N (60), .40f, 0,   .6f } },
  { "FIFTH GEAR",       0, 0, { 1, .50f, .20f, .55f, .58f, N (45), 0,   0,    .6f } },
  { "RADIO MOO",        0, 0, { 1, .56f, .30f, .60f, .08f, N (74), 0,   0,    .6f } },
  { "LASER COW",        1, 0, { 1, .82f, .45f, .50f, .25f, N (64), 0,   0,    .6f } },
  { "SIREN MILK",       1, 0, { 1, .24f, .50f, .48f, .40f, N (57), .50f, 0,   .6f } },
  { "ALMOST ROBOT",     0, 0, { .84f, .64f, .50f, .50f, .30f, N (48), 0, 0,   .6f } },
  { "OCTAVE CLANG",     0, 0, { 1, .50f, .70f, .45f, 1,    N (69), 0,   0,    .6f } },
  { "SCREAM TO MOVE",   0, 0, { 1, .53f, .35f, .50f, .20f, N (40), 0,   .80f, .6f } } } },
 { "HIGH", {
  { "LOST IN SPACE",    0, 4, { S, .60f, .60f, .50f, .30f, .35f, .50f, 0,    .8f } },
  { "HOLY SMOKE",       0, 2, { 0, .64f, .70f, .50f, .60f, .30f, 0,    0,    1 } },
  { "DRUNK ORBIT",      0, 5, { .20f, .40f, .60f, .50f, .70f, .40f, .25f, .30f, .8f } },
  { "THREE AM",         1, 7, { F, .60f, .65f, .50f, .50f, N (45), .45f, 0,  .7f } },
  { "MOON WALK",        0, 4, { 0, .60f, .50f, .48f, 1,    .45f, 0,    0,    .7f } },
  { "SEASICK HEIFER",   0, 1, { F, .58f, .55f, .50f, .60f, N (62), 0,   0,    .9f } },
  { "HEAVY EYELIDS",    0, 2, { S, .56f, .70f, .50f, .25f, .30f, .48f, 0,    .9f } },
  { "BROKEN ROBOT",     0, 3, { 1, .55f, .40f, .55f, .33f, N (43), 0,   0,    .75f } },
  { "SATELLITE BELL",   0, 4, { 1, .50f, .30f, .42f, .58f, N (67), .40f, 0,   .75f } } } } };
}
String MooProcessor::bankName (int b) const { return banks[b].name; }
int MooProcessor::bankSize (int b) const { return (int) banks[b].r.size(); }
static const Recipe& recipe (int n) { for (auto& b : banks) { if (n < (int) b.r.size()) return b.r[(size_t) n]; n -= (int) b.r.size(); } return banks[0].r[0]; }
String MooProcessor::presetTitle (int n) const { return recipe (n).name; }
void MooProcessor::applyPreset (int n)
{
    const auto& r = recipe (n); for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), r.v[(size_t) k]);
    setParam ("sync", r.sync); setParam ("drunk", (float) (r.mood & 1)); setParam ("stoned", (float) (r.mood >> 1 & 1)); setParam ("spaced", (float) (r.mood >> 2 & 1)); releaseNote();
}
void MooProcessor::randomise()
{
    static const StringArray a { "ENDLESS", "TWISTED", "COSMIC", "LOOPY", "DIZZY", "SPIRAL", "UPSIDE", "ORBITAL", "WARPED", "BACKWARD", "HOLLOW", "MELTING" }, n { "HEIFER", "PASTURE", "CAROUSEL", "UDDER", "BARN", "GRAVITY", "MILKMAN", "HOOVES", "HAYSTACK", "SAUCER", "RIBBON", "WINDMILL" };
    auto maybe = [this] (float c) { return random.nextFloat() < c; }; const float zones[4] = { 0, F, S, 1 }; const bool string = maybe (.18f);
    const float set[kKnobs] = { string ? (maybe (.7f) ? F : S) : maybe (.65f) ? zones[random.nextInt (4)] : in (0, 1), string ? .5f : .5f + (maybe (.5f) ? -1.0f : 1.0f) * in (.05f, .3f), string ? in (.88f, .97f) : in (.1f, .85f), in (.42f, .6f), maybe (.25f) ? 0 : maybe (.2f) ? 1 : in (.05f, .6f), (float) random.nextInt (49) / 60 + .1f, ! string && maybe (.35f) ? in (.2f, .75f) : 0, maybe (.25f) ? in (.2f, .85f) : 0, in (.35f, .9f) };
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (set[k] * 1000) / 1000);
    setParam ("sync", maybe (.4f)); setParam ("drunk", maybe (.18f)); setParam ("stoned", maybe (.15f)); setParam ("spaced", maybe (.18f)); releaseNote(); presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* MooProcessor::createEditor() { return new MooEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MooProcessor(); }
