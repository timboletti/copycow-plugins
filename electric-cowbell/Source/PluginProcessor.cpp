#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace zap;

// ---------------------------------------------------------------- parameter
static juce::String unitOf (const Def&) { return {}; } // units are part of the value text
static int addedIn (int i) // tells Logic which parameters are new: 2 since 2.1, 3 since 2.6
{
    if (i >= kModRangeFirst) return 3; if (i >= kModOnFirst) return 2; return i >= kModFirst && (i - kModFirst) % NumM >= mCell + kOwnTargets ? 3 : 1;
}
ZapParam::ZapParam (int i)
    : RangedAudioParameter (juce::ParameterID (fullId (i), addedIn (i)), fullName (i), juce::AudioProcessorParameterWithIDAttributes().withLabel (unitOf (defOf (i)))),
      def (defOf (i)), index (i),
      range (def.lo, def.hi,
             [d = &def] (float, float, float n) { return fromNorm (*d, n); },
             [d = &def] (float, float, float v) { return toNorm (*d, v); },
             [d = &def] (float lo, float hi, float v) { v = juce::jlimit (lo, hi, v); return d->kind == Kind::Float ? v : std::round (v); }),
      norm (toNorm (def, def.def))
{
}
juce::StringArray ZapParam::getAllValueStrings() const
{
    juce::StringArray a;
    if (def.kind != Kind::Float) for (int v = (int) def.lo; v <= (int) def.hi; ++v) a.add (formatValue (def, (float) v));
    return a;
}

// ---------------------------------------------------------------- MIDI CC map
static const int ccParams[] = { pMode, pTune, pDecay, pWidth, pSwSpeed, pSwRange, pSwDir, pLfoSpeed, pLfoDepth, pLfoWave, pSH, pOutput };
int ZapProcessor::paramForCc (int cc)
{
    if (cc >= 20 && cc <= 31) return chParam (0, ccParams[cc - 20]);
    if (cc >= 102 && cc <= 113) return chParam (1, ccParams[cc - 102]);
    if (cc == 80) return chParam (0, pMute);
    if (cc == 81) return chParam (1, pMute);
    return -1;
}
int ZapProcessor::ccForParam (int index)
{
    for (int cc = 0; cc < 128; ++cc) if (paramForCc (cc) == index) return cc;
    return -1;
}

// ---------------------------------------------------------------- processor
static float hoodLevel (int mode) { return mode == 2 ? 1.12f : 1.0f; } // BARN FIND takes highs away: as loud as before
static juce::File bellsFile() { return PresetManager::folder().getChildFile ("bells.txt"); }
static juce::File lookFile() { return PresetManager::folder().getChildFile ("look.txt"); }
static int lookFrom (const juce::String& s, bool oldWood) { const int n = s.getIntValue(); return s.isNotEmpty() ? (n >= 1 && n <= 3 ? n - 1 : 0) : oldWood ? 1 : 0; } // stored as 1, 2, 3; up to 1.9 it was METAL or WOOD
ZapProcessor::ZapProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    for (auto& c : ccIn) c.store (-1);
    auto add = [this] (int i, juce::AudioProcessorParameterGroup& g) { auto p = std::make_unique<ZapParam> (i); params[(size_t) i] = p.get(); g.addChild (std::move (p)); };
    for (int c = 0; c < 2; ++c)
    {
        const auto ch = juce::String (c + 1);
        auto orig = std::make_unique<juce::AudioProcessorParameterGroup> ("ch" + ch, "Channel " + ch, " | ");
        auto ext  = std::make_unique<juce::AudioProcessorParameterGroup> ("ch" + ch + "x", "Channel " + ch + " Extras", " | ");
        for (int p = 0; p < NumP; ++p) add (chParam (c, p), channelDefs()[(size_t) p].ext ? *ext : *orig);
        addParameterGroup (std::move (orig)); addParameterGroup (std::move (ext));
    }
    auto gl = std::make_unique<juce::AudioProcessorParameterGroup> ("global", "Global", " | ");
    for (int g = 0; g < NumG; ++g) add (glParam (g), *gl);
    addParameterGroup (std::move (gl));
    for (int m = 0; m < kMods; ++m)
    {
        const auto n = juce::String (m + 1); auto g = std::make_unique<juce::AudioProcessorParameterGroup> ("mod" + n, "MILK-SHAKE " + n, " | ");
        for (int k = 0; k < NumM; ++k) add (modParam (m, k), *g);
        addParameterGroup (std::move (g));
    }
    auto sw = std::make_unique<juce::AudioProcessorParameterGroup> ("modon", "MILK-SHAKE On", " | ");
    for (int m = 0; m < kMods; ++m) add (modOnParam (m), *sw);
    addParameterGroup (std::move (sw));
    auto rg = std::make_unique<juce::AudioProcessorParameterGroup> ("modrange", "MILK-SHAKE Range", " | ");
    for (int m = 0; m < kMods; ++m) add (modRangeParam (m), *rg);
    addParameterGroup (std::move (rg));

    if (! presets.all().empty()) // start on a sound, not on silence or defaults
    {
        const auto& p = presets.all().front(); State s; presets.load (p, s);
        for (int i = 0; i < kNumParams; ++i) params[(size_t) i]->setValue (toNorm (defOf (i), s.v[i]));
        presetName = p.name; presetCategory = p.category;
    }
    look = lookFrom (lookFile().loadFileAsString().trim(), PresetManager::folder().getChildFile ("casing.txt").loadFileAsString().trim() == "WOOD"); // a new instance starts with the last choice
    bells = bellsFile().loadFileAsString().trim() != "OFF";
    history.attach (*this, {}, [this] { return juce::var (juce::Array<juce::var> { presetName, presetCategory, presetFactory, hood.mode.load(), hood.noise.load(), trim.load() }); },
                    [this] (const juce::var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 6) { presetName = (*a)[0].toString(); presetCategory = (*a)[1].toString(); presetFactory = (bool) (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; trim = (float) (*a)[5]; } });
    startTimerHz (60);
}
void ZapProcessor::setBells (bool b)
{
    bells = b; bellsFile().getParentDirectory().createDirectory(); bellsFile().replaceWithText (b ? "ON" : "OFF");
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}
void ZapProcessor::setLook (int l)
{
    look = juce::jlimit (0, 2, l); lookFile().getParentDirectory().createDirectory(); lookFile().replaceWithText (juce::String (look + 1));
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}
ZapProcessor::~ZapProcessor() { stopTimer(); }

bool ZapProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet().isDisabled();
}
void ZapProcessor::prepareToPlay (double fs, int block)
{
    engine.prepare (fs); modulation.prepare (fs); hoodSound.prepare (fs); lowCut.prepare (fs); hoodGain = hoodLevel (hood.mode.load()) * trim.load();
    scratch.setSize (2, juce::jmax (64, block));
    setLatencySamples (engine.latency());
}
State ZapProcessor::currentState() const
{
    State s; for (int i = 0; i < kNumParams; ++i) s.v[i] = params[(size_t) i]->value();
    return s;
}

void ZapProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.getChannel() > 0 && ! engine.listensTo (m.getChannel())) return;
    if (m.isNoteOn()) modulation.hit (engine);
    if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isPitchWheel()) engine.pitchWheel ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isAllSoundOff()) engine.panic();
    else if (m.isController() && paramForCc (m.getControllerNumber()) >= 0) ccIn[(size_t) m.getControllerNumber()].store (m.getControllerValue(), std::memory_order_relaxed);
}

void ZapProcessor::LowCut::run (float* l, float* r, int n, bool on)
{
    if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; } // CLEAN without NOISE stays bit for bit the same
    constexpr double damp = 1.4142136; float* x[2] = { l, r };
    for (int j = 0; j < n; ++j)
    {
        mix = on ? juce::jmin (1.0f, mix + fade) : juce::jmax (0.0f, mix - fade);
        for (int c = 0; c < 2; ++c) { const double in = x[c][j], hp = (in - (damp + g) * s[c][0] - s[c][1]) / (1 + g * (g + damp)), bp = g * hp + s[c][0], lp = g * bp + s[c][1]; s[c][0] = g * hp + bp; s[c][1] = g * bp + lp; x[c][j] = (float) (in + (hp - in) * mix); }
    }
}
void ZapProcessor::render (juce::AudioBuffer<float>& out, int start, int num)
{
    while (num > 0)
    {
        const int n = juce::jmin (num, scratch.getNumSamples(), 64); const int mode = hood.mode.load (std::memory_order_relaxed);
        hoodSound.begin (mode, hood.noise.load (std::memory_order_relaxed), n); // every voice drifts on its own, so the hits stay on time
        for (int c = 0; c < 2; ++c) for (int v = 0; v < Channel::MaxVoices; ++v) engine.ch[c].setDrift (v, hoodSound.active() ? hoodSound.cents (c * Channel::MaxVoices + v) / 1200.0f : 0.0f);
        auto* L = scratch.getWritePointer (0); auto* R = scratch.getWritePointer (1);
        modulation.render (engine, L, R, n);
        hoodSound.finish (L, R, n);
        if (const float to = hoodLevel (mode) * trim.load (std::memory_order_relaxed); hoodGain != to || to != 1.0f) { float next = hoodGain + (to - hoodGain) * juce::jmin (1.0f, (float) (n / (0.05 * getSampleRate()))); if (std::abs (to - next) < 0.0005f) next = to; for (int i = 0; i < n; ++i) { const float g = hoodGain + (next - hoodGain) * (float) (i + 1) / (float) n; L[i] *= g; R[i] *= g; } hoodGain = next; }
        lowCut.run (L, R, n, hoodSound.active());
        if (out.getNumChannels() >= 2) { out.copyFrom (0, start, L, n); out.copyFrom (1, start, R, n); }
        else if (out.getNumChannels() == 1) { auto* d = out.getWritePointer (0, start); for (int i = 0; i < n; ++i) d[i] = 0.5f * (L[i] + R[i]); }
        for (int c = 0; c < 2; ++c) if (engine.ch[c].envelope() > envMeter[c].load (std::memory_order_relaxed)) envMeter[c].store (engine.ch[c].envelope(), std::memory_order_relaxed);
        start += n; num -= n;
    }
}
void ZapProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const juce::ScopedNoDenormals noDenormals;
    State s; for (int i = 0; i < kNumParams; ++i) s.v[i] = params[(size_t) i]->value();
    milkshake::Transport t;
    if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition()) { t.bpm = p->getBpm().orFallback (120.0); t.playing = p->getIsPlaying() && p->getPpqPosition().hasValue(); t.ppq = p->getPpqPosition().orFallback (0.0); }
    modulation.begin (engine, s, t);
    if (panic.exchange (false)) engine.panic();
    for (int c = 0; c < 2; ++c) if (const float v = guiHit[c].exchange (0.0f); v > 0) { modulation.hit (engine); engine.hit (c, v); }

    int pos = 0; const int total = buffer.getNumSamples();
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, total, meta.samplePosition);
        if (at > pos) { render (buffer, pos, at - pos); pos = at; }
        handleMidi (meta.getMessage());
    }
    if (pos < total) render (buffer, pos, total - pos);
    for (int c = 0; c < 2; ++c)
    {
        if (const float h = engine.takeHit (c); h > 0) hitMeter[c].store (h);
        for (int side = 0; side < 2; ++side) if (const float p = engine.takeLevel (c, side) * hoodGain; p > outMeter[c][side].load()) outMeter[c][side].store (p); // each channel has its own meter
    }
}

void ZapProcessor::timerCallback() // CCs reach the host as ordinary parameter changes, off the audio thread
{
    for (int cc = 0; cc < 128; ++cc)
        if (const int v = ccIn[(size_t) cc].exchange (-1); v >= 0)
        {
            auto& p = param (paramForCc (cc)); const float n = (float) v / 127.0f;
            const float q = p.def.kind == Kind::Float ? n : toNorm (p.def, fromNorm (p.def, n));
            if (p.getValue() != q) { p.beginChangeGesture(); p.setValueNotifyingHost (q); p.endChangeGesture(); }
        }
}

// ---------------------------------------------------------------- state changes from the interface
NormState ZapProcessor::normState() const { NormState n; for (size_t i = 0; i < n.size(); ++i) n[i] = params[i]->getValue(); return n; }
void ZapProcessor::put (int i, float n) { auto& p = param (i); if (p.getValue() != n) { p.beginChangeGesture(); p.setValueNotifyingHost (n); p.endChangeGesture(); } }
bool ZapProcessor::step (bool forward) { const bool any = (forward ? history.redo() : history.undo()).isNotEmpty(); if (any) stateChanged.sendChangeMessage(); return any; }
void ZapProcessor::setChannelOn (int c, bool on)
{
    put (chParam (c, pMute), on ? 0.0f : 1.0f); if (on) put (glParam (gPlay), 0.5f); // a channel that is on is on the keys as well
}
void ZapProcessor::applyNorm (const NormState& n)
{
    for (size_t i = 0; i < n.size(); ++i)
        if (auto* p = params[i]; p->getValue() != n[i]) { p->beginChangeGesture(); p->setValueNotifyingHost (n[i]); p->endChangeGesture(); }
}
void ZapProcessor::apply (const State& s, bool soundOnly)
{
    NormState n = normState();
    const State before = currentState();
    for (int i = 0; i < kNumParams; ++i)
        if ((! soundOnly || isSoundParam (i) || i == chParam (0, pMute) || i == chParam (1, pMute)) && s.v[i] != before.v[i]) n[(size_t) i] = toNorm (defOf (i), s.v[i]);
    applyNorm (n);
}
void ZapProcessor::nameRandomSound() // every roll gets a name of its own; SAVE suggests it
{
    static const char* first[] = { "Wobbly", "Nervous", "Greasy", "Cosmic", "Moist", "Suspicious", "Turbo", "Lazy", "Electric", "Haunted", "Rubber", "Sweaty", "Velvet", "Angry", "Drunken", "Holy", "Tiny", "Radioactive", "Sneaky", "Disco", "Grumpy", "Plastic", "Confused", "Midnight", "Hairy", "Spicy", "Quantum", "Sleepy", "Unpaid", "Forbidden", "Bouncy", "Crispy", "Melting", "Illegal", "Soggy", "Funky", "Dizzy", "Retired", "Muddy", "Vegan", "Awkward", "Backwards", "Bubbly", "Caffeinated", "Cheesy", "Chrome", "Clumsy", "Crooked", "Curly", "Dangerous", "Deep-Fried", "Dusty", "Emotional", "Expired", "Fermented", "Flying", "Fluffy", "Foggy", "Frozen", "Fuzzy", "Galactic", "Giggling", "Glittery", "Gravy", "Half-Baked", "Homemade", "Hungry", "Hypnotic", "Invisible", "Itchy", "Jealous", "Jumbo", "Karate", "Leaking", "Limping", "Loose", "Lost", "Lunar", "Magnetic", "Microwaved", "Mumbling", "Mystic", "Naughty", "Neon", "Noisy", "Offended", "Oily", "Overcooked", "Paranoid", "Pickled", "Polite", "Porcelain", "Psychic", "Purple", "Questionable", "Reckless", "Rented", "Rusty", "Salty", "Screaming", "Secret", "Shiny", "Slippery", "Smelly", "Snoring", "Sour", "Squeaky", "Stolen", "Stubborn", "Submarine", "Swampy", "Tangled", "Thirsty", "Toasted", "Twisted", "Undercover", "Unplugged", "Vibrating", "Wireless", "Wonky", "Yodeling", "Zappy" };
    static const char* second[] = { "Cow", "Udder", "Moo", "Boink", "Zap", "Blub", "Beeple", "Goat", "Tractor", "Pudding", "Laser", "Toaster", "Hoof", "Pickle", "Noodle", "Barn", "Kazoo", "Milkshake", "Robot", "Turnip", "Wombat", "Donut", "Bucket", "Gizmo", "Chicken", "Cheese", "Doorbell", "Fridge", "Moped", "Yoghurt", "Potato", "Trampoline", "Sausage", "Hamster", "Bagpipe", "Meatball", "Banjo", "Pancake", "Llama", "Calf", "Accordion", "Alien", "Asteroid", "Avocado", "Badger", "Bathtub", "Beaver", "Biscuit", "Blender", "Bratwurst", "Broccoli", "Bulldozer", "Burrito", "Cactus", "Camel", "Carrot", "Caterpillar", "Cauliflower", "Clown", "Coconut", "Cowbell", "Cucumber", "Disco-Ball", "Dumpling", "Elevator", "Falafel", "Ferret", "Flamingo", "Flipper", "Gherkin", "Glockenspiel", "Gnome", "Goblin", "Gorilla", "Haystack", "Hedgehog", "Hiccup", "Iguana", "Jellyfish", "Kebab", "Ketchup", "Koala", "Lasagna", "Lawnmower", "Lobster", "Marmot", "Meerkat", "Mothership", "Mushroom", "Mustard", "Octopus", "Omelette", "Onion", "Otter", "Penguin", "Pigeon", "Pinball", "Platypus", "Pretzel", "Radish", "Rooster", "Sandwich", "Satellite", "Saxophone", "Scooter", "Slipper", "Snail", "Sneeze", "Spaghetti", "Submarine", "Teapot", "Tentacle", "Toenail", "Tuba", "UFO", "Unicorn", "Vacuum", "Waffle", "Walrus", "Wizard", "Yeti", "Zeppelin" };
    static const char* third[] = { "Deluxe", "2000", "Attack", "Blues", "Parade", "on Ice", "Boogie", "Express", "Incident", "Jr.", "in Space", "Shuffle", "3000", "Academy", "at Night", "Ballet", "Club", "Crisis", "Dance", "Disaster", "Fever", "for Two", "from Mars", "Funk", "Ghost", "Hotel", "Machine", "Massage", "Mk II", "on Fire", "on Toast", "Party", "Polka", "Republic", "Rodeo", "Scandal", "Therapy", "to Go", "Tornado", "Trouble", "Unplugged", "vs. Cow", "Waltz", "XXL" };
    auto& r = juce::Random::getSystemRandom(); auto pick = [&r] (auto& list) { return juce::String (list[r.nextInt ((int) std::size (list))]); };
    auto recently = [this] (const juce::String& s) { return recentNames.contains (s); };
    juce::String n; do { const auto a = pick (first), b = pick (second); n = a + " " + b; if (a == b) n.clear(); else if (r.nextInt (3) == 0) n << " " << pick (third); } while (n.isEmpty() || n.length() > 26 || n == presetName || presets.indexOf (n, true) >= 0 || presets.indexOf (n, false) >= 0 || recently (n));
    presetName = n; presetFactory = false; recentNames.add (n); if (recentNames.size() > 200) recentNames.remove (0);
}
float ZapProcessor::tame (const State& now)
{
    constexpr double fs = 48000; constexpr int block = 480, shots = 10, blocks = 28; // 0.28 s each, spread over 32 bars so slow modulators show up
    auto e = std::make_unique<Engine>(); auto m = std::make_unique<Modulation>(); e->prepare (fs); m->prepare (fs);
    State s = now; s.gl (gMaster) = defOf (glParam (gMaster)).def; s.gl (gKeys) = 1; s.gl (gPlay) = 1; s.gl (gMidiCh) = 0;
    static const int notes[] = { 36, 48, 60, 48 }; std::array<float, (size_t) block> L, R; float peak = 0; milkshake::Transport t; t.bpm = 120; t.playing = true;
    for (int k = 0; k < shots; ++k)
        for (int b = 0; b < blocks; ++b)
        {
            t.ppq = k * 12.85 + b * 0.02; m->begin (*e, s, t);
            if (b == 0) { m->hit (*e); if (k % 5 == 4) { e->hit (0, 100 / 127.0f); e->hit (1, 100 / 127.0f); } else { e->noteOn (notes[k % 5], 100 / 127.0f); if (k % 5 == 3) for (int n : { 55, 60, 64 }) e->noteOn (n, 100 / 127.0f); } }
            m->render (*e, L.data(), R.data(), block); for (int i = 0; i < block; ++i) peak = std::max ({ peak, std::abs (L[(size_t) i]), std::abs (R[(size_t) i]) });
        }
    return juce::jlimit (0.05f, 1.0f, juce::Decibels::decibelsToGain (-3.9f) / juce::jmax (peak, 1.0e-6f)); // never louder, only quieter where it has to be
}
void ZapProcessor::randomize()
{
    apply (randomizer.generate (currentState(), request), true); trim = tame (currentState());
    nameRandomSound();
    stateChanged.sendChangeMessage();
}
void ZapProcessor::loadPreset (const PresetInfo& info)
{
    const PresetInfo p = info;
    State s = currentState(); float level = 1;
    if (! presets.load (p, s, &level)) return;
    apply (s, true); trim = level;
    presetName = p.name; presetCategory = p.category; presetFactory = ! p.isUser();
    stateChanged.sendChangeMessage();
}
void ZapProcessor::setTarget (int m, int target)
{
    put (modParam (m, mCell + target), 0.5f); put (modParam (m, mTarget), toNorm (defOf (modParam (m, mTarget)), (float) target));
}
void ZapProcessor::assignTarget (int m, int target, bool add)
{
    const State s = currentState(); auto none = [] (float a) { return std::abs (a) < 0.004f; }; auto set = [this] (int i, float v) { put (i, toNorm (defOf (i), v)); };
    if (const bool main = (int) s.mod (m, mTarget) == target; ! none (s.mod (m, mCell + target)) || (main && ! none (s.mod (m, mDepth)))) { if (main) set (modParam (m, mDepth), 0); set (modParam (m, mCell + target), 0); return; } // clicked again: let go
    bool idle = none (s.mod (m, mDepth)); for (int t = 0; t < kTargets; ++t) idle = idle && none (s.mod (m, mCell + t));
    if (! add || idle || (int) s.mod (m, mTarget) == target) { setTarget (m, target); if (none (s.mod (m, mDepth))) set (modParam (m, mDepth), 0.4f); }
    else if (none (s.mod (m, mCell + target))) set (modParam (m, mCell + target), 0.4f);
    put (modOnParam (m), 1);
}
void ZapProcessor::clearMods()
{
    NormState n = normState(); for (int m = 0; m < kMods; ++m) emptyMod (n, m);
    applyNorm (n); stateChanged.sendChangeMessage();
}
void ZapProcessor::emptyMod (NormState& n, int m) { n[(size_t) modParam (m, mDepth)] = 0.5f; n[(size_t) modRangeParam (m)] = 0; for (int t = 0; t < kTargets; ++t) n[(size_t) modParam (m, mCell + t)] = 0.5f; }
void ZapProcessor::clearMod (int m) { NormState n = normState(); emptyMod (n, m); applyNorm (n); stateChanged.sendChangeMessage(); }
void ZapProcessor::randomizeMods()
{
    State s = currentState(); auto& r = juce::Random::getSystemRandom();
    std::vector<int> pool; const int play = (int) s.gl (gPlay); // only what can be heard right now
    for (int t = 0; t < kOwnTargets; ++t)
    {
        const int c = t / (kOwnTargets / 2), p = kTargetParam[t % (kOwnTargets / 2)];
        if (play == 2 - 2 * c || s.ch (c, pMute) > 0.5f || (p == pSwRange && (int) s.ch (c, pMode) == 3) || (p == xMix && (int) s.ch (c, pMode) == 5) || (p == xFM && ((int) s.ch (c, pMode) == 0 || (int) s.ch (c, pMode) == 5))) continue;
        pool.push_back (t);
    }
    if (pool.empty()) for (int t = 0; t < kOwnTargets; ++t) pool.push_back (t);
    for (int i = (int) pool.size() - 1; i > 0; --i) std::swap (pool[(size_t) i], pool[(size_t) r.nextInt (i + 1)]);
    const int active = juce::jmin ((int) pool.size(), 2 + r.nextInt (4));
    auto beats = [&r] { static const double plain[] = { 32, 16, 8, 4, 3, 2, 1.5, 4.0 / 3, 1, 0.75, 2.0 / 3, 0.5, 1.0 / 3, 0.25 }, odd[] = { 12, 6, 5, 3.5, 2.5, 1.75, 1.25, 0.875, 0.375 }; return r.nextInt (4) == 0 ? odd[r.nextInt (9)] : plain[r.nextInt (14)]; }; // mostly straight and triplets
    for (int m = 0; m < kMods; ++m)
    {
        const int t = pool[(size_t) m % pool.size()]; int shape = r.nextInt (milkshake::kNumShapes); const bool pitch = isPitchTarget (t); auto stepped = [&] { return milkshake::isStepped (shape); };
        if (pitch && ! stepped() && r.nextFloat() < 0.7f) shape = r.nextBool() ? milkshake::Random : milkshake::Dice;
        float d = 0.2f + 0.55f * r.nextFloat(); if (pitch && ! stepped()) d *= 0.08f; if (kTargetParam[t % (kOwnTargets / 2)] == xNoise) d *= 0.6f; if (r.nextFloat() < 0.35f) d = -d;
        const bool sync = r.nextFloat() < 0.75f;
        s.mod (m, mShape) = (float) shape; s.mod (m, mSync) = sync ? 1.0f : 0.0f; s.mod (m, mRate) = sync ? milkshake::rateForBeats (beats()) : 0.25f + 0.45f * r.nextFloat(); s.mod (m, mTarget) = (float) t; s.mod (m, mDepth) = m < active ? d : 0.0f;
        for (int k = 0; k < kTargets; ++k) s.mod (m, mCell + k) = 0;
    }
    for (int m = 0; m < kMods; ++m) { s.v[modOnParam (m)] = 1; s.v[modRangeParam (m)] = 0; }
    NormState n = normState(); for (int i = kModFirst; i < kNumParams; ++i) n[(size_t) i] = toNorm (defOf (i), s.v[i]);
    applyNorm (n); trim = tame (currentState()); stateChanged.sendChangeMessage();
}
bool ZapProcessor::savePreset (const juce::String& name, const juce::String& category)
{
    const int f = presets.indexOf (name.trim(), true);
    if (! presets.save (name.trim(), f >= 0 ? presets.all()[(size_t) f].category : category, currentState(), f >= 0, trim.load())) return false;
    presetName = name.trim(); presetCategory = category; presetFactory = f >= 0;
    stateChanged.sendChangeMessage();
    return true;
}

// ---------------------------------------------------------------- host state
void ZapProcessor::getStateInformation (juce::MemoryBlock& block)
{
    juce::XmlElement xml ("ZAPSTOCK");
    xml.setAttribute ("version", 4); { juce::ValueTree t ("HOOD"); hood.save (t); for (auto* id : { "hoodMode", "hoodNoise" }) xml.setAttribute (id, t[id].toString()); }
    xml.setAttribute ("trim", juce::String (trim.load(), 5)); xml.setAttribute ("preset", presetName); xml.setAttribute ("category", presetCategory); xml.setAttribute ("factory", presetFactory);
    xml.setAttribute ("uiScale", uiScale); xml.setAttribute ("drawer", drawerOpen); xml.setAttribute ("look", look + 1); xml.setAttribute ("bells", bells);
    auto* v = xml.createNewChildElement ("PARAMS");
    for (auto* p : params) v->setAttribute (p->paramID, juce::String ((double) p->getValue(), 9, true)); // normalised: restores bit-exactly
    for (int m = 0; m < kMods; ++m) v->setAttribute (param (modParam (m, mTarget)).paramID + "Name", targetName ((int) param (modParam (m, mTarget)).value())); // survives a longer list
    auto* r = xml.createNewChildElement ("RANDOM");
    r->setAttribute ("sound", (int) request.sound); r->setAttribute ("amount", request.amount); r->setAttribute ("ch1", request.channel[0]); r->setAttribute ("ch2", request.channel[1]);
    int keep = 0; for (int k = 0; k < kKeeps; ++k) keep |= request.keep[k] ? 1 << k : 0; r->setAttribute ("keep", keep);
    copyXmlToBinary (xml, block);
}
void ZapProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("ZAPSTOCK")) return;
    if (auto* v = xml->getChildByName ("PARAMS"); v != nullptr && xml->getIntAttribute ("version", 1) < 3) PresetManager::adoptMilkshake1 (*v, true);
    if (auto* v = xml->getChildByName ("PARAMS"))
        for (auto* p : params)
        {
            const auto n = (float) v->getDoubleAttribute (p->paramID, p->getDefaultValue());
            p->setValueNotifyingHost (std::isfinite (n) ? juce::jlimit (0.0f, 1.0f, n) : p->getDefaultValue());
        }
    if (auto* v = xml->getChildByName ("PARAMS"); v != nullptr && v->getDoubleAttribute ("engine", 1.0) < 0.5) // saved before 1.4 in Original mode: the extras were bypassed
        for (auto* p : params) if (p->def.ext) p->setValueNotifyingHost (p->getDefaultValue());
    if (auto* v = xml->getChildByName ("PARAMS"); v != nullptr && ! v->hasAttribute ("play")) // before 1.5 KEYS chose the channel as well
        if (const int k = juce::roundToInt (3.0 * v->getDoubleAttribute ("keys", 0.0)); k >= 0 && k <= 3) { params[(size_t) glParam (gKeys)]->setValueNotifyingHost (k > 0 ? 1.0f : 0.0f); params[(size_t) glParam (gPlay)]->setValueNotifyingHost (k == 1 ? 0.0f : k == 2 ? 1.0f : 0.5f); }
    if (xml->getIntAttribute ("version", 1) < 4 && param (glParam (gKeys)).value() > 0.5f) // before 2.7 a second switch took a channel off the keys: now it is simply off
        if (const int play = (int) param (glParam (gPlay)).value(); play != 1) { param (chParam (play == 0 ? 1 : 0, pMute)).setValueNotifyingHost (1); param (glParam (gPlay)).setValueNotifyingHost (0.5f); }
    if (auto* v = xml->getChildByName ("PARAMS"))
        for (int m = 0; m < kMods; ++m) { auto& p = param (modParam (m, mTarget)); const auto name = v->getStringAttribute (p.paramID + "Name"); if (const int t = targetFromName (name.toStdString()); t >= 0) p.setValueNotifyingHost (toNorm (p.def, (float) t)); else if (name.isNotEmpty()) param (modParam (m, mDepth)).setValueNotifyingHost (0.5f); } // the control it moved is gone
    if (auto* v = xml->getChildByName ("PARAMS"); v != nullptr && xml->getIntAttribute ("version", 1) < 2 && v->getDoubleAttribute ("engine", 1.0) > 0.5)
    {
        State s = currentState(); for (int c = 0; c < 2; ++c) { auto old = [&] (const char* id, double d, int steps) { return juce::roundToInt (v->getDoubleAttribute (juce::String (c == 0 ? "c1_" : "c2_") + id, d) * steps); }; s.adoptBefore25 (c, old ("sweep_dir", 0.5, 2), old ("lfo_wave", 0.5, 2), old ("osc1_wave", 0, 4), old ("osc2_wave", 0, 4)); for (int q : { pSwDir, pSwRange, pLfoWave, pLfoDepth, xWave }) param (chParam (c, q)).setValueNotifyingHost (toNorm (channelDefs()[(size_t) q], s.ch (c, q))); }
    }
    drawerOpen = xml->getBoolAttribute ("drawer", false); look = lookFrom (xml->getStringAttribute ("look"), xml->getStringAttribute ("casing") == "wood"); // older projects: metal
    bells = xml->getBoolAttribute ("bells", bells); { const double t = xml->getDoubleAttribute ("trim", 1.0); trim = std::isfinite (t) ? (float) juce::jlimit (0.05, 1.0, t) : 1.0f; }
    presetName = xml->getStringAttribute ("preset"); presetCategory = xml->getStringAttribute ("category"); presetFactory = xml->getBoolAttribute ("factory", true);
    uiScale = juce::jlimit (0.38f, 2.0f, (float) xml->getDoubleAttribute ("uiScale", standardSize));
    if (auto* r = xml->getChildByName ("RANDOM"))
    {
        request = {}; const float a = juce::jlimit (0.0f, 1.0f, (float) r->getDoubleAttribute ("amount", 0.8));
        if (r->hasAttribute ("style")) // before 2.5: FULL, SUBTLE, EXTREME, CHARACTER
        {
            const int style = r->getIntAttribute ("style"); request.amount = style == 1 ? 0.15f * a : style == 2 ? a : 0.8f * a; if (style == 3) request.sound = (Sound) (1 + juce::jlimit (0, (int) Sound::Count - 2, r->getIntAttribute ("character")));
        }
        else { request.amount = a; request.sound = (Sound) juce::jlimit (0, (int) Sound::Count - 1, r->getIntAttribute ("sound")); const int keep = r->getIntAttribute ("keep"); for (int k = 0; k < kKeeps; ++k) request.keep[k] = (keep >> k & 1) != 0; }
        request.channel[0] = r->getBoolAttribute ("ch1", true); request.channel[1] = r->getBoolAttribute ("ch2", true);
    }
    { juce::ValueTree t ("HOOD"); for (auto* id : { "hoodMode", "hoodNoise" }) if (xml->hasAttribute (id)) t.setProperty (id, xml->getStringAttribute (id), nullptr); hood.load (t); } history.reset(); stateChanged.sendChangeMessage();
}

juce::AudioProcessorEditor* ZapProcessor::createEditor() { return new ZapEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ZapProcessor(); }
