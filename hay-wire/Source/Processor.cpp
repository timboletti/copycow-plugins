#include "Processor.h"
#include "Editor.h"
using namespace juce;

// SPEED: links langsam, rechts schnell. Die gespeicherten Werte zaehlen weiter von 1/32 an, damit alte Projekte und Presets gleich bleiben
struct SpeedParameter : AudioParameterChoice
{
    using AudioParameterChoice::AudioParameterChoice;
    const NormalisableRange<float>& getNormalisableRange() const override { return turned; }
private:
    float getDefaultValue() const override { return convertTo0to1 (2.0f); }
    const NormalisableRange<float> turned { 0.0f, (float) hay::kSpeeds - 1.0f, [] (float, float end, float v) { return jlimit (0.0f, end, (1.0f - v) * end); }, [] (float, float end, float v) { return jlimit (0.0f, 1.0f, 1.0f - v / end); }, [] (float a, float b, float v) { return (float) roundToInt (jlimit (a, b, v)); } };
};

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    const auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)); }).withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100; });
    auto number = [&] (const String& id, const String& name, int a, int b, int d) { l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, a, b, d)); };
    auto flag = [&] (const String& id, const String& name, bool d) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    auto knob = [&] (const String& id, const String& name, float d) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0, 1), d, percent)); };
    auto choice = [&] (const String& id, const String& name, const StringArray& c, int d) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, d)); };
    knob ("wire", "Haywire", 0.1f); knob ("drunk", "Drunk", 0); knob ("stoned", "Stoned", 0); knob ("spaced", "Spaced Out", 0);
    choice ("route", "Route", StringArray (hay::kRouteNames, hay::kRoutes), 0); l.add (std::make_unique<SpeedParameter> (ParameterID { "speed", 1 }, "Speed", StringArray (hay::kSpeedNames, hay::kSpeeds), 2));
    knob ("length", "Length", 0.5f); knob ("swing", "Swing", 0.15f); choice ("home", "Home", { "Off", "1 Bar", "2 Bars", "4 Bars", "8 Bars" }, 3); flag ("run", "Run", true); flag ("sound", "Sound", true);
    choice ("key", "Key", StringArray (hay::kKeys, 12), 9); choice ("scale", "Scale", StringArray (hay::kScaleNames, hay::kScales), 0); number ("octave", "Octave", -1, 4, 0);
    for (int k = 0; k < 8; ++k)
    {
        const String n = "Stack " + String (k + 1) + " ";
        number (HayProcessor::sid (k, "Note"), n + "Note", 0, 9, 0); number (HayProcessor::sid (k, "Hops"), n + "Hops", 1, 8, 2); flag (HayProcessor::sid (k, "Hold"), n + "Hold", false); flag (HayProcessor::sid (k, "Skip"), n + "Skip", false);
    }
    choice ("tone", "Sound Type", StringArray (hay::kToneNames, hay::kTones), 0);      // neu in 1.2.0, darum ganz hinten
    knob ("master", "Master", 0.75f);                                                              // neu in 1.3.0
    return l;
}

HayProcessor::HayProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "HAYWIRE", makeLayout())
{
    auto raw = [this] (const String& id) { return apvts.getRawParameterValue (id); };
    for (int k = 0; k < 8; ++k) stacks[(size_t) k] = { raw (sid (k, "Note")), raw (sid (k, "Hops")), raw (sid (k, "Hold")), raw (sid (k, "Skip")) };
    route = raw ("route"); speed = raw ("speed"); home = raw ("home"); wire = raw ("wire"); length = raw ("length"); swing = raw ("swing"); drunk = raw ("drunk"); stoned = raw ("stoned"); spaced = raw ("spaced");
    run = raw ("run"); sound = raw ("sound"); tone = raw ("tone"); master = raw ("master"); key = raw ("key"); scale = raw ("scale"); octave = raw ("octave"); loadPreset (0);
    auto hops = [this] { String h; for (auto& x : hopStates) h << (int) x.load(); return h; };
    history.attach (*this, {}, [this, hops] { return var (Array<var> { hops(), (int) seed.load(), presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load() }); },
                    [this] (const var& v) { auto* a = v.getArray(); if (a == nullptr || a->size() != 7) return; const String h = (*a)[0].toString(); for (int i = 0; i < 64; ++i) hopStates[(size_t) i] = (int8_t) jlimit (0, 2, (int) (h[i] - '0'));
                        seed = (uint32) (int) (*a)[1]; presetName = (*a)[2].toString(); presetIndex = (*a)[3]; dirty = (*a)[4]; hood.mode = (int) (*a)[5]; hood.noise = (float) (*a)[6]; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); });
}

bool HayProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono(); }

hay::Settings HayProcessor::settings() const
{
    hay::Settings s; auto in = [] (std::atomic<float>* p, int a, int b) { return jlimit (a, b, roundToInt (p->load())); }; auto on = [] (std::atomic<float>* p) { return p->load() > 0.5f; };
    for (size_t k = 0; k < 8; ++k) { auto& a = s.stack[k]; auto& p = stacks[k]; a.note = in (p.note, 0, 9); a.hops = in (p.hops, 1, 8); a.hold = on (p.hold); a.skip = on (p.skip); for (size_t j = 0; j < 8; ++j) a.hop[j] = hopStates[k * 8 + j].load(); }
    s.route = in (route, 0, hay::kRoutes - 1); s.speed = in (speed, 0, hay::kSpeeds - 1); s.home = in (home, 0, hay::kHomes - 1); s.key = in (key, 0, 11); s.scale = in (scale, 0, hay::kScales - 1); s.octave = in (octave, -1, 4);
    s.wire = wire->load(); s.length = length->load(); s.swing = swing->load(); auto mood = [] (auto* p) { const float v = p->load(); return v < 0.01f ? 0.0f : v; }; s.drunk = mood (drunk); s.stoned = mood (stoned); s.spaced = mood (spaced); s.run = on (run); s.seed = seed.load(); return s;
}

void HayProcessor::prepareToPlay (double sr, int) { sampleRate = sr; queued = 0; held.fill (0); wasPlaying = false; expected = -1.0e9; heldKey = -1; transpose = 0; voices.prepare (sr); gain = -1; hoodSound.prepare (sr); lowCut.prepare (sr); }

void HayProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
    static constexpr double damp = 1.4142136; float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? jmin (1.0f, mix + fade) : jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c) if (x[c] != nullptr) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
    }
}

void HayProcessor::allOff (MidiBuffer& m, int at)
{
    for (int n = 0; n < 128; ++n) if (held[(size_t) n] > 0) { m.addEvent (MidiMessage::noteOff (1, n), at); held[(size_t) n] = 0; } queued = 0; voices.silence();
}

template <typename F> void HayProcessor::notesOf (const hay::Settings& s, const hay::Hop& h, F&& add)
{
    if (! h.sounds) return; const double u = s.step(); const auto& a = s.stack[h.stack]; const int n = hay::pitch (s, a.note + h.slip);
    const double len = h.tie > 1 ? (h.tie - 0.1) * u : jmap ((double) s.length, 0.12, 0.96) * u; const float v = h.loud ? 0.97f : h.hop == 0 ? 0.72f : 0.6f;
    add (0.0, h.twice ? len * 0.5 : len, n, v, false); if (h.twice) add (u * 0.5, len * 0.5, n + 12, v * 0.75f, false);
    const float echo = jmin (1.0f, s.spaced * 2); if (h.spaced && echo > 0.15f) for (int j = 1; j < 4; ++j) add (0.75 * j, len * 0.7, n + 12 * jmin (j, 2), v * echo * std::pow (0.45f + 0.25f * jmax (0.0f, s.spaced * 2 - 1), (float) j), true);
}

void HayProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int size = audio.getNumSamples(); audio.clear();
    // Gespielte Taste verschiebt die Melodie, C3 = unveraendert
    for (const auto e : midi) { const auto m = e.getMessage(); if (m.isNoteOn()) heldKey = m.getNoteNumber(); else if (m.isNoteOff() && m.getNoteNumber() == heldKey) heldKey = -1; else if (m.isAllNotesOff()) heldKey = -1; }
    const int shiftBy = heldKey < 0 ? 0 : jlimit (-36, 36, heldKey - 60); transpose = shiftBy; midi.clear();

    double bpm = 120, ppq = 0; bool isPlaying = false;
    if (auto* ph = getPlayHead()) if (auto p = ph->getPosition())
    {
        if (auto b = p->getBpm()) bpm = jlimit (10.0, 999.0, *b);
        if (auto t = p->getTimeSignature()) if (t->numerator > 0 && t->denominator > 0) bar = t->numerator * 4.0 / t->denominator;
        if (auto q = p->getPpqPosition()) { ppq = *q; isPlaying = p->getIsPlaying(); }
    }
    auto s = settings(); s.barQuarters = bar; if (! s.run) isPlaying = false;
    const double perSample = bpm / 60 / sampleRate, end = ppq + size * perSample, u = s.step();
    if (! isPlaying) { if (wasPlaying) allOff (midi, 0); expected = -1.0e9; }
    else if (size > 0)
    {
        const auto first = (int64) std::ceil (ppq / u - 1.0e-6);
        if (std::abs (ppq - expected) > 0.02 || s.speed != lastSpeed || s.home != lastHome)   // Start, Sprung, Loop, anderes Raster
        {
            // Vorausberechnete Toene verwerfen, Echos und Note-aus bleiben
            int keep = 0; for (int i = 0; i < queued; ++i) { const auto& e = queue[(size_t) i]; bool drop = e.primary; if (e.velocity <= 0 && e.note >= 0) for (int j = 0; j < queued; ++j) if (queue[(size_t) j].pair == e.pair && queue[(size_t) j].primary) drop = true; keepFlag[(size_t) i] = ! drop; }
            for (int i = 0; i < queued; ++i) if (keepFlag[(size_t) i]) queue[(size_t) keep++] = queue[(size_t) i]; queued = keep;
            state = hay::stateBefore (s, first); done = first; lastSpeed = s.speed; lastHome = s.home;
        }
        for (; (double) done * u < end + (s.drunk ? hay::kLookAhead : 0.0) - 1.0e-9; ++done)
        {
            const auto h = hay::advance (s, state, done); const double at = (double) done * u + h.shift;
            auto sample = [&] (double q) { return jmax (0, roundToInt ((q - ppq) / perSample)); };
            Event show; show.at = sample (at); show.primary = true; show.pair = ++pairs; show.step = { h, (float) (u * 60 / bpm) }; push (show);
            notesOf (s, h, [&] (double off, double len, int n, float v, bool echo)
            {
                n += shiftBy; if (n < 0 || n > 127) return; Event e; e.note = n; e.pair = ++pairs; e.at = sample (at + off); e.velocity = v; e.primary = ! echo; push (e);
                e.at = jmax (e.at + 1, sample (at + off + len)); e.velocity = 0; e.primary = false; push (e);
            });
        }
        expected = end;
    }
    wasPlaying = playing = isPlaying;

    int count = 0, keep = 0;
    for (int i = 0; i < queued; ++i) { auto e = queue[(size_t) i]; if (e.at < size) due[(size_t) count++] = e; else { e.at -= size; queue[(size_t) keep++] = e; } }
    queued = keep; std::sort (due.begin(), due.begin() + count, [] (const Event& a, const Event& b) { return a.at != b.at ? a.at < b.at : (a.velocity <= 0) != (b.velocity <= 0) ? a.velocity <= 0 : a.pair < b.pair; });
    const float wanted = (float) masterGain (master->load()), glide = 1 - std::exp (-1 / ((float) sampleRate * 0.02f)); if (gain < 0) gain = wanted; float loudest = 0;
    int next = 0; const bool audible = sound->load() > 0.5f; if (! audible) voices.silence(); voices.tone = jlimit (0, hay::kTones - 1, roundToInt (tone->load()));
    const int circuit = hood.mode.load (std::memory_order_relaxed), channels = audio.getNumChannels(); const float hiss = hood.noise.load (std::memory_order_relaxed); float* out[2] = { channels > 0 ? audio.getWritePointer (0) : nullptr, channels > 1 ? audio.getWritePointer (1) : nullptr };
    for (int n = 0; n < size; ++n)
    {
        if (n % 64 == 0) { hoodSound.begin (circuit, hiss, jmin (64, size - n)); for (int k = 0; k < hay::Voices::count; ++k) { const float c = circuit ? hoodSound.cents (k) : 0.0f; voices.bend[(size_t) k] = c == 0.0f ? 1.0f : std::exp2 (c / 1200.0f); } }
        for (; next < count && due[(size_t) next].at <= n; ++next)
        {
            const auto& e = due[(size_t) next];
            if (e.note < 0) { int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b > 0) steps[(size_t) a] = e.step; fifo.finishedWrite (b); continue; }
            auto& now = held[(size_t) e.note];
            if (e.velocity > 0) { if (now > 0) { midi.addEvent (MidiMessage::noteOff (1, e.note), n); voices.off (e.note); } midi.addEvent (MidiMessage::noteOn (1, e.note, e.velocity), n); ++now; if (audible) voices.on (e.note, e.velocity); }
            else if (now > 0 && --now == 0) { midi.addEvent (MidiMessage::noteOff (1, e.note), n); voices.off (e.note); }
        }
        gain += (wanted - gain) * glide; const float v = voices.next() * gain; for (auto* o : out) if (o != nullptr) o[n] = v;
        if (n % 64 == 63 || n == size - 1) { const int from = n - n % 64, len = n - from + 1; float* l = out[0] ? out[0] + from : nullptr; float* r = out[1] ? out[1] + from : nullptr; hoodSound.finish (l, r, len); lowCut.run (l, r, len, hoodSound.active()); }      // Platine unter der Plakette, ganz am Ende
    }
    loudest = audio.getMagnitude (0, size);
    if (loudest > level.load()) level = loudest;
}

//==============================================================================
void HayProcessor::setParam (const String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) { const float n = p->convertTo0to1 (v); if (! approximatelyEqual (p->getValue(), n)) { p->beginChangeGesture(); p->setValueNotifyingHost (n); p->endChangeGesture(); } } else jassertfalse;
}
void HayProcessor::setHop (int k, int j, int v) { hopStates[(size_t) (k * 8 + j)] = (int8_t) v; dirty = true; history.poke(); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }

void HayProcessor::loadPreset (int i) { presetIndex = hay::wrap (i, hay::kNumPresets); applyPreset (hay::makePreset (presetIndex)); if (loaded) history.poke(); loaded = true; }
void HayProcessor::applyPreset (const hay::Preset& p)
{
    const auto& s = p.s; auto b = [] (bool x) { return x ? 1.0f : 0.0f; };
    for (int k = 0; k < 8; ++k) { const auto& a = s.stack[k]; setParam (sid (k, "Note"), (float) a.note); setParam (sid (k, "Hops"), (float) a.hops); setParam (sid (k, "Hold"), b (a.hold)); setParam (sid (k, "Skip"), b (a.skip)); for (int j = 0; j < 8; ++j) hopStates[(size_t) (k * 8 + j)] = (int8_t) a.hop[j]; }
    setParam ("route", (float) s.route); setParam ("speed", (float) s.speed); setParam ("home", (float) s.home); setParam ("wire", s.wire); setParam ("length", s.length); setParam ("swing", s.swing);
    setParam ("drunk", s.drunk); setParam ("stoned", s.stoned); setParam ("spaced", s.spaced); setParam ("key", (float) s.key); setParam ("scale", (float) s.scale); setParam ("octave", (float) s.octave); setParam ("tone", (float) p.tone);
    seed = s.seed; presetName = String (p.name); dirty = false;
}

void HayProcessor::randomise()
{
    static const StringArray a { "DIZZY", "TIPSY", "ITCHY", "LOOSE", "SUNBURNT", "RUSTY", "WOBBLY", "GIDDY", "CROOKED", "SNEEZY", "COSMIC", "HAIRY" }, b { "HOEDOWN", "TUMBLE", "BALER", "HAYRIDE", "STAMPEDE", "LADDER", "BARNSTORM", "HOPSCOTCH", "HANGOVER", "STRAWMAN", "SOMERSAULT", "HICCUP" };
    auto chance = [this] (float p) { return random.nextFloat() < p; }; auto pick = [this] (std::initializer_list<int> l) { return *(l.begin() + random.nextInt ((int) l.size())); }; auto in = [this] (float x, float y) { return x + random.nextFloat() * (y - x); };
    int n = pick ({ 0, 0, 1, 2 });
    for (int k = 0; k < 8; ++k)
    {
        setParam (sid (k, "Note"), (float) n); setParam (sid (k, "Hops"), (float) pick ({ 1, 1, 1, 2, 2, 3, 3, 4, 5 })); setParam (sid (k, "Hold"), chance (0.15f) ? 1.0f : 0.0f); setParam (sid (k, "Skip"), k > 0 && chance (0.12f) ? 1.0f : 0.0f);
        for (int j = 0; j < 8; ++j) hopStates[(size_t) (k * 8 + j)] = (int8_t) (chance (j ? 0.28f : 0.1f) ? hay::Silent : chance (j ? 0.18f : 0.4f) ? hay::Loud : hay::Normal);
        n = chance (0.25f) ? 0 : jlimit (0, 9, n + pick ({ -4, -2, -1, 1, 2, 3, 5 }));
    }
    if (hopStates[0] == hay::Silent) hopStates[0] = hay::Loud; const int m = pick ({ 0, 0, 0, 1, 2, 4, 3, 5, 6, 7 });
    setParam ("route", (float) pick ({ 0, 0, 0, 2, 3, 4 })); setParam ("speed", (float) pick ({ 2, 2, 2, 2, 1, 4 })); setParam ("home", (float) pick ({ 0, 2, 3, 3 })); setParam ("wire", (float) pick ({ 0, 10, 20, 35 }) / 100.0f); setParam ("length", in (0.2f, 0.8f)); setParam ("swing", in (0, 0.4f));
    setParam ("drunk", m & 1 ? in (0.3f, 0.8f) : 0.0f); setParam ("stoned", m & 2 ? in (0.3f, 0.8f) : 0.0f); setParam ("spaced", m & 4 ? in (0.3f, 0.8f) : 0.0f); setParam ("scale", (float) pick ({ 0, 0, 1, 2, 3 }));
    seed = (uint32) random.nextInt (0x7fffffff); presetName = a[random.nextInt (a.size())] + " " + b[random.nextInt (b.size())]; dirty = false; history.poke();
}

File HayProcessor::writeMidiClip() const
{
    auto s = settings(); s.barQuarters = bar; const int bars = jmax (4, hay::kHomeBars[s.home]); const double u = s.step(), tpq = 960, total = bars * bar; MidiMessageSequence seq; auto q = hay::stateBefore (s, 0);
    for (int64 k = 0; (double) k * u < total - 1.0e-9; ++k)
    {
        const auto h = hay::advance (s, q, k);
        notesOf (s, h, [&] (double off, double len, int n, float v, bool) { const double at = jmax (0.0, (double) k * u + h.shift + off); if (at >= total || n < 0 || n > 127) return; seq.addEvent (MidiMessage::noteOn (1, n, v).withTimeStamp (std::round (at * tpq))); seq.addEvent (MidiMessage::noteOff (1, n).withTimeStamp (std::round (jmin (total, at + len) * tpq))); });
    }
    seq.addEvent (MidiMessage::endOfTrack().withTimeStamp (total * tpq)); seq.sort(); seq.updateMatchedPairs(); MidiFile f; f.setTicksPerQuarterNote ((int) tpq); f.addTrack (seq);
    auto out = File::getSpecialLocation (File::tempDirectory).getChildFile ("HAY-WIRE " + File::createLegalFileName (presetName) + ".mid"); out.deleteFile(); if (auto stream = out.createOutputStream()) { f.writeTo (*stream); return out; } return {};
}

//==============================================================================
void HayProcessor::getStateInformation (MemoryBlock& data)
{
    auto s = apvts.copyState(); String h; for (auto& x : hopStates) h << (int) x.load(); s.setProperty ("hopStates", h, nullptr); s.setProperty ("seed", (int) seed.load(), nullptr); s.setProperty ("preset", presetIndex, nullptr); s.setProperty ("moods", 2, nullptr);
    s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("look", look, nullptr); if (cows >= 0) s.setProperty ("cows", cows, nullptr); s.setProperty ("size", sizePercent, nullptr); hood.save (s); if (auto x = s.createXml()) copyXmlToBinary (*x, data);
}
void HayProcessor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; auto s = ValueTree::fromXml (*x);
    if (! s.hasProperty ("moods"))      // bis 1.3.0 waren die Launen Hebel, und HAYWIRE machte sie staerker
    {
        const float w = s.getChildWithProperty ("id", "wire").getProperty ("value", 0.1f);
        for (auto* id : { "drunk", "stoned", "spaced" }) if (auto c = s.getChildWithProperty ("id", id); c.isValid() && (float) c["value"] > 0.5f) c.setProperty ("value", 0.5f + w * 0.5f, nullptr);
    }
    apvts.replaceState (s); const auto h = s["hopStates"].toString();
    for (int i = 0; i < 64; ++i) hopStates[(size_t) i] = (int8_t) (i < h.length() ? jlimit (0, 2, (int) (h[i] - '0')) : 0);
    seed = (uint32) (int) s.getProperty ("seed", 1); presetName = s.getProperty ("presetName", "HAY-WIRE").toString();
    presetIndex = 0; for (int i = 0; i < hay::kNumPresets; ++i) if (presetName == String (hay::makePreset (i).name)) presetIndex = i;      // gibt es das Preset nicht mehr, bleiben Name und Klang
    dirty = s.getProperty ("dirty", false);
    look = jlimit (0, 3, (int) s.getProperty ("look", 1)); cows = (int) s.getProperty ("cows", 1) != 0 ? 1 : 0; sizePercent = jlimit (50, 150, (int) s.getProperty ("size", 90)); hood.load (s); history.reset();
}
AudioProcessorEditor* HayProcessor::createEditor() { return new HayEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HayProcessor(); }
