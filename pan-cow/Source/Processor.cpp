#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace pan;

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l; auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)); }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; });
    auto knob = [&] (const String& id, const String& name, float def) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0, 1), def, percent)); };
    auto choice = [&] (const String& id, const String& name, const char* const* names, int n, int def) { StringArray a; for (int i = 0; i < n; ++i) a.add (names[i]); l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, a, def)); };
    auto flag = [&] (const String& id, const String& name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    for (int i = 0; i < kFlies; ++i) { const String n = "Fly " + String (i + 1) + " "; choice (PanProcessor::flyId ("path", i), n + "Path", kPathNames, kPaths, Swing); choice (PanProcessor::flyId ("time", i), n + "Time", kTimeNames, kTimes, 7); knob (PanProcessor::flyId ("width", i), n + "Width", 0.8f); }
    static const char* const count[] = { "1", "2", "3", "4" }; choice ("flies", "Flies", count, 4, 0); choice ("link", "Link", kLinkNames, kLinks, Free); flag ("split", "L R", false);
    knob ("drunk", "Drunk", 0); knob ("stoned", "Stoned", 0); knob ("spaced", "Spaced Out", 0); flag ("swat", "Swat", false); knob ("sub", "Mono Sub", 0.65f); knob ("mix", "Mix", 1); flag ("on", "On", true); return l;
}

PanProcessor::PanProcessor() : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "PANCOW", makeLayout())
{
    auto raw = [this] (const String& id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; };
    for (int i = 0; i < kFlies; ++i) fly[(size_t) i] = { raw (flyId ("path", i)), raw (flyId ("time", i)), raw (flyId ("width", i)) };
    flies = raw ("flies"); link = raw ("link"); split = raw ("split"); drunk = raw ("drunk"); stoned = raw ("stoned"); spaced = raw ("spaced"); swat = raw ("swat"); sub = raw ("sub"); mix = raw ("mix"); on = raw ("on"); loadPreset (0);
    history.attach (*this, { "swat" }, [this] { Array<var> a { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load() }; for (int i = 0; i < kFlies; ++i) a.add (route (i)); return var (a); },
                    [this] (const var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 5 + kFlies) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; for (int i = 0; i < kFlies; ++i) setRoute (i, (*a)[5 + i].toString()); } });
}
Settings PanProcessor::settings() const
{
    Settings s; for (size_t i = 0; i < kFlies; ++i) s.fly[i] = { jlimit (0, (int) kPaths - 1, roundToInt (fly[i].path->load())), jlimit (0, kTimes - 1, roundToInt (fly[i].time->load())), jlimit (0.0f, 1.0f, fly[i].width->load()) };
    s.flies = 1 + jlimit (0, 3, roundToInt (flies->load())); s.link = jlimit (0, (int) kLinks - 1, roundToInt (link->load())); s.split = split->load() > 0.5f; s.drunk = drunk->load(); s.stoned = stoned->load(); s.spaced = spaced->load(); s.swat = swat->load() > 0.5f; s.sub = sub->load(); s.mix = mix->load(); s.on = on->load() > 0.5f; return s;
}

//==============================================================================
void PanProcessor::prepareToPlay (double sr, int) { rate = sr; engine.prepare (sr); hoodSound.prepare (sr); lowCut.prepare (sr); freeBeat = 0; peakL = peakR = 0; }
bool PanProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto i = l.getMainInputChannelSet(); return l.getMainOutputChannelSet() == AudioChannelSet::stereo() && (i == AudioChannelSet::stereo() || i == AudioChannelSet::mono()); }
void PanProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
    static constexpr double damp = 1.4142136; float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? jmin (1.0f, mix + fade) : jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c) if (x[c] != nullptr) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
    }
}
void PanProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; midi.clear(); const int n = audio.getNumSamples(); if (n == 0 || audio.getNumChannels() < 2) return; if (getTotalNumInputChannels() == 1) audio.copyFrom (1, 0, audio, 0, 0, n);
    for (int c = 0; c < 2; ++c) { auto* x = audio.getWritePointer (c); for (int i = 0; i < n; ++i) if (! std::isfinite (x[i])) x[i] = 0; }
    double bpm = 120, now = freeBeat; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto b = p->getBpm()) bpm = jlimit (10.0, 999.0, *b); if (auto q = p->getPpqPosition()) if (p->getIsPlaying()) now = *q; }   // steht der Song, laeuft die Bewegung frei weiter
    // Jede Fliege hat ihre eigene gemalte Route, die der ersten gilt bei LINK fuer alle
    engine.process (audio.getWritePointer (0), audio.getWritePointer (1), n, settings(), drawing, now, bpm); freeBeat = now + n * bpm / 60 / rate;
    // Ganz am Ende die Platine unter der Plakette. Mit ON aus schweigt sie auch
    const bool live = on->load() > 0.5f; for (int from = 0; from < n; from += 64) { const int m = jmin (64, n - from); float *l = audio.getWritePointer (0, from), *r = audio.getWritePointer (1, from); hoodSound.begin (live ? hood.mode.load (std::memory_order_relaxed) : 0, live ? hood.noise.load (std::memory_order_relaxed) : 0.0f, m); hoodSound.wobble (l, r, m); hoodSound.finish (l, r, m); lowCut.run (l, r, m, hoodSound.active()); }
    beat = freeBeat; tempo = bpm; beatAt = Time::getMillisecondCounter(); swatted = (float) engine.swatNow(); peakL = jmax (peakL.load(), audio.getMagnitude (0, 0, n)); peakR = jmax (peakR.load(), audio.getMagnitude (1, 0, n));
}

//==============================================================================
void PanProcessor::wake (int i) { const int now = settings().flies, want = i < now ? jmax (1, i) : i + 1; setParam ("flies", (float) want - 1); dirty = true; }
// Gleich lange Stuecke entlang der Linie, am Ende zurueck zum Anfang
bool PanProcessor::setDrawing (int i, const std::vector<Point<float>>& in)
{
    if (in.size() < 6) return false; auto p = in; p.push_back (p.front()); std::vector<double> at { 0 }; for (size_t k = 1; k < p.size(); ++k) at.push_back (at.back() + std::hypot (p[k].x - p[k - 1].x, (p[k].y - p[k - 1].y) * 0.06)); const double all = at.back(); if (all < 0.15) return false;
    const auto s = settings(); auto& d = drawing[(size_t) (s.link != Free ? 0 : i)]; size_t j = 1; for (int k = 0; k < kPoints; ++k) { const double t = all * k / kPoints; while (j + 1 < at.size() && at[j] < t) ++j; const float q = (float) ((t - at[j - 1]) / jmax (1e-9, at[j] - at[j - 1])); d.x[(size_t) k] = p[j - 1].x + (p[j].x - p[j - 1].x) * q; d.y[(size_t) k] = p[j - 1].y + (p[j].y - p[j - 1].y) * q; }
    if (i >= s.flies) setParam ("flies", (float) i); setParam (flyId ("path", s.link != Free ? 0 : i), Draw); setParam (flyId ("width", i), 1); dirty = true; history.poke(); return true;
}

//==============================================================================
int PanProcessor::numBanks() const { return (int) banks().size(); }
int PanProcessor::bankSize (int b) const { return (int) banks()[(size_t) b].list.size(); }
String PanProcessor::bankName (int b) const { return banks()[(size_t) b].name; }
String PanProcessor::presetTitle (int i) const { const int b = bankOf (i); return banks()[(size_t) b].list[(size_t) (i - bankStart (b))].name; }
void PanProcessor::setParam (const String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) { const float x = p->convertTo0to1 (v); if (! approximatelyEqual (p->getValue(), x)) { p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture(); } } else jassertfalse;
}
void PanProcessor::loadPreset (int i)
{
    const int n = numPresets(); presetIndex = (i % n + n) % n; const int b = bankOf (presetIndex); const auto& q = banks()[(size_t) b].list[(size_t) (presetIndex - bankStart (b))];
    for (int k = 0; k < kFlies; ++k) { const auto f = k < (int) q.fly.size() ? q.fly[(size_t) k] : Fly {}; setParam (flyId ("path", k), (float) f.path); setParam (flyId ("time", k), (float) f.time); setParam (flyId ("width", k), f.width); }
    setParam ("flies", (float) q.fly.size() - 1); setParam ("link", (float) q.link); setParam ("split", q.split ? 1.0f : 0.0f); setParam ("drunk", (float) q.drunk / 100); setParam ("stoned", (float) q.stoned / 100); setParam ("spaced", (float) q.spaced / 100); setParam ("sub", (float) q.sub / 100); setParam ("mix", 1); presetName = q.name; dirty = false;
}
void PanProcessor::randomise()
{
    static const int count[] = { 1, 2, 2, 3, 3, 4 }; const int n = count[random.nextInt (6)]; setParam ("flies", (float) n - 1); setParam ("link", n > 1 && random.nextBool() ? (float) (1 + random.nextInt (kLinks - 1)) : 0.0f); setParam ("split", random.nextInt (4) == 0 ? 1.0f : 0.0f);
    for (int i = 0; i < kFlies; ++i) { setParam (flyId ("path", i), (float) random.nextInt (Draw)); setParam (flyId ("time", i), (float) jlimit (3, 8, 8 - i / 2 - random.nextInt (4))); setParam (flyId ("width", i), i == 0 && n > 1 ? in (0, .4f) : in (.45f, 1)); }
    for (auto* k : { "drunk", "stoned", "spaced" }) setParam (k, random.nextInt (4) == 0 ? in (.2f, .8f) : 0.0f); setParam ("mix", 1);
    static const char* const a[] = { "DIZZY", "LOST", "ROUND", "NERVOUS", "LAZY", "WILD", "SQUARE", "CROSSED", "TIPSY", "STRAY", "CURIOUS", "HOMESICK", "SIDEWAYS", "POLITE" }; static const char* const b[] = { "FLIES", "PASTURE", "RODEO", "TAIL", "FENCE", "COWBELL", "MERRY GO MOO", "EARS", "STAMPEDE", "HORNET", "SWALLOW", "WINDOW", "LAMPSHADE", "PICNIC" };
    presetName = String (a[random.nextInt (numElementsInArray (a))]) + " " + b[random.nextInt (numElementsInArray (b))]; dirty = false;
}

//==============================================================================
String PanProcessor::route (int i) const { StringArray a; for (int k = 0; k < kPoints; ++k) { a.add (String (drawing[(size_t) i].x[(size_t) k].load(), 4)); a.add (String (drawing[(size_t) i].y[(size_t) k].load(), 4)); } return a.joinIntoString (" "); }
void PanProcessor::setRoute (int i, const String& t) { const auto a = StringArray::fromTokens (t, " ", {}); if (a.size() == 2 * kPoints) for (int k = 0; k < kPoints; ++k) { drawing[(size_t) i].x[(size_t) k] = jlimit (-1.0f, 1.0f, a[2 * k].getFloatValue()); drawing[(size_t) i].y[(size_t) k] = jlimit (-1.0f, 1.0f, a[2 * k + 1].getFloatValue()); } }
void PanProcessor::getStateInformation (MemoryBlock& data)
{
    auto s = apvts.copyState(); hood.save (s); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); s.setProperty ("size", sizePercent, nullptr); if (cow >= 0) s.setProperty ("cow", cow, nullptr); else s.removeProperty ("cow", nullptr);
    for (int i = 0; i < kFlies; ++i) s.setProperty ("route" + String (i + 1), route (i), nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
}
void PanProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return; auto s = ValueTree::fromXml (*xml); apvts.replaceState (s); setParam ("swat", 0);
    for (int i = 0; i < kFlies; ++i) setRoute (i, s.getProperty ("route" + String (i + 1)).toString());
    presetName = s.getProperty ("presetName", "JUST A SWING").toString(); presetIndex = 0; for (int i = 0; i < numPresets(); ++i) if (presetTitle (i) == presetName) presetIndex = i;   // ueber den Namen, Nummern koennen sich aendern
    dirty = s.getProperty ("dirty", false); cow = jlimit (-1, 1, (int) s.getProperty ("cow", -1)); look = jlimit (0, 3, (int) s.getProperty ("look", 1)); sizePercent = jlimit (50, 150, (int) s.getProperty ("size", 90)); hood.load (s); history.reset();
}
AudioProcessorEditor* PanProcessor::createEditor() { return new PanEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PanProcessor(); }
