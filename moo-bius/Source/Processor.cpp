#include "Processor.h"
#include "Editor.h"
using namespace juce;
using namespace moo;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; using H = MooProcessor; const Settings def; const char* names[kKnobs] = { "Twist", "Speed", "Feedback", "Mix", "Wide", "Tune", "Follow", "Drunk", "Stoned", "Spaced Out" };
    for (int k = 0; k < kKnobs; ++k) P::knob (l, H::knobId (k), names[k], def.v[(size_t) k]);
    P::flag (l, "sync", "Sync", false); P::flag (l, "on", "On", true);
    P::addMods (l, H::own(), { Twist, Tune, Speed, Feedback, Wide, Follow, Spaced, Drunk });
    return l;
}
MooProcessor::MooProcessor() : CowProcessor (makeLayout(), "MOOBIUS", own())
{
    for (int k = 0; k < kKnobs; ++k) p.knob[(size_t) k] = apvts.getRawParameterValue (knobId (k)); auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    p.sync = raw ("sync"); p.on = raw ("on"); loadPreset (0);
    history.attach (*this, {}, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load() }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 5) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; } });
}
Settings MooProcessor::settings (const float* o) const
{
    Settings s; for (size_t k = 0; k < kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, p.knob[k]->load() + (o ? o[k] : 0.0f)); auto on = [] (const std::atomic<float>* a) { return a->load() > 0.5f; };
    s.sync = on (p.sync); s.on = on (p.on); s.hood = hood.mode.load (std::memory_order_relaxed); s.noise = hood.noise.load (std::memory_order_relaxed);
    if (const int k = playedNote(); k >= 0) { s.key = k; s.bend = bend.load() + (o ? o[Tune] * (kHighest - kLowest) : 0.0f); } return s;
}
void MooProcessor::midiEvent (const MidiMessage& m)
{
    if (m.isNoteOn()) { int n = m.getNoteNumber(); while (n < kLowest) n += 12; while (n > kHighest) n -= 12; key.store (n); playedAt.store (p.knob[Tune]->load()); }
    else if (m.isPitchWheel()) bend.store ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2);
}

//==============================================================================
// Name, SYNC, dann TWIST SPEED FEEDBACK MIX WIDE TUNE FOLLOW DRUNK STONED SPACED OUT, was am Ende fehlt ist 0. Namen hoechstens 21 Zeichen.
// Projekte finden ihr Preset ueber den Namen: neue Zeilen dazu ist erlaubt, vorhandene nicht umbenennen
namespace
{
constexpr float F = 1.0f / 3, S = 2.0f / 3;
constexpr float N (int note) { return (float) (note - kLowest) / (float) (kHighest - kLowest); }   // MIDI-Note als Stellung von TUNE
struct Recipe { const char* name; bool sync; std::array<float, kKnobs> v; };
struct Bank { const char* name; std::vector<Recipe> r; };
const Bank banks[6] = {
 { "ENDLESS", {
  { "ENDLESS PASTURE",       0, { 0,     .62f,  .40f,  .50f,  .15f,  .42f } },
  { "STAIRWAY TO HAY",       0, { 0,     .66f,  .80f,  .50f,  .50f,  .35f } },
  { "FALLING LEAVES",        0, { 0,     .36f,  .70f,  .50f,  .25f,  .55f } },
  { "EIGHT BAR CLIMB",       1, { 0,     .57f,  .75f,  .50f,  .30f,  .40f } },
  { "ONE BAR WASH",          1, { 0,     .685f, .55f,  .50f,  .50f,  .45f } },
  { "NODDING COW",           1, { 0,     .80f,  .60f,  .50f,  0,     .30f } },
  { "SLOW BREATH",           0, { 0,     .56f,  .20f,  .45f,  1,     .38f } },
  { "CROSSED EYES",          0, { .08f,  .70f,  .85f,  .50f,  1,     .50f } },
  { "TOUCH AND GO",          0, { 0,     .54f,  .65f,  .52f,  .20f,  .30f,  .70f } },
  { "PARKED PHASER",         0, { 0,     .50f,  .88f,  .50f,  0,     .52f } } } },
 { "JET", {
  { "JET MILK",              0, { F,     .61f,  .72f,  .50f,  1,     N (57) } },
  { "FALLING BARN",          0, { F,     .36f,  .80f,  .50f,  .30f,  N (66), .20f,  0,     .5f } },
  { "TAKE OFF",              1, { F,     .63f,  .85f,  .50f,  .50f,  N (45) } },
  { "WIDE WINGS",            0, { F,     .57f,  .35f,  .48f,  1,     N (72) } },
  { "TIN SHED",              0, { F,     .55f,  .70f,  .45f,  .40f,  N (81) } },
  { "HALFWAY HEIFER",        0, { .17f,  .64f,  .75f,  .50f,  .35f,  .50f } },
  { "HIT THE JET",           0, { F,     .53f,  .78f,  .52f,  .60f,  N (52), .85f } },
  { "UNDERPASS",             1, { F,     .33f,  .62f,  .50f,  .25f,  N (36) } } } },
 { "STRINGS", {
  { "SITTING BULL",          0, { F,     .50f,  .97f,  .55f,  0,     N (45) } },
  { "LOW FENCE",             0, { F,     .50f,  .93f,  .45f,  .10f,  N (33) } },
  { "BARBED WIRE",           0, { S,     .50f,  .94f,  .50f,  0,     N (57) } },
  { "GLASS FENCE",           0, { F,     .50f,  .92f,  .45f,  .05f,  N (76) } },
  { "BENDING WIRE",          0, { F,     .54f,  .93f,  .52f,  .50f,  N (50) } },
  { "DRUNK HARP",            0, { F,     .50f,  .94f,  .50f,  0,     N (62), 0,     .35f } },
  { "PLUCKED COW",           0, { S,     .515f, .90f,  .50f,  .30f,  N (52) } } } },
 { "SPIRAL", {
  { "SPIRAL COWS",           1, { S,     .66f,  .35f,  .50f,  .40f,  .50f,  0,     0,     0,     .8f } },
  { "CLIMBING UDDER",        1, { 0,     .64f,  .45f,  .50f,  .60f,  .40f,  0,     0,     0,     .7f } },
  { "DOWN THE WELL",         1, { S,     .32f,  .30f,  .50f,  .30f,  .40f,  0,     0,     0,     1 } },
  { "OUT OF TUNA",           0, { .60f,  .57f,  .30f,  .55f,  1,     .35f,  0,     .5f } },
  { "UP AND AWAY",           1, { S,     .74f,  .20f,  .48f,  .15f,  .45f,  0,     0,     0,     .9f } },
  { "SOFT DETUNE",           0, { S,     .58f,  .10f,  .45f,  .80f,  .45f } },
  { "SHIFTING HOOVES",       1, { S,     .62f,  .15f,  .50f,  .20f,  .30f,  0,     0,     0,     .45f } },
  { "METAL STAIRS",          0, { S,     .60f,  .90f,  .48f,  .35f,  N (60) } },
  { "JET STAIRS",            1, { F,     .60f,  .60f,  .48f,  .50f,  N (52), 0,     0,     0,     .65f } } } },
 { "ROBOT", {
  { "DALEK DAIRY",           0, { 1,     .50f,  .15f,  .65f,  0,     N (30) } },
  { "BULL BELL",             1, { 1,     .60f,  .35f,  .50f,  .58f,  N (60), 0,     0,     0,     .5f } },
  { "FIFTH GEAR",            0, { 1,     .50f,  .20f,  .55f,  .58f,  N (45) } },
  { "RADIO MOO",             0, { 1,     .56f,  .30f,  .60f,  .08f,  N (74) } },
  { "LASER COW",             1, { 1,     .82f,  .45f,  .50f,  .25f,  N (64) } },
  { "SIREN MILK",            1, { 1,     .24f,  .40f,  .48f,  .40f,  N (57), 0,     0,     0,     .6f } },
  { "ALMOST ROBOT",          0, { .84f,  .64f,  .50f,  .50f,  .30f,  N (48) } },
  { "OCTAVE CLANG",          0, { 1,     .50f,  .70f,  .45f,  1,     N (69) } },
  { "SCREAM TO MOVE",        0, { 1,     .53f,  .35f,  .50f,  .20f,  N (40), .80f } } } },
 { "HIGH", {
  { "LOST IN SPACE",         0, { S,     .60f,  .35f,  .50f,  .30f,  .35f,  0,     0,     0,     .8f } },
  { "HOLY SMOKE",            0, { 0,     .64f,  .70f,  .50f,  .60f,  .30f,  0,     0,     1 } },
  { "DRUNK ORBIT",           0, { .20f,  .40f,  .60f,  .50f,  .70f,  .40f,  .30f,  .8f,   0,     .8f } },
  { "THREE AM",              1, { F,     .60f,  .65f,  .50f,  .50f,  N (45), 0,     .7f,   .7f,   .7f } },
  { "MOON WALK",             0, { 0,     .60f,  .50f,  .48f,  1,     .45f,  0,     0,     0,     .7f } },
  { "SEASICK HEIFER",        0, { F,     .58f,  .55f,  .50f,  .60f,  N (62), 0,     .9f } },
  { "HEAVY EYELIDS",         0, { S,     .56f,  .50f,  .50f,  .25f,  .30f,  0,     0,     .9f } },
  { "BROKEN ROBOT",          0, { 1,     .55f,  .40f,  .55f,  .33f,  N (43), 0,     .75f,  .75f } },
  { "SATELLITE BELL",        0, { 1,     .50f,  .30f,  .42f,  .58f,  N (67), 0,     0,     0,     .75f } } } } };
}
String MooProcessor::bankName (int b) const { return banks[b].name; }
int MooProcessor::bankSize (int b) const { return (int) banks[b].r.size(); }
static const Recipe& recipe (int n) { for (auto& b : banks) { if (n < (int) b.r.size()) return b.r[(size_t) n]; n -= (int) b.r.size(); } return banks[0].r[0]; }
String MooProcessor::presetTitle (int n) const { return recipe (n).name; }
void MooProcessor::applyPreset (int n)
{
    const auto& r = recipe (n); for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), r.v[(size_t) k]);
    setParam ("sync", r.sync); releaseNote();
}
// Bis 1.2.1 waren DRUNK, STONED und SPACED OUT Schalter mit einem gemeinsamen AMOUNT, und MILK-SHAKE hatte 16 Notenwerte und nur NEXT RATE
// und NEXT DEPTH. Alte Projekte klingen nach dem Umrechnen gleich
void MooProcessor::convert (ValueTree& s)
{
    auto at = [&s] (const String& id) { return s.getChildWithProperty ("id", id); }; auto get = [&at] (const String& id, float def) { auto c = at (id); return c.isValid() ? (float) c["value"] : def; };
    auto put = [&] (const String& id, float v) { auto c = at (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); }; auto drop = [&] (const String& id) { if (auto c = at (id); c.isValid()) s.removeChild (c, nullptr); };
    if ((int) s.getProperty ("shake", 1) >= 2) return; constexpr int oldAmount = 7, oldOwn = 8; const float amount = get ("amount", 0.6f); std::vector<int> high, idle;
    for (int k : { Drunk, Stoned, Spaced }) { const bool on = get (knobId (k), 0) > 0.5f; put (knobId (k), on ? amount : 0); if (on) high.push_back (k); } drop ("amount");
    for (int m = 0; m < 8; ++m)
    {
        const String id = "mod" + String (m + 1); const int next = (m + 1) % 8, t = roundToInt (get (id + "Target", 0)); const float extra = get (id + "ToAMOUNT", 0); drop (id + "ToAMOUNT");
        if (get (id + "Sync", 1) > 0.5f) put (id + "Rate", milkshake::rateFromV1 (get (id + "Rate", 8.0f / 15)));
        if (t >= oldOwn) put (id + "Target", (float) (numOwn + next + (t > oldOwn ? 8 : 0)));
        // Wer AMOUNT bewegt hat, bewegt jetzt die Regler der Zustaende, die eingeschaltet waren. War keiner an, hat es nichts bewirkt
        if (t == oldAmount) { put (id + "Target", (float) (high.empty() ? (int) Drunk : high[0])); for (size_t k = 1; k < high.size(); ++k) put (cellId (m, high[k]), get (id + "Depth", 0)); if (high.empty()) idle.push_back (m); } else for (int k : high) put (cellId (m, k), extra);
        for (int d = 0; d < 2; ++d) { const String old = id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE"); put (cellId (m, numOwn + 8 * d + next), get (old, 0)); drop (old); }
    }
    // Wer ins Leere zielte, bleibt wirkungslos, auch wenn der Nachbar an seinem DEPTH dreht. Dessen Nachbar dann ebenso
    for (size_t k = 0; k < idle.size() && k < 8; ++k) { const int m = idle[k], before = (m + 7) % 8, push = numOwn + 8 + m; put ("mod" + String (m + 1) + "Depth", 0); put (cellId (before, push), 0); if (roundToInt (get ("mod" + String (before + 1) + "Target", 0)) == push) idle.push_back (before); }
}
void MooProcessor::randomise()
{
    static const StringArray a { "ENDLESS", "TWISTED", "COSMIC", "LOOPY", "DIZZY", "SPIRAL", "UPSIDE", "ORBITAL", "WARPED", "BACKWARD", "HOLLOW", "MELTING" }, n { "HEIFER", "PASTURE", "CAROUSEL", "UDDER", "BARN", "GRAVITY", "MILKMAN", "HOOVES", "HAYSTACK", "SAUCER", "RIBBON", "WINDMILL" };
    auto maybe = [this] (float c) { return random.nextFloat() < c; }; const float zones[4] = { 0, F, S, 1 }; const bool string = maybe (.18f);
    const float set[kKnobs] = { string ? (maybe (.7f) ? F : S) : maybe (.65f) ? zones[random.nextInt (4)] : in (0, 1), string ? .5f : .5f + (maybe (.5f) ? -1.0f : 1.0f) * in (.05f, .3f), string ? in (.88f, .97f) : in (.1f, .85f), in (.42f, .6f), maybe (.25f) ? 0 : maybe (.2f) ? 1 : in (.05f, .6f), (float) random.nextInt (49) / 60 + .1f, maybe (.25f) ? in (.2f, .85f) : 0, maybe (.18f) ? in (.25f, .9f) : 0, maybe (.15f) ? in (.25f, .9f) : 0, maybe (.24f) ? in (.25f, .9f) : 0 };
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (set[k] * 1000) / 1000);
    setParam ("sync", maybe (.4f)); releaseNote(); presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* MooProcessor::createEditor() { return new MooEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MooProcessor(); }
