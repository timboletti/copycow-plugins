#include "Processor.h"
#include "Editor.h"
using namespace juce;
using namespace lapse;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; using H = LapseProcessor; const Settings def; const char* names[kKnobs] = { "Stripes", "Shift", "Fade", "Shuffle", "Twins", "Mutate", "Mix", "Dry Wet", "Repeat Size", "Pitch Tune", "Crush Grit", "Reverse Chunks", "Half Stretch", "Stop Curve", "Mute Holes", "Repeat Amount", "Reverse Amount", "Half Amount", "Pitch Amount", "Stop Amount", "Crush Amount", "Mute Amount" };
    for (int k = 0; k < kKnobs; ++k) P::knob (l, H::knobId (k), names[k], def.v[(size_t) k]);
    P::choice (l, "cut", "Cut", { "GRID", "HITS", "FREE" }, 0); P::choice (l, "bars", "Bars", { "1", "2", "4" }, 1); P::flag (l, "keepOne", "Keep The One", true); P::flag (l, "fx", "Effects", true); P::flag (l, "catch", "Loop", false); P::flag (l, "on", "On", true); P::knob (l, "from", "Part Start", 0); P::knob (l, "to", "Part End", 1); P::knob (l, "master", "Master", 0.75f);
    P::addMods (l, H::own(), { Shuffle, Tune, Size, Twins, Grit, Shift, DryWet, Mix });
    return l;
}
LapseProcessor::LapseProcessor() : CowProcessor (makeLayout(), "COWLAPSE", own())
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    for (int k = 0; k < kKnobs; ++k) p.knob[(size_t) k] = raw (knobId (k)); p.mode = raw ("cut"); p.bars = raw ("bars"); p.one = raw ("keepOne"); p.fx = raw ("fx"); p.caught = raw ("catch"); p.on = raw ("on"); p.a = raw ("from"); p.b = raw ("to"); master = raw ("master");
    dice.s = (uint32_t) random.nextInt() | 1; loadPreset (0);
    static_assert (sizeof (Pattern) == 3 * kMax + sizeof (int) + (2 * 48 + 3 * kMax) * sizeof (float));   // ohne Luecken, damit zwei Muster sich Byte fuer Byte vergleichen lassen
    history.attach (*this, { "catch", "on" }, [this] { const auto q = engine.pattern.load(); return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), var (&q, sizeof (q)) }); },
                    [this] (const var& v)
                    {
                        auto* a = v.getArray(); if (a == nullptr || a->size() != 6) return; presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4];
                        const var made = (*a)[5]; if (auto* m = made.getBinaryData(); m != nullptr && m->getSize() == sizeof (Pattern)) { Pattern q; m->copyTo (&q, 0, sizeof (q)); engine.pattern.store (q); }
                    });
}
Settings LapseProcessor::settings (const float* o) const
{
    Settings s; for (int k = 0; k < kKnobs; ++k) s.v[(size_t) k] = jlimit (0.0f, 1.0f, p.knob[(size_t) k]->load() + (o && k < kOwn ? o[k] : 0.0f));
    s.mode = jlimit (0, 2, roundToInt (p.mode->load())); s.bars = 1 << jlimit (0, 2, roundToInt (p.bars->load())); s.one = p.one->load() > 0.5f; s.fx = p.fx->load() > 0.5f; s.caught = p.caught->load() > 0.5f; s.on = p.on->load() > 0.5f; s.a = jmin (p.a->load(), p.b->load()); s.b = jmax (p.a->load(), p.b->load()); return s;
}

//==============================================================================
// Der festgehaltene Loop gehoert zum Projekt. Er ueberlebt auch einen Neustart des Audiogeraets und eine andere Samplerate
static std::unique_ptr<Clip> fitted (const Clip& c, double sr)
{
    auto out = std::make_unique<Clip> (c); if (std::abs (c.rate - sr) < 0.5) return out; const double step = c.rate / sr; const int n = (int) ((double) c.l.size() / step); out->rate = sr; out->l.assign ((size_t) n, 0); out->r = out->l; const auto& q = Sinc::get(); const int set = Sinc::pick (step); auto go = [&] (const std::vector<float>& x, std::vector<float>& y) { std::vector<float> in (x.size() + 2 * Sinc::taps, 0.0f); std::copy (x.begin(), x.end(), in.begin() + Sinc::taps); alignas (32) float k[Sinc::taps]; for (int i = 0; i < n; ++i) { const double at = i * step; const auto w = (size_t) at; q.row (set, at - (double) w, k); y[(size_t) i] = Sinc::dot (in.data() + w + Sinc::taps - (Sinc::half - 1), k); } }; go (c.l, out->l); go (c.r, out->r); return out;
}
void LapseProcessor::prepareEngine (double sr)
{
    if (auto c = engine.grab()) { clip = std::move (c); clipId = engine.frozenId.load(); } engine.prepare (sr); hoodSound.prepare (sr); lowRest.prepare (sr); gain = -1; setLatencySamples (0);
    if (clip != nullptr && p.caught->load() > 0.5f) engine.give (fitted (*clip, sr));
}
void LapseProcessor::output (float* l, float* r, int n)
{
    const float want = p.on->load() > 0.5f ? masterGain (master->load()) : 1.0f, glide = 1 - (float) std::exp (-1 / (getSampleRate() * 0.01)); if (gain < 0) gain = want; float top[2] {};
    for (int i = 0; i < n; ++i) { gain += (want - gain) * glide; if (std::abs (want - gain) < 1.0e-5f) gain = want; l[i] *= gain; r[i] *= gain; top[0] = jmax (top[0], std::abs (l[i])); top[1] = jmax (top[1], std::abs (r[i])); }
    for (size_t c = 0; c < 2; ++c) if (top[c] > outPeak[c].load (std::memory_order_relaxed)) outPeak[c].store (top[c], std::memory_order_relaxed);
}
void LapseProcessor::saveExtra (ValueTree& t) const
{
    const auto q = engine.pattern.load(); auto line = [] (auto& a, int digits) { StringArray s; for (auto x : a) s.add (digits ? String ((double) x, digits) : String ((int) x)); return s.joinIntoString (" "); };
    t.setProperty ("cells", line (q.cells, 0), nullptr); t.setProperty ("ord", line (q.ord, 0), nullptr); t.setProperty ("len", line (q.len, 0), nullptr); t.setProperty ("count", q.n, nullptr); t.setProperty ("snap", snap, nullptr); if (cow >= 0) t.setProperty ("cow", cow == 1, nullptr); hood.save (t); t.setProperty ("throwA", line (q.a, 6), nullptr); t.setProperty ("throwB", line (q.b, 6), nullptr); t.setProperty ("throwT", line (q.t, 6), nullptr); t.setProperty ("throwU", line (q.u, 6), nullptr); t.setProperty ("cuts", line (q.cut, 6), nullptr);
    if (p.caught->load() < 0.5f) return; const int id = engine.frozenId.load();
    if (tape.id != id || tape.text.isEmpty())
    {
        auto c = engine.grab(); if (c == nullptr && clip != nullptr) c = std::make_unique<Clip> (*clip); if (c == nullptr) return; const int n = (int) c->l.size(); AudioBuffer<float> b (2, n); b.copyFrom (0, 0, c->l.data(), n); b.copyFrom (1, 0, c->r.data(), n); MemoryBlock mb; { FlacAudioFormat f; auto os = std::make_unique<MemoryOutputStream> (mb, false); if (auto* w = f.createWriterFor (os.get(), c->rate, 2, 24, {}, 5)) { os.release(); std::unique_ptr<AudioFormatWriter> own_ (w); own_->writeFromAudioSampleBuffer (b, 0, n); } } tape.text = String (c->beats, 3) + "|" + mb.toBase64Encoding(); tape.id = id;
    }
    t.setProperty ("loop", tape.text, nullptr);
}
// 1.0.0: elf eigene Ziele, 16 Notenwerte statt 30, nur NEXT RATE und NEXT DEPTH statt aller acht. Ablauf aus LACTIC-ACID 1.3.0
void LapseProcessor::convert (ValueTree& s)
{
    if ((int) s.getProperty ("mods", 1) >= 2) return; constexpr int oldOwn = 11;
    auto at = [&s] (const String& id) { return s.getChildWithProperty ("id", id); }; auto put = [&] (const String& id, float v) { auto c = at (id); if (! c.isValid()) { c = ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    for (int k = 0; k < 8; ++k)
    {
        const String id = "mod" + String (k + 1); const int next = (k + 1) % 8;
        if (auto c = at (id + "Rate"); c.isValid()) if (auto y = at (id + "Sync"); ! y.isValid() || (float) y["value"] > 0.5f) c.setProperty ("value", milkshake::rateFromV1 ((float) c["value"]), nullptr);
        if (auto c = at (id + "Target"); c.isValid()) { const int t = roundToInt ((float) c["value"]); if (t >= oldOwn) c.setProperty ("value", (float) (numOwn + next + (t > oldOwn ? 8 : 0)), nullptr); }
        for (int d = 0; d < 2; ++d) if (auto c = at (id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE")); c.isValid()) { put (cellId (k, numOwn + 8 * d + next), (float) c["value"]); s.removeChild (c, nullptr); }
    }
}
void LapseProcessor::loadExtra (const ValueTree& t)
{
    snap = jlimit (0, 4, (int) t.getProperty ("snap", 2)); cow = t.hasProperty ("cow") ? ((bool) t["cow"] ? 1 : 0) : -1; hood.load (t); Pattern q; auto read = [&t] (const char* id, auto& a, double lo, double hi) { StringArray s; s.addTokens (t.getProperty (id).toString(), " ", ""); if (s.size() != (int) a.size()) return; for (size_t i = 0; i < a.size(); ++i) a[i] = (std::decay_t<decltype (a[0])>) jlimit (lo, hi, s[(int) i].getDoubleValue()); };
    q.roll (dice); read ("cells", q.cells, 0, 254); read ("ord", q.ord, 0, kMax - 1); read ("len", q.len, 0, kMax - 1); read ("throwA", q.a, 0, 0.999999); read ("throwB", q.b, 0, 0.999999); read ("throwT", q.t, 0, 1); read ("throwU", q.u, 0, 1); read ("cuts", q.cut, 0, 1); q.n = jlimit (0, kMax, (int) t.getProperty ("count", 0)); engine.pattern.store (q); history.reset();
    const String text = t.getProperty ("loop").toString(); clip = nullptr; tape = {}; if (text.isEmpty()) return; MemoryBlock mb; if (! mb.fromBase64Encoding (text.fromFirstOccurrenceOf ("|", false, false))) return;
    FlacAudioFormat f; std::unique_ptr<AudioFormatReader> r (f.createReaderFor (new MemoryInputStream (mb, false), true)); if (r == nullptr || r->lengthInSamples < 64 || r->lengthInSamples > (int64) (13 * r->sampleRate)) return; const int n = (int) r->lengthInSamples; AudioBuffer<float> b (2, n); r->read (&b, 0, n, 0, true, true);
    auto c = std::make_unique<Clip>(); c->rate = r->sampleRate; c->beats = jlimit (4.0, 16.0, text.upToFirstOccurrenceOf ("|", false, false).getDoubleValue()); c->l.assign (b.getReadPointer (0), b.getReadPointer (0) + n); c->r.assign (b.getReadPointer (1), b.getReadPointer (1) + n); clip = std::move (c); if (getSampleRate() > 0) engine.give (fitted (*clip, getSampleRate()));
}

File LapseProcessor::renderLoop() const
{
    auto c = engine.grab(); if (c == nullptr) return {}; auto e = std::make_unique<Engine>(); auto s = settings(); s.v[Mutate] = 0; s.caught = true; s.on = true; const double sr = c->rate, bpm = 60 * c->beats * sr / (double) c->l.size(), size = jmax (0.004, (double) (s.b - s.a)) * c->beats, from = s.a * c->beats; const int n = (int) std::lround (size * 60 / bpm * sr);
    e->pattern.store (engine.pattern.load()); e->prepare (sr); e->give (std::move (c)); AudioBuffer<float> out (2, n); float l[32], r[32]; for (int round = 0; round < 2; ++round) for (int at = 0; at < n; at += 32) { const int m = jmin (32, n - at); std::fill (l, l + 32, 0.0f); std::fill (r, r + 32, 0.0f); e->process (l, r, m, s, from + round * size + at / sr * bpm / 60, bpm, true); out.copyFrom (0, at, l, m); out.copyFrom (1, at, r, m); }
    const auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("COPYCOW").getNonexistentChildFile ("COW-LAPSE " + File::createLegalFileName (presetName) + " " + String (roundToInt (bpm)) + " BPM", ".wav", false); f.getParentDirectory().createDirectory(); auto os = f.createOutputStream(); if (os == nullptr) return {}; WavAudioFormat w; if (auto* wr = w.createWriterFor (os.get(), sr, 2, 24, {}, 0)) { os.release(); std::unique_ptr<AudioFormatWriter> own_ (wr); own_->writeFromAudioSampleBuffer (out, 0, n); return f; } return {};
}

//==============================================================================
void LapseProcessor::edit (std::function<void (Pattern&)> f) { keep(); auto q = engine.pattern.load(); f (q); engine.pattern.store (q); dirty = true; }
void LapseProcessor::bake()
{
    const auto s = settings(); auto q = engine.pattern.load(); const auto f = makeFrame (s, q, [this] (int i) { return engine.env (i); }); q.fit (f.n); for (int i = 0; i < f.n; ++i) { q.ord[(size_t) i] = (int8_t) f.o[(size_t) i]; q.len[(size_t) i] = (int8_t) f.l[(size_t) i]; } engine.pattern.store (q); setParam ("shuffle", 0); setParam ("twins", 0);
}
void LapseProcessor::moveChop (int from, int to) { auto q = engine.pattern.load(); q.fit (stripesOf (settings())); if (from == to || jmin (from, to) < 0 || jmax (from, to) >= q.n) return; q.move (from, to); engine.pattern.store (q); dirty = true; keep(); }
void LapseProcessor::sort()
{
    keep(); bake(); auto q = engine.pattern.load(); auto c = q.cells; for (int i = 0; i < q.n; ++i) c[(size_t) q.len[(size_t) i]] = q.cells[(size_t) i]; q.cells = c; q.plain(); engine.pattern.store (q); dirty = true;
}
void LapseProcessor::wipe() { edit ([] (Pattern& q) { q.cells.fill (0); }); }
void LapseProcessor::diceEffects() { edit ([this] (Pattern& q) { const float d = in (0.3f, 0.65f); for (auto& c : q.cells) { c = 0; if (dice.next() < d) { c = (uint8_t) (1 << (1 + dice.below (kFx))); if (dice.next() < 0.3f) c |= (uint8_t) (1 << (1 + dice.below (kFx - 1))); } } }); }

//==============================================================================
// Muster: je Platz die Effekte als Ziffern, 1 REPEAT 2 REVERSE 3 HALF 4 PITCH 5 STOP 6 CRUSH 7 MUTE. Es wiederholt sich ueber alle Plaetze
namespace
{
struct Set { int knob; float v; }; struct Recipe { const char* name; int stripes; const char* cells; std::vector<Set> set; }; struct Bank { const char* name; std::vector<Recipe> r; };
constexpr int A (int fx) { return Amount1 + fx - 1; }
const std::vector<Bank>& banks()
{
    static const std::vector<Bank> b {
     { "GLITCH", {
      { "MILK ERROR",      16, "0,0,1,0,2,0,3,0,14,0,7,0,0,5,2,16", {} },
      { "PIXEL UDDER",     16, "0,6,0,16,1,0,6,3,6,1,0,6,0,6,64,5", { { Grit, .6f } } },
      { "CORRUPT CUD",     16, "0,0,26,0,1,0,5,16,0,3,0,24,0,1,72,2", { { Shuffle, .15f } } },
      { "BAD SECTOR",      32, "0,0,0,1,0,6,0,0,2,0,7,0,0,16,0,0", { { Size, .43f } } },
      { "LOOSE CABLE",     32, "0,0,7,0,0,0,7,7,0,0,1,0,0,7,0,6", { { A (Hole), .7f }, { Fade, .08f } } },
      { "BLUE SCREAM",      8, "0,0,16,5,0,3,1,26", { { Size, .71f }, { Grit, .75f } } },
      { "SYNTAX TERROR",   24, "0,0,1,0,4,0,0,2,16,0,7,0", { { Twins, .2f }, { Tune, 1 } } } } },
     { "STUTTER", {
      { "STUTTER",         16, "0,0,1,1", {} },
      { "BRAINFREEZE",      4, "0,1,14,1", { { Size, .57f } } },
      { "MACHINE GUN CALF", 8, "0,0,0,1", { { Size, .86f } } },
      { "LAST BITE",       16, "0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1", { { Size, .43f } } },
      { "ST ST STEER",      8, "0,1,0,1,0,0,1,1", { { A (Repeat), .5f }, { Size, .43f } } },
      { "ZIPPER",           4, "0,1,0,14", { { Size, 1 }, { Tune, .71f } } },
      { "HICCUP",          16, "0,0,0,1,0,0,1,0,0,0,0,1,0,1,0,0", { { A (Repeat), .5f }, { Size, .29f } } } } },
     { "SHUFFLE", {
      { "WRONG STABLE",    16, "0,0,0,0,0,0,0,1", { { Shuffle, .8f }, { Twins, .15f } } },
      { "SEEING DOUBLE",   16, "0", { { Shuffle, .2f }, { Twins, .6f } } },
      { "GENTLE HERDING",   8, "0", { { Shuffle, .25f } } },
      { "STAMPEDE",        32, "0", { { Shuffle, 1 } } },
      { "TWIN TOWN",        8, "0", { { Twins, .9f } } },
      { "NEW ORDER",       16, "0", { { Shuffle, .5f } } },
      { "GHOST HERD",      16, "0", { { Shuffle, .7f }, { Mix, .5f } } } } },
     { "REVERSE", {
      { "BACKWARDS",       16, "0,2", {} },
      { "REWIND THE HERD",  8, "0,2,0,0,0,2,3,2", { { Shuffle, .25f } } },
      { "MOONWALK",         4, "2", { { Chunks, .6f } } },
      { "INHALE",           8, "0,2", { { A (Reverse), .5f } } },
      { "TAIL FIRST",       2, "2", {} },
      { "YES NO YES",      16, "0,0,2,0,0,2,0,24", { { Tune, .29f } } } } },
     { "SLOW", {
      { "SLOW FOOD",        8, "0,3", {} },
      { "TREACLE",          4, "3", { { Stretch, .5f } } },
      { "BRAKES",          16, "0,0,0,5", {} },
      { "DOWN THE DRAIN",   8, "0,0,0,0,0,0,4,45", { { Tune, 0 } } },
      { "TAPE DECK COW",    4, "0,5,0,35", { { Curve, .3f } } },
      { "NAP TIME",         8, "0,0,3,0,0,5,3,5", { { Stretch, .5f }, { Curve, .7f } } },
      { "POWER CUT",        2, "0,5", { { Curve, .2f } } } } },
     { "PITCH", {
      { "DEEP END",        16, "4", { { Tune, 0 }, { Twins, .3f } } },
      { "FIFTH LEG",        8, "0,4,0,4", { { Tune, .79f } } },
      { "CHIPMOONK",       16, "0,0,4,0,0,14,0,4", { { Tune, 1 }, { Size, .14f } } },
      { "HALF COW",         8, "0,34", { { Tune, .29f } } },
      { "OCTAVE BARN",     16, "0,4,0,0,4,0,0,14", { { Tune, 0 }, { Size, .43f } } },
      { "THIRD EYE",        8, "0,0,4,0,24,0,4,0", { { Tune, .625f }, { DryWet, .6f } } } } },
     { "DIRT", {
      { "ROBO-COW",        16, "6", {} },
      { "EIGHT BIT BARN",  16, "0,6,0,6", { { Grit, .75f } } },
      { "RUST",            16, "6", { { Grit, .2f }, { DryWet, .6f } } },
      { "MODEM",           32, "0,16,0,6,0,0,46,0", { { Grit, .85f }, { Size, .57f }, { Shuffle, .3f } } },
      { "BROKEN ARCADE",    8, "0,16,6,46,0,6,16,5", { { Grit, .65f }, { Tune, 1 } } } } },
     { "GATE", {
      { "HOLY SWISS",      16, "0,7", { { Holes, .6f }, { A (Hole), .5f } } },
      { "TRANCE COW",       2, "7", { { Holes, 1 }, { A (Hole), .5f } } },
      { "OFFBEAT",          8, "7", { { A (Hole), .5f } } },
      { "MOTHS",           32, "0,0,7,0,0,7,0,0,7,0,0,7,0,7,7,0", {} },
      { "MORSE MOO",       16, "0,7,0,7,17,0,7,0", { { Holes, .4f }, { A (Hole), .4f } } } } },
     { "ALIVE", {
      { "NEVER THE SAME",  16, "0,0,0,1,0,0,2,0", { { Mutate, .35f }, { Shuffle, .3f } } },
      { "SLOW DECAY",      16, "0", { { Mutate, .15f } } },
      { "COW-LAPSE",       32, "0,0,1,0,2,0,3,0,14,0,7,0,0,5,2,16", { { Mutate, .9f }, { Shuffle, .7f }, { Twins, .3f } } },
      { "MUTANT HERD",      8, "0,0,1,0,0,2,0,4", { { Mutate, .5f }, { Twins, .35f }, { Tune, .29f } } },
      { "RESTLESS",        16, "0", { { Mutate, .4f }, { Shuffle, .5f }, { Twins, .3f } } } } },
     { "START", {
      { "CLEAN COW",       16, "0", {} },
      { "EMPTY BARN",       8, "0", {} } } } };
    return b;
}
}
int LapseProcessor::numBanks() const { return (int) banks().size(); }
int LapseProcessor::bankSize (int b) const { return (int) banks()[(size_t) b].r.size(); }
String LapseProcessor::bankName (int b) const { return banks()[(size_t) b].name; }
String LapseProcessor::presetTitle (int i) const { const int b = bankOf (i); return banks()[(size_t) b].r[(size_t) (i - bankStart (b))].name; }
void LapseProcessor::applyPreset (int i)
{
    const int b = bankOf (i); const auto& r = banks()[(size_t) b].r[(size_t) (i - bankStart (b))]; Settings def; auto v = def.v; v[Stripes] = (float) (r.stripes - 2) / 30; for (auto& s : r.set) v[(size_t) s.knob] = s.v; keep();
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (v[(size_t) k] * 10000) / 10000); setParam ("fx", 1);
    Pattern q; StringArray c; c.addTokens (r.cells, ",", ""); for (int k = 0; k < kMax; ++k) for (auto x : c[k % c.size()]) if (x > '0' && x < '8') q.cells[(size_t) k] |= (uint8_t) (1 << (int) (x - '0')); Dice d; d.s = (uint32_t) String (r.name).hashCode() | 1; for (int k = 0; k < 8; ++k) d.next(); q.roll (d); if (roundToInt (value ("cut")) == Free) setParam ("cut", lapse::Grid); engine.pattern.store (q);
}
void LapseProcessor::randomise()
{
    static const StringArray a { "ROGUE", "BROKEN", "DIZZY", "ROBO", "LASER", "TOXIC", "LOST", "TURBO", "CORRUPT", "HAUNTED", "NEON", "BOOTLEG" }, n { "HOOF", "CUD", "UDDER", "CALF", "BUTTER", "BARN", "BELL", "MOO", "STABLE", "TRACTOR", "GATE", "HERD" };
    keep(); auto maybe = [this] (float c) { return random.nextFloat() < c; }; auto one = [this] (std::initializer_list<float> l) { return *(l.begin() + random.nextInt ((int) l.size())); }; Settings def; auto v = def.v;
    v[Stripes] = (one ({ 8, 8, 16, 16, 16, 16, 32, 12 }) - 2) / 30; v[Fade] = value ("fade"); v[Shift] = value ("shift"); v[Shuffle] = maybe (.6f) ? in (.1f, .8f) : 0; v[Twins] = maybe (.5f) ? in (.1f, .7f) : 0; v[Mutate] = value ("mutate"); v[Mix] = 1; v[Size] = random.nextFloat(); v[Tune] = one ({ 0, 5.0f / 24, 7.0f / 24, 17.0f / 24, 19.0f / 24, 1 }); v[Grit] = in (.15f, .85f); v[Chunks] = in (0, 1) * in (0, 1); v[Stretch] = random.nextFloat(); v[Curve] = random.nextFloat(); v[Holes] = random.nextFloat(); for (int q = 1; q <= kFx; ++q) v[(size_t) amountKnob (q)] = one ({ .5f, .75f, 1, 1 });
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (k), std::round (v[(size_t) k] * 1000) / 1000); Pattern q = engine.pattern.load(); q.plain(); q.roll (dice); const float d = in (.35f, .75f); for (auto& c : q.cells) { c = 0; if (dice.next() < d) { c = (uint8_t) (1 << (1 + dice.below (kFx))); if (dice.next() < .35f) c |= (uint8_t) (1 << (1 + dice.below (kFx - 1))); } } engine.pattern.store (q);
    presetName = a[random.nextInt (a.size())] + " " + n[random.nextInt (n.size())]; dirty = false;
}
AudioProcessorEditor* LapseProcessor::createEditor() { return new LapseEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LapseProcessor(); }
