#include "Processor.h"
#include "Editor.h"
using namespace juce;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; using H = DejaProcessor; const deja::Settings def; const char* names[deja::kKnobs] = { "Time", "Spread", "Notes", "Deja Moo", "Length", "Jitter", "Bias", "Repeats", "Tone", "Wide", "Mix", "Glide", "Rattle", "Holes" };
    for (int k = 0; k < deja::kKnobs; ++k) P::knob (l, H::knobId (k), names[k], def.v[(size_t) k]); P::choice (l, "scale", "Scale", StringArray (deja::kScaleNames, deja::kScales), def.scale); P::flag (l, "sync", "Sync", true); P::flag (l, "on", "On", true); P::flag (l, "keepTones", "Keep Tones", false); P::flag (l, "keepBeat", "Keep Beat", false);
    P::addMods (l, H::own(), { deja::Spread, deja::Bias, deja::DejaMoo, deja::Jitter, deja::Notes, deja::Wide, deja::Tone, deja::Mix });
    return l;
}
DejaProcessor::DejaProcessor() : CowProcessor (makeLayout(), "DEJAMOO", own())
{
    for (int k = 0; k < deja::kKnobs; ++k) p.knob[(size_t) k] = apvts.getRawParameterValue (knobId (k)); p.scale = apvts.getRawParameterValue ("scale"); p.sync = apvts.getRawParameterValue ("sync"); p.on = apvts.getRawParameterValue ("on"); p.keepTones = apvts.getRawParameterValue ("keepTones"); p.keepBeat = apvts.getRawParameterValue ("keepBeat");
    loadPreset (0);
    history.attach (*this, {}, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), letGo, ringText (engine.getHome()) }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 7) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; letGo = (float) (*a)[5]; if (deja::Ring r; (*a)[6].toString() != ringText (engine.getHome()) && ringFrom ((*a)[6].toString(), r)) engine.putHome (r); } });
}
deja::Settings DejaProcessor::settings (const float* o) const
{
    deja::Settings s; for (size_t k = 0; k < deja::kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, p.knob[k]->load() + (o ? o[k] : 0.0f));
    s.scale = jlimit (0, deja::kScales - 1, roundToInt (p.scale->load())); s.sync = p.sync->load() > 0.5f; s.on = p.on->load() > 0.5f; s.keepTones = p.keepTones->load() > 0.5f; s.keepBeat = p.keepBeat->load() > 0.5f; s.hood = hood.mode.load (std::memory_order_relaxed); s.noise = hood.noise.load (std::memory_order_relaxed); return s;
}
String DejaProcessor::ringText (const deja::Ring& r) { StringArray a; for (auto& m : r) for (float x : { m.a, m.b, m.c, m.d, m.q, m.e, m.f, m.hole }) a.add (String (x, 10)); return a.joinIntoString (" "); }
bool DejaProcessor::ringFrom (const String& t, deja::Ring& r)
{
    StringArray a; a.addTokens (t, " ", ""); if (a.size() != deja::kMarbles * 8) return false; for (int k = 0; k < deja::kMarbles; ++k) { auto f = [&] (int i) { return a[k * 8 + i].getFloatValue(); }; r[(size_t) k] = { f (0), f (1), f (2), f (3), f (4), f (5), f (6), f (7) }; } return true;
}
// Die Murmeln gehoeren zum Projekt, sonst waere das festgehaltene Muster nach dem Laden weg
void DejaProcessor::saveExtra (ValueTree& t) const
{
    StringArray a; for (auto& m : engine.getRing()) for (float x : { m.a, m.b, m.c, m.d }) a.add (String (x, 10)); t.setProperty ("marbles", a.joinIntoString (" "), nullptr); a.clear(); for (auto& m : engine.getRing()) for (float x : { m.q, m.e, m.f, m.hole }) a.add (String (x, 10)); t.setProperty ("splinters", a.joinIntoString (" "), nullptr); t.setProperty ("letGo", letGo, nullptr); hood.save (t);
}
// Bis 1.1 war STEPS Gleiten und Tonvorrat in einem Regler, 1.2 hatte dafuer NOTES und GLIDE. Seit 1.3 gibt es RATTLE und HOLES, und MILK-SHAKE hat 30 Notenwerte
// und MOD1 RATE bis MOD8 DEPTH statt NEXT RATE und NEXT DEPTH. Alte Projekte klingen nach dem Umrechnen gleich
void DejaProcessor::convert (ValueTree& s)
{
    auto at = [&s] (const String& id) { return s.getChildWithProperty ("id", id); }; auto get = [&at] (const String& id, float def) { auto c = at (id); return c.isValid() ? (float) c["value"] : def; };
    auto put = [&] (const String& id, float v) { auto c = at (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); }; auto drop = [&] (const String& id) { if (auto c = at (id); c.isValid()) s.removeChild (c, nullptr); };
    if ((int) s.getProperty ("shake", 1) >= 2) return; const bool first = at ("steps").isValid() && ! at ("glide").isValid(); const int oldOwn = first ? 11 : 12;
    if (first) { const float x = get ("steps", 0.6f); put ("notes", x < 0.5f ? 0.125f : x < 0.72f ? 0.375f : x < 0.9f ? 0.625f : 0.875f); put ("glide", x < 0.4f ? 1 - x / 0.4f : 0.0f); drop ("steps"); }
    for (int m = 0; m < 8; ++m)
    {
        const String id = "mod" + String (m + 1); const int next = (m + 1) % 8, t = roundToInt (get (id + "Target", 0)); if (first) { put (id + "ToNOTES", get (id + "ToSTEPS", 0)); drop (id + "ToSTEPS"); }
        if (get (id + "Sync", 1) > 0.5f) put (id + "Rate", milkshake::rateFromV1 (get (id + "Rate", 8.0f / 15))); if (t >= oldOwn) put (id + "Target", (float) (numOwn + next + (t > oldOwn ? 8 : 0)));
        for (int d = 0; d < 2; ++d) { const String old = id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE"); put (cellId (m, numOwn + 8 * d + next), get (old, 0)); drop (old); }
    }
}
void DejaProcessor::loadExtra (const ValueTree& t)
{
    hood.load (t); letGo = jlimit (0.0f, 1.0f, (float) t.getProperty ("letGo", 0.1f)); StringArray a; a.addTokens (t.getProperty ("marbles").toString(), " ", ""); if (a.size() != deja::kMarbles * 4) return;
    deja::Ring r; for (int k = 0; k < deja::kMarbles; ++k) { auto f = [&] (int i) { return jlimit (0.0f, 1.0f, a[k * 4 + i].getFloatValue()); }; r[(size_t) k] = { f (0), f (1), f (2), f (3) }; deja::Dice::extras (r[(size_t) k]); }
    a.clear(); a.addTokens (t.getProperty ("splinters").toString(), " ", ""); if (a.size() == deja::kMarbles * 4) for (int k = 0; k < deja::kMarbles; ++k) { auto& m = r[(size_t) k]; m.q = jlimit (0.0f, 1.0f, a[k * 4].getFloatValue()); m.e = jlimit (0.0f, 1.0f, a[k * 4 + 1].getFloatValue()); m.f = jlimit (0.0f, 1.0f, a[k * 4 + 2].getFloatValue()); m.hole = jlimit (-1.0f, 1.0f, a[k * 4 + 3].getFloatValue()); }
    engine.setRing (r);
}
deja::Ring DejaProcessor::throwRing (const deja::Settings& s, uint32_t seed)
{
    using namespace deja; Dice d; d.s = seed * 2654435761u | 1; for (int i = 0; i < 8; ++i) d.next(); Ring best; float most = -1.0e9f; const int n = jmax (2, lengthOf (s));
    for (int go = 0; go < 60; ++go)
    {
        Ring r; for (auto& m : r) m = d.marble(); float score = 0; int home = 0; std::vector<int> seen;
        for (int k = 0; k < n; ++k) { const float a = pitchOf (s, r[(size_t) k]), b = pitchOf (s, r[(size_t) ((k + 1) % n)]); const int q = roundToInt (a); if (std::find (seen.begin(), seen.end(), q) == seen.end()) seen.push_back (q); if (((q % 12) + 12) % 12 == 0) ++home; const float step = std::abs (a - b); score += step < 0.5f ? -0.6f : step > 13 ? -0.5f : 0.3f; score += 0.4f * jmin (1.0f, std::abs (r[(size_t) k].c - r[(size_t) ((k + 1) % n)].c) * 2); }
        for (int k = 0; k < n; ++k) for (int q = 0; q < k; ++q) { const auto &x = r[(size_t) k], &y = r[(size_t) q]; const float dx = (panOf (s, x) - panOf (s, y)) * 290, dy = (pitchOf (s, x) - pitchOf (s, y)) * 2.9f, away = std::sqrt (dx * dx + dy * dy); if (away < 45) score -= (45 - away) / 45 * 4 / (float) n; }   // liegen nicht uebereinander
        score += (float) jmin (5, (int) seen.size()) * 0.8f + (home > 0 && home * 2 <= n + 1 ? 1.2f : 0.0f); if (score > most) { most = score; best = r; }
    }
    return best;
}

//==============================================================================
// Rezepte (9 Baenke zu 6) mal Launen (10). In der Liste steht nur, was sich deutlich unterscheidet, siehe kept. Namen hoechstens 21 Zeichen
namespace
{
using namespace deja; constexpr int perBank = 60;
constexpr float S16T = .1f, S16 = .2f, T8 = .3f, D16 = .4f, E8 = .5f, T4 = .6f, D8 = .7f, Q4 = .8f; constexpr float L (int n) { return (float) (n - 1) / 15; }
struct Recipe { const char* name; int scale; std::array<float, kKnobs> v; int keep = 0; };   // keep: 1 = TONES, 2 = BEAT          // TIME, SPREAD, NOTES, DEJA MOO | LENGTH, JITTER, BIAS, REPEATS, TONE, WIDE, MIX, GLIDE, RATTLE, HOLES
struct Bank { const char* name; Recipe r[6]; };
const Bank banks[9] = {
 { "MELODY", {
  { "HEARD IT",       2, { E8,  .50f, .375f, .50f, L (5), 0,    .50f, .45f, 0,    .80f, .50f, 0 } },
  { "MUSIC BOX",      1, { D16, .45f, .375f, .50f, L (8), 0,    .68f, .55f, 0,    .90f, .48f, 0 } },
  { "SMALL TOWN",     0, { D8,  .38f, .375f, .50f, L (4), 0,    .50f, .38f, .08f, .70f, .50f, 0 } },
  { "NURSERY",        2, { E8,  .40f, .375f, .50f, L (3), 0,    .60f, .45f, 0,    .75f, .50f, 0 } },
  { "BELL TOWER",     3, { Q4,  .55f, .375f, .50f, L (6), 0,    .55f, .32f, 0,    1,    .52f, 0 } },
  { "HALF ASLEEP",    0, { D8,  .42f, .375f, .60f, L (6), .10f, .42f, .40f, .10f, .85f, .52f, 0 } } } },
 { "RHYTHM", {
  { "FIVE FOUR",      1, { D16, .30f, .625f, .50f, L (5), 0,    .55f, .62f, 0,    1,    .48f, 0 } },
  { "SEVEN COWS",     0, { S16, .35f, .625f, .50f, L (7), 0,    .50f, .70f, 0,    .90f, .45f, 0 } },
  { "GALLOP",         2, { T8,  .25f, .375f, .50f, L (3), 0,    .50f, .60f, 0,    .85f, .46f, 0 } },
  { "ON THE GRID",    0, { S16, .12f, .375f, .50f, L (4), 0,    .50f, .55f, .05f, 1,    .44f, 0 } },
  { "OFF THE GRID",   0, { E8,  .20f, .375f, .50f, L (6), .55f, .50f, .50f, 0,    .90f, .46f, 0 } },
  { "TRIPLE MILK",    3, { T4,  .35f, .625f, .50f, L (4), 0,    .52f, .42f, 0,    .90f, .48f, 0 } } } },
 { "GLASS", {
  { "GLASS BARN",     2, { D16, .35f, .875f, .30f, L (7), .10f, .80f, .65f, 0,    1,    .46f, 0 } },
  { "ICE CUBES",      3, { S16, .45f, .625f, .50f, L (6), .15f, .82f, .58f, 0,    1,    .44f, 0 } },
  { "CHANDELIER",     1, { T8,  .50f, .625f, .65f, L (8), .08f, .80f, .75f, 0,    1,    .44f, 0 } },
  { "THIN AIR",       2, { E8,  .30f, .375f, .50f, L (5), .05f, .88f, .50f, 0,    .95f, .46f, 0 } },
  { "FIREFLIES",      2, { S16, .60f, .375f, .08f, L (9), .50f, .78f, .62f, 0,    1,    .44f, 0 } },
  { "SNOW GLOBE",     1, { D8,  .55f, .375f, .22f, L (8), .35f, .75f, .50f, .05f, 1,    .48f, 0 } } } },
 { "DEEP", {
  { "DEEP POCKET",    0, { D8,  .35f, .875f, .75f, L (4), .10f, .25f, .35f, .15f, .60f, .52f, 0 } },
  { "CELLAR",         0, { Q4,  .40f, .375f, .50f, L (5), 0,    .28f, .30f, .20f, .70f, .52f, 0 } },
  { "SLOW BULL",      0, { Q4,  .25f, .625f, .50f, L (3), 0,    .22f, .35f, .10f, .60f, .54f, 0 } },
  { "UNDERPASS",      3, { E8,  .45f, .625f, .50f, L (6), .08f, .32f, .48f, .25f, .80f, .50f, 0 } },
  { "HEAVY HOOVES",   0, { E8,  .15f, .875f, .50f, L (4), .20f, .25f, .40f, .10f, .75f, .50f, 0 } },
  { "MIDNIGHT FEED",  0, { D8,  .50f, .375f, .35f, L (7), .15f, .35f, .45f, .10f, .85f, .52f, 0 } } } },
 { "SLIDE", {
  { "SLIDING COW",    0, { D8,  .45f, .125f, .40f, L (4), .15f, .45f, .40f, .05f, .80f, .50f, .8f } },
  { "WET FLOOR",      0, { E8,  .30f, .125f, .50f, L (5), .10f, .50f, .50f, 0,    .85f, .50f, .95f } },
  { "SIREN",          0, { Q4,  .55f, .125f, .50f, L (2), 0,    .55f, .35f, .10f, .70f, .50f, .875f } },
  { "TROMBONE",       0, { D8,  .25f, .125f, .50f, L (4), 0,    .42f, .40f, 0,    .70f, .52f, .5f } },
  { "SEASICK",        0, { E8,  .16f, .125f, .20f, L (6), .40f, .48f, .55f, .10f, .90f, .52f, .75f } },
  { "RUBBER GATE",    0, { D16, .65f, .125f, .70f, L (5), .20f, .55f, .55f, 0,    1,    .48f, .625f } } } },
 { "BROKEN", {
  { "ARCADE",         0, { S16, .55f, .625f, .50f, L (3), 0,    .58f, .70f, .72f, .90f, .42f, 0 } },
  { "EIGHT BIT COW",  1, { D16, .45f, .375f, .50f, L (8), 0,    .55f, .60f, .60f, .85f, .44f, 0 } },
  { "BAD CABLE",      0, { E8,  .20f, .125f, .10f, L (5), .60f, .50f, .50f, .50f, .90f, .46f, 0 } },
  { "OLD SAMPLER",    2, { E8,  .40f, .375f, .50f, L (6), .06f, .45f, .45f, .35f, .80f, .50f, 0 } },
  { "MODEM",          3, { S16T,.70f, .625f, .30f, L (9), .10f, .65f, .85f, .80f, 1,    .38f, 0 } },
  { "LOW BATTERY",    0, { D8,  .30f, .125f, .50f, L (3), .10f, .35f, .40f, .55f, .70f, .48f, .7f } } } },
 { "CHAOS", {
  { "LOST MARBLES",   0, { D16, .70f, .375f, 0,    L (8), .55f, .55f, .60f, 0,    1,    .48f, 0 } },
  { "MARBLE RAIN",    2, { S16, .80f, .375f, 0,    L (16),.80f, .55f, 1,    0,    1,    .42f, 0 } },
  { "SPILLED",        0, { E8,  .75f, .125f, .05f, L (8), 1,    .50f, .65f, .10f, 1,    .46f, 0 } },
  { "SHELL GAME",     2, { E8,  .50f, .625f, 1,    L (3), 0,    .50f, .55f, 0,    1,    .48f, 0 } },
  { "STUMBLE HOME",   2, { E8,  .25f, .375f, .62f, L (7), .90f, .40f, .50f, .15f, .70f, .50f, 0 } },
  { "WHO SAID THAT",  3, { Q4,  .85f, .625f, .15f, L (6), .30f, .50f, .40f, 0,    1,    .50f, 0 } } } },
 { "HOLES", {
  { "NO COW",         0, { S16, .40f, .375f, .50f, L (7), 0,    .50f, .70f, 0,    .90f, .48f, 0,    0,    .50f } },
  { "SAME BEAT",      2, { S16, .55f, .375f, 0,    L (8), 0,    .50f, .70f, 0,    .90f, .50f, 0,    .30f, .45f }, 2 },
  { "SWISS CHEESE",   1, { T8,  .45f, .625f, .50f, L (11),0,    .60f, .75f, 0,    1,    .46f, 0,    0,    .60f } },
  { "MISSING TEETH",  0, { D16, .20f, .875f, .50f, L (5), 0,    .40f, .65f, .12f, .85f, .48f, 0,    0,    .40f } },
  { "NEW BEAT",       3, { E8,  .50f, .375f, .15f, L (6), .30f, .55f, .60f, 0,    1,    .48f, 0,    .20f, .45f }, 1 },
  { "FENCE GAP",      0, { S16, .30f, .625f, .85f, L (9), .10f, .45f, .80f, 0,    1,    .44f, .30f, 0,    .55f } } } },
 { "RATTLE", {
  { "SPLIT SCREEN",   0, { E8,  .40f, .375f, .50f, L (4), 0,    .50f, .50f, 0,    .90f, .46f, 0,    .80f } },
  { "LOOSE BOLT",     2, { D8,  .55f, .625f, .50f, L (5), .20f, .60f, .45f, 0,    1,    .48f, 0,    .60f } },
  { "TYPEWRITER",     3, { Q4,  .15f, .875f, .40f, L (6), 0,    .55f, .40f, .15f, .90f, .46f, 0,    1,    .15f } },
  { "HAILSTORM",      1, { D16, .60f, .375f, .05f, L (12),.25f, .78f, .60f, 0,    1,    .42f, 0,    .75f, .25f } },
  { "DRUM ROLL",      0, { Q4,  0,    .375f, .50f, L (3), 0,    .50f, .35f, 0,    .70f, .48f, 0,    1 } },
  { "POPCORN COW",    2, { T4,  .75f, .625f, .20f, L (7), .15f, .60f, .50f, .30f, 1,    .46f, 0,    .70f, .30f } } } } };
struct Mood { const char* name; float spread, fresh, jit, bias, rep, tone, wide, mix; };
const Mood moods[10] = { { "", 0, 0, 0, 0, 0, 0, 0, 0 }, { "SHORT", 0, 0, 0, 0, -.18f, 0, 0, .01f }, { "LONG", 0, 0, 0, 0, .20f, 0, 0, -.02f }, { "LOOSE", 0, 0, .28f, 0, 0, .02f, 0, 0 }, { "BRIGHT", 0, 0, 0, .10f, 0, 0, .05f, -.02f },
 { "DARK", 0, 0, 0, -.10f, 0, .05f, 0, .01f }, { "WILD", .22f, 0, .08f, 0, .04f, 0, .06f, 0 }, { "SHY", -.16f, 0, 0, 0, -.06f, 0, -.25f, -.03f }, { "DUSTY", 0, 0, .04f, 0, 0, .22f, -.05f, 0 }, { "FRESH", .04f, 1, .03f, 0, 0, 0, 0, 0 } };
}
// Feste Nummer = Bank * 60 + Laune * 6 + Rezept. Aus ihr werden auch die Murmeln gewuerfelt, deshalb nie neu durchzaehlen
namespace { const std::vector<int> kept[9] = {
    { 0, 1, 2, 4, 16 },
    { 60, 61, 62, 63, 64, 65 },
    { 120, 121, 122, 123, 129, 124, 125, 137 },
    { 180, 186, 181, 223, 182, 184, 185 },
    { 240, 252, 241, 242, 243, 244, 245 },
    { 300, 301, 302, 304, 305, 311 },
    { 360, 366, 361, 362, 374, 363, 364, 365, 377 },
    { 420, 421, 422, 423, 424, 425 },
    { 480, 481, 482, 483, 484, 485 } }; }
String DejaProcessor::bankName (int b) const { return banks[b].name; }
int DejaProcessor::bankSize (int b) const { return (int) kept[b].size(); }
static int fixedNumber (int i) { for (auto& k : kept) { if (i < (int) k.size()) return k[(size_t) i]; i -= (int) k.size(); } return kept[0][0]; }
String DejaProcessor::presetTitle (int n) const { const int i = fixedNumber (n); return (i % perBank / 6 ? String (moods[i % perBank / 6].name) + " " : String()) + banks[i / perBank].r[i % 6].name; }
void DejaProcessor::applyPreset (int n)
{
    const int i = fixedNumber (n); const auto& r = banks[i / perBank].r[i % 6]; const auto& m = moods[i % perBank / 6]; auto v = r.v; auto add = [&v] (int k, float d, float lo, float hi) { v[(size_t) k] = jlimit (lo, hi, v[(size_t) k] + d); };
    add (Spread, m.spread, .06f, 1); add (Jitter, m.jit, 0, 1); add (Bias, m.bias, .12f, .92f); add (Repeats, m.rep, .1f, 1); add (Tone, m.tone, 0, .85f); add (Wide, m.wide, .2f, 1); add (Mix, m.mix, .3f, .6f); if (m.fresh > 0) v[DejaMoo] = v[DejaMoo] > 0.45f ? .28f : v[DejaMoo] > .02f ? 0 : .12f;   // FRESH: das Muster veraendert sich langsam
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (v[(size_t) k] * 1000) / 1000); setParam ("scale", (float) r.scale); setParam ("sync", 1); setParam ("keepTones", (r.keep & 1) ? 1.0f : 0.0f); setParam ("keepBeat", (r.keep & 2) ? 1.0f : 0.0f); letGo = 0.1f; auto s = settings(); engine.setRing (throwRing (s, (uint32_t) (i + 1)));
}
void DejaProcessor::randomise()
{
    static const StringArray a { "SECOND", "GLASSY", "LOST", "DIZZY", "ROLLING", "LUCKY", "BORROWED", "SLEEPY", "CRYSTAL", "MIDNIGHT", "CLUMSY", "FAMOUS" }, n { "MARBLE", "HERD", "DICE", "COWBELL", "TRACTOR", "POCKET", "PASTURE", "MEMORY", "MILKMAN", "STAIRCASE", "REPLAY", "MOOD" };
    auto maybe = [this] (float c) { return random.nextFloat() < c; }; auto one = [this] (std::initializer_list<float> l) { return *(l.begin() + random.nextInt ((int) l.size())); };
    const float set[kKnobs] = { one ({ S16, T8, D16, D16, E8, E8, D8 }), in (.15f, .8f), one ({ .125f, .375f, .375f, .375f, .625f, .625f, .875f }), one ({ .5f, .5f, .5f, 0, .25f, .35f, .7f, .9f }), L (2 + random.nextInt (8)), maybe (.5f) ? 0 : in (.05f, .9f), in (.25f, .8f), in (.25f, .75f), maybe (.6f) ? 0 : in (.1f, .75f), in (.6f, 1), in (.42f, .56f), maybe (.75f) ? 0 : in (.2f, .95f), maybe (.6f) ? 0 : in (.2f, .8f), maybe (.55f) ? 0 : in (.12f, .55f) };
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (set[k] * 1000) / 1000); setParam ("scale", (float) random.nextInt (kScales)); setParam ("sync", 1); { const auto s = settings(); const auto old = engine.getRing(); auto ring = throwRing (s, (uint32_t) random.nextInt()); if (s.keepTones || s.keepBeat) for (size_t k = 0; k < ring.size(); ++k) ring[k] = Engine::fresh (s, old[k], ring[k]); engine.setRing (ring); }   // TONES und BEAT gelten auch hier
    presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* DejaProcessor::createEditor() { return new DejaEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DejaProcessor(); }
