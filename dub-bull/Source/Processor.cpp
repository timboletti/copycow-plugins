#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace dub;

// Die ersten sechzehn gab es schon in 1.0, Reihenfolge und IDs bleiben. "(1.0)" und "(1.1)": kein Regler mehr, klingt nur in alten Projekten weiter
static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; using D = DubProcessor; const Settings def;
    const auto side = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { const int a = roundToInt (std::abs (v * 2 - 1) * 100); return a < 4 ? String ("Shut") : (v < 0.5f ? "Dark " : "Thin ") + String (a); }).withValueFromStringFunction ([] (const String& t) { const float a = t.retainCharacters ("0123456789").getFloatValue() / 200; return t.containsIgnoreCase ("d") ? 0.5f - a : 0.5f + a; });
    const auto note = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (kNotes[jlimit (0, kTimes - 1, roundToInt (v * 12))].name); }).withValueFromStringFunction ([] (const String& t) { for (int i = 0; i < kTimes; ++i) if (t.trim().equalsIgnoreCase (kNotes[i].name)) return (float) i / 12; return 8.0f / 12; });
    const auto count = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (lengthOf (v)); }).withValueFromStringFunction ([] (const String& t) { return lengthKnob (jlimit (1, kSteps, t.getIntValue())); });
    auto knob = [&] (int k, const char* name) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { D::knobId (k), 1 }, name, NormalisableRange<float> (0, 1), def.v[(size_t) k], k == Horns ? side : k == Swing ? note : k == Length ? count : P::percent())); };
    knob (Horns, "Horns"); knob (Swing, "Time"); knob (Dirt, "Dirt"); knob (Moo, "Moo"); knob (Chew, "Chew (1.0)"); knob (Tail, "Tail (1.0)"); knob (Drunk, "Drunk"); knob (Stoned, "Stoned (1.0)"); knob (Spaced, "Spaced Out");
    P::flag (l, "throw", "Throw (1.0)", false); P::flag (l, "ole", "Ole (1.0)", false); P::flag (l, "stampede", "Stampede (1.1)", false); P::flag (l, "seq", "Sequencer", false); P::choice (l, "bars", "Bars (1.0)", { "1", "2", "4" }, 0); P::flag (l, "free", "Free Time (1.0)", false); P::flag (l, "on", "On", true);
    knob (Rep, "Repeat"); knob (Glide, "Glide (1.1)"); knob (Decay, "Decay"); knob (Mix, "Mix"); knob (Level, "Level"); knob (Length, "Length"); P::flag (l, "hits", "Hits Only (1.1)", true); P::flag (l, "dark", "Dark Key (1.1)", false); P::flag (l, "thin", "Thin Key (1.1)", false);
    P::addMods (l, D::own(), { Horns, Dirt, Spaced, Swing, Rep, Moo, Drunk, Level }); return l;
}
DubProcessor::DubProcessor() : CowProcessor (makeLayout(), "DUBBULL", own())
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); }; for (int k = 0; k < kKnobs; ++k) knob[(size_t) k] = raw (knobId (k)); for (int m = 0; m < kMoves; ++m) move[(size_t) m] = raw (moveId (m));
    seq = raw ("seq"); free = raw ("free"); on = raw ("on"); hits = raw ("hits"); dark = raw ("dark"); thin = raw ("thin"); loadPreset (0);
    history.attach (*this, { "dark", "thin" }, [this] { return var (Array<var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), laneText(), hex (pattern (Throw)), hex (pattern (Ole)), hex (pattern (Stampede)) }); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 9) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; laneFrom ((*a)[5].toString()); for (int m = 0; m < kMoves; ++m) setPattern (m, (uint64_t) (*a)[6 + m].toString().getHexValue64()); } });
}
Settings DubProcessor::settings (const float* o) const
{
    Settings s; auto is = [] (const std::atomic<float>* a) { return a->load() > 0.5f; }; s.grab = grab.load(); s.hold = hand.load(); s.free = is (free);
    for (size_t k = 0; k < kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, knob[k]->load() + (o != nullptr && k < kOwn && ! (k == Swing && s.grab) ? o[k] : 0.0f));   // solange die Hand auf TIME liegt, laesst MILK-SHAKE es in Ruhe
    for (size_t m = 0; m < kMoves; ++m) { s.move[m] = is (move[m]); s.steps[m] = steps[m].load(); } for (size_t i = 0; i < kSteps; ++i) s.lane[i] = horn[i].load();
    s.seq = is (seq); s.on = is (on); s.hits = is (hits); s.dark = is (dark); s.thin = ! s.dark && is (thin); s.hood = hood.mode.load(); s.noise = hood.noise.load(); return s;
}
void DubProcessor::letGo() { grab.store (false); hand.store (false); if (value ("free") < 0.5f) setParam ("time", std::round (value ("time") * 12) / 12); }
void DubProcessor::addBar (int bar)
{
    const int old = length(), last = (old - 1) / kBar; if (old >= (bar + 1) * kBar) return;
    for (int b = last + 1; b <= bar; ++b)
    {
        bool empty = true; for (int i = 0; i < kBar; ++i) { empty &= lane (b * kBar + i) == 0; for (int m = 0; m < kMoves; ++m) empty &= (pattern (m) >> (b * kBar + i) & 1) == 0; } if (! empty) continue;
        for (int i = 0; i < kBar; ++i) { setLane (b * kBar + i, lane (last * kBar + i)); for (int m = 0; m < kMoves; ++m) if (pattern (m) >> (last * kBar + i) & 1) setPattern (m, pattern (m) | uint64_t (1) << (b * kBar + i)); }
    }
    setParam ("length", lengthKnob ((bar + 1) * kBar));
}
void DubProcessor::ensureHits()
{
    if (horns (settings()) != 0) return; setParam ("seq", 1); bool any = false; for (int i = 0; i < length(); ++i) any |= lane (i) != 0; if (! any) for (int i = jmin (4, length() - 1); i < length(); i += 8) setLane (i, 0.8f);
}

//==============================================================================
// Spur als Text: 1 bis 9 duenn, a bis i dunkel, alles andere kein Hit
void DubProcessor::setLane (const char* t) { for (int i = 0; i < kSteps; ++i) { const char c = *t != 0 ? *t++ : '.'; setLane (i, c >= '1' && c <= '9' ? (float) (c - '0') / 10 : c >= 'a' && c <= 'i' ? (float) (c - 'a' + 1) / -10 : 0.0f); } }
String DubProcessor::laneText() const { StringArray a; for (int i = 0; i < kSteps; ++i) a.add (String (roundToInt (lane (i) * 100))); return a.joinIntoString (","); }
void DubProcessor::laneFrom (const String& t) { const auto a = StringArray::fromTokens (t, ",", ""); for (int i = 0; i < kSteps; ++i) setLane (i, (float) a[i].getIntValue() / 100); }

static const Recipe& recipe (int n) { for (auto& b : kBanks) { if (n < (int) b.r.size()) return b.r[(size_t) n]; n -= (int) b.r.size(); } return kBanks[0].r[0]; }
int DubProcessor::numBanks() const { return numElementsInArray (kBanks); }
int DubProcessor::bankSize (int b) const { return (int) kBanks[b].r.size(); }
String DubProcessor::bankName (int b) const { return kBanks[b].name; }
String DubProcessor::presetTitle (int n) const { return recipe (n).name; }
// Alles, was es nur noch fuer alte Projekte gibt, aus dem Weg
void DubProcessor::plainOld() { for (auto* id : { "free", "chew", "tail", "stoned", "throw", "ole", "stampede", "dark", "thin", "glide" }) setParam (id, 0); setParam ("hits", 1); }
// MIX und LEVEL fasst kein Preset an, sonst springt es auf einem Return-Kanal
void DubProcessor::applyPreset (int i)
{
    const auto& r = recipe (i); plainOld();
    setParam ("horns", 0.5f + (float) r.horns / 200); setParam ("time", (float) r.time / 12); for (int k = 0; k < 5; ++k) setParam (knobId (Rep + k), (float) r.v[k] / 100);
    setParam ("seq", r.how & kSeq ? 1.0f : 0.0f); setParam ("length", lengthKnob (r.length)); setParam ("decay", (float) r.decay / 100); clearSteps(); setLane (r.lane);
}
void DubProcessor::randomise()
{
    static const StringArray a { "ANGRY", "HEAVY", "DUBBY", "HOLY", "LAZY", "CROOKED", "SMOKY", "STUBBORN", "COSMIC", "BAREFOOT", "RUSTY", "FLYING" }, b { "BULL", "HORNS", "MATADOR", "PASTURE", "OX", "HOOVES", "RODEO", "CHARGE", "TOREADOR", "STEAK", "ARENA", "NOSTRIL" };
    auto maybe = [this] (float c) { return random.nextFloat() < c; }; auto put = [this] (int k, float v) { setParam (knobId (k), std::round (v * 1000) / 1000); }; auto some = [&] (int k, float c, float lo, float hi) { put (k, maybe (c) ? in (lo, hi) : 0); };
    plainOld(); clearSteps();
    static const int often[] = { n32, n16T, n16, n8T, n16D, n8, n4T, n8D, n8D, n8D, n4, n4, n4D, n2 }; setParam ("time", (float) often[random.nextInt (numElementsInArray (often))] / 12); put (Rep, in (0.4f, 0.85f));
    some (Dirt, 0.7f, 0.1f, 0.8f); some (Moo, 0.4f, 0.4f, 1); some (Drunk, 0.35f, 0.2f, 0.8f); some (Spaced, 0.65f, 0.15f, 0.9f); static const int lengths[] = { 16, 16, 16, 16, 16, 16, 32, 32, 12, 14, 15, 7, 24, 20 }; const int len = lengths[random.nextInt (numElementsInArray (lengths))]; setParam ("length", lengthKnob (len));
    // Halb und halb: HORNS zu, nur die Hits klingen, oder HORNS offen, dann mal mit und mal ohne Hits
    const bool shut = maybe (0.5f), hits = shut || maybe (0.5f); put (Horns, shut ? 0.5f : 0.5f + (maybe (0.6f) ? -1.0f : 1.0f) * in (0.15f, 0.42f));
    if (hits) for (int i = 0; i < len; ++i) if (maybe (i % 4 == 0 && i > 0 ? 0.45f : 0.15f)) setLane (i, (maybe (0.5f) ? -1.0f : 1.0f) * std::round (in (0.4f, 1) * 20) / 20);
    put (Decay, in (0.15f, 0.75f)); setParam ("seq", hits ? 1.0f : 0.0f); ensureHits();
    presetName = a[random.nextInt (a.size())] + " " + b[random.nextInt (b.size())]; dirty = false;
}

//==============================================================================
void DubProcessor::saveExtra (ValueTree& s) const
{
    if (bull >= 0) s.setProperty ("bull", bull, nullptr); else s.removeProperty ("bull", nullptr); for (int m = 0; m < kMoves; ++m) s.setProperty ("steps" + String (m + 1), hex (pattern (m)), nullptr); s.setProperty ("lane", laneText(), nullptr); s.setProperty ("made", 12, nullptr); hood.save (s);
}
void DubProcessor::loadExtra (const ValueTree& s)
{
    for (int m = 0; m < kMoves; ++m) setPattern (m, (uint64_t) s.getProperty ("steps" + String (m + 1), "0").toString().getHexValue64()); laneFrom (s.getProperty ("lane", "").toString()); bull = jlimit (-1, 1, (int) s.getProperty ("bull", -1)); hood.load (s);
}
// Projekte bis 1.1, erkannt daran, dass "made" fehlt. In 1.0 war HORNS Farbe, Laenge und Einschalter zugleich, in der Mitte war das Echo aus und nur THROW warf etwas hinein
void DubProcessor::convert (ValueTree& s)
{
    auto find = [&s] (const String& id) { return s.getChildWithProperty ("id", id); }; const bool old = ! find ("rep").isValid();
    for (auto* q : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (q)) if (! find (p->paramID).isValid()) { ValueTree c ("PARAM"); c.setProperty ("id", p->paramID, nullptr); c.setProperty ("value", p->convertFrom0to1 (p->getDefaultValue()), nullptr); s.appendChild (c, nullptr); }
    if ((int) s.getProperty ("made", 11) >= 12) return;
    if (old)
    {
        const float a = std::abs ((float) find ("horns").getProperty ("value") * 2 - 1), amount = a < 0.04f ? 0.74f : 0.3f + 0.64f * std::pow (a, 0.8f) + (a > 0.94f ? (a - 0.94f) * 2 : 0);
        find ("rep").setProperty ("value", jlimit (0.0f, 1.0f, (amount - 0.2f) / 0.86f), nullptr); find ("hits").setProperty ("value", a < 0.04f ? 1.0f : 0.0f, nullptr); find ("glide").setProperty ("value", 0.1f, nullptr);
        // BARS dehnte die 16 Schritte auf 1, 2 oder 4 Takte. Heute ist ein Schritt immer ein Sechzehntel, also ruecken sie entsprechend auseinander
        const int wide = 1 << jlimit (0, 2, roundToInt ((float) find ("bars").getProperty ("value"))); auto bit = [&s] (int m, int i) { return ((int) s.getProperty ("steps" + String (m + 1), 0) >> i & 1) != 0; }; StringArray l; uint64_t bits[kMoves] {};
        for (int i = 0; i < 16 * wide; ++i) { l.add (i % wide == 0 && bit (Throw, i / wide) ? "1" : "0"); for (int m : { (int) Ole, (int) Stampede }) if (bit (m, i / wide)) bits[m] |= uint64_t (1) << i; }
        s.setProperty ("lane", l.joinIntoString (","), nullptr); for (int m = 0; m < kMoves; ++m) s.setProperty ("steps" + String (m + 1), hex (bits[m]), nullptr); find ("length").setProperty ("value", lengthKnob (16 * wide), nullptr); find ("decay").setProperty ("value", 0.43 + std::log ((double) wide) / std::log (64.0), nullptr);
    }
    // Projekte bis 1.1: Ein Hit blieb dort halb so lange stehen, wie DECAY sagte, und kam dann weich zurueck. Jetzt faellt er gleich, dafuer laenger
    const float d = find ("decay").getProperty ("value"); find ("decay").setProperty ("value", jlimit (0.0f, 1.0f, (float) (std::log (0.8 * std::pow (64.0, (double) d)) / std::log (32.0))), nullptr);
    // HITS mit gedrehtem HORNS: Nur die Hits kamen durch, flache in der Farbe des Reglers. Heute macht der Regler selbst auf, also wandert die Farbe in die Hits
    const float h = (float) find ("horns").getProperty ("value") * 2 - 1; if ((float) find ("hits").getProperty ("value") < 0.5f || std::abs (h) < 0.04f) return;
    auto l = StringArray::fromTokens (s.getProperty ("lane", "").toString(), ",", ""); for (auto& t : l) if (t.getIntValue() != 0 && std::abs (t.getIntValue()) < 5) t = String (roundToInt (h * 100)); s.setProperty ("lane", l.joinIntoString (","), nullptr); find ("horns").setProperty ("value", 0.5f, nullptr);
}
AudioProcessorEditor* DubProcessor::createEditor() { return new DubEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DubProcessor(); }
