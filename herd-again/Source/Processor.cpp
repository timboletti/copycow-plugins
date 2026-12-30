#include "Processor.h"
#include "Editor.h"
using namespace juce;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; using H = HerdProcessor; const herd::Settings def; const char* names[herd::kKnobs] = { "Time A", "Time B", "Repeats", "Pitch", "Speed", "Dirt", "Smear", "High Cut", "Wide", "Duck", "Mix", "Low Cut", "Auto A", "Auto B", "Drunk", "Stoned", "Spaced Out" };
    P::choice (l, "mode", "Mode", StringArray (herd::kModeNames, herd::kModes), 0); for (int k = 0; k < herd::kKnobs; ++k) P::knob (l, H::knobId (k), names[k], def.v[(size_t) k]); P::choice (l, "scale", "Scale", StringArray (herd::kScaleNames, herd::kScales), 0);
    const char* flags[H::kFlags] = { "Loop A", "Loop B", "Reverse A", "Reverse B", "Half A", "Half B", "Sync", "Link", "Overdub", "Last Note", "Digi", "Tape Stop", "On" }; for (int f = 0; f < H::kFlags; ++f) if (f == H::Link) P::choice (l, "link", "Link", StringArray (herd::kLinkNames, herd::kLinks), 0); else P::flag (l, H::flagId (f), flags[f], f == H::Sync || f == H::On);
    P::addMods (l, H::own(), { herd::Pitch, herd::Wide, herd::Mix, herd::Repeats, herd::Dirt, herd::HighCut, herd::Smear, herd::Speed });
    return l;
}
HerdProcessor::HerdProcessor() : CowProcessor (makeLayout(), "HERDAGAIN", own())
{
    for (int k = 0; k < herd::kKnobs; ++k) p.knob[(size_t) k] = apvts.getRawParameterValue (knobId (k)); for (int f = 0; f < kFlags; ++f) p.flag[(size_t) f] = apvts.getRawParameterValue (flagId (f)); p.mode = apvts.getRawParameterValue ("mode"); p.scale = apvts.getRawParameterValue ("scale");
    loadPreset (0);
    history.attach (*this, { "tapeStop" }, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load() }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 5) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; } });
}
herd::Settings HerdProcessor::settings (const float* o) const
{
    herd::Settings s; for (size_t k = 0; k < herd::kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, p.knob[k]->load() + (o ? o[k] : 0.0f)); auto f = [this] (int i) { return p.flag[(size_t) i]->load() > 0.5f; };
    s.mode = jlimit (0, herd::kModes - 1, roundToInt (p.mode->load())); s.scale = jlimit (0, herd::kScales - 1, roundToInt (p.scale->load())); s.loop = { f (LoopA), f (LoopB) }; s.rev = { f (RevA), f (RevB) }; s.half = { f (HalfA), f (HalfB) };
    s.sync = f (Sync); s.link = jlimit (0, herd::kLinks - 1, roundToInt (p.flag[Link]->load())); s.dub = f (Dub); s.last = f (Last); s.digi = f (Digi); s.stop = f (Stop); s.on = f (On);
    s.wet = p.knob[herd::Mix]->load() > 0.995f; return s;   // ganz rechts heisst: nur Echo, auch wenn MILK-SHAKE an MIX zieht
}
double HerdProcessor::getTailLengthSeconds() const
{
    const auto s = settings(); if (s.loop[0] || s.loop[1]) return std::numeric_limits<double>::infinity(); herd::Echoes e; const double end = herd::lay (s, bpmNow.load(), e); const double g = 0.3 + 0.66 * s.v[herd::Repeats]; return 1 + end * jmax (1.0, std::log (0.001) / std::log (g) / 8);
}

//==============================================================================
// Presets: ein Rezept, manchmal mit einer Laune davor. Welche es gibt, steht in "kept", ausgesucht per Klangvergleich (CowTests <Ordner> presets)
namespace
{
using namespace herd; using H = HerdProcessor;
constexpr float T32 = 0, S16 = .2f, T8 = .3f, D16 = .4f, E8 = .5f, T4 = .6f, D8 = .7f, Q4 = .8f, D4 = .9f;
constexpr int Tone = HighCut;   // In der Liste steht hier eine Klangfarbe: unter .5 dunkel, darueber duenn. cuts() macht daraus LOW CUT und HIGH CUT
enum { GoDrunk = 100, GoStoned, GoSpaced };   // Launen im Rezept: ihr Regler steht dann in der Mitte
struct Recipe { const char* name; int mode; std::array<float, LowCut> v; int f1 = -1, f2 = -1, scale = 0; };          // TIME A, B, REPEATS, PITCH, SPEED | DIRT, SMEAR, TONE, WIDE, DUCK, MIX
struct Bank { const char* name; Recipe r[6]; };
const Bank banks[7] = {
 { "DUB", {
  { "BARN DUB",      Sky,  { D8, Q4, .62f, .50f, .50f, .45f, .10f, .42f, .80f, .20f, .50f } },
  { "LAST CALL",     Sky,  { D8, Q4, .74f, .40f, .50f, .50f, .50f, .45f, .90f, 0,    .56f }, H::Last },
  { "SIREN COW",     Moon, { D8, D8, .68f, .62f, .50f, .60f, .20f, .46f, .80f, .25f, .50f } },
  { "SOUND SYSTEM",  Pong, { D8, Q4, .70f, .46f, .50f, .65f, .15f, .38f, .90f, .20f, .52f } },
  { "MUD ECHO",      Sky,  { Q4, D8, .60f, .50f, .56f, .85f, .35f, .30f, .70f, .15f, .48f } },
  { "SKANK",         Pong, { E8, D8, .52f, .50f, .50f, .35f, 0,    .60f, .85f, .30f, .46f } } } },
 { "PONG", {
  { "MATCH POINT",   Pong, { D8, E8, .60f, .50f, .50f, .10f, 0,    .58f, 1,    .30f, .50f }, H::Digi },
  { "RALLY",         Pong, { E8, E8, .66f, .50f, .50f, .20f, 0,    .52f, 1,    .20f, .48f } },
  { "DRUNK UMPIRE",  Pong, { E8, D8, .68f, .42f, .60f, .55f, .10f, .45f, .90f, .20f, .50f }, GoDrunk },
  { "FAST SERVE",    Pong, { S16, S16, .62f, .50f, .50f, .15f, 0,  .55f, 1,    .35f, .42f } },
  { "TRIPLE BOUNCE", Pong, { T8, T4, .64f, .55f, .50f, .25f, .10f, .52f, .95f, .25f, .48f } },
  { "SLOW MOTION",   Pong, { Q4, Q4, .62f, .38f, .72f, .45f, .40f, .44f, .90f, .20f, .52f }, GoStoned } } },
 { "RISE", {
  { "TAKE ME UP",    Ufo,  { D8, Q4, .66f, .86f, .50f, .30f, .20f, .55f, 1,    .30f, .52f } },
  { "OVER THE MOON", Moon, { D8, Q4, .66f, .78f, .50f, .30f, .15f, .50f, .90f, .35f, .52f } },
  { "HOT AIR",       Sky,  { D8, E8, .68f, .80f, .50f, .20f, .30f, .55f, .90f, .25f, .50f } },
  { "COW CHOIR",     Ufo,  { D8, E8, .70f, .90f, .50f, .15f, .60f, .50f, 1,    .30f, .52f }, -1, -1, 3 },
  { "LADDER",        Pong, { E8, E8, .74f, .92f, .50f, .10f, .10f, .55f, .90f, .30f, .48f }, H::Digi, -1, 1 },
  { "LIFT OFF",      Moon, { E8, D8, .72f, .96f, .30f, .35f, .25f, .56f, .90f, .20f, .50f } } } },
 { "FALL", {
  { "TAPE DOWN",     Sky,  { D8, Q4, .66f, .18f, .50f, .45f, .15f, .46f, .85f, .20f, .52f } },
  { "HAY TUMBLE",    Sky,  { Q4, D8, .72f, .34f, .12f, .25f, 0,    .50f, .90f, 0,    .50f } },
  { "DEEP SIESTA",   Moon, { Q4, D8, .70f, .22f, .80f, .60f, .75f, .35f, .80f, .40f, .55f }, GoStoned },
  { "SINKING BARN",  Ufo,  { D8, Q4, .68f, .12f, .50f, .50f, .35f, .42f, .95f, .30f, .52f } },
  { "FIFTHS DOWN",   Pong, { D8, E8, .70f, .15f, .50f, .25f, .20f, .48f, .95f, .30f, .50f }, -1, -1, 4 },
  { "WELL",          Moon, { E8, E8, .74f, .08f, .62f, .40f, .55f, .38f, .80f, .35f, .52f } } } },
 { "PAD", {
  { "FOG",           Moon, { D8, Q4, .74f, .50f, .60f, .30f, 1,    .44f, .95f, .30f, .54f } },
  { "MILK CLOUD",    Sky,  { Q4, D4, .78f, .56f, .50f, .15f, .90f, .52f, 1,    .35f, .54f } },
  { "HALO",          Ufo,  { D8, E8, .76f, .80f, .50f, .10f, .95f, .60f, 1,    .40f, .52f }, -1, -1, 4 },
  { "SLEEPING HERD", Moon, { Q4, Q4, .80f, .42f, .74f, .50f, .85f, .34f, .90f, .40f, .56f } },
  { "GLASS FIELD",   Ufo,  { E8, T8, .72f, .70f, .50f, 0,    .80f, .68f, 1,    .35f, .50f }, H::Digi, -1, 3 },
  { "NIGHT BUS",     Pong, { D8, D4, .72f, .45f, .55f, .55f, .70f, .36f, .90f, .30f, .54f } } } },
 { "DIGI", {
  { "MILK POWDER",   Ufo,  { D16, E8, .60f, .20f, .50f, .70f, 0,   .56f, 1,    .20f, .45f }, H::Digi },
  { "CLEAN PLATE",   Sky,  { D8, Q4, .58f, .50f, .50f, 0,    0,    .55f, .90f, .25f, .46f }, H::Digi },
  { "EIGHT BIT COW", Pong, { S16, D16, .62f, .50f, .50f, .85f, 0,  .55f, 1,    .20f, .42f }, H::Digi },
  { "ROBOT HERD",    Ufo,  { E8, S16, .66f, .75f, .50f, .55f, 0,   .52f, 1,    .25f, .46f }, H::Digi, -1, 2 },
  { "SPREADSHEET",   Moon, { S16, E8, .64f, .50f, .50f, .05f, 0,   .60f, .90f, .30f, .44f }, H::Digi },
  { "MODEM",         Pong, { T32, S16, .72f, .84f, .38f, .75f, 0,  .58f, 1,    .20f, .42f }, H::Digi, GoSpaced } } },
 { "WEIRD", {
  { "BACKWARDS",     Sky,  { Q4, D8, .60f, .50f, .50f, .30f, .10f, .50f, .90f, .25f, .52f }, H::RevB },
  { "ABDUCTION",     Ufo,  { D8, Q4, .70f, .85f, .40f, .40f, .30f, .54f, 1,    .20f, .54f }, GoSpaced },
  { "PUB CRAWL",     Moon, { E8, D8, .68f, .44f, .64f, .60f, .25f, .46f, 1,    .15f, .52f }, GoDrunk, GoStoned },
  { "MIRROR",        Pong, { D8, D8, .66f, .50f, .50f, .20f, .20f, .52f, 1,    .20f, .52f }, H::RevA, H::RevB },
  { "STAMPEDE",      Sky,  { Q4, Q4, .80f, .60f, .02f, .35f, 0,    .52f, 1,    0,    .50f }, GoDrunk },
  { "WRONG PLANET",  Ufo,  { T4, D8, .72f, .10f, .70f, .55f, .50f, .48f, 1,    .20f, .54f }, GoSpaced, H::RevA } } } };
struct Mood { const char* name; float rep, pitch, speed, dirt, smear, tone, duck, mix; };
const Mood moods[10] = { { "PLAIN", 0, 0, 0, 0, 0, 0, 0, 0 }, { "WARM", .03f, 0, 0, .15f, .08f, -.08f, 0, .01f }, { "SHORT", -.20f, 0, 0, -.05f, -.05f, .03f, 0, 0 }, { "ENDLESS", .16f, 0, 0, .04f, .12f, -.03f, .12f, 0 }, { "BRIGHT", 0, .02f, 0, -.12f, 0, .10f, .05f, -.02f },
 { "SLEEPY", .04f, -.05f, .16f, .08f, .20f, -.10f, .05f, .02f }, { "NERVOUS", .02f, .04f, -.18f, .03f, 0, .04f, -.05f, -.01f }, { "POLITE", -.06f, 0, 0, -.08f, .04f, 0, .45f, 0 }, { "BLURRY", .05f, 0, .04f, .05f, .40f, -.04f, .10f, .02f }, { "RUSTY", 0, -.03f, 0, .35f, 0, -.06f, 0, .02f } };
// Laune * 6 + Rezept, je Bank. Nur was sich hoerbar unterscheidet: WARM, BRIGHT, POLITE, BLURRY und RUSTY sind kaum vom Rezept zu trennen
const std::vector<int> kept[7] = {
 { 0, 1, 2, 3, 4, 5, 33, 38, 39, 41 }, { 0, 1, 2, 3, 4, 5, 30, 32, 34, 35, 36, 37, 38, 41 }, { 0, 1, 2, 3, 4, 5, 34 }, { 1, 2, 3, 4, 5, 15, 17, 34 }, { 0, 1, 3, 4, 5, 20, 35 }, { 0, 1, 2, 3, 4, 5, 32 }, { 0, 1, 2, 3, 4, 5, 17, 39 } };
void cuts (float* v, float tone)
{
    v[HighCut] = tone < .48f ? jlimit (0.2f, 1.0f, (float) (std::log (400 * std::pow (55.0, tone * 2.0) * 1.5 / 300) / std::log (20000.0 / 300))) : 1.0f;
    v[LowCut] = tone > .52f ? jlimit (0.0f, 1.0f, (float) (std::log (jmax (20.0, 25 * std::pow (60.0, (tone - .5) * 2) * 0.8) / 20) / std::log (60.0))) : 0.0f;
}
struct Pick { const Recipe& r; const Mood& m; };
Pick pick (int i) { size_t b = 0; while (i >= (int) kept[b].size()) i -= (int) kept[b++].size(); const int k = kept[b][(size_t) i]; return { banks[b].r[k % 6], moods[k / 6] }; }
}
void HerdProcessor::convert (ValueTree& s)
{
    const int version = s.getProperty ("shake", 1); if (version >= 4) return; auto find = [&s] (const String& id) { return s.getChildWithProperty ("id", id); };
    auto get = [&find] (const String& id, float def) { auto c = find (id); return c.isValid() ? (float) c.getProperty ("value") : def; };
    auto put = [&] (const String& id, float v) { auto c = find (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    auto move = [&] (const String& from, const String& to) { if (auto c = find (from); c.isValid()) { const float v = c.getProperty ("value"); s.removeChild (c, nullptr); put (to, v); } };
    for (auto* id : { "drunk", "stoned", "spaced" }) put (id, get (id, 0) > 0.5f ? 0.5f : 0.0f);   // bis 1.11.1 Schalter, die Mitte des Reglers ist genauso stark
    if (version == 3) { for (int m = 0; m < 8; ++m) { const String id = "mod" + String (m + 1) + "Target"; const int t = roundToInt (get (id, 0)); if (t >= Drunk) put (id, (float) (t + kKnobs - Drunk)); } return; }
    for (auto* id : { "timeA", "timeB" }) put (id, timeFromV1 (get (id, 0.7f), get ("sync", 1) > 0.5f)); for (auto* id : { "autoA", "autoB" }) put (id, 0.5f);
    if (version == 2) { for (int m = 0; m < 8; ++m) { const String id = "mod" + String (m + 1) + "Target"; const int t = roundToInt (get (id, 0)); if (t >= AutoA) put (id, (float) (t + kKnobs - AutoA)); } return; }   // 1.7.0 hatte zwei Regler weniger
    const bool old = ! find ("lowcut").isValid(); const int own = old ? LowCut : AutoA;   // bis 1.5.0 gab es TONE statt LOW CUT und HIGH CUT
    if (old) { float v[kKnobs] {}; cuts (v, get ("tone", 0.5f)); put ("lowcut", v[LowCut]); put ("highcut", v[HighCut]); if (auto c = find ("tone"); c.isValid()) s.removeChild (c, nullptr); }
    for (int m = 0; m < 8; ++m)
    {   // bis 1.6.0 hatte MILK-SHAKE 16 statt 30 Notenwerte und nur NEXT RATE und NEXT DEPTH statt aller acht
        const String id = "mod" + String (m + 1); const int next = (m + 1) % 8, t = roundToInt (get (id + "Target", 0)); move (id + "ToTONE", id + "ToHIGHCUT");
        if (get (id + "Sync", 1) > 0.5f) put (id + "Rate", milkshake::rateFromV1 (get (id + "Rate", 8.0f / 15.0f))); if (t >= own) put (id + "Target", (float) (kKnobs + next + (t > own ? 8 : 0)));
        for (int d = 0; d < 2; ++d) move (id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE"), cellId (m, kKnobs + 8 * d + next));
    }
}
int HerdProcessor::numBanks() const { return 7; }
int HerdProcessor::bankSize (int b) const { return (int) kept[b].size(); }
String HerdProcessor::bankName (int b) const { return banks[b].name; }
String HerdProcessor::presetTitle (int i) const { const auto q = pick (i); return (&q.m == moods ? String() : String (q.m.name) + " ") + q.r.name; }
void HerdProcessor::applyPreset (int i)
{
    const auto q = pick (i); const auto& r = q.r; const auto& m = q.m; std::array<float, kKnobs> v {}; std::copy (r.v.begin(), r.v.end(), v.begin()); v[TimeA] = timeFromV1 (v[TimeA], true); v[TimeB] = timeFromV1 (v[TimeB], true); v[AutoA] = v[AutoB] = 0.5f; for (int f : { r.f1, r.f2 }) if (f >= GoDrunk) v[(size_t) (Drunk + f - GoDrunk)] = 0.5f; auto add = [&v] (int k, float d, float lo, float hi) { v[(size_t) k] = jlimit (lo, hi, v[(size_t) k] + d); };
    add (Repeats, m.rep, .1f, .95f); add (Pitch, m.pitch, 0, 1); add (Speed, m.speed, 0, 1); add (Dirt, m.dirt, 0, 1); add (Smear, m.smear, 0, 1); add (Tone, m.tone, .2f, .8f); cuts (v.data(), v[Tone]); add (Duck, m.duck, 0, .9f); add (Mix, m.mix, .2f, .7f);
    setParam ("mode", (float) r.mode); for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (v[(size_t) k] * 100) / 100); setParam ("scale", (float) r.scale); for (int f = 0; f < On; ++f) setParam (flagId (f), f == r.f1 || f == r.f2 || f == Sync ? 1.0f : 0.0f);
}
void HerdProcessor::randomise()
{
    static const StringArray a { "SECOND", "LATE", "LOST", "DIZZY", "LUNAR", "MUDDY", "BORROWED", "SLEEPY", "RUBBER", "MIDNIGHT", "WOBBLY", "FAMOUS" }, n { "BALLOON", "HERD", "SERVE", "COWBELL", "TRACTOR", "ORBIT", "PASTURE", "RETURN", "MILKMAN", "JOYRIDE", "ABDUCTION", "MOOD" };
    const double times[] = { 0.5, 2.0 / 3, 0.75, 1, 1.5, 1.0 / 3, 0.375, 2, 0.25, 1.25 }; auto maybe = [this] (float c) { return random.nextFloat() < c; }; const int ta = random.nextInt (10), tb = (ta + 1 + random.nextInt (9)) % 10; auto drift = [&] { return maybe (.75f) ? .5f : maybe (.5f) ? in (.2f, .42f) : in (.6f, .9f); }; auto mood = [&] (float c) { return maybe (c) ? in (.25f, .85f) : 0.0f; };
    setParam ("mode", (float) random.nextInt (kModes)); float set[kKnobs] = { timeFor (times[ta]), timeFor (times[tb]), in (.4f, .78f), maybe (.3f) ? .5f : in (.1f, .95f), maybe (.5f) ? .5f : in (.1f, .85f), in (0, .75f), maybe (.5f) ? .1f : in (.3f, 1), maybe (.5f) ? 1 : in (.5f, .9f), in (.6f, 1), maybe (.5f) ? 0 : in (.2f, .7f), in (.42f, .58f), maybe (.5f) ? 0 : in (.15f, .55f), drift(), drift(), mood (.25f), mood (.2f), mood (.25f) }; for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (set[k] * 100) / 100);
    setParam ("scale", maybe (.6f) ? 0 : (float) (1 + random.nextInt (4))); const float chance[On] = { 0, 0, .15f, .2f, 0, 0, 1, 0, 0, .1f, .25f, 0 }; for (int f = RevA; f < On; ++f) if (f != HalfA && f != HalfB && f != Dub) setParam (flagId (f), f == Sync || maybe (chance[f]) ? 1.0f : 0.0f);   // laufende Loops bleiben
    setParam ("link", maybe (.75f) ? 0 : (float) (1 + random.nextInt (kLinks - 1)));
    presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* HerdProcessor::createEditor() { return new HerdEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HerdProcessor(); }
