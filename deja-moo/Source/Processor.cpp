#include "Processor.h"
#include "Editor.h"
using namespace juce;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; using H = DejaProcessor; const deja::Settings def; const char* names[deja::kKnobs] = { "Time", "Spread", "Steps", "Deja Moo", "Length", "Jitter", "Bias", "Repeats", "Tone", "Wide", "Mix" };
    for (int k = 0; k < deja::kKnobs; ++k) P::knob (l, H::knobId (k), names[k], def.v[(size_t) k]); P::choice (l, "scale", "Scale", StringArray (deja::kScaleNames, deja::kScales), def.scale); P::flag (l, "sync", "Sync", true); P::flag (l, "on", "On", true);
    P::addMods (l, H::own(), { deja::Spread, deja::Bias, deja::DejaMoo, deja::Jitter, deja::Steps, deja::Wide, deja::Tone, deja::Mix });
    return l;
}
DejaProcessor::DejaProcessor() : CowProcessor (makeLayout(), "DEJAMOO", own())
{
    for (int k = 0; k < deja::kKnobs; ++k) p.knob[(size_t) k] = apvts.getRawParameterValue (knobId (k)); p.scale = apvts.getRawParameterValue ("scale"); p.sync = apvts.getRawParameterValue ("sync"); p.on = apvts.getRawParameterValue ("on");
    loadPreset (0);
}
deja::Settings DejaProcessor::settings (const float* o) const
{
    deja::Settings s; for (size_t k = 0; k < deja::kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, p.knob[k]->load() + (o ? o[k] : 0.0f));
    s.scale = jlimit (0, deja::kScales - 1, roundToInt (p.scale->load())); s.sync = p.sync->load() > 0.5f; s.on = p.on->load() > 0.5f; return s;
}
// Die Murmeln gehoeren zum Projekt, sonst waere das festgehaltene Muster nach dem Laden weg
void DejaProcessor::saveExtra (ValueTree& t) const
{
    StringArray a; for (auto& m : engine.getRing()) for (float x : { m.a, m.b, m.c, m.d }) a.add (String (x, 10)); t.setProperty ("marbles", a.joinIntoString (" "), nullptr); t.setProperty ("letGo", letGo, nullptr);
}
void DejaProcessor::loadExtra (const ValueTree& t)
{
    letGo = jlimit (0.0f, 1.0f, (float) t.getProperty ("letGo", 0.1f)); StringArray a; a.addTokens (t.getProperty ("marbles").toString(), " ", ""); if (a.size() != deja::kMarbles * 4) return;
    deja::Ring r; for (int k = 0; k < deja::kMarbles; ++k) { auto f = [&] (int i) { return jlimit (0.0f, 1.0f, a[k * 4 + i].getFloatValue()); }; r[(size_t) k] = { f (0), f (1), f (2), f (3) }; } engine.setRing (r);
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
// Rezepte (7 Baenke zu 6) mal Launen (10). In der Liste steht nur, was sich deutlich unterscheidet, siehe kept. Namen hoechstens 21 Zeichen
namespace
{
using namespace deja; constexpr int perBank = 60;
constexpr float S16T = .1f, S16 = .2f, T8 = .3f, D16 = .4f, E8 = .5f, T4 = .6f, D8 = .7f, Q4 = .8f; constexpr float L (int n) { return (float) (n - 1) / 15; }
struct Recipe { const char* name; int scale; std::array<float, kKnobs> v; };          // TIME, SPREAD, STEPS, DEJA MOO | LENGTH, JITTER, BIAS, REPEATS, TONE, WIDE, MIX
struct Bank { const char* name; Recipe r[6]; };
const Bank banks[7] = {
 { "MELODY", {
  { "HEARD IT",       2, { E8,  .50f, .60f, .50f, L (5), 0,    .50f, .45f, 0,    .80f, .50f } },
  { "MUSIC BOX",      1, { D16, .45f, .60f, .50f, L (8), 0,    .68f, .55f, 0,    .90f, .48f } },
  { "SMALL TOWN",     0, { D8,  .38f, .60f, .50f, L (4), 0,    .50f, .38f, .08f, .70f, .50f } },
  { "NURSERY",        2, { E8,  .40f, .60f, .50f, L (3), 0,    .60f, .45f, 0,    .75f, .50f } },
  { "BELL TOWER",     3, { Q4,  .55f, .60f, .50f, L (6), 0,    .55f, .32f, 0,    1,    .52f } },
  { "HALF ASLEEP",    0, { D8,  .42f, .60f, .60f, L (6), .10f, .42f, .40f, .10f, .85f, .52f } } } },
 { "RHYTHM", {
  { "FIVE FOUR",      1, { D16, .30f, .80f, .50f, L (5), 0,    .55f, .62f, 0,    1,    .48f } },
  { "SEVEN COWS",     0, { S16, .35f, .80f, .50f, L (7), 0,    .50f, .70f, 0,    .90f, .45f } },
  { "GALLOP",         2, { T8,  .25f, .60f, .50f, L (3), 0,    .50f, .60f, 0,    .85f, .46f } },
  { "ON THE GRID",    0, { S16, .12f, .60f, .50f, L (4), 0,    .50f, .55f, .05f, 1,    .44f } },
  { "OFF THE GRID",   0, { E8,  .20f, .60f, .50f, L (6), .55f, .50f, .50f, 0,    .90f, .46f } },
  { "TRIPLE MILK",    3, { T4,  .35f, .80f, .50f, L (4), 0,    .52f, .42f, 0,    .90f, .48f } } } },
 { "GLASS", {
  { "GLASS BARN",     2, { D16, .35f, .95f, .30f, L (7), .10f, .80f, .65f, 0,    1,    .46f } },
  { "ICE CUBES",      3, { S16, .45f, .80f, .50f, L (6), .15f, .82f, .58f, 0,    1,    .44f } },
  { "CHANDELIER",     1, { T8,  .50f, .80f, .65f, L (8), .08f, .80f, .75f, 0,    1,    .44f } },
  { "THIN AIR",       2, { E8,  .30f, .60f, .50f, L (5), .05f, .88f, .50f, 0,    .95f, .46f } },
  { "FIREFLIES",      2, { S16, .60f, .60f, .08f, L (9), .50f, .78f, .62f, 0,    1,    .44f } },
  { "SNOW GLOBE",     1, { D8,  .55f, .60f, .22f, L (8), .35f, .75f, .50f, .05f, 1,    .48f } } } },
 { "DEEP", {
  { "DEEP POCKET",    0, { D8,  .35f, .95f, .75f, L (4), .10f, .25f, .35f, .15f, .60f, .52f } },
  { "CELLAR",         0, { Q4,  .40f, .60f, .50f, L (5), 0,    .28f, .30f, .20f, .70f, .52f } },
  { "SLOW BULL",      0, { Q4,  .25f, .80f, .50f, L (3), 0,    .22f, .35f, .10f, .60f, .54f } },
  { "UNDERPASS",      3, { E8,  .45f, .80f, .50f, L (6), .08f, .32f, .48f, .25f, .80f, .50f } },
  { "HEAVY HOOVES",   0, { E8,  .15f, .95f, .50f, L (4), .20f, .25f, .40f, .10f, .75f, .50f } },
  { "MIDNIGHT FEED",  0, { D8,  .50f, .60f, .35f, L (7), .15f, .35f, .45f, .10f, .85f, .52f } } } },
 { "SLIDE", {
  { "SLIDING COW",    0, { D8,  .45f, .08f, .40f, L (4), .15f, .45f, .40f, .05f, .80f, .50f } },
  { "WET FLOOR",      0, { E8,  .30f, .02f, .50f, L (5), .10f, .50f, .50f, 0,    .85f, .50f } },
  { "SIREN",          0, { Q4,  .55f, .05f, .50f, L (2), 0,    .55f, .35f, .10f, .70f, .50f } },
  { "TROMBONE",       0, { D8,  .25f, .20f, .50f, L (4), 0,    .42f, .40f, 0,    .70f, .52f } },
  { "SEASICK",        0, { E8,  .16f, .10f, .20f, L (6), .40f, .48f, .55f, .10f, .90f, .52f } },
  { "RUBBER GATE",    0, { D16, .65f, .15f, .70f, L (5), .20f, .55f, .55f, 0,    1,    .48f } } } },
 { "BROKEN", {
  { "ARCADE",         0, { S16, .55f, .80f, .50f, L (3), 0,    .58f, .70f, .72f, .90f, .42f } },
  { "EIGHT BIT COW",  1, { D16, .45f, .60f, .50f, L (8), 0,    .55f, .60f, .60f, .85f, .44f } },
  { "BAD CABLE",      0, { E8,  .20f, .45f, .10f, L (5), .60f, .50f, .50f, .50f, .90f, .46f } },
  { "OLD SAMPLER",    2, { E8,  .40f, .60f, .50f, L (6), .06f, .45f, .45f, .35f, .80f, .50f } },
  { "MODEM",          3, { S16T,.70f, .80f, .30f, L (9), .10f, .65f, .85f, .80f, 1,    .38f } },
  { "LOW BATTERY",    0, { D8,  .30f, .12f, .50f, L (3), .10f, .35f, .40f, .55f, .70f, .48f } } } },
 { "CHAOS", {
  { "LOST MARBLES",   0, { D16, .70f, .60f, 0,    L (8), .55f, .55f, .60f, 0,    1,    .48f } },
  { "MARBLE RAIN",    2, { S16, .80f, .60f, 0,    L (16),.80f, .55f, 1,    0,    1,    .42f } },
  { "SPILLED",        0, { E8,  .75f, .45f, .05f, L (8), 1,    .50f, .65f, .10f, 1,    .46f } },
  { "SHELL GAME",     2, { E8,  .50f, .80f, 1,    L (3), 0,    .50f, .55f, 0,    1,    .48f } },
  { "STUMBLE HOME",   2, { E8,  .25f, .60f, .62f, L (7), .90f, .40f, .50f, .15f, .70f, .50f } },
  { "WHO SAID THAT",  3, { Q4,  .85f, .80f, .15f, L (6), .30f, .50f, .40f, 0,    1,    .50f } } } } };
struct Mood { const char* name; float spread, fresh, jit, bias, rep, tone, wide, mix; };
const Mood moods[10] = { { "", 0, 0, 0, 0, 0, 0, 0, 0 }, { "SHORT", 0, 0, 0, 0, -.18f, 0, 0, .01f }, { "LONG", 0, 0, 0, 0, .20f, 0, 0, -.02f }, { "LOOSE", 0, 0, .28f, 0, 0, .02f, 0, 0 }, { "BRIGHT", 0, 0, 0, .10f, 0, 0, .05f, -.02f },
 { "DARK", 0, 0, 0, -.10f, 0, .05f, 0, .01f }, { "WILD", .22f, 0, .08f, 0, .04f, 0, .06f, 0 }, { "SHY", -.16f, 0, 0, 0, -.06f, 0, -.25f, -.03f }, { "DUSTY", 0, 0, .04f, 0, 0, .22f, -.05f, 0 }, { "FRESH", .04f, 1, .03f, 0, 0, 0, 0, 0 } };
}
// Feste Nummer = Bank * 60 + Laune * 6 + Rezept. Aus ihr werden auch die Murmeln gewuerfelt, deshalb nie neu durchzaehlen
namespace { const std::vector<int> kept[7] = {
    { 0, 1, 2, 4, 16 },
    { 60, 61, 62, 63, 64, 65 },
    { 120, 121, 122, 123, 129, 124, 125, 137 },
    { 180, 186, 181, 223, 182, 184, 185 },
    { 240, 252, 241, 242, 243, 244, 245 },
    { 300, 301, 302, 304, 305, 311 },
    { 360, 366, 361, 362, 374, 363, 364, 365, 377 } }; }
String DejaProcessor::bankName (int b) const { return banks[b].name; }
int DejaProcessor::bankSize (int b) const { return (int) kept[b].size(); }
static int fixedNumber (int i) { for (auto& k : kept) { if (i < (int) k.size()) return k[(size_t) i]; i -= (int) k.size(); } return kept[0][0]; }
String DejaProcessor::presetTitle (int n) const { const int i = fixedNumber (n); return (i % perBank / 6 ? String (moods[i % perBank / 6].name) + " " : String()) + banks[i / perBank].r[i % 6].name; }
void DejaProcessor::applyPreset (int n)
{
    const int i = fixedNumber (n); const auto& r = banks[i / perBank].r[i % 6]; const auto& m = moods[i % perBank / 6]; auto v = r.v; auto add = [&v] (int k, float d, float lo, float hi) { v[(size_t) k] = jlimit (lo, hi, v[(size_t) k] + d); };
    add (Spread, m.spread, .06f, 1); add (Jitter, m.jit, 0, 1); add (Bias, m.bias, .12f, .92f); add (Repeats, m.rep, .1f, 1); add (Tone, m.tone, 0, .85f); add (Wide, m.wide, .2f, 1); add (Mix, m.mix, .3f, .6f); if (m.fresh > 0) v[DejaMoo] = v[DejaMoo] > 0.45f ? .28f : v[DejaMoo] > .02f ? 0 : .12f;   // FRESH: das Muster veraendert sich langsam
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (v[(size_t) k] * 1000) / 1000); setParam ("scale", (float) r.scale); setParam ("sync", 1); letGo = 0.1f; auto s = settings(); engine.setRing (throwRing (s, (uint32_t) (i + 1)));
}
void DejaProcessor::randomise()
{
    static const StringArray a { "SECOND", "GLASSY", "LOST", "DIZZY", "ROLLING", "LUCKY", "BORROWED", "SLEEPY", "CRYSTAL", "MIDNIGHT", "CLUMSY", "FAMOUS" }, n { "MARBLE", "HERD", "DICE", "COWBELL", "TRACTOR", "POCKET", "PASTURE", "MEMORY", "MILKMAN", "STAIRCASE", "REPLAY", "MOOD" };
    auto maybe = [this] (float c) { return random.nextFloat() < c; }; auto one = [this] (std::initializer_list<float> l) { return *(l.begin() + random.nextInt ((int) l.size())); };
    const float set[kKnobs] = { one ({ S16, T8, D16, D16, E8, E8, D8 }), in (.15f, .8f), one ({ .1f, .6f, .6f, .6f, .8f, .8f, .95f }), one ({ .5f, .5f, .5f, 0, .25f, .35f, .7f, .9f }), L (2 + random.nextInt (8)), maybe (.5f) ? 0 : in (.05f, .9f), in (.25f, .8f), in (.25f, .75f), maybe (.6f) ? 0 : in (.1f, .75f), in (.6f, 1), in (.42f, .56f) };
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (set[k] * 1000) / 1000); setParam ("scale", (float) random.nextInt (kScales)); setParam ("sync", 1); engine.setRing (throwRing (settings(), (uint32_t) random.nextInt()));
    presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* DejaProcessor::createEditor() { return new DejaEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DejaProcessor(); }
