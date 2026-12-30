#include "Processor.h"
#include "Editor.h"
using namespace juce;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor;
    auto shown = [&l] (const char* id, const char* name, float def, const char* unit, String (*f) (float)) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0, 1), def, AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([f] (float v, int) { return f (v); }))); };
    shown ("width", "Width", 0.55f, "%", [] (float v) { return String (roundToInt (v * 200)); });
    P::knob (l, "sway", "Depth", 0.5f);
    shown ("detune", "Detune", 0.36f, "ct", [] (float v) { return String (rus::centsOf (v), 1); });
    P::knob (l, "mix", "Mix", 0.5f);
    shown ("rate", "Rate", 0.5f, "x", [] (float v) { return String (rus::rateOf (v), 2); });
    shown ("delay", "Delay", 0.35f, "ms", [] (float v) { return String (rus::delayMs (v), 1); });
    P::knob (l, "drunk", "Drunk", 0.0f);
    shown ("sub", "Mono Sub", 0.55f, "Hz", [] (float v) { return v < 0.02f ? String ("Off") : String (roundToInt (rus::subHz (v))); });
    P::knob (l, "dust", "Dust", 0.1f); P::knob (l, "punch", "Punch", 0.0f); P::knob (l, "stonedby", "Stoned", 0.0f); P::knob (l, "spacedby", "Spaced Out", 0.0f);
    P::flag (l, "one", "I", true); P::flag (l, "two", "II", false); P::flag (l, "twins", "Twins", false);
    P::flag (l, "mono", "Mono Check", false); P::flag (l, "safe", "Safe", false); P::flag (l, "on", "On", true); P::flag (l, "hq", "HQ", false); P::flag (l, "boing", "Boing", false);
    P::addMods (l, RusProcessor::own(), { 0, 1, 6, 2, 5, 3, 9, 4 });
    return l;
}

RusProcessor::RusProcessor() : CowProcessor (makeLayout(), "COWRUS", own())
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    for (int i = 0; i < count; ++i) knobs[i] = raw (ids[i]);
    one = raw ("one"); two = raw ("two"); twins = raw ("twins"); mono = raw ("mono"); safe = raw ("safe"); on = raw ("on"); hq = raw ("hq"); boing = raw ("boing"); loadPreset (0);
    history.attach (*this, { "boing" }, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load() }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 5) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; } });
}

rus::Settings RusProcessor::settings (const float* o) const
{
    float v[count]; for (int i = 0; i < count; ++i) v[i] = jlimit (0.0f, 1.0f, knobs[i]->load() + (o ? o[i] : 0.0f)); if (knobs[Sub]->load() < 0.02f) v[Sub] = 0;
    rus::Settings s; s.width = v[Width]; s.sway = v[Sway]; s.detune = v[Detune]; s.mix = v[Mix]; s.rate = v[Rate]; s.delay = v[Delay]; s.drunkBy = v[DrunkBy]; s.stonedBy = v[StonedBy]; s.spacedBy = v[SpacedBy]; s.sub = v[Sub]; s.dust = v[Dust]; s.punch = v[Punch];
    auto b = [] (std::atomic<float>* p) { return p->load() > 0.5f; }; s.one = b (one); s.two = b (two); s.twins = b (twins); s.mono = b (mono); s.safe = b (safe); s.on = b (on); s.hq = b (hq); s.boing = b (boing); auto high = [this, o, &v] (int k) { return knobs[k]->load() > 0.004f || v[k] > 0.004f || (o && std::abs (o[k]) > 0); }; s.drunk = high (DrunkBy); s.stoned = high (StonedBy); s.spaced = high (SpacedBy);
    // Zieht MILK-SHAKE den Regler kurz auf null, laeuft der Zustand weiter, sonst reissen Echos ab
    s.echo = rus::echoSeconds (bpmNow.load (std::memory_order_relaxed)); return s;
}

//==============================================================================
// Presets: nur, was sich hoerbar unterscheidet. Zweites Wort = Rezept fuer ein Instrument, erstes Wort = Abwandlung davon
namespace
{
enum { I = 1, II = 2, T = 4, Drunk = 8, Stoned = 16, Spaced = 32 };
enum { Slim, Fresh, Silky, Faraway, Plain };
struct Preset { int bank, mood; const char* name; int mode; float v[10]; };   // v[6] gilt fuer alle Zustaende, die das Rezept anschaltet. WIDTH SWAY DETUNE MIX RATE DELAY AMOUNT SUB DUST PUNCH
const char* const banks[8] = { "POLY", "KEYS", "STRINGS", "VOICE", "DRUMS", "BASS", "WOBBLE", "TRIPPY" };
const Preset presets[] = {   // nach Bank sortiert
 { 0, Fresh, "PASTURE", I, { .55f, .50f, .36f, .50f, .50f, .35f, .50f, .50f, .15f, 0 } },
 { 0, Fresh, "MEADOW", II, { .55f, .50f, .36f, .50f, .50f, .35f, .50f, .50f, .18f, 0 } },
 { 0, Fresh, "GAMESHOW", I | II, { .55f, .55f, .36f, .50f, .50f, .30f, .50f, .50f, .12f, 0 } },
 { 0, Fresh, "HORIZON", I | T, { .66f, .45f, .40f, .50f, .40f, .45f, .50f, .55f, .10f, 0 } },
 { 0, Fresh, "CASSETTE", II | Drunk, { .55f, .62f, .30f, .55f, .38f, .35f, .45f, .50f, .55f, 0 } },
 { 0, Fresh, "BIG SKY", II | T, { .72f, .55f, .52f, .56f, .30f, .62f, .50f, .60f, .08f, 0 } },
 { 0, Silky, "HORIZON", I | T, { .66f, .45f, .40f, .50f, .40f, .45f, .50f, .55f, .10f, 0 } },
 { 0, Faraway, "HORIZON", I | T, { .66f, .45f, .40f, .50f, .40f, .45f, .50f, .55f, .10f, 0 } },
 { 0, Faraway, "BIG SKY", II | T, { .72f, .55f, .52f, .56f, .30f, .62f, .50f, .60f, .08f, 0 } },
 { 1, Fresh, "PARLOUR", T, { .50f, .30f, .26f, .38f, .50f, .28f, .50f, .55f, 0, .20f } },
 { 1, Fresh, "RHODEO", I, { .55f, .60f, .30f, .46f, .62f, .30f, .50f, .55f, .20f, .10f } },
 { 1, Fresh, "ATTIC", I | T | Drunk, { .58f, .50f, .32f, .46f, .35f, .35f, .50f, .55f, .60f, 0 } },
 { 1, Fresh, "GLASSHOUSE", T, { .62f, .30f, .44f, .46f, .50f, .50f, .50f, .60f, 0, .15f } },
 { 1, Silky, "CHAPEL", II, { .58f, .42f, .30f, .42f, .30f, .40f, .50f, .52f, .10f, 0 } },
 { 1, Faraway, "CHAPEL", II, { .58f, .42f, .30f, .42f, .30f, .40f, .50f, .52f, .10f, 0 } },
 { 1, Faraway, "GLASSHOUSE", T, { .62f, .30f, .44f, .46f, .50f, .50f, .50f, .60f, 0, .15f } },
 { 2, Fresh, "FENCE", T, { .60f, .30f, .32f, .46f, .50f, .42f, .50f, .60f, 0, .20f } },
 { 2, Fresh, "PRAIRIE", I, { .60f, .55f, .30f, .48f, .45f, .35f, .50f, .58f, .12f, .15f } },
 { 2, Fresh, "CREEK", II | T, { .62f, .48f, .36f, .48f, .42f, .45f, .50f, .60f, .10f, .10f } },
 { 2, Fresh, "HARVEST", II, { .56f, .66f, .30f, .52f, .55f, .35f, .50f, .58f, .20f, 0 } },
 { 2, Fresh, "RANCH", T, { .74f, .30f, .20f, .50f, .50f, .72f, .50f, .62f, .05f, .25f } },
 { 2, Faraway, "FENCE", T, { .60f, .30f, .32f, .46f, .50f, .42f, .50f, .60f, 0, .20f } },
 { 2, Faraway, "RANCH", T, { .74f, .30f, .20f, .50f, .50f, .72f, .50f, .62f, .05f, .25f } },
 { 3, Fresh, "CHOIR", T, { .58f, .30f, .34f, .40f, .50f, .38f, .50f, .66f, 0, .15f } },
 { 3, Fresh, "GOSPEL", II | T, { .68f, .40f, .46f, .48f, .36f, .56f, .50f, .68f, .05f, 0 } },
 { 3, Fresh, "YODEL", I | T, { .60f, .72f, .60f, .50f, .55f, .48f, .50f, .66f, 0, 0 } },
 { 3, Fresh, "CAMPFIRE", II | Drunk, { .52f, .44f, .30f, .38f, .34f, .30f, .25f, .64f, .35f, .10f } },
 { 3, Faraway, "GOSPEL", II | T, { .68f, .40f, .46f, .48f, .36f, .56f, .50f, .68f, .05f, 0 } },
 { 4, Fresh, "HOOF", T, { .62f, .30f, .24f, .46f, .50f, .20f, .50f, .72f, 0, .40f } },
 { 4, Fresh, "SHAKER", I | II, { .72f, .75f, .30f, .52f, .56f, .30f, .50f, .80f, .05f, .30f } },
 { 4, Fresh, "BARN DOOR", II | T, { .82f, .50f, .44f, .62f, .45f, .75f, .50f, .76f, .12f, .35f } },
 { 5, Fresh, "CELLAR", I, { .50f, .40f, .30f, .34f, .45f, .30f, .50f, .72f, .12f, .30f } },
 { 5, Fresh, "TRACTOR", I | T, { .60f, .50f, .40f, .44f, .50f, .40f, .50f, .78f, .20f, .30f } },
 { 5, Fresh, "UDDER", T, { .56f, .30f, .30f, .40f, .50f, .24f, .50f, .74f, 0, .35f } },
 { 5, Fresh, "MUDDY", II | T | Drunk, { .62f, .60f, .44f, .46f, .36f, .45f, .30f, .80f, .50f, .20f } },
 { 5, Fresh, "NEON", I | II, { .54f, .60f, .30f, .40f, .54f, .30f, .50f, .76f, .10f, .20f } },
 { 5, Faraway, "MUDDY", II | T | Drunk, { .62f, .60f, .44f, .46f, .36f, .45f, .30f, .80f, .50f, .20f } },
 { 6, Fresh, "SAILOR", II | Drunk, { .62f, .90f, .36f, .62f, .60f, .40f, .60f, .50f, .10f, 0 } },
 { 6, Fresh, "CAROUSEL", I | II | Drunk, { .60f, 1.0f, .36f, .58f, .34f, .30f, .30f, .50f, .10f, 0 } },
 { 6, Fresh, "TIPSY", I | T | Drunk, { .64f, .70f, .55f, .58f, .40f, .50f, .85f, .52f, .15f, 0 } },
 { 6, Fresh, "MELTED", II | Drunk, { .60f, .95f, .36f, .70f, .22f, .40f, .75f, .50f, .70f, 0 } },
 { 6, Fresh, "TWISTER", II | T | Drunk, { .76f, .85f, .90f, .62f, .78f, .60f, .35f, .56f, 0, 0 } },
 { 6, Fresh, "DAYDREAM", T | Drunk, { .72f, .30f, .80f, .66f, .50f, .90f, .55f, .54f, .20f, 0 } },
 { 6, Slim, "DAYDREAM", T | Drunk, { .72f, .30f, .80f, .66f, .50f, .90f, .55f, .54f, .20f, 0 } },
 { 6, Faraway, "TIPSY", I | T | Drunk, { .64f, .70f, .55f, .58f, .40f, .50f, .85f, .52f, .15f, 0 } },
 { 6, Faraway, "MELTED", II | Drunk, { .60f, .95f, .36f, .70f, .22f, .40f, .75f, .50f, .70f, 0 } },
 { 6, Faraway, "TWISTER", II | T | Drunk, { .76f, .85f, .90f, .62f, .78f, .60f, .35f, .56f, 0, 0 } },
 { 7, Plain, "LAST ORDERS", II | T | Drunk, { .66f, .60f, .30f, .54f, .40f, .40f, .75f, .52f, .25f, 0 } },
 { 7, Plain, "ONE TOO MANY", I | II | T | Drunk, { .74f, .80f, .55f, .60f, .30f, .60f, 1.0f, .52f, .10f, 0 } },
 { 7, Plain, "COUCH COW", I | T | Stoned, { .62f, .55f, .35f, .56f, .40f, .50f, .70f, .52f, .40f, 0 } },
 { 7, Plain, "LAVA LAMP", T | Stoned, { .74f, .30f, .62f, .66f, .50f, .80f, .90f, .54f, 0, 0 } },
 { 7, Plain, "SLOW GRASS", II | Stoned, { .58f, .80f, .30f, .60f, .34f, .30f, .50f, .52f, .20f, 0 } },
 { 7, Plain, "COW ON THE MOON", II | T | Spaced, { .84f, .50f, .40f, .50f, .40f, .50f, .65f, .56f, .10f, 0 } },
 { 7, Plain, "ORBIT", T | Spaced, { .90f, .30f, .24f, .44f, .50f, .30f, .85f, .62f, 0, .30f } },
 { 7, Plain, "SATELLITE", I | Spaced, { .70f, .45f, .30f, .40f, .45f, .30f, .45f, .60f, .05f, .20f } },
 { 7, Plain, "LONG WAY HOME", I | T | Drunk | Stoned, { .66f, .60f, .40f, .56f, .36f, .50f, .70f, .52f, .35f, 0 } },
 { 7, Plain, "LOST IN SPACE", II | T | Stoned | Spaced, { .86f, .60f, .50f, .56f, .30f, .70f, .75f, .56f, .10f, 0 } },
 { 7, Plain, "BAD DECISIONS", I | T | Drunk | Stoned | Spaced, { .80f, .60f, .40f, .55f, .40f, .50f, .70f, .52f, .10f, 0 } },
};
// Verschiebung: WIDTH SWAY DETUNE MIX RATE DELAY AMOUNT SUB DUST PUNCH
struct Mood { const char* name; float d[10]; };
const Mood moods[5] = {
 { "SLIM",  { -.14f, -.10f, -.08f, -.08f, 0, -.08f, 0, 0, 0, 0 } }, { "FRESH", {} },
 { "SILKY", { .03f, -.14f, -.10f, .06f, -.10f, .04f, 0, 0, .06f, 0 } }, { "FARAWAY", { .08f, .04f, .06f, .16f, -.08f, .22f, 0, .03f, .14f, -.05f } }, { "", {} } };
}

String RusProcessor::bankName (int b) const { return banks[b]; }
int RusProcessor::numPresets() const { return numElementsInArray (presets); }
int RusProcessor::bankOf (int i) const { return presets[i].bank; }
String RusProcessor::presetTitle (int i) const { const String m = moods[presets[i].mood].name; return m.isEmpty() ? String (presets[i].name) : m + " " + presets[i].name; }
void RusProcessor::applyPreset (int i)
{
    const auto& r = presets[i]; const auto& m = moods[r.mood];
    for (int k = 0; k < 10; ++k) { if (k == DrunkBy) continue; const bool untouched = k == Punch && r.v[k] < 0.01f; setParam (ids[k], untouched ? 0.0f : jlimit (0.0f, 1.0f, r.v[k] + m.d[k])); }
    setParam ("one", r.mode & I ? 1.0f : 0.0f); setParam ("two", r.mode & II ? 1.0f : 0.0f); setParam ("twins", r.mode & T ? 1.0f : 0.0f); 
    setParam ("drunk", r.mode & Drunk ? r.v[DrunkBy] : 0.0f); setParam ("stonedby", r.mode & Stoned ? r.v[DrunkBy] : 0.0f); setParam ("spacedby", r.mode & Spaced ? r.v[DrunkBy] : 0.0f);
}
// Alte Projekte klingen so weiter wie vorher. Bis 1.2.0 war DRUNK ein Regler ohne Schalter, in 1.3.0 gab es einen AMOUNT fuer alle drei Zustaende,
// bis 1.5.0 hatte jeder Zustand Schalter und Regler. Jetzt ist der Regler alles: ganz links ist aus
void RusProcessor::convert (ValueTree& s)
{
    auto get = [&s] (const String& id, float def) { auto c = s.getChildWithProperty ("id", id); return c.isValid() ? (float) c.getProperty ("value") : def; };
    auto put = [&s] (const String& id, float v) { auto c = s.getChildWithProperty ("id", id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    const int version = s.getProperty ("shake", 1); if (version >= 3) return;
    if (version < 2 && ! s.getChildWithProperty ("id", "tipsy").isValid()) { const bool on = get ("drunk", 0) > 0.005f; put ("tipsy", on ? 1.0f : 0.0f); put ("stoned", 0); put ("spaced", 0); if (! on) put ("drunk", 0.5f); }
    if (version < 2 && ! s.getChildWithProperty ("id", "stonedby").isValid())
    {
        for (auto* id : { "stonedby", "spacedby" }) put (id, get ("drunk", 0.5f));
        const bool high[] = { get ("tipsy", 0) > 0.5f, get ("stoned", 0) > 0.5f, get ("spaced", 0) > 0.5f }; const int goal[] = { DrunkBy, StonedBy, SpacedBy };
        for (int m = 0; m < 8; ++m)
        {   // NEXT RATE und NEXT DEPTH sind um zwei Plaetze gerutscht. Wer AMOUNT bewegt hat, bewegt jetzt die Regler der eingeschalteten Zustaende
            const String id = "mod" + String (m + 1); const int t = roundToInt (get (id + "Target", 0)); const float extra = get (cellId (m, DrunkBy), 0);
            if (t >= 10) put (id + "Target", (float) (t + 2)); int main = -1; for (int k = 0; k < 3; ++k) if (high[k]) { if (t == DrunkBy && main < 0) { main = goal[k]; put (id + "Target", (float) main); } else put (cellId (m, goal[k]), t == DrunkBy ? get (id + "Depth", 0) : extra); }
        }
    }
    if (version < 2) for (int m = 0; m < 8; ++m)
    {   // bis 1.3.0 hatte MILK-SHAKE 16 statt 30 Notenwerte und nur NEXT RATE und NEXT DEPTH statt aller acht
        const String id = "mod" + String (m + 1); const int next = (m + 1) % 8, t = roundToInt (get (id + "Target", 0));
        if (get (id + "Sync", 1) > 0.5f) put (id + "Rate", milkshake::rateFromV1 (get (id + "Rate", 8.0f / 15.0f))); if (t >= numOwn) put (id + "Target", (float) (numOwn + next + (t > numOwn ? 8 : 0)));
        put (id + "Range", 0);
        for (int d = 0; d < 2; ++d) if (auto c = s.getChildWithProperty ("id", id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE")); c.isValid()) { put (cellId (m, numOwn + 8 * d + next), (float) c.getProperty ("value")); s.removeChild (c, nullptr); }
    }
    // Schalter aus heisst jetzt Regler auf 0. Was MILK-SHAKE dort bewegt hat, war nicht zu hoeren und bleibt auch jetzt still
    const char* const flags[] = { "tipsy", "stoned", "spaced" }; const int knob[] = { DrunkBy, StonedBy, SpacedBy };
    for (int k = 0; k < 3; ++k)
    {
        const bool lit = get (flags[k], 0) > 0.5f; if (auto c = s.getChildWithProperty ("id", flags[k]); c.isValid()) s.removeChild (c, nullptr); if (lit) continue; put (ids[knob[k]], 0);
        for (int m = 0; m < 8; ++m)
        {   // Hauptziel ohne Wirkung: Er zeigt jetzt mit DEPTH 0 auf sein eigenes RATE. So bleibt gleich, was er sonst noch bewegt
            put (cellId (m, knob[k]), 0); const String id = "mod" + String (m + 1); if (roundToInt (get (id + "Target", 0)) == knob[k]) { put (id + "Target", (float) (numOwn + m)); put (id + "Depth", 0); }
        }
    }
}

void RusProcessor::randomise()
{
    static const StringArray a { "STRETCHED", "SUNNY", "VELVET", "DOUBLE", "FOGGY", "SEASICK", "GOLDEN", "WOBBLY", "SLEEPY", "FLUFFY", "SWAYING", "HONEST" }, n { "HEIFER", "BARN", "DACHSHUND COW", "TWINS", "HIPS", "TAPE DECK", "BOVINE", "CREAM", "PANORAMA", "LIMOUSINE", "HAMMOCK", "MOO" };
    const int m = 1 + random.nextInt (7); setParam ("one", m & I ? 1.0f : 0.0f); setParam ("two", m & II ? 1.0f : 0.0f); setParam ("twins", m & T ? 1.0f : 0.0f);
    const int g = random.nextFloat() < .4f ? 1 + random.nextInt (7) : 0; auto mood = [&] (int bit) { return g & bit ? in (.3f, .8f) : 0.0f; };
    const float v[count] = { in (.42f, .8f), in (.25f, .85f), in (.12f, .65f), in (.32f, .64f), in (.22f, .7f), in (.05f, .75f), mood (1), in (.45f, .72f), random.nextFloat() < .5f ? in (.05f, .6f) : 0.0f, random.nextFloat() < .35f ? in (.2f, .8f) : 0.0f, mood (2), mood (4) };
    for (int k = 0; k < count; ++k) setParam (ids[k], v[k]); presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}

AudioProcessorEditor* RusProcessor::createEditor() { return new RusEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RusProcessor(); }
