#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Names.h"

MooProcessor::MooProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "MOOSAIC", makeLayout())
{
    for (int i = 0; i < kNumParams; ++i) { raw[(size_t) i] = state.getRawParameterValue (defOf (i).id); params[(size_t) i] = state.getParameter (defOf (i).id); }
    for (int m = 0; m < kMods; ++m) for (int p = 0; p < kPerMod; ++p) { modRaw[(size_t) m][(size_t) p] = state.getRawParameterValue (modId (m, p)); modParams[(size_t) m][(size_t) p] = state.getParameter (modId (m, p)); }
    if (const auto x = juce::parseXML (settingsFile())) look = lookFrom (*x);        // a new instance starts with the last look chosen
}
bool MooProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto i = l.getMainInputChannelSet(), o = l.getMainOutputChannelSet(); const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo();
    return (i == s && o == s) || (i == m && (o == m || o == s));
}
void MooProcessor::prepareToPlay (double sr, int block)
{
    rate = sr; engine.prepare (sr, fixedSeed ? fixedSeed : (unsigned) juce::Random::getSystemRandom().nextInt()); setLatencySamples (engine.latency());
    const int n = juce::jmax (block, 1);
    dry.setSize (2, engine.latency() + 1); dry.clear(); dryPos = 0; wet.setSize (2, n); in.setSize (2, n); ticks.assign ((size_t) n, 0);
    mix.reset (sr, 0.02); gain.reset (sr, 0.02); bypass.reset (sr, 0.01); mix.setCurrentAndTargetValue (value (pMix)); gain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (value (pOutput))); bypass.setCurrentAndTargetValue (1);
    mod.prepare (kOwnTargets, tPitch); mixMod.assign ((size_t) n, 0); modPos = 0; follow = mixOffset = 0;
    freePpq = 0; lastTick = -1; fast = slow = hp = hpIn = 0; refractory = 0;
}
void MooProcessor::render (juce::AudioBuffer<float>& buf, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buf.getNumSamples(), nIn = getMainBusNumInputChannels(), nOut = getMainBusNumOutputChannels();
    if (total == 0 || nOut == 0) return;

    moo::Params p; const float fk = value (pFreak);
    p.freeze = value (pFreeze) > 0.5f; p.delay = value (pMode) > 0.5f; p.quality = (int) value (pQuality); p.scale = (int) value (pScale);
    p.density = value (pDensity); p.size = value (pSize); p.shape = value (pShape); p.time = value (pTime); p.pitch = value (pPitch);
    p.rSize = value (pRSize); p.rShape = value (pRShape); p.rTime = value (pRTime); p.rPitch = value (pRPitch); p.feedback = value (pFeedback); p.reverb = value (pReverb);
    p.flip = fk * value (pFlip); p.hop = fk * value (pHop); p.hiccup = fk * value (pHiccup); p.glide = fk * value (pGlide); p.wander = fk * value (pWander); p.moo = fk * value (pMoo);
    mix.setTargetValue (value (pMix)); gain.setTargetValue (juce::Decibels::decibelsToGain (value (pOutput))); bypass.setTargetValue (bypassed ? 0.0f : 1.0f);

    const int seed = (int) value (pSeed);
    double ppq = freePpq, bpm = 120; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition())
    {
        if (auto b = pos->getBpm()) if (*b > 1) bpm = *b;
        playing = pos->getIsPlaying(); if (auto q = pos->getPpqPosition()) { if (playing) ppq = *q; }
    }
    const double perSample = bpm / 60.0 / rate, len = kRateBeats[(int) value (pRate)];
    const float ratio = juce::jmap (value (pSense), 5.0f, 1.35f), floorLevel = juce::Decibels::decibelsToGain (juce::jmap (value (pSense), -24.0f, -54.0f));
    const float fr = std::exp (-1.0f / (float) (0.012 * rate)), sl = 1.0f - std::exp (-1.0f / (float) (0.08 * rate));

    for (int m = 0; m < kMods; ++m)
    {
        auto& s = modSettings.slot[m]; s.shape = (int) modValue (m, mShape); s.rate = modValue (m, mRate); s.depth = modValue (m, mDepth); s.target = (int) modValue (m, mTarget); s.sync = modValue (m, mSync) > 0.5f;
        for (int t = 0; t < kTargets; ++t) s.extra[t] = modValue (m, kModParts + t);
    }
    for (int m = 0; m < kMods; ++m) if (! modOn (m))        // switched off: no effect, and the one before it cannot wake it up
    {
        auto& s = modSettings.slot[m]; auto& before = modSettings.slot[(m + kMods - 1) % kMods]; s.depth = 0; for (auto& e : s.extra) e = 0; before.extra[tNextDepth] = 0; if (before.target == tNextDepth) before.depth = 0;
    }
    // Hits come from the grains or their trigger. A free-running delay starts none, so attacks in the input count there.
    const bool listen = seed == 2 || (seed == 0 && p.delay);
    const float followFall = std::exp (-1.0f / (float) (0.03 * rate)), glide = 1.0f - std::exp (-1.0f / (float) (0.0012 * rate));
    const moo::Params base = p; const float mooBase = value (pMoo), mixBase = value (pMix);

    float peak = 0; const int chunk = wet.getNumSamples();
    for (int start = 0; start < total; start += chunk)
    {
        const int n = juce::jmin (chunk, total - start);
        for (int c = 0; c < 2; ++c) { if (nIn > 0) in.copyFrom (c, 0, buf, juce::jmin (c, nIn - 1), start, n); else in.clear (c, 0, n); }
        const float *l = in.getReadPointer (0), *r = in.getReadPointer (1);
        for (int i = 0; i < n; ++i)
        {
            bool hit = false;
            if (seed == 1) { const auto t = (juce::int64) std::floor ((ppq + (start + i) * perSample) / len + 1e-6); hit = t != lastTick; lastTick = t; }
            else if (listen)
            {
                float x = 0.5f * (l[i] + r[i]); if (! std::isfinite (x)) x = 0;
                hp = 0.97f * (hp + x - hpIn); hpIn = x; const float a = std::abs (hp);
                fast = juce::jmax (a, fast * fr); if (refractory > 0) --refractory;
                if (refractory == 0 && fast > floorLevel && fast > slow * ratio) { hit = true; refractory = (int) (0.045 * rate); }
                slow += sl * (fast - slow);
            }
            ticks[(size_t) i] = hit;
        }
        // The modulation runs on a fixed grid of 32 samples, whatever the host's block size is.
        for (int i = 0; i < n;)
        {
            if (modPos == 0)
            {
                const milkshake::Transport t { playing, ppq + (start + i) * perSample, bpm };
                mod.process (32.0 / rate, modSettings, t, follow);
                p.density = mod.apply (tDensity, base.density); p.size = mod.apply (tSize, base.size); p.time = mod.apply (tTime, base.time); p.shape = mod.apply (tShape, base.shape);
                p.feedback = mod.apply (tFeedback, base.feedback); p.reverb = mod.apply (tReverb, base.reverb); p.pitch = base.pitch + mod.semitones();
                const float f = mod.apply (tFreak, fk), mo = mod.apply (tMoo, mooBase);
                p.flip = f * value (pFlip); p.hop = f * value (pHop); p.hiccup = f * value (pHiccup); p.glide = f * value (pGlide); p.wander = f * value (pWander); p.moo = f * mo;
                const float now[kOwnTargets] = { p.density, p.size, p.time, p.shape, juce::jlimit (0.0f, 1.0f, (p.pitch + 24) / 48), p.feedback, p.reverb, f, mo, mod.apply (tMix, mixBase) };
                for (int k = 0; k < kOwnTargets; ++k) modded[(size_t) k].store (now[k], std::memory_order_relaxed);
            }
            const int len = juce::jmin (n - i, 32 - modPos); const float to = mod.offset (tMix);
            engine.process (l + i, r + i, seed > 0 ? reinterpret_cast<const bool*> (ticks.data()) + i : nullptr, wet.getWritePointer (0) + i, wet.getWritePointer (1) + i, len, p);
            if (seed == 0 && ! p.delay) { if (engine.takeStarts() > 0) mod.hit(); }
            for (int j = i; j < i + len; ++j)
            {
                if ((seed > 0 || p.delay) && ticks[(size_t) j]) mod.hit();
                const float a = juce::jmax (std::abs (l[j]), std::abs (r[j])); follow = std::isfinite (a) ? juce::jmax (a, follow * followFall) : 0.0f;
                mixOffset = to == 0 && std::abs (mixOffset) < 1e-6f ? 0.0f : mixOffset + glide * (to - mixOffset); mixMod[(size_t) j] = mixOffset;
            }
            i += len; modPos = (modPos + len) % 32;
        }

        const int size = dry.getNumSamples(), lat = size - 1;
        for (int i = 0; i < n; ++i)
        {
            const float m = juce::jlimit (0.0f, 1.0f, mix.getNextValue() + mixMod[(size_t) i]), g = gain.getNextValue(), on = bypass.getNextValue(); float o[2];
            const int rd = (dryPos + size - lat) % size;
            for (int c = 0; c < 2; ++c)
            {
                dry.setSample (c, dryPos, in.getSample (c, i)); const float d = dry.getSample (c, rd);
                const float e = ((1 - m) * (1 + m) * d + m * (2 - m) * wet.getSample (c, i)) * g;
                o[c] = d + (e - d) * on;
            }
            dryPos = (dryPos + 1) % size; peak = juce::jmax (peak, std::abs (o[0]), std::abs (o[1]));
            if (nOut == 1) buf.setSample (0, start + i, 0.5f * (o[0] + o[1])); else { buf.setSample (0, start + i, o[0]); buf.setSample (1, start + i, o[1]); }
        }
    }
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, total);
    freePpq = ppq + total * perSample;
    if (peak > meter.load()) meter.store (peak);
}

// ---------------------------------------------------------------- state
MooProcessor::Values MooProcessor::current() const
{
    Values v; for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = value (i);
    for (int m = 0; m < kMods; ++m) for (int p = 0; p < kPerMod; ++p) v.mod[(size_t) m][(size_t) p] = modValue (m, p);
    return v;
}
void MooProcessor::apply (const Values& v)
{
    for (int i = 0; i < kNumParams; ++i) put (param (i), v[(size_t) i]);
    for (int m = 0; m < kMods; ++m) for (int p = 0; p < kPerMod; ++p) put (modParam (m, p), v.mod[(size_t) m][(size_t) p]);
    changed.sendChangeMessage();
}
// ---------------------------------------------------------------- MILK-SHAKE
void MooProcessor::resetMods (Values& v) { for (int m = 0; m < kMods; ++m) for (int p = 0; p < kPerMod; ++p) v.mod[(size_t) m][(size_t) p] = modDefault (m, p); }
void MooProcessor::writeMods (juce::XmlElement& x) const
{
    for (int m = 0; m < kMods; ++m) for (int p = 0; p < kPerMod; ++p)
    {
        const float v = modValue (m, p);
        if (p == mShape) x.setAttribute (modId (m, p), milkshake::kShapeNames[(int) v]); else if (p == mTarget) x.setAttribute (modId (m, p), kTargetName[(int) v]); else if (p < kModParts || p == mOn || v != 0) x.setAttribute (modId (m, p), juce::String (v, 6));
    }
}
void MooProcessor::readMods (const juce::StringPairArray& a, Values& v)
{
    resetMods (v);                                       // anything saved before MILK-SHAKE existed stays unmodulated
    for (int m = 0; m < kMods; ++m) for (int p = 0; p < kPerMod; ++p)
    {
        const auto s = a.getValue (modId (m, p), {}); if (s.isEmpty()) continue; auto& to = v.mod[(size_t) m][(size_t) p];
        if (p == mShape || p == mTarget) { const int i = (p == mShape ? modShapeNames() : modTargetNames()).indexOf (s); if (i >= 0) to = (float) i; }
        else to = juce::jlimit (p == mRate || p == mSync || p == mOn ? 0.0f : -1.0f, 1.0f, s.getFloatValue());
    }
}
void MooProcessor::assign (int m, int t, bool additional)
{
    const auto set = [&] (int part, float v) { put (modParam (m, part), v); };
    if (additional && hasEffect (m) && (int) modValue (m, mTarget) != t) { if (std::abs (modValue (m, kModParts + t)) < 0.004f) set (kModParts + t, 0.4f); }
    else { set (kModParts + t, 0); set (mTarget, (float) t); if (std::abs (modValue (m, mDepth)) < 0.004f) set (mDepth, 0.4f); }
    set (mOn, 1);
}
void MooProcessor::clearShake() { push(); auto v = current(); for (auto& m : v.mod) { m[mDepth] = 0; for (int t = 0; t < kTargets; ++t) m[(size_t) (kModParts + t)] = 0; } apply (v); }
void MooProcessor::shake()
{
    using namespace milkshake; push(); auto v = current(); auto u = [this] { return rnd.nextFloat(); };
    int pool[] = { tDensity, tSize, tTime, tShape, tPitch, tFeedback, tReverb, tFreak, tMoo, tMix, tNextRate }; for (int i = 10; i > 0; --i) std::swap (pool[i], pool[rnd.nextInt (i + 1)]);
    const int n = 2 + rnd.nextInt (4);
    for (int m = 0; m < kMods; ++m)
    {
        auto& s = v.mod[(size_t) m]; const int t = pool[m]; int shape = rnd.nextInt (kNumShapes); if (t == tPitch && ! isStepped (shape) && u() < 0.7f) shape = Random;
        float d = 0.2f + 0.55f * u(); if (t == tPitch && ! isStepped (shape)) d *= 0.08f; if (t == tMix || t == tFeedback) d *= 0.6f; if (u() < 0.35f) d = -d; if (m >= n) d = 0;
        const bool sync = u() < 0.75f; s[mShape] = (float) shape; s[mSync] = sync; s[mRate] = sync ? (float) (2 + rnd.nextInt (12)) / 15.0f : 0.25f + 0.45f * u(); s[mTarget] = (float) t; s[mDepth] = d; s[mOn] = 1;
        for (int k = 0; k < kTargets; ++k) s[(size_t) (kModParts + k)] = 0;
    }
    apply (v);
}
juce::File MooProcessor::settingsFile() { return presetFolder().getSiblingFile ("MOOSAIC Settings.xml"); }
int MooProcessor::lookFrom (const juce::XmlElement& x)
{
    if (! x.hasAttribute ("look")) return x.getBoolAttribute ("wood") ? Wood : Metal;            // 1.3 only knew metal and wood
    const int l = x.getIntAttribute ("look"); return l >= Metal && l <= kLooks ? l : Metal;
}
void MooProcessor::setLook (int l)
{
    if (l < Metal || l > kLooks) return;
    look = l; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    juce::XmlElement x ("SETTINGS"); x.setAttribute ("look", l); if (settingsFile().getParentDirectory().createDirectory()) x.writeTo (settingsFile());
}
void MooProcessor::push() { history.push_back ({ current(), presetName }); if (history.size() > 50) history.erase (history.begin()); }
void MooProcessor::undo() { if (history.empty()) return; const auto s = history.back(); history.pop_back(); presetName = s.name; apply (s.v); }

void MooProcessor::randomize()
{
    push(); auto v = current(); auto& r = rnd;
    auto u = [&] { return r.nextFloat(); }; auto range = [&] (float a, float b) { return a + (b - a) * r.nextFloat(); }; auto chance = [&] (float c) { return r.nextFloat() < c; };
    auto set = [&] (int i, float x) { if (! isLocked (i)) v[(size_t) i] = juce::jlimit (defOf (i).lo, defOf (i).hi, x); };
    const bool delay = v[pMode] > 0.5f, synced = v[pSeed] > 0.5f;
    if (style == Subtle)
    {
        for (int i : { pSize, pShape, pTime, pRSize, pRShape, pRTime, pRPitch, pFeedback, pReverb, pFlip, pHop, pHiccup, pGlide, pWander, pMoo })
        { const auto& d = defOf (i); const float now = v[(size_t) i]; if (std::abs (now) < 0.001f && d.group == gFreak && ! chance (0.2f)) continue; set (i, now + (d.hi - d.lo) * 0.12f * (u() + u() - 1)); }
        const float d = v[pDensity]; set (pDensity, d < 0.5f ? juce::jlimit (0.05f, delay && ! synced ? 0.28f : 0.34f, d + range (-0.08f, 0.08f)) : juce::jlimit (0.72f, 1.0f, d + range (-0.08f, 0.08f)));
        // stay clear of the corners where nothing is left to hear
        if (! isLocked (pSize)) v[pSize] = delay ? juce::jlimit (0.2f, 0.8f, v[pSize]) : juce::jmin (v[pSize], 0.93f);
        if (! isLocked (pTime) && delay) v[pTime] = juce::jmin (v[pTime], 0.2f);
        if (! isLocked (pFeedback)) v[pFeedback] = juce::jmin (v[pFeedback], 0.85f);
    }
    else
    {
        const bool wild = style == Freaky;
        if (delay) { set (pDensity, synced ? u() : chance (0.5f) ? range (0.0f, 0.28f) : range (0.72f, 1.0f)); set (pSize, chance (0.5f) ? 0.5f : range (0.2f, 0.8f)); set (pShape, chance (0.6f) ? 0.0f : u()); }
        else
        {
            set (pDensity, synced ? range (0.72f, 1.0f) : chance (0.3f) ? range (0.08f, 0.34f) : range (wild ? 0.66f : 0.72f, 0.98f));
            set (pSize, chance (wild ? 0.25f : 0.12f) ? range (0.02f, 0.28f) : range (wild ? 0.42f : 0.55f, 0.92f)); set (pShape, range (0.1f, 0.9f));
        }
        set (pTime, delay ? u() * 0.2f : u() * u() * (wild ? 1.0f : 0.7f));
        static const float good[] = { 0, 0, 0, 0, 12, -12, 7, -5, 12, 24, -24, 19 }; set (pPitch, good[r.nextInt (wild ? 12 : 9)]);
        const bool scaled = chance (0.6f); set (pScale, scaled ? (float) (2 + r.nextInt (5)) : 0.0f);
        auto spread = [&] (float amount) { return chance (0.35f) ? 0.0f : range (-amount, amount); };
        set (pRSize, spread (wild ? 0.9f : 0.5f)); set (pRShape, spread (wild ? 0.8f : 0.4f)); set (pRTime, chance (0.15f) ? 0.0f : range (-0.4f, wild ? 1.0f : 0.6f));
        set (pRPitch, chance (wild ? 0.35f : 0.6f) ? 0.0f : (v[pScale] > 0 ? range (0.15f, wild ? 0.9f : 0.5f) : range (0.01f, wild ? 0.6f : 0.06f)));
        for (int i : { pFlip, pHop, pHiccup, pGlide, pWander, pMoo }) set (i, chance (wild ? 0.7f : 0.3f) ? (wild ? range (0.2f, 1.0f) : range (0.08f, 0.45f)) : 0.0f);
        set (pFeedback, range (0.0f, wild ? 0.75f : 0.6f)); set (pReverb, chance (0.2f) ? 0.0f : u() * (wild ? 0.9f : 0.7f)); set (pQuality, chance (0.4f) ? 0.0f : (float) r.nextInt (4));
        if (wild && v[pFreak] < 0.3f) v[pFreak] = 1.0f;
    }
    juce::String n; do n = rollName (r); while (usedNames.contains (n));                       // no repeats for a good while
    usedNames.add (n); if (usedNames.size() > 200) usedNames.remove (0);
    presetName = n;
    apply (v);
}

juce::File MooProcessor::presetFolder()
{
    const auto over = juce::SystemStats::getEnvironmentVariable ("MOOSAIC_PRESETS", {}); if (over.isNotEmpty()) return juce::File (over);
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets/COPYCOW/MOOSAIC");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("COPYCOW/MOOSAIC");
   #endif
}
std::vector<PresetInfo> MooProcessor::presets() const
{
    std::vector<PresetInfo> l; int i = 0; for (auto& f : factoryPresets()) l.push_back ({ f.name, i++, {}, f.category });
    auto files = presetFolder().findChildFiles (juce::File::findFiles, false, "*.moosaic"); files.sort(); for (auto& f : files) l.push_back ({ f.getFileNameWithoutExtension(), -1, f, {} });
    return l;
}
void MooProcessor::loadPreset (const PresetInfo& info)
{
    Values v = current(); juce::StringPairArray pairs;
    if (info.factory >= 0) { for (auto& t : juce::StringArray::fromTokens (factoryPresets()[(size_t) info.factory].values, " ", "")) if (t.isNotEmpty()) pairs.set (t.upToFirstOccurrenceOf ("=", false, false), t.fromFirstOccurrenceOf ("=", false, false).replaceCharacter ('_', ' ')); }
    else { const auto x = juce::parseXML (info.file); if (x == nullptr || ! x->hasTagName ("MOOSAIC_PRESET")) return; for (int i = 0; i < x->getNumAttributes(); ++i) pairs.set (x->getAttributeName (i), x->getAttributeValue (i)); }
    push();
    for (int i = 0; i < kNumParams; ++i) if (i != pOutput) { const auto& d = defOf (i); const auto s = pairs.getValue (d.id, {}); v[(size_t) i] = s.isEmpty() ? d.def : juce::jlimit (d.lo, d.hi, s.getFloatValue()); }
    readMods (pairs, v);
    presetName = info.name; apply (v);
}
bool MooProcessor::savePreset (const juce::String& name)
{
    const auto n = juce::File::createLegalFileName (name.trim()); if (n.isEmpty() || ! presetFolder().createDirectory()) return false;
    juce::XmlElement x ("MOOSAIC_PRESET"); for (int i = 0; i < kNumParams; ++i) if (i != pOutput) x.setAttribute (defOf (i).id, juce::String (value (i), 5));
    writeMods (x);
    if (! x.writeTo (presetFolder().getChildFile (n + ".moosaic"))) return false;
    presetName = n; changed.sendChangeMessage(); return true;
}
void MooProcessor::getStateInformation (juce::MemoryBlock& m)
{
    juce::XmlElement x ("MOOSAIC_STATE"); x.setAttribute ("preset", presetName); x.setAttribute ("ui", uiScale); x.setAttribute ("style", style);
    juce::String a, b; for (bool q : locked) a << (q ? '1' : '0'); for (bool q : groupLocked) b << (q ? '1' : '0'); x.setAttribute ("locks", a); x.setAttribute ("groups", b);
    auto* p = x.createNewChildElement ("P"); for (int i = 0; i < kNumParams; ++i) p->setAttribute (defOf (i).id, juce::String (value (i), 6));
    writeMods (*x.createNewChildElement ("MILKSHAKE")); x.setAttribute ("look", look); x.setAttribute ("drawer", drawerOpen); x.setAttribute ("closedUi", closedScale);
    copyXmlToBinary (x, m);
}
void MooProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName ("MOOSAIC_STATE")) return;
    presetName = x->getStringAttribute ("preset", presetName); uiScale = juce::jlimit (0.5f, 2.0f, (float) x->getDoubleAttribute ("ui", 1)); style = juce::jlimit (0, 2, x->getIntAttribute ("style", Full));
    const auto a = x->getStringAttribute ("locks"), b = x->getStringAttribute ("groups"); for (int i = 0; i < kNumParams; ++i) locked[(size_t) i] = a[i] == '1'; for (int i = 0; i < kNumGroups; ++i) groupLocked[(size_t) i] = b[i] == '1';
    if (auto* p = x->getChildByName ("P")) for (int i = 0; i < kNumParams; ++i) if (p->hasAttribute (defOf (i).id)) param (i).setValueNotifyingHost (param (i).convertTo0to1 ((float) p->getDoubleAttribute (defOf (i).id)));
    juce::StringPairArray mods; if (auto* p = x->getChildByName ("MILKSHAKE")) for (int i = 0; i < p->getNumAttributes(); ++i) mods.set (p->getAttributeName (i), p->getAttributeValue (i));
    Values v; readMods (mods, v); for (int m = 0; m < kMods; ++m) for (int p = 0; p < kPerMod; ++p) modParam (m, p).setValueNotifyingHost (modParam (m, p).convertTo0to1 (v.mod[(size_t) m][(size_t) p]));
    look = lookFrom (*x); drawerOpen = x->getBoolAttribute ("drawer", false); closedScale = (float) x->getDoubleAttribute ("closedUi", 0);
    changed.sendChangeMessage();
}
juce::AudioProcessorEditor* MooProcessor::createEditor() { return new MooEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MooProcessor(); }
