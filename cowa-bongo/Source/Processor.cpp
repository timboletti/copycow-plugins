#include "Processor.h"
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace cowa;

static CowProcessor::Layout makeLayout()
{
    CowProcessor::Layout l; using P = CowProcessor; const char* names[kSounds] = { "Tune", "Hard", "Bend", "Decay", "Froth", "Milk" }; const StringArray fills (kFillNames, kFills);
    for (int c = 0; c < kCans; ++c) { const String n = "Can " + String (c + 1) + " "; P::choice (l, "d" + String (c + 1) + "fill", n + "Filling", fills, 0); P::knob (l, CowaProcessor::soundId (false, c, Loud), n + "Level", .75f); P::flag (l, "mute" + String (c + 1), n + "Mute", false); for (int s = 0; s < 2; ++s) for (int k = 0; k < kSounds; ++k) P::knob (l, CowaProcessor::soundId (s == 1, c, k), n + (s ? "Sour " : "") + names[k], .5f); }
    P::knob (l, "sour", "Fresh/Sour", 0); P::knob (l, "drips", "Drips", 0); P::knob (l, "drunk", "Drunk", 0); P::knob (l, "stoned", "Stoned", 0); P::knob (l, "spaced", "Spaced Out", 0); P::knob (l, "swing", "Swing", 0); P::knob (l, "punch", "Punch", .3f); P::knob (l, "room", "Room", .25f); P::knob (l, "vol", "Level", .75f); P::flag (l, "spill", "Spill", false);
    StringArray scales; for (auto& s : kScale) scales.add (s.name); P::choice (l, "scale", "Scale", scales, 0); P::choice (l, "key", "Key", StringArray (kKeyNames, 12), 7); P::choice (l, "beat", "Beat", { "A", "B", "C", "D" }, 0); P::choice (l, "chain", "Chain", { "1", "2", "3", "4" }, 0);
    P::addMods (l, CowaProcessor::own(), { TTune, TDecay, THard, TFroth, TMilk, TDrips, TSour, TBend });
    for (int c = 0; c < kCans; ++c) P::knob (l, CowaProcessor::soundId (false, c, Pan), "Can " + String (c + 1) + " Pan", panOf (c)); return l;   // neue Parameter ganz ans Ende
}
// Eine AU kennt keine abgeschalteten Ausgaenge, dort waeren immer alle fuenf an und im Hauptausgang fehlten die Drums.
// Deshalb gibt es die Einzelausgaenge nur in der VST3
CowaProcessor::BusesProperties CowaProcessor::outputs()
{
    auto b = BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true); if (PluginHostType::getPluginLoadedAs() != AudioProcessor::wrapperType_AudioUnit) for (int c = 1; c <= kCans; ++c) b = b.withOutput ("Can " + String (c), AudioChannelSet::stereo(), false); return b;
}
CowaProcessor::CowaProcessor() : CowProcessor (makeLayout(), "COWABONGO", own(), -1, outputs())
{
    auto raw = [this] (const String& id) { auto* q = apvts.getRawParameterValue (id); jassert (q); return q; }; static std::atomic<float> none { 0 };
    for (int c = 0; c < kCans; ++c) { auto& a = sound[(size_t) c]; a.fill = raw ("d" + String (c + 1) + "fill"); a.mute = raw ("mute" + String (c + 1)); for (int k = 0; k < kAll; ++k) { a.d[(size_t) k] = raw (soundId (false, c, k)); a.s[(size_t) k] = raw (soundId (true, c, k)); } }
    for (size_t t = 0; t < kTargets; ++t) knobs[t] = *kGlobalIds[t] ? raw (kGlobalIds[t]) : &none; p = { raw ("scale"), raw ("key"), raw ("beat"), raw ("chain"), raw ("spill") };
    // Eigene Presets: was auch die mitgelieferten nicht anfassen, steht nicht in der Datei
    StringArray fixed { "vol", "spill" }; for (int c = 0; c < kCans; ++c) for (auto id : { "mute" + String (c + 1), soundId (false, c, Loud), soundId (false, c, Pan) }) fixed.add (id);
    user.attach (*this, "COWA-BONGO", fixed, [this] (const String& n) { presetName = n; dirty = false; },
        [this] (XmlElement& x) { for (int k = 0; k < kPatterns; ++k) { String t; const auto b = beat (k); for (auto& row : b.c) for (auto& q : row) t << String::charToString ((juce_wchar) charOf (q)); x.setAttribute ("beat" + String::charToString ((juce_wchar) ('A' + k)), t); } for (int c = 0; c < kCans; ++c) x.setAttribute ("drum" + String (c + 1), kit[(size_t) c]); x.setAttribute ("vibe", kVibe[vibe].name); },
        [this] (const XmlElement& x)   // kommt von Fremden: was nicht passt, wird ein leerer Beat oder ein leerer Name
        {
            release(); calf = 0; Bank fresh; for (int k = 0; k < kPatterns; ++k) { const auto t = x.getStringAttribute ("beat" + String::charToString ((juce_wchar) ('A' + k))); if (t.length() == kCans * kSteps) for (int i = 0; i < kCans * kSteps; ++i) { const auto q = t[i]; fresh[(size_t) k].c[i / kSteps][i % kSteps] = q < 128 ? cellOf ((char) q) : Cell(); } }
            { const SpinLock::ScopedLockType l (lock); bank = fresh; } for (int c = 0; c < kCans; ++c) { const auto n = x.getStringAttribute ("drum" + String (c + 1)).toUpperCase().retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -+!?&.").substring (0, 8).trim(); kit[(size_t) c] = n.isEmpty() ? String ("CAN ") + String (c + 1) : n; }
            for (int i = 0; i < kVibes; ++i) if (x.getStringAttribute ("vibe") == kVibe[i].name) vibe = i; sel.store (0); if (! running.load()) shownBeat.store (chainStart());
        });
    readShelf(); loadPreset (0); mine = bank; forget();
}

//==============================================================================
// Regler je Kanne
void CowaProcessor::grab (int can, std::initializer_list<int> which)
{
    release(); heldSour = sour() >= .5f; for (int k : which) for (int c = 0; c < kCans; ++c) if (can < 0 || can == c) held.push_back ({ apvts.getParameter (soundId (heldSour, c, k)), c, k, sound[(size_t) c].d[(size_t) k]->load(), sound[(size_t) c].s[(size_t) k]->load() }); for (auto& h : held) h.param->beginChangeGesture();
}
void CowaProcessor::release() { for (auto& h : held) h.param->endChangeGesture(); held.clear(); }
void CowaProcessor::turnBy (int k, float move)
{
    const float w = sour(); for (auto& h : held) if (h.k == k) { const float x = jlimit (0.0f, 1.0f, mix (h.a, h.b, w) + move), y = k >= Loud ? x : heldSour ? (x - (1 - w) * h.a) / jmax (.01f, w) : (x - w * h.b) / jmax (.01f, 1 - w); h.param->setValueNotifyingHost (jlimit (0.0f, 1.0f, y)); } dirty = true;
}
void CowaProcessor::resetSound (int can, int k)
{
    release(); const bool sr = sour() >= .5f; for (int c = 0; c < kCans; ++c) if (can < 0 || can == c) { const int n = drumIndex (kit[(size_t) c]); float v = k == Pan ? panOf (c) : k == Milk ? .5f : .75f; if (k == Milk || k == Pan) {} else if (n >= kDrums && ! sr) v = k == Loud ? shelf[(size_t) (n - kDrums)].loud : shelf[(size_t) (n - kDrums)].v[k]; else if (k != Loud) v = kDrum[sr ? sourOf (n, c) : jmax (0, n)].v[k]; setParam (soundId (sr, c, k), v); } dirty = true;
}
void CowaProcessor::setFill (int can, int f) { for (int c = 0; c < kCans; ++c) if (can < 0 || can == c) setParam ("d" + String (c + 1) + "fill", (float) f); dirty = true; }

//==============================================================================
// Drums
File CowaProcessor::shelfOverride;
File CowaProcessor::shelfFile() { if (shelfOverride != File()) return shelfOverride; auto d = File::getSpecialLocation (File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("COPYCOW/COWA-BONGO Drums.xml"); }
void CowaProcessor::readShelf()
{
    shelf.clear(); const auto x = parseXML (shelfFile()); if (x == nullptr) return; for (auto* e : x->getChildIterator()) { Own o; o.name = e->getStringAttribute ("name").toUpperCase().substring (0, 8); o.fill = jlimit (0, kFills - 1, e->getIntAttribute ("fill")); o.loud = jlimit (0.0f, 1.0f, (float) e->getDoubleAttribute ("level", .75)); for (int k = 0; k < 5; ++k) o.v[k] = jlimit (0.0f, 1.0f, (float) e->getDoubleAttribute (kSoundIds[k], .5)); for (int i = 2; i < 10 && drumIndex (o.name) >= 0 && drumIndex (o.name) < kDrums; ++i) o.name = o.name.substring (0, 6).trim() + " " + String (i);   /* so heisst inzwischen eine eingebaute */ if (o.name.isNotEmpty() && drumIndex (o.name) < 0) shelf.push_back (o); }
}
bool CowaProcessor::writeShelf()
{
    XmlElement x ("DRUMS"); for (auto& o : shelf) { auto* e = x.createNewChildElement ("DRUM"); e->setAttribute ("name", o.name); e->setAttribute ("fill", o.fill); e->setAttribute ("level", o.loud); for (int k = 0; k < 5; ++k) e->setAttribute (kSoundIds[k], o.v[k]); } const auto f = shelfFile(); return f.getParentDirectory().createDirectory().wasOk() && x.writeTo (f);
}
int CowaProcessor::drumIndex (const String& n) const { for (int i = 0; i < kDrums; ++i) if (n == kDrum[i].name) return i; for (size_t i = 0; i < shelf.size(); ++i) if (shelf[i].name == n) return kDrums + (int) i; return -1; }
// Die saure Seite ist immer eine andere Drum, so hat SOUR von Anfang an etwas zu tun
void CowaProcessor::loadDrum (int can, int n, int offset)
{
    const bool own = n >= kDrums; const Own* o = own ? &shelf[(size_t) (n - kDrums)] : nullptr; kit[(size_t) can] = own ? o->name : String (kDrum[n].name); const auto& b = kDrum[sourOf (own ? 0 : n, offset)]; setParam ("d" + String (can + 1) + "fill", (float) (own ? o->fill : kDrum[n].fill)); if (own) setParam (soundId (false, can, Loud), o->loud);
    for (int k = 0; k < 5; ++k) { setParam (soundId (false, can, k), own ? o->v[k] : kDrum[n].v[k]); setParam (soundId (true, can, k), b.v[k]); }
}
void CowaProcessor::nextDrum (int can, int dir) { mark (false); readShelf(); const int n = drumIndex (kit[(size_t) can]), at = n < 0 ? -1 : placeOf (n), all = numDrums(); loadDrum (can, drumAt (at < 0 ? (dir > 0 ? 0 : all - 1) : (at + dir + all) % all), can); touched(); audition (can, 1); }
void CowaProcessor::pickDrum (int can, int pos) { if (pos < 0 || pos >= numDrums()) return; mark (false); loadDrum (can, drumAt (pos), can); touched(); audition (can, 1); }
String CowaProcessor::saveDrum (int can)
{
    readShelf(); String stem = kit[(size_t) can].upToLastOccurrenceOf (" ", false, false).trim(); if (stem.isEmpty()) stem = kit[(size_t) can]; stem = stem.substring (0, 5).trim(); String n; for (int i = 2; i < 100; ++i) if (n = stem + " " + String (i); drumIndex (n) < 0) break;
    Own o; o.name = n; o.fill = fill (can); o.loud = side (can, Loud, 0); for (int k = 0; k < 5; ++k) o.v[k] = side (can, k, sour()); shelf.push_back (o); if (! writeShelf()) { shelf.pop_back(); return {}; } kit[(size_t) can] = n; touched(); return n;
}
bool CowaProcessor::renameDrum (int can, String n)
{
    n = n.toUpperCase().retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -+!?&.").trim().substring (0, 8).trim(); const String old = kit[(size_t) can]; readShelf(); const int i = drumIndex (old); if (n.isEmpty() || i < kDrums || (n != old && drumIndex (n) >= 0)) return false; shelf[(size_t) (i - kDrums)].name = n; if (! writeShelf()) { readShelf(); return false; } for (auto& k : kit) if (k == old) k = n; touched(); return true;
}
bool CowaProcessor::deleteDrum (int can) { readShelf(); const int i = drumIndex (kit[(size_t) can]); if (i < kDrums) return false; shelf.erase (shelf.begin() + (i - kDrums)); return writeShelf(); }   // der Klang bleibt in der Kanne, nur das Regal vergisst ihn

//==============================================================================
// UNDO
CowaProcessor::Snap CowaProcessor::photo() const { Snap s; for (auto* q : getParameters()) s.knobs.push_back (q == apvts.getParameter ("spill") ? 0.0f : q->getValue()); { const SpinLock::ScopedLockType l (lock); s.bank = bank; } s.kit = kit; s.name = presetName; s.preset = presetIndex; s.circuit = hood.mode.load(); s.noise = hood.noise.load(); s.vibe = vibe; s.wild = wild; s.dirty = dirty; s.mine = user.take(); return s; }
void CowaProcessor::watched() { auto s = before; before = photo(); if (s.knobs.empty() || s == before) return; past.push_back (std::move (s)); if (past.size() > 60) past.erase (past.begin()); future.clear(); lastNudge = nullptr; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
void CowaProcessor::mark (bool byMouse)
{
    lastNudge = nullptr; if (marking || ! MessageManager::existsAndIsCurrentThread()) return; auto s = photo(); held_ = byMouse; if (! past.empty() && past.back() == s) { if (! byMouse) future.clear(); return; } past.push_back (std::move (s)); if (past.size() > 60) past.erase (past.begin()); if (! byMouse) future.clear();
}
void CowaProcessor::nudge (const void* who) { const auto t = Time::getMillisecondCounter(); if (who != lastNudge || t - nudgeAt > 700) mark (false); lastNudge = who; nudgeAt = t; }
// Die Platine meldet sich erst, nachdem sie sich geaendert hat. Der Schnappschuss davor bekommt deshalb ihre alte Stellung
void CowaProcessor::hoodMoved()
{
    const auto t = Time::getMillisecondCounter(); if (lastNudge != &hood || t - nudgeAt > 700) { auto s = photo(); s.circuit = hoodWas; s.noise = noiseWas; past.push_back (std::move (s)); if (past.size() > 60) past.erase (past.begin()); future.clear(); }
    lastNudge = &hood; nudgeAt = t; hoodWas = hood.mode.load(); noiseWas = hood.noise.load(); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}
void CowaProcessor::settle() { if (! held_) return; held_ = false; if (! past.empty() && past.back() == photo()) past.pop_back(); else future.clear(); }
bool CowaProcessor::undo (bool redo)
{
    auto &from = redo ? future : past, &to = redo ? past : future; const auto now = photo(); while (! from.empty() && from.back() == now) from.pop_back(); if (from.empty()) return false; const Snap s = from.back(); from.pop_back(); to.push_back (now); marking = true; lastNudge = nullptr; hood.mode = hoodWas = s.circuit; hood.noise = noiseWas = s.noise; release(); calf = 0;
    const auto& all = getParameters(); for (int i = 0; i < all.size(); ++i) if (all[i] != apvts.getParameter ("spill") && ! approximatelyEqual (all[i]->getValue(), s.knobs[(size_t) i])) { all[i]->beginChangeGesture(); all[i]->setValueNotifyingHost (s.knobs[(size_t) i]); all[i]->endChangeGesture(); }
    { const SpinLock::ScopedLockType l (lock); bank = s.bank; } kit = s.kit; presetName = s.name; presetIndex = s.preset; vibe = s.vibe; wild = s.wild; if (! running.load()) shownBeat.store (chainStart()); user.give (s.mine); marking = false; touched(); dirty = s.dirty; before = {}; return true;
}

int CowaProcessor::note (int can) const { const int k = roundToInt (p.key->load()); return rootOf (k) + roundToInt (semitones (liveSound (can, Milk), liveSound (can, Tune), scale())); }

//==============================================================================
void CowaProcessor::prepareToPlay (double sr, int)
{
    rate = sr; rateNow.store (sr); engineMod.prepare (numOwn, pitchTarget); chunkPos = 0; envelope = 0; engine.prepare (sr); for (auto& c : lowCut) c.prepare (sr);
    // Jeder Einzelausgang braucht sein eigenes Rauschen, sonst zaehlt es sich im Mixer zusammen. Dafuer laeuft der Zufall verschieden weit vor
    for (size_t i = 0; i < circuit.size(); ++i) { auto& c = circuit[i]; c.prepare (sr); std::array<float, 64> a {}, b {}; auto spin = [&] (float x) { c.begin (0, x, 64); c.finish (a.data(), b.data(), 64); a.fill (0); b.fill (0); }; for (size_t k = 0; k < i * 60; ++k) spin (.01f); for (int k = 0; c.active() && k < 5000; ++k) spin (0); }
    queued = 0; order = 0; clock = 0; expected = -1e9; wasPlaying = false; tip = 0; glugs = 0; glugAt = 0; wasSpilling = false; chance = Rng (20261229); seeds = 1; current.fill (0); spilled.store (0);
    { const SpinLock::ScopedLockType l (lock); mine = bank; }
}
void CowaProcessor::push (Tap t) { int a, b, c, d; tapFifo.prepareToWrite (1, a, b, c, d); if (b > 0) taps[(size_t) a] = t; tapFifo.finishedWrite (b); }
void CowaProcessor::dropBeat() { int keep = 0; for (int i = 0; i < queued; ++i) if (! queue[(size_t) i].n.fromBeat) queue[(size_t) keep++] = queue[(size_t) i]; queued = keep; std::make_heap (queue.begin(), queue.begin() + queued); }
void CowaProcessor::taste()
{
    if (running.load()) return; hush.store (true); const double step = rate * 15 / bpmNow.load(); const auto b = beat (shownBeat.load());
    for (int s = 0; s < kSteps; ++s) for (int c = 0; c < kCans; ++c) if (const auto x = b.c[c][s]; x.v && ! muted (c)) for (int j = 0; j < x.n; ++j) { Tap t; t.can = c; t.plain = t.beat = true; t.vel = (x.v > 1 ? 1.0f : s % 2 ? .5f : .6f) * (x.n > 1 ? .6f + .4f * (float) (j + 1) / (float) x.n : 1.0f); t.wait = roundToInt ((s + (double) j / x.n + (s % 2 ? value ("swing") * .55 : 0)) * step); push (t); }
}

void CowaProcessor::strike (int64 at, int can, float vel, bool byHand, bool dry, bool fromBeat, float up)
{
    const double beatLen = rate * 60 / bpm; at += (int64) (now (TStoned) * beatLen * .07) + (byHand ? 0 : (int64) (chance() * now (TDrunk) * beatLen * .11)); Note n; n.can = can; n.vel = vel; n.fromBeat = fromBeat; n.up = up; add (at, n);
    const int drips = dry ? 0 : roundToInt (now (TDrips) * 8); double d = beatLen * .5, t = (double) at; for (int k = 1; k <= drips; ++k) { t += d; d *= .74; Note q = n; q.drip = true; q.vel = vel * .55f * std::pow (.83f, (float) k); q.up = up + 12 + (float) (k % 2) * 2; q.stretch = .4f; q.pan = k % 2 ? .3f : -.3f; add ((int64) t, q); }
    const float sp = now (TSpaced); if (sp > .02f) for (int k = 1; k < 5; ++k) { Note q = n; q.ghost = true; q.vel = vel * sp * .75f * std::pow (.62f, (float) k - 1); q.up = up + (sp > .5f ? 3.0f : 0.0f) * (float) k; q.pan = k % 2 ? .85f : -.85f; q.stretch = .8f; add (at + (int64) (k * beatLen * .75), q); }
}
void CowaProcessor::schedule (double ppq, double perSample, int n)
{
    const double end = (ppq + n * perSample) * 4; int guard = 0;
    for (; (double) nextStep < end - 1e-9 && guard < 64; ++nextStep, ++guard)
    {
        const int64 bar = nextStep >= 0 ? nextStep / 16 : -((15 - nextStep) / 16); const int s = (int) (nextStep - bar * 16);
        if (s == 0 || latch) { first = chainStart(); length = chainLength(); latch = false; }   // ein anderer Beat faengt mit dem naechsten Takt an
        const int k = first + (int) (((bar % length) + length) % length); shownBeat.store (k); shownStep.store (s);
        const double step = rate * 15 / bpm; const int64 at = clock + (int64) jmax (0.0, std::round (((double) nextStep / 4 - ppq) / perSample + (s % 2 ? now (TSwing) * .55 * step : 0)));
        if (tip < .5f) for (int c = 0; c < kCans; ++c) { const auto x = mine[(size_t) k].c[c][s]; if (x.v && ! muted (c)) for (int j = 0; j < x.n; ++j) strike (at + (int64) (j * step / x.n), c, (x.v > 1 ? 1.0f : s % 2 ? .5f : .6f) * (x.n > 1 ? .6f + .4f * (float) (j + 1) / (float) x.n : 1.0f), false, j > 0, true); }
    }
}
// Hier werden aus einem Schlag Klangwerte. Erst jetzt, damit MILK-SHAKE jeden Schlag einzeln trifft
void CowaProcessor::fire (const Note& n)
{
    const float w = now (TSour); auto v = [&] (int k) { return jlimit (0.0f, 1.0f, side (n.can, k, w) + current[(size_t) (k == Milk ? (int) TMilk : k)]); }; const float milk = v (Milk) * (1 - tip), tune = v (Tune), st = now (TStoned); const int key = roundToInt (p.key->load());
    Hit h; h.can = n.can; h.fill = fill (n.can); h.vel = n.vel; h.hard = v (Hard); h.bend = v (Bend); h.decay = v (Decay); h.froth = v (Froth); h.pan = (jlimit (0.0f, 1.0f, sound[(size_t) n.can].d[Pan]->load() + current[TPan]) - .5f) * 2 + n.pan; h.length = 1 + st; h.stretch = n.stretch; h.snap = now (TPunch); { const float g = sound[(size_t) n.can].d[Loud]->load(); if (g < .01f) return; h.gain = g / .75f * (g / .75f); } h.shade = tune - .5f + (milk - .5f) * .33f; h.seed = ++seeds;
    const float semi = semitones (milk, tune, tip > .02f ? kFree : scale()) + n.up - st * 5 + (chance() - .5f) * now (TDrunk) * 3; h.hz = 440 * std::pow (2.0, (rootOf (key) + semi - 69) / 12); engine.strike (h);
    if (! n.drip && ! n.ghost) { engineMod.hit(); envelope = jmax (envelope, n.vel); }
    int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b > 0) shows[(size_t) a] = n; fifo.finishedWrite (b);
}
// SPILL: die Kannen kippen, die Tonhoehe laeuft aus, es gluckert. Losgelassen laufen sie wieder voll
void CowaProcessor::spill (int n)
{
    const bool on = p.spill->load() > .5f; tip += ((on ? 1.0f : 0.0f) - tip) * (1 - (float) std::exp (-n / rate * (on ? 3.2 : 4.5))); if (! on && tip < .003f) tip = 0; spilled.store (tip, std::memory_order_relaxed);
    if (on != wasSpilling) { wasSpilling = on; glugs = 0; glugAt = 0; if (on) dropBeat(); else if (tip <= .02f) glugs = 99; }
    if (! on && tip <= 0) return; if (glugs >= (on ? 60 : 9) || (on && tip > .97f && glugs > 26)) return; glugAt -= n; if (glugAt > 0) return; glugAt += rate * (on ? .085 : .110); ++glugs;
    Note q; q.can = jmin (4, (int) (chance() * 5)); q.vel = .3f + chance() * .35f; q.stretch = .6f; q.up = on ? 6.0f : 0.0f; q.ghost = true; add (clock + (int64) (chance() * .04 * rate), q);
}

void CowaProcessor::processBlock (AudioBuffer<float>& whole, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals; const int total = whole.getNumSamples(); whole.clear(); if (total == 0 || whole.getNumChannels() == 0) { midi.clear(); return; } auto audio = getBusBuffer (whole, false, 0);
    float* out[kCans][2] {}; bool split = false; for (int c = 0; c < kCans; ++c) if (auto* bus = getBus (false, c + 1); bus != nullptr && bus->isEnabled()) { auto b = getBusBuffer (whole, false, c + 1); if (b.getNumChannels() == 2) { out[c][0] = b.getWritePointer (0); out[c][1] = b.getWritePointer (1); split = true; } }
    double tempo = 120, ppq = 0; bool playing = false; if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { if (auto b = q->getBpm()) tempo = jlimit (10.0, 999.0, *b); if (auto t = q->getPpqPosition()) { ppq = *t; playing = q->getIsPlaying(); } }
    bpm = tempo; bpmNow.store (bpm, std::memory_order_relaxed); const double perSample = bpm / 60 / rate; { const SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) mine = bank; }
    if (playing != wasPlaying) { expected = -1e9; dropBeat(); if (! playing) shownStep.store (-1); } if (hush.exchange (false) && ! playing) dropBeat();
    if (playing && std::abs (ppq - expected) > .02) { nextStep = (int64) std::ceil (ppq * 4 - 1e-6); latch = true; }   // Start, Sprung, Loop
    wasPlaying = playing; running.store (playing, std::memory_order_relaxed); stepAt.store (playing ? (float) std::fmod (ppq * 4, 16.0) : -1, std::memory_order_relaxed);
    { int a, b, c, d; tapFifo.prepareToRead (tapFifo.getNumReady(), a, b, c, d); auto take = [&] (int from, int n) { for (int i = from; i < from + n; ++i) { const auto& t = taps[(size_t) i]; if (t.beat && playing) continue; if (t.plain) { Note q; q.can = t.can; q.vel = t.vel; q.fromBeat = t.beat; add (clock + t.wait, q); } else strike (clock + t.wait, t.can, t.vel, true, false, false); } }; take (a, b); take (c, d); tapFifo.finishedRead (b + d); }

    const auto m = modSettings (true); auto ev = midi.cbegin(); std::array<float, 32> l {}, r {}; const float fall = (float) std::exp (-32.0 / (.12 * rate));
    for (int at = 0; at < total;)
    {
        const int n = jmin (32 - chunkPos, total - at); const double here = ppq + at * perSample;
        for (; ev != midi.cend() && (*ev).samplePosition < at + n; ++ev)
        {
            // C1 bis E1: die fuenf Kannen. Ab C2: die gewaehlte Kanne chromatisch, C3 ist ihr eigener Ton
            const auto msg = (*ev).getMessage(); if (! msg.isNoteOn()) continue; const int k = msg.getNoteNumber(); const float vel = msg.getFloatVelocity(); const int64 when = clock + jmax (0, (*ev).samplePosition - at);
            if (k >= 36 && k < 36 + kCans) strike (when, k - 36, vel, true, false, false); else if (k >= 48) strike (when, jmax (0, sel.load()), vel, true, false, false, (float) (k - 60));
        }
        if (chunkPos == 0) { envelope *= fall; engineMod.process (32.0 / rate, m, { playing, here, bpm }, envelope); for (int t = 0; t < numOwn; ++t) offsets[(size_t) t].store (current[(size_t) t] = engineMod.offset (t), std::memory_order_relaxed); }
        spill (n); if (playing) { schedule (here, perSample, n); }
        const int mode = hood.mode.load (std::memory_order_relaxed); const float hiss = hood.noise.load (std::memory_order_relaxed); auto& board = circuit[0]; board.begin (mode, hiss, n);
        for (int c = 0; c < kCans; ++c) { const float q = board.cents (c); engine.lean[(size_t) c] = std::abs (q) < 1.0e-4f ? 1.0f : std::exp2 (q / 1200); }   // jede Kanne leiert fuer sich, die Schlaege bleiben puenktlich
        cowa::Bus bus; bus.punch = now (TPunch); bus.room = now (TRoom); const float v = now (TLevel); bus.level = v < .01f ? 0 : v / .75f * (v / .75f);
        for (int done = 0; done < n;)
        {
            const int until = queued > 0 ? (int) jlimit ((int64) 0, (int64) (n - done), queue[0].at - clock) : n - done;
            if (until > 0) { float* aux[kCans][2] {}; if (split) for (int c = 0; c < kCans; ++c) for (int s = 0; s < 2; ++s) aux[c][s] = out[c][s] ? out[c][s] + at + done : nullptr; engine.run (l.data(), r.data(), until, bus, split ? aux : nullptr); audio.copyFrom (0, at + done, l.data(), until); if (audio.getNumChannels() > 1) audio.copyFrom (1, at + done, r.data(), until); else audio.addFrom (0, at + done, r.data(), until); done += until; clock += until; }
            while (queued > 0 && queue[0].at <= clock && done < n) { const auto q = queue[0].n; std::pop_heap (queue.begin(), queue.begin() + queued); --queued; fire (q); }
        }
        // Platine und Tiefschnitt, jeder Ausgang fuer sich
        { const bool two = audio.getNumChannels() > 1; float *a = audio.getWritePointer (0, at), *b = two ? audio.getWritePointer (1, at) : nullptr; if (! two) FloatVectorOperations::multiply (a, .5f, n); board.finish (a, b, n); lowCut[0].run (a, b, n, board.active());
          for (int c = 0; c < 2; ++c) { float* x = c == 0 || ! two ? a : b; if (c == 0 || two) FloatVectorOperations::multiply (x, cowa::kTrim, n); const auto r = FloatVectorOperations::findMinAndMax (x, n); const float now = jmax (-r.getStart(), r.getEnd()); auto& p = engine.peak[c]; float old = p.load(); while (now > old && ! p.compare_exchange_weak (old, now)) {} } }   // die Anzeige misst, was wirklich herauskommt
        if (split) for (int c = 0; c < kCans; ++c) if (out[c][0] != nullptr) { auto& q = circuit[(size_t) c + 1]; q.begin (mode, hiss, n); q.finish (out[c][0] + at, out[c][1] + at, n); lowCut[(size_t) c + 1].run (out[c][0] + at, out[c][1] + at, n, q.active()); for (int s = 0; s < 2; ++s) FloatVectorOperations::multiply (out[c][s] + at, cowa::kTrim, n); }
        chunkPos = (chunkPos + n) & 31; at += n;
    }
    expected = playing ? ppq + total * perSample : -1e9; midi.clear();
}

//==============================================================================
// Beat
void CowaProcessor::breed()
{
    mark (false); if (! calf) { mumAt = shownBeat.load(); mum = beat (mumAt); } Beat c; do c = mutate (mum, 3 + random.nextInt (3), [this] { return random.nextFloat(); }); while (c == mum); ++calf; edit (mumAt, [&] (Beat& q) { q = c; });
}
void CowaProcessor::wean (bool keep) { if (calf && ! keep) mark (false); if (calf && ! keep) edit (mumAt, [&] (Beat& q) { q = mum; }); calf = 0; }

void CowaProcessor::applyKit (const std::array<int, kCans>& names) { for (int c = 0; c < kCans; ++c) loadDrum (c, names[(size_t) c], c); }
//==============================================================================
// RANDOM: SEQ, SOUND, MELODY oder alles. LEVEL, die Lautstaerken der Drums, MUTE und MILK-SHAKE bleiben immer stehen
// SOUND: neue Klaenge aus der Stimmung. Jede Kanne behaelt ihre Note, auch auf der sauren Seite: TUNE gehoert zur Drum, die Milch gleicht es aus
void CowaProcessor::rollSound (int c)
{
    const float loud = side (c, Loud, 0); float was[2]; for (int s = 0; s < 2; ++s) was[s] = side (c, Milk, (float) s) * kReach + (side (c, Tune, (float) s) - .5f) * 24;
    if (scale() != kFree) for (float& x : was)   // steht der Ton genau auf der Kante zwischen zwei Stufen, ein Hauch zur Seite: sonst kippt er beim Umrechnen
    {
        auto at = [&] (float semi) { return semitones (semi / kReach, .5f, scale()); }; const float want = at (x); for (float by : { 0.0f, .01f, -.01f }) if (approximatelyEqual (at (x + by - .004f), want) && approximatelyEqual (at (x + by + .004f), want)) { x += by; break; }
    }
    const bool any = random.nextFloat() < wild * .45f; const int n = any ? drumOf (kPerc[random.nextInt (kPercs)]) : drumOf (kVibe[vibe].drum[c][random.nextInt (2)]); loadDrum (c, n, random.nextInt (4)); setParam (soundId (false, c, Loud), loud); if (random.nextFloat() < wild * .35f) setParam ("d" + String (c + 1) + "fill", (float) random.nextInt (kFills));
    const float by = .04f + .24f * wild; for (int s = 0; s < 2; ++s) { for (int k : { (int) Hard, (int) Bend, (int) Decay }) { const String id = soundId (s == 1, c, k); setParam (id, jlimit (0.0f, 1.0f, value (id) + in (-by, by))); } const float milk = jlimit (0.0f, 1.0f, (was[s] - (side (c, Tune, (float) s) - .5f) * 24) / kReach); setParam (soundId (s == 1, c, Milk), milk); setParam (soundId (s == 1, c, Tune), jlimit (0.0f, 1.0f, .5f + (was[s] - milk * kReach) / 24)); }
}
void CowaProcessor::rollMelody (int c) { const float far = .4f * (.55f + .6f * wild); for (int s = 0; s < 2; ++s) setParam (soundId (s == 1, c, Milk), jlimit (0.0f, 1.0f, .15f + .13f * (float) c + in (-far, far))); }
void CowaProcessor::randomise (int parts, int only)
{
    mark (false); marking = true; release(); calf = 0; auto rnd = [this] { return random.nextFloat(); }; auto maybe = [&] (float base, float often, float a, float b) { return jlimit (0.0f, 1.0f, base + (rnd() < wild * often ? in (a, b) : 0.0f)); }; const auto& v = kVibe[vibe]; const int here = shownBeat.load();
    if (parts & Sounds) { for (int c = 0; c < kCans; ++c) if (only < 0 || only == c) rollSound (c); if (only < 0) { setParam ("drips", maybe (v.drips, .4f, .1f, .5f)); setParam ("spaced", maybe (v.spaced, .3f, .1f, .4f)); setParam ("room", v.room); } }
    if (parts & Melody)
    {
        std::array<int, kCans> was; for (int c = 0; c < kCans; ++c) was[(size_t) c] = note (c); if (only < 0) setParam ("scale", (float) (rnd() < wild * .4f ? random.nextInt (kScales) : v.scale));
        for (int tries = 0; tries < 40; ++tries) { std::vector<int> seen; bool other = false; for (int c = 0; c < kCans; ++c) { if (only < 0 || only == c) rollMelody (c); const int n = note (c); other |= n != was[(size_t) c]; if (std::find (seen.begin(), seen.end(), n) == seen.end()) seen.push_back (n); } if (other && ((int) seen.size() > 3 || only >= 0)) break; }
    }
    if (parts & Seq)
    {
        const auto b = groove (beat (here), vibe, wild, only, rnd); { const SpinLock::ScopedLockType l (lock); bank[(size_t) here] = b; if (parts == All && only < 0) for (int k = 0; k < kPatterns; ++k) if (k != here) bank[(size_t) k] = mutate (b, 3 + 3 * k, rnd); } if (only < 0) setParam ("swing", jlimit (0.0f, 1.0f, v.swing + in (-.1f, .1f)));
    }
    if (parts == All && only < 0)
    {
        setParam ("drunk", maybe (0, .5f, .1f, .5f)); setParam ("stoned", maybe (0, .4f, .1f, .6f)); setParam ("punch", in (.2f, .5f));
        static const char* const a[] = { "SOUR", "HOLY", "WOBBLY", "STOLEN", "MIDNIGHT", "CURDLED", "LUKEWARM", "LUCKY", "RUSTY", "FOAMY", "SLEEPY", "ILLEGAL" }; static const char* const b[] = { "BUCKET", "CHURN", "YOGHURT", "PUDDLE", "MILKMAN", "MOUSTACHE", "TEASPOON", "FRIDGE", "BATHTUB", "CEREAL", "UDDER", "KETTLE" }; user.leave(); presetName = String (a[random.nextInt (12)]) + " " + b[random.nextInt (12)];
    }
    marking = false; touched(); taste();
}

int CowaProcessor::numBanks() const { return numElementsInArray (kPresetBanks); }
int CowaProcessor::bankSize (int b) const { return kPresetBanks[b].size; }
String CowaProcessor::bankName (int b) const { return kPresetBanks[b].name; }
String CowaProcessor::presetTitle (int i) const { return kPresets[i].name; }
void CowaProcessor::applyPreset (int i)
{
    release(); const auto& q = kPresets[i];   // MUTE und die Lautstaerken der Drums bleiben, wie sie sind
    sel.store (0); calf = 0; std::array<int, kCans> names {}; for (int c = 0; c < kCans; ++c) names[(size_t) c] = drumOf (q.drum[c]); applyKit (names); Rng rnd ((uint32_t) i * 77 + 5);
    for (int c = 0; c < kCans; ++c) { const float shift[5] = { 0, q.hard, q.bend, q.decay, q.froth }; for (int s = 0; s < 2; ++s) for (int k = 1; k < 5; ++k) if (! approximatelyEqual (shift[k], 0.0f)) { const String id = soundId (s == 1, c, k); setParam (id, jlimit (0.0f, 1.0f, value (id) + shift[k])); } setParam (soundId (false, c, Milk), q.milk[c]); setParam (soundId (true, c, Milk), jlimit (0.0f, 1.0f, q.milk[4 - c] * .7f + rnd() * .3f)); }
    vibe = bankOf (i); setParam ("sour", 0); setParam ("drips", q.drips); setParam ("swing", q.swing); setParam ("drunk", q.drunk); setParam ("stoned", q.stoned); setParam ("spaced", q.spaced); setParam ("room", q.room); setParam ("punch", q.punch); setParam ("scale", (float) q.scale); setParam ("key", (float) q.key); setParam ("beat", 0); setParam ("chain", 0); setParam ("spill", 0);
    Beat a; for (int c = 0; c < kCans; ++c) for (int s = 0; s < kSteps; ++s) a.c[c][s] = cellOf (q.row[c][s]); { const SpinLock::ScopedLockType l (lock); bank[0] = a; bank[1] = mutate (a, 4, rnd); bank[2] = mutate (a, 8, rnd); bank[3] = mutate (bank[1], 10, rnd); } if (! running.load()) shownBeat.store (0);
}

//==============================================================================
// Vor 1.5.0 gab es das Ziel PAN nicht, RATE und DEPTH der Modulatoren lagen eine Stelle weiter vorn
void CowaProcessor::convert (ValueTree& s)
{
    if (s.getChildWithProperty ("id", "pan1").isValid()) return; for (int m = 1; m < 9; ++m) if (auto q = s.getChildWithProperty ("id", "mod" + String (m) + "Target"); q.isValid()) if (const int t = roundToInt ((float) q["value"]); t >= TPan) q.setProperty ("value", (float) (t + 1), nullptr);
}
void CowaProcessor::saveExtra (ValueTree& s) const
{
    const SpinLock::ScopedLockType l (lock); for (int k = 0; k < kPatterns; ++k) { String t; for (auto& row : bank[(size_t) k].c) for (auto& x : row) t << String::charToString ((juce_wchar) charOf (x)); s.setProperty ("beat" + String::charToString ((juce_wchar) ('A' + k)), t, nullptr); }
    for (int c = 0; c < kCans; ++c) s.setProperty ("drum" + String (c + 1), kit[(size_t) c], nullptr); s.setProperty ("selected", sel.load(), nullptr); s.setProperty ("vibe", String (kVibe[vibe].name), nullptr); s.setProperty ("wild", wild, nullptr); hood.save (s);
}
void CowaProcessor::loadExtra (const ValueTree& s)
{
    release(); calf = 0; { const SpinLock::ScopedLockType l (lock); for (int k = 0; k < kPatterns; ++k) { const String t = s["beat" + String::charToString ((juce_wchar) ('A' + k))].toString(); if (t.length() == kCans * kSteps) for (int i = 0; i < kCans * kSteps; ++i) bank[(size_t) k].c[i / kSteps][i % kSteps] = cellOf ((char) t[i]); } }
    for (int c = 0; c < kCans; ++c) kit[(size_t) c] = s["drum" + String (c + 1)].toString().substring (0, 8); past.clear(); future.clear(); lastNudge = nullptr; hood.load (s); hoodWas = hood.mode.load(); noiseWas = hood.noise.load(); vibe = 0; for (int i = 0; i < kVibes; ++i) if (s["vibe"].toString() == kVibe[i].name) vibe = i; wild = jlimit (0.0f, 1.0f, (float) s.getProperty ("wild", .3f)); readShelf(); sel.store (jlimit (0, kCans - 1, (int) s.getProperty ("selected", 0))); setParam ("spill", 0); if (! running.load()) shownBeat.store (chainStart());
}

//==============================================================================
// DRAG WAV: ein zweites Exemplar spielt den Beat zweimal, genommen wird der zweite Durchgang. So klingt alles vom Ende vorn weiter
AudioBuffer<float> CowaProcessor::renderLoop (double sr, double tempo)
{
    struct Head : AudioPlayHead { double ppq = 0, bpm = 120; Optional<PositionInfo> getPosition() const override { PositionInfo q; q.setBpm (bpm); q.setPpqPosition (ppq); q.setIsPlaying (true); return q; } } head; head.bpm = tempo;
    MemoryBlock state; getStateInformation (state); CowaProcessor twin; twin.setStateInformation (state.getData(), (int) state.getSize()); twin.setPlayHead (&head); twin.prepareToPlay (sr, 512); const int bars = chainLength(), size = roundToInt (bars * 240 / tempo * sr); AudioBuffer<float> out (2, size), part (2, 512); MidiBuffer none;
    for (int pass = 0; pass < 2; ++pass) for (int at = 0; at < size; at += 512) { const int n = jmin (512, size - at); AudioBuffer<float> b (part.getArrayOfWritePointers(), 2, n); head.ppq = (pass * size + at) * tempo / 60 / sr; twin.processBlock (b, none); if (pass) for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, n); }
    twin.setPlayHead (nullptr); return out;
}
File CowaProcessor::loopFile (const String& ending) const { return File::getSpecialLocation (File::userMusicDirectory).getChildFile ("COPYCOW/COWA-BONGO").getNonexistentChildFile (File::createLegalFileName (presetName + " " + String (roundToInt (bpmNow.load())) + " BPM"), ending, false); }   // im Musikordner, damit Projekte die Datei auch morgen noch finden
MidiFile CowaProcessor::makeMidi() const
{
    MidiMessageSequence t; const double step = 240, swing = value ("swing") * .55, end = chainLength() * 16 * step; for (int b = 0; b < chainLength(); ++b) { const auto x = beat (chainStart() + b); for (int c = 0; c < kCans; ++c) if (! muted (c)) for (int s = 0; s < kSteps; ++s) if (const auto q = x.c[c][s]; q.v) for (int j = 0; j < q.n; ++j) { const double at = (b * 16 + s + (s % 2 ? swing : 0) + (double) j / q.n) * step; const float v = (q.v > 1 ? 1.0f : s % 2 ? .5f : .6f) * (q.n > 1 ? .6f + .4f * (float) (j + 1) / (float) q.n : 1.0f); t.addEvent (MidiMessage::noteOn (1, 36 + c, v).withTimeStamp (jmin (end - 12, std::round (at))));   /* ein Roll ganz am Ende rutscht mit SWING sonst hinter den letzten Takt */ t.addEvent (MidiMessage::noteOff (1, 36 + c).withTimeStamp (jmin (end, std::round (at + step / q.n * .4)))); } }
    t.updateMatchedPairs(); t.addEvent (MidiMessage::endOfTrack().withTimeStamp (end)); MidiFile f; f.setTicksPerQuarterNote (960); f.addTrack (t); return f;
}
File CowaProcessor::writeMidi() { const auto f = loopFile (".mid"); if (f.getParentDirectory().createDirectory().failed()) return {}; auto os = f.createOutputStream(); return os != nullptr && makeMidi().writeTo (*os) ? f : File(); }
File CowaProcessor::writeWav()
{
    const double sr = rateNow.load(), tempo = bpmNow.load(); const auto x = renderLoop (sr, tempo); const auto f = loopFile (".wav");
    if (f.getParentDirectory().createDirectory().failed()) return {}; auto os = f.createOutputStream(); if (os == nullptr) return {}; WavAudioFormat w; std::unique_ptr<AudioFormatWriter> wr (w.createWriterFor (os.get(), sr, 2, 24, {}, 0)); if (wr == nullptr) return {}; os.release(); return wr->writeFromAudioSampleBuffer (x, 0, x.getNumSamples()) ? f : File();
}
AudioProcessorEditor* CowaProcessor::createEditor() { return new CowaEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CowaProcessor(); }
