#include "Processor.h"
#include "Editor.h"
using namespace juce;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; StringArray rooms (rumi::kRoomNames, rumi::kRooms);
    const float def[rumi::kKnobs] = { 0.4f, 0.55f, 0.5f, 0.5f, 0.5f, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0.5f }; const char* names[rumi::kKnobs] = { "Dry/Wet", "Belly", "Digest", "Gas", "Mood", "Chew", "Burp", "Moo", "Tail Flick", "Hiccup", "Herd", "Night", "Low Cut", "High Cut", "Level" };
    P::choice (l, "room", "Stomach", rooms, 0); for (int k = 0; k < rumi::kKnobs; ++k) P::knob (l, RumiProcessor::knobId (k), names[k], def[k]);
    P::flag (l, "hold", "Hold It In", false); P::flag (l, "tip", "Tip The Cow", false); P::flag (l, "on", "On", true);
    P::addMods (l, RumiProcessor::own(), { rumi::Mood, rumi::Gas, rumi::Gulp, rumi::Digest, rumi::Belly, rumi::Moo, rumi::Flick, rumi::Chew });
    return l;
}

RumiProcessor::RumiProcessor() : CowProcessor (makeLayout(), "RUMINATE", own())
{
    for (int k = 0; k < rumi::kKnobs; ++k) p.knob[(size_t) k] = apvts.getRawParameterValue (knobId (k));
    p.room = apvts.getRawParameterValue ("room"); p.hold = apvts.getRawParameterValue ("hold"); p.tip = apvts.getRawParameterValue ("tip"); p.on = apvts.getRawParameterValue ("on");
    loadPreset (findPreset ("FRESH ORBIT"));
    history.attach (*this, { "tip" }, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load() }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 5) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; } });
}
rumi::Settings RumiProcessor::settings (const float* o) const
{
    rumi::Settings s; for (size_t k = 0; k < rumi::kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, p.knob[k]->load() + (o ? o[k] : 0.0f));
    s.room = jlimit (0, rumi::kRooms - 1, roundToInt (p.room->load())); s.hold = p.hold->load() > 0.5f; s.tip = p.tip->load() > 0.5f; s.on = p.on->load() > 0.5f; s.hood = hood.mode.load (std::memory_order_relaxed); s.noise = hood.noise.load (std::memory_order_relaxed); return s;
}

// Projekte bis 1.4.3: MILK-SHAKE hatte 16 Notenwerte, und jeder Modulator bewegte nur den naechsten (NEXT RATE, NEXT DEPTH)
void RumiProcessor::convert (ValueTree& s)
{
    if ((int) s.getProperty ("shake", 1) >= 2) return; auto at = [&s] (const String& id) { return s.getChildWithProperty ("id", id); }; auto get = [&at] (const String& id, float def) { const auto c = at (id); return c.isValid() ? (float) c["value"] : def; };
    auto put = [&] (const String& id, float v) { auto c = at (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    const int oldOwn = at ("level").isValid() ? numOwn : at ("lowcut").isValid() ? rumi::Level : rumi::LowCut;   // LOW CUT und HIGH CUT kamen mit 1.3.0, LEVEL mit 1.4.0
    for (int m = 0; m < 8; ++m)
    {
        const String id = "mod" + String (m + 1); const int next = (m + 1) % 8, t = roundToInt (get (id + "Target", 0)); if (t >= oldOwn) put (id + "Target", (float) (numOwn + next + (t > oldOwn ? 8 : 0)));
        if (get (id + "Sync", 1) > 0.5f) put (id + "Rate", milkshake::rateFromV1 (get (id + "Rate", 8.0f / 15)));
        for (int d = 0; d < 2; ++d) { const String old = id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE"); put (cellId (m, numOwn + 8 * d + next), get (old, 0)); if (auto c = at (old); c.isValid()) s.removeChild (c, nullptr); }
    }
}

//==============================================================================
// Erstes Wort = Laune (10), Rest = Rezept (7 Gruppen zu 6). Von allen Kombinationen gibt es nur die in kept,
// ausgesucht nach Klangvergleich. Nummer = Gruppe * 60 + Laune * 6 + Rezept, sie steht fest
namespace
{
using namespace rumi;
struct Recipe { const char* name; int room; std::array<float, kKnobs> v; };          // GULP BELLY DIGEST GAS MOOD | CHEW BURP MOO FLICK HICCUP HERD NIGHT
struct Bank { const char* name; Recipe r[6]; };
const Bank banks[7] = {
 { "SMALL", {
  { "STALL",        Abomasum,  { .30f, .12f, .14f, .55f, .50f, 0, 0, 0, 0, 0, 0, 0 } },
  { "PANTRY",       Omasum,    { .28f, .08f, .16f, .70f, .42f, 0, 0, 0, 0, 0, 0, 0 } },
  { "MILK ROOM",    Omasum,    { .33f, .30f, .24f, .60f, .66f, 0, 0, 0, 0, 0, .12f, 0 } },
  { "CRATE",        Reticulum, { .28f, .05f, .20f, .30f, .45f, 0, 0, 0, 0, 0, 0, 0 } },
  { "PORCH",        Abomasum,  { .32f, .26f, .22f, .45f, .60f, 0, 0, 0, 0, 0, .15f, 0 } },
  { "HENHOUSE",     Rumen,     { .30f, .02f, .15f, .65f, .55f, 0, 0, 0, 0, 0, 0, 0 } } } },
 { "PLATE", {
  { "TIN ROOF",     Omasum,    { .36f, .50f, .38f, .55f, .72f, 0, 0, 0, 0, 0, 0, 0 } },
  { "MILK CAN",     Omasum,    { .38f, .35f, .45f, .35f, .55f, 0, 0, 0, 0, 0, .2f, 0 } },
  { "SILVER SPOON", Omasum,    { .34f, .65f, .52f, .75f, .85f, 0, 0, 0, 0, 0, .1f, 0 } },
  { "COPPER TUB",   Omasum,    { .40f, .55f, .50f, .60f, .30f, .15f, 0, 0, 0, 0, .15f, 0 } },
  { "BAKING TRAY",  Omasum,    { .36f, .80f, .42f, .80f, .50f, 0, .3f, 0, 0, 0, 0, 0 } },
  { "BARN DOOR",    Omasum,    { .45f, .70f, .60f, .65f, .62f, 0, 0, 0, 0, 0, .4f, 0 } } } },
 { "SPRING", {
  { "BEDSPRING",    Reticulum, { .38f, .45f, .45f, .35f, .50f, 0, 0, 0, 0, 0, 0, 0 } },
  { "TRACTOR SEAT", Reticulum, { .42f, .70f, .50f, .50f, .35f, 0, .35f, 0, 0, 0, 0, 0 } },
  { "FENCE WIRE",   Reticulum, { .40f, .30f, .55f, .15f, .75f, .25f, 0, 0, 0, 0, 0, 0 } },
  { "SURF COW",     Reticulum, { .48f, .55f, .52f, .40f, .62f, 0, 0, 0, 0, 0, .2f, 0 } },
  { "TRAMPOLINE",   Reticulum, { .50f, .90f, .60f, .55f, .45f, .3f, .5f, 0, 0, 0, 0, 0 } },
  { "DOORBELL",     Reticulum, { .40f, .15f, .62f, .10f, .85f, 0, 0, 0, 0, 0, .35f, 0 } } } },
 { "DIGITAL", {
  { "DISCO BARN",   Abomasum,  { .38f, .55f, .42f, .50f, .60f, 0, 0, 0, 0, 0, .2f, 0 } },
  { "NEON UDDER",   Abomasum,  { .42f, .65f, .52f, .70f, .75f, 0, 0, 0, 0, 0, .45f, 0 } },
  { "VHS FARM",     Abomasum,  { .45f, .45f, .48f, .90f, .35f, .2f, 0, 0, 0, 0, .3f, 0 } },
  { "ARCADE",       Abomasum,  { .36f, .25f, .35f, .20f, .70f, 0, 0, 0, 0, .35f, 0, 0 } },
  { "SYNTH SILO",   Abomasum,  { .46f, .85f, .62f, .65f, .55f, 0, .3f, 0, 0, 0, .25f, 0 } },
  { "MIRROR BALL",  Abomasum,  { .40f, .60f, .50f, .55f, .65f, .35f, 0, 0, .25f, 0, .2f, 0 } } } },
 { "SPACE", {
  { "ORBIT",        Rumen,     { .42f, .55f, .50f, .50f, .50f, .25f, .3f, 0, 0, 0, .25f, 0 } },
  { "CRATER",       Rumen,     { .45f, .75f, .58f, .60f, .30f, 0, 0, 0, 0, 0, .15f, 0 } },
  { "NEBULA",       Rumen,     { .52f, .85f, .72f, .90f, .62f, 0, 0, 0, 0, 0, .55f, 0 } },
  { "COMET",        Rumen,     { .48f, .60f, .62f, .55f, .85f, .4f, .6f, 0, 0, 0, .2f, 0 } },
  { "VOID",         Rumen,     { .58f, 1.0f, .85f, .75f, .22f, 0, 0, 0, 0, 0, .3f, 0 } },
  { "SATELLITE",    Rumen,     { .46f, .40f, .66f, .35f, .70f, .3f, 0, .2f, 0, 0, .3f, 0 } } } },
 { "RHYTHM", {
  { "TAIL WHIP",    Rumen,     { .46f, .50f, .55f, .55f, .55f, 0, 0, 0, .85f, 0, .2f, 0 } },
  { "SECOND LUNCH", Abomasum,  { .44f, .45f, .35f, .50f, .55f, .85f, 0, 0, 0, 0, 0, 0 } },
  { "STUMBLE",      Omasum,    { .42f, .55f, .45f, .55f, .60f, 0, 0, 0, .3f, .7f, 0, 0 } },
  { "OFFBEAT HOOF", Reticulum, { .48f, .50f, .55f, .35f, .55f, .3f, 0, 0, .75f, 0, 0, 0 } },
  { "NIGHT SHIFT",  Rumen,     { .48f, .60f, .45f, .60f, .50f, 0, 0, 0, 0, 0, .2f, .75f } },
  { "MILKING BEAT", Abomasum,  { .46f, .35f, .50f, .40f, .65f, .35f, 0, 0, .6f, .35f, .2f, 0 } } } },
 { "WEIRD", {
  { "CHOIR",        Rumen,     { .55f, .70f, .68f, .75f, .60f, 0, 0, .75f, 0, 0, .6f, 0 } },
  { "BELCH",        Reticulum, { .50f, .60f, .60f, .45f, .45f, .2f, 1.0f, .3f, 0, 0, 0, 0 } },
  { "BACKWARDS",    Omasum,    { .55f, .75f, .55f, .70f, .55f, 0, 0, 0, 0, 0, .3f, 1.0f } },
  { "STAMPEDE",     Abomasum,  { .55f, .65f, .62f, .60f, .60f, .4f, .4f, 0, .4f, .6f, .8f, 0 } },
  { "FEVER DREAM",  Rumen,     { .60f, .90f, .75f, .95f, .55f, .3f, .5f, .5f, .3f, .4f, .7f, .4f } },
  { "MUMBLE",       Omasum,    { .52f, .40f, .58f, .50f, .35f, .5f, 0, .95f, 0, .3f, .25f, 0 } } } } };
struct Mood { const char* name; float gulp, belly, digest, gas, mood, extra; int add; float addBy; };
const Mood moods[10] = { { "FRESH", 0, 0, 0, 0, 0, 1, Chew, 0 }, { "WARM", 0, .03f, .02f, .05f, -.16f, 1, Herd, .08f }, { "SLEEPY", .04f, .08f, .10f, .15f, -.12f, .85f, Herd, .12f }, { "HOLY", .05f, .14f, .13f, .10f, .10f, 1, Moo, .18f }, { "BLOATED", .08f, .22f, .06f, .12f, -.05f, 1, Burp, .45f },
 { "MOONLIT", .05f, .06f, .08f, .05f, .05f, 1, Night, .32f }, { "GRUMPY", .02f, -.08f, -.04f, -.15f, -.22f, 1, Moo, .30f }, { "VELVET", -.04f, .02f, .03f, .20f, -.08f, .8f, Herd, .2f }, { "TIPSY", .04f, .04f, .02f, .18f, .04f, 1, Hiccup, .3f }, { "ENDLESS", .06f, .12f, .24f, .10f, .03f, 1, Chew, .22f } };
const short kept[] = {
    0, 1, 3, 5, 8, 16, 30, 37,
    60, 62, 63, 77, 88, 92, 99, 116,
    120, 122, 123, 125, 127, 154, 157, 178,
    180, 182, 183, 187, 196, 213,
    240, 242, 243, 247, 256, 277, 296,
    300, 301, 302, 303, 304, 305, 322, 339,
    360, 361, 362, 363, 364, 365, 391, 396, 416, 419,
};
}
int RumiProcessor::bankStart (int b) const { int n = 0; for (int k : kept) n += k < b * 60; return n; }
String RumiProcessor::bankName (int b) const { return banks[b].name; }
String RumiProcessor::presetTitle (int i) const { const int k = kept[i]; return String (moods[k % 60 / 6].name) + " " + banks[k / 60].r[k % 6].name; }
void RumiProcessor::applyPreset (int i)
{
    const int k0 = kept[i]; const auto& r = banks[k0 / 60].r[k0 % 6]; const auto& m = moods[k0 % 60 / 6]; auto v = r.v; const float move[] = { m.gulp, m.belly, m.digest, m.gas, m.mood };
    for (size_t k = 0; k < 5; ++k) v[k] = jlimit (0.02f, 1.0f, v[k] + move[k]); for (size_t k = Chew; k < kKnobs; ++k) v[k] *= m.extra; auto& a = v[(size_t) m.add]; a = jlimit (0.0f, 1.0f, a + m.addBy); v[LowCut] = 0; v[HighCut] = 1;
    setParam ("room", (float) r.room); for (int k = 0; k < Level; ++k) setParam (knobId (k), std::round (v[(size_t) k] * 100) / 100); setParam ("hold", 0);
}
void RumiProcessor::randomise()
{
    static const StringArray a { "SUNDAY", "COSMIC", "SOUR", "FERMENTED", "LOST", "SOGGY", "SACRED", "CHEWY", "DROWSY", "ELECTRIC", "FORBIDDEN", "GENTLE" }, n { "PASTURE", "BELLY", "BARN", "CUD", "MILK DREAM", "CATHEDRAL", "HEIFER", "MEADOW", "LUNCH", "SILO", "BOVINE", "CLOVER" };
    setParam ("room", (float) random.nextInt (kRooms)); const float lo[] = { .3f, .1f, .2f, 0, .15f }, hi[] = { .65f, .95f, .85f, 1, .9f }; for (int k = 0; k < 5; ++k) setParam (knobId (k), in (lo[k], hi[k]));
    std::array<int, 7> pool; for (int k = 0; k < 7; ++k) pool[(size_t) k] = Chew + k; for (int k = 6; k > 0; --k) std::swap (pool[(size_t) k], pool[(size_t) random.nextInt (k + 1)]); const int active = 1 + random.nextInt (3);
    for (int k = 0; k < 7; ++k) setParam (knobId (pool[(size_t) k]), k < active ? in (.3f, .9f) : 0.0f);
    presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* RumiProcessor::createEditor() { return new RumiEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RumiProcessor(); }
