#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace dub;

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l; const Settings def; const char* names[kKnobs] = { "Horns", "Time", "Dirt", "Moo", "Chew", "Tail", "Drunk", "Stoned", "Spaced Out" };
    const auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)); }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; });
    const auto side = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { const int a = roundToInt (std::abs (v * 2 - 1) * 100); return a < 4 ? String ("Off") : (v < 0.5f ? "Dark " : "Thin ") + String (a); }).withValueFromStringFunction ([] (const String& t) { const float a = t.retainCharacters ("0123456789").getFloatValue() / 200; return t.containsIgnoreCase ("d") ? 0.5f - a : 0.5f + a; });
    const auto note = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (kNotes[jlimit (0, kTimes - 1, roundToInt (v * 12))].name); }).withValueFromStringFunction ([] (const String& t) { for (int i = 0; i < kTimes; ++i) if (t.trim().equalsIgnoreCase (kNotes[i].name)) return (float) i / 12; return 8.0f / 12; });
    for (int k = 0; k < kKnobs; ++k) l.add (std::make_unique<AudioParameterFloat> (ParameterID { DubProcessor::knobId (k), 1 }, names[k], NormalisableRange<float> (0, 1), def.v[(size_t) k], k == Horns ? side : k == Swing ? note : percent));
    auto flag = [&l] (const String& id, const String& name, bool d) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    flag ("throw", "Throw", false); flag ("ole", "Ole", false); flag ("stampede", "Stampede", false); flag ("seq", "Sequencer", false); l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bars", 1 }, "Bars", StringArray { "1", "2", "4" }, 0)); flag ("free", "Free Time", false); flag ("on", "On", true); return l;
}
DubProcessor::DubProcessor() : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "DUBBULL", makeLayout())
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); }; for (int k = 0; k < kKnobs; ++k) knob[(size_t) k] = raw (knobId (k)); for (int m = 0; m < kMoves; ++m) move[(size_t) m] = raw (moveId (m));
    seq = raw ("seq"); bars = raw ("bars"); free = raw ("free"); on = raw ("on"); loadPreset (0);
}
Settings DubProcessor::settings() const
{
    Settings s; auto is = [] (const std::atomic<float>* a) { return a->load() > 0.5f; }; for (size_t k = 0; k < kKnobs; ++k) s.v[k] = jlimit (0.0f, 1.0f, knob[k]->load()); for (size_t m = 0; m < kMoves; ++m) { s.move[m] = is (move[m]); s.steps[m] = steps[m].load(); }
    s.seq = is (seq); s.free = is (free); s.on = is (on); s.grab = grab.load(); s.bars = 1 << jlimit (0, 2, roundToInt (bars->load())); return s;
}
void DubProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; midi.clear(); const int total = audio.getNumSamples(); if (total == 0 || audio.getNumChannels() == 0) return; double bpm = 120, ppq = 0; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto b = p->getBpm()) bpm = jlimit (10.0, 999.0, *b); if (auto q = p->getPpqPosition()) { ppq = *q; playing = p->getIsPlaying(); } }
    bpmNow.store (bpm, std::memory_order_relaxed); const auto s = settings(); float* l = audio.getWritePointer (0); const bool stereo = audio.getNumChannels() > 1; float* r = stereo ? audio.getWritePointer (1) : nullptr;
    for (int i = 0; i < total; ++i) { if (! std::isfinite (l[i])) l[i] = 0; if (stereo && ! std::isfinite (r[i])) r[i] = 0; }
    for (int at = 0; at < total;)
    {
        const int n = jmin (32 - chunk, total - at); const double beat = ppq + at * bpm / 60 / rate;
        if (stereo) engine.process (l + at, r + at, n, s, bpm, beat, playing); else { std::array<float, 32> copy; std::copy (l + at, l + at + n, copy.begin()); engine.process (l + at, copy.data(), n, s, bpm, beat, playing); }
        chunk = (chunk + n) & 31; at += n;
    }
    for (int c = 2; c < audio.getNumChannels(); ++c) audio.clear (c, 0, total);
}
void DubProcessor::letGo() { grab.store (false); if (value ("free") < 0.5f) setParam ("time", std::round (value ("time") * 12) / 12); }

//==============================================================================
static const Recipe& recipe (int n) { for (auto& b : kBanks) { if (n < (int) b.r.size()) return b.r[(size_t) n]; n -= (int) b.r.size(); } return kBanks[0].r[0]; }
int DubProcessor::numBanks() const { return numElementsInArray (kBanks); }
int DubProcessor::bankSize (int b) const { return (int) kBanks[b].r.size(); }
String DubProcessor::bankName (int b) const { return kBanks[b].name; }
String DubProcessor::presetTitle (int n) const { return recipe (n).name; }
void DubProcessor::setParam (const String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) { const float x = p->convertTo0to1 (v); if (! approximatelyEqual (p->getValue(), x)) { p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture(); } } else jassertfalse;
}
void DubProcessor::loadPreset (int i)
{
    const int n = numPresets(); presetIndex = (i % n + n) % n; const auto& r = recipe (presetIndex); setParam ("free", 0); setParam ("horns", 0.5f + (float) r.horns / 200); setParam ("time", (float) r.time / 12); for (int k = 0; k < 7; ++k) setParam (knobId (Dirt + k), (float) r.v[k] / 100);
    setParam ("seq", (float) r.seq); setParam ("bars", r.bars == 4 ? 2.0f : (float) r.bars - 1); for (int m = 0; m < kMoves; ++m) { setParam (moveId (m), 0); int bits = 0; for (int k = 0; r.steps[m][k] != 0; ++k) if (r.steps[m][k] == 'x') bits |= 1 << k; setPattern (m, bits); }
    presetName = r.name; dirty = false;
}
void DubProcessor::randomise()
{
    static const StringArray a { "ANGRY", "HEAVY", "DUBBY", "HOLY", "LAZY", "CROOKED", "SMOKY", "STUBBORN", "COSMIC", "BAREFOOT", "RUSTY", "FLYING" }, b { "BULL", "HORNS", "MATADOR", "PASTURE", "OX", "HOOVES", "RODEO", "CHARGE", "TOREADOR", "STEAK", "ARENA", "NOSTRIL" };
    auto maybe = [this] (float c) { return random.nextFloat() < c; }; auto put = [this] (int k, float v) { setParam (knobId (k), std::round (v * 1000) / 1000); }; auto some = [&] (int k, float c, float lo, float hi) { put (k, maybe (c) ? in (lo, hi) : 0); };
    const bool thrown = maybe (0.3f); put (Horns, thrown ? 0.5f : 0.5f + (maybe (0.6f) ? -1.0f : 1.0f) * in (0.12f, 0.43f)); static const int often[] = { n32, n16T, n16, n8T, n16D, n8, n4T, n8D, n8D, n8D, n4, n4, n4D, n2 }; setParam ("free", 0); setParam ("time", (float) often[random.nextInt (numElementsInArray (often))] / 12);
    some (Dirt, 0.7f, 0.1f, 0.8f); some (Moo, 0.35f, 0.4f, 1); some (Chew, 0.3f, 0.4f, 1); some (Tail, 0.65f, 0.2f, 1); for (int k : { (int) Drunk, (int) Stoned, (int) Spaced }) some (k, 0.27f, 0.25f, 0.9f);
    static const char* const tosses[] = { "....x.......x...", "............x...", "..x.......x.....", "......x.......x.", "...x..x....x..x.", "x...............", ".......x........", "..x..x..x..x..x." };
    setParam ("bars", (float) random.nextInt (3)); setParam ("seq", thrown || maybe (0.4f) ? 1.0f : 0.0f); const char* t = tosses[random.nextInt (numElementsInArray (tosses))]; int bits = 0; for (int k = 0; k < kSteps; ++k) if (t[k] == 'x') bits |= 1 << k; setPattern (Throw, bits);
    const int gone = 1 + random.nextInt (4), roll = 1 + random.nextInt (4); setPattern (Ole, maybe (0.35f) ? ((1 << gone) - 1) << (16 - gone) : 0); setPattern (Stampede, maybe (0.45f) ? ((1 << roll) - 1) << (maybe (0.5f) ? 16 - roll : 8 - roll) : 0); for (int m = 0; m < kMoves; ++m) setParam (moveId (m), 0);
    presetName = a[random.nextInt (a.size())] + " " + b[random.nextInt (b.size())]; dirty = false;
}

//==============================================================================
void DubProcessor::getStateInformation (MemoryBlock& data)
{
    auto s = apvts.copyState(); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); if (bull >= 0) s.setProperty ("bull", bull, nullptr); else s.removeProperty ("bull", nullptr); s.setProperty ("size", sizePercent, nullptr);
    for (int m = 0; m < kMoves; ++m) s.setProperty ("steps" + String (m + 1), pattern (m), nullptr); if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
}
void DubProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return; auto s = ValueTree::fromXml (*xml); apvts.replaceState (s); for (int m = 0; m < kMoves; ++m) setPattern (m, (int) s.getProperty ("steps" + String (m + 1), 0));
    presetName = s.getProperty ("presetName", "BULL").toString(); presetIndex = 0; for (int i = 0; i < numPresets(); ++i) if (presetTitle (i) == presetName) presetIndex = i;   // ueber den Namen, Nummern koennen sich aendern
    dirty = s.getProperty ("dirty", false); bull = jlimit (-1, 1, (int) s.getProperty ("bull", -1)); look = jlimit (0, 3, (int) s.getProperty ("look", 1)); sizePercent = jlimit (50, 150, (int) s.getProperty ("size", 90));
}
AudioProcessorEditor* DubProcessor::createEditor() { return new DubEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DubProcessor(); }
