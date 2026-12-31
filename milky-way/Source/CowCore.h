// Grundgeruest: Parameter, MILK-SHAKE, Presets, Speichern. Stammt aus TRI-MOO, hier fuer einen Synth ohne Eingang.
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "milkshake.h"

class CowProcessor : public juce::AudioProcessor
{
public:
    using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

    // own: eigene Ziele der Modulation, MOD1 RATE bis MOD8 DEPTH kommen von selbst dazu
    CowProcessor (Layout layout, const juce::String& tag, const juce::StringArray& own, int pitchTarget)
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, tag, std::move (layout)), targets (withMods (own)), numOwn (own.size()), pitch (pitchTarget)
    {
        auto raw = [this] (const juce::String& id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; };
        for (int s = 0; s < 8; ++s)
        {
            const juce::String id = "mod" + juce::String (s + 1); auto& m = mods[(size_t) s];
            m.shape = raw (id + "Shape"); m.rate = raw (id + "Rate"); m.depth = raw (id + "Depth"); m.target = raw (id + "Target"); m.sync = raw (id + "Sync"); m.on = raw (id + "On"); m.range = raw (id + "Range");
            for (int t = 0; t < targets.size(); ++t) m.extra[(size_t) t] = raw (cellId (s, t));
        }
        engineMod.prepare (numOwn, pitch);
    }

    //==============================================================================
    static juce::StringArray withMods (juce::StringArray a) { for (auto* w : { " RATE", " DEPTH" }) for (int s = 1; s < 9; ++s) a.add ("MOD" + juce::String (s) + w); return a; }
    static juce::AudioParameterFloatAttributes percent()
    {
        return juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); })
            .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
    }
    static void knob (Layout& l, const juce::String& id, const juce::String& name, float def) { l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0, 1), def, percent())); }
    static void flag (Layout& l, const juce::String& id, const juce::String& name, bool def) { l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); }
    static void choice (Layout& l, const juce::String& id, const juce::String& name, const juce::StringArray& c, int def) { l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, c, def)); }
    static juce::String cellIdFor (int slot, const juce::String& target) { return "mod" + juce::String (slot + 1) + "To" + target.removeCharacters (" "); }
    static void addMods (Layout& l, const juce::StringArray& own, const std::array<int, 8>& firstTarget)
    {
        juce::StringArray shapes; for (auto* n : milkshake::kShapeNames) shapes.add (n);
        const auto all = withMods (own); const int shape[] = { 0, 6, 8, 5, 6, 0, 8, 9 };
        for (int s = 0; s < 8; ++s)
        {
            const juce::String id = "mod" + juce::String (s + 1), name = "Mod " + juce::String (s + 1) + " ";
            choice (l, id + "Shape", name + "Shape", shapes, shape[s]); knob (l, id + "Rate", name + "Rate", 17.0f / 29.0f);
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id + "Depth", 1 }, name + "Depth", juce::NormalisableRange<float> (-1, 1), 0.0f, percent()));
            choice (l, id + "Target", name + "Target", all, firstTarget[(size_t) s]); flag (l, id + "Sync", name + "Sync", true); flag (l, id + "On", name + "On", true); choice (l, id + "Range", name + "Range", { "100%", "200%", "300%", "400%" }, 0);
            for (auto& t : all) l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { cellIdFor (s, t), 1 }, name + "to " + t, juce::NormalisableRange<float> (-1, 1), 0.0f, percent()));
        }
    }

    //==============================================================================
    // Vom Effekt zu liefern
    virtual int numBanks() const = 0;
    virtual juce::String bankName (int) const = 0;
    virtual juce::String presetTitle (int) const = 0;
    virtual void applyPreset (int) = 0;
    virtual void randomise() = 0;
    virtual juce::String shownName (int target) const { return targets[target]; }   // was auf dem Geraet steht. Die Kennungen bleiben
    virtual void saveExtra (juce::ValueTree&) const {}
    virtual void loadExtra (const juce::ValueTree&) {}
    virtual bool calmTarget (int) const { return false; }                     // diese Ziele bewegt RANDOM in der Schublade nur sanft
    virtual bool skipTarget (int) const { return false; }                     // diese gar nicht
    virtual int numPresets() const = 0;
    virtual int bankOf (int preset) const = 0;
    bool isPreset (int i) const { return i == presetIndex && presetName == presetTitle (i); }
    int bankStart (int bank) const { int i = 0; while (i < numPresets() && bankOf (i) < bank) ++i; return i; }
    int bankSize (int bank) const { return bankStart (bank + 1) - bankStart (bank); }
    // Wo steht ein Preset jetzt? Gibt es den Namen nicht (mehr), vorn anfangen
    int findPreset (const juce::String& name) const { for (int i = 0; i < numPresets(); ++i) if (presetTitle (i) == name) return i; return 0; }

    //==============================================================================
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono(); }

    //==============================================================================
    void setParam (const juce::String& id, float value)
    {
        if (auto* p = apvts.getParameter (id)) { const float v = p->convertTo0to1 (value); if (! juce::approximatelyEqual (p->getValue(), v)) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); } }
        else jassertfalse;
    }
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    juce::String cellId (int slot, int target) const { return cellIdFor (slot, targets[target]); }
    bool modOn (int s) const { return mods[(size_t) s].on->load() > 0.5f; }
    float liveOffset (int t) const { return offsets[(size_t) t].load (std::memory_order_relaxed); }
    milkshake::Settings modSettings (bool forAudio = false) const
    {
        milkshake::Settings m; const int nT = targets.size();
        for (size_t s = 0; s < 8; ++s)
        {
            auto& p = mods[s]; auto& q = m.slot[s]; q.shape = juce::jlimit (0, milkshake::kNumShapes - 1, juce::roundToInt (p.shape->load())); q.rate = p.rate->load(); q.depth = p.depth->load(); q.sync = p.sync->load() > 0.5f; q.range = 1 + juce::jlimit (0, 3, juce::roundToInt (p.range->load()));
            q.target = juce::jlimit (0, nT - 1, juce::roundToInt (p.target->load())); for (int t = 0; t < nT; ++t) q.extra[t] = p.extra[(size_t) t]->load();
            if (forAudio && p.on->load() < 0.5f) { q.depth = 0; for (auto& e : q.extra) e = 0; }
        }
        return m;
    }
    void clearMod (int s) { const juce::String id = "mod" + juce::String (s + 1); setParam (id + "Depth", 0); setParam (id + "Range", 0); for (int t = 0; t < targets.size(); ++t) setParam (cellId (s, t), 0); }
    void clearMods() { for (int s = 0; s < 8; ++s) clearMod (s); modsChanged (false); }
    virtual void modsChanged (bool /*rolled*/) {}   // nach RANDOM (true) und CLEAR (false) in der Schublade
    // meist gerade und Triolen, jeder vierte Wurf etwas Krummes
    double syncBeats() { static const double plain[] = { 32, 16, 8, 4, 3, 2, 1.5, 4.0 / 3, 1, 0.75, 2.0 / 3, 0.5, 1.0 / 3, 0.25 }, odd[] = { 12, 6, 5, 3.5, 2.5, 1.75, 1.25, 0.875, 0.375 }; return random.nextInt (4) == 0 ? odd[random.nextInt (9)] : plain[random.nextInt (14)]; }
    void randomiseMods()
    {
        clearMods(); std::vector<int> pool; for (int t = 0; t < numOwn; ++t) if (! skipTarget (t)) pool.push_back (t);
        for (int i = (int) pool.size() - 1; i > 0; --i) std::swap (pool[(size_t) i], pool[(size_t) random.nextInt (i + 1)]);
        const int active = juce::jmin ((int) pool.size(), 2 + random.nextInt (4));
        for (int s = 0; s < 8; ++s)
        {
            const juce::String id = "mod" + juce::String (s + 1); const int t = pool[(size_t) s % pool.size()]; float d = 0.2f + 0.55f * random.nextFloat();
            if (calmTarget (t)) d *= 0.6f; if (random.nextFloat() < 0.35f) d = -d; if (s >= active) d = 0; const bool sync = random.nextFloat() < 0.75f;
            setParam (id + "Shape", (float) random.nextInt (milkshake::kNumShapes)); setParam (id + "Sync", sync ? 1.0f : 0.0f);
            setParam (id + "Rate", sync ? milkshake::rateForBeats (syncBeats()) : 0.2f + 0.45f * random.nextFloat()); setParam (id + "Target", (float) t); setParam (id + "Depth", d); setParam (id + "On", 1);
        }
        modsChanged (true); dirty = true;
    }
    void loadPreset (int i)
    {
        presetIndex = (i % numPresets() + numPresets()) % numPresets(); applyPreset (presetIndex); clearMods(); for (int s = 1; s < 9; ++s) setParam ("mod" + juce::String (s) + "On", 1);
        presetName = presetTitle (presetIndex); dirty = false;
    }

    // Bis 1.2 hatte MILK-SHAKE 16 statt 30 Notenwerte und nur NEXT RATE und NEXT DEPTH statt aller acht. Alte Projekte klingen so weiter
    void convert (juce::ValueTree& s)
    {
        const int was = s.getProperty ("shake", 1); if (was >= 4) return;
        auto get = [&s] (const juce::String& id, float def) { auto c = s.getChildWithProperty ("id", id); return c.isValid() ? (float) c.getProperty ("value") : def; };
        auto put = [&s] (const juce::String& id, float v) { auto c = s.getChildWithProperty ("id", id); if (! c.isValid()) { c = juce::ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
        if (was >= 2) { const int more = was == 2 ? 4 : 1; for (int m = 0; m < 8; ++m) { const juce::String id = "mod" + juce::String (m + 1) + "Target"; const int t = juce::roundToInt (get (id, 0)); if (t >= numOwn - more) put (id, (float) (t + more)); } return; }   // 1.3 kannte DRUNK, STONED und SPACED OUT noch nicht, 1.5 kein GLIDE
        for (int m = 0; m < 8; ++m)
        {
            const juce::String id = "mod" + juce::String (m + 1); put (id + "Range", 0); const int next = (m + 1) % 8, t = juce::roundToInt (get (id + "Target", 0));
            if (get (id + "Sync", 1) > 0.5f) put (id + "Rate", milkshake::rateFromV1 (get (id + "Rate", 8.0f / 15.0f))); if (t >= numOwn - 4) put (id + "Target", (float) (numOwn + next + (t > numOwn - 4 ? 8 : 0)));
            for (int d = 0; d < 2; ++d) if (auto c = s.getChildWithProperty ("id", id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE")); c.isValid()) { put (cellId (m, numOwn + 8 * d + next), (float) c.getProperty ("value")); s.removeChild (c, nullptr); }
        }
    }

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& data) override
    {
        auto s = apvts.copyState(); s.setProperty ("preset", presetIndex, nullptr); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr);
        s.setProperty ("look", look, nullptr); s.setProperty ("modOpen", modOpen, nullptr); s.setProperty ("cows", cows != 0, nullptr); s.setProperty ("shake", 4, nullptr); s.setProperty ("size", sizePercent, nullptr); saveExtra (s);
        if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
    }
    void setStateInformation (const void* data, int size) override
    {
        auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
        auto s = juce::ValueTree::fromXml (*xml); const bool older = ! s.getChildWithProperty ("id", "auto").isValid(); convert (s); apvts.replaceState (s); if (older) { setParam ("auto", 0); setParam ("master", 0.75f); }   // Projekte von vor 1.2 bleiben so laut, wie sie waren
        presetName = s.getProperty ("presetName", "COW").toString(); presetIndex = findPreset (presetName); dirty = s.getProperty ("dirty", false);
        look = juce::jlimit (0, 3, (int) s.getProperty ("look", 1)); modOpen = s.getProperty ("modOpen", false); cows = s.getProperty ("cows", true) ? 1 : 0; sizePercent = juce::jlimit (50, 150, (int) s.getProperty ("size", 90)); loadExtra (s);
    }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "COW"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts;
    const juce::StringArray targets; const int numOwn; const int pitch;   // Ziel in Halbtoenen
    milkshake::Engine engineMod;
    int presetIndex = 0, look = 0, sizePercent = 90, cows = -1; juce::String presetName; bool dirty = false, modOpen = false;
    juce::Random random;
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }

protected:
    struct ModParams { std::atomic<float>*shape, *rate, *depth, *target, *sync, *on, *range; std::array<std::atomic<float>*, milkshake::kMaxTargets> extra; };
    std::array<ModParams, 8> mods {};
    std::array<std::atomic<float>, milkshake::kMaxTargets> offsets {}; std::array<float, milkshake::kMaxTargets> current {};
    double rate = 44100; float envelope = 0; int chunkPos = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CowProcessor)
};
