// Gemeinsames Grundgeruest von FAT-COW und MAD-COW: Parameter, MILK-SHAKE, Presets, Speichern.
// Die Datei liegt in beiden Ordnern gleich, damit jeder Effekt fuer sich baut.
#pragma once
#include <array>
#include <algorithm>
#include <atomic>
#include <vector>
#include <juce_audio_utils/juce_audio_utils.h>
#include "history.h"
#include "hoodsound.h"
#include "milkshake.h"

class CowProcessor : public juce::AudioProcessor
{
public:
    using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

    // own: eigene Ziele der Modulation, MOD1 bis MOD8 RATE und DEPTH kommen von selbst dazu
    CowProcessor (Layout layout, const juce::String& tag, const juce::StringArray& own)
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, tag, std::move (layout)), targets (withMods (own)), numOwn (own.size())
    {
        auto raw = [this] (const juce::String& id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; };
        for (int s = 0; s < 8; ++s)
        {
            const juce::String id = "mod" + juce::String (s + 1); auto& m = mods[(size_t) s];
            m.shape = raw (id + "Shape"); m.rate = raw (id + "Rate"); m.depth = raw (id + "Depth"); m.target = raw (id + "Target"); m.sync = raw (id + "Sync"); m.on = raw (id + "On"); m.range = raw (id + "Range");
            for (int t = 0; t < targets.size(); ++t) m.extra[(size_t) t] = raw (cellId (s, t));
        }
        engineMod.prepare (numOwn, -1); power = raw ("on");
    }
    // Rueckgaengig: im Konstruktor des Effekts ganz am Ende aufrufen
    void startHistory()
    {
        history.attach (*this, {}, [this] { return juce::var (juce::Array<juce::var> { presetName, presetIndex, dirty, hood.mode.load(), hood.noise.load(), extraState() }); },
                        [this] (const juce::var& v) { if (auto* a = v.getArray(); a != nullptr && a->size() == 6) { presetName = (*a)[0].toString(); presetIndex = (*a)[1]; dirty = (*a)[2]; hood.mode = (int) (*a)[3]; hood.noise = (float) (*a)[4]; setExtraState ((*a)[5]); } });
    }
    virtual int extraState() const { return 0; }                              // was ausser Parametern noch zurueckgenommen wird
    virtual void setExtraState (int) {}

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
            choice (l, id + "Shape", name + "Shape", shapes, shape[s]); knob (l, id + "Rate", name + "Rate", milkshake::rateForBeats (1));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id + "Depth", 1 }, name + "Depth", juce::NormalisableRange<float> (-1, 1), 0.0f, percent()));
            choice (l, id + "Target", name + "Target", all, firstTarget[(size_t) s]); flag (l, id + "Sync", name + "Sync", true); flag (l, id + "On", name + "On", true);
            for (auto& t : own) l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { cellIdFor (s, t), 1 }, name + "to " + t, juce::NormalisableRange<float> (-1, 1), 0.0f, percent()));
        }
        for (int s = 0; s < 8; ++s)   // seit 1.6 neu, deshalb ganz hinten
        {
            const juce::String id = "mod" + juce::String (s + 1), name = "Mod " + juce::String (s + 1) + " "; l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id + "Range", 2 }, name + "Range", juce::StringArray { "100 %", "200 %", "300 %", "400 %" }, 0));
            for (int t = own.size(); t < all.size(); ++t) l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { cellIdFor (s, all[t]), 2 }, name + "to " + all[t], juce::NormalisableRange<float> (-1, 1), 0.0f, percent()));
        }
    }

    //==============================================================================
    // Vom Effekt zu liefern
    virtual void prepareEngine (double sampleRate) = 0;                       // setzt auch die Latenz
    virtual void render (float* left, float* right, int n, const float* offsets) = 0;   // hoechstens 32 Samples
    virtual int numBanks() const = 0;
    virtual juce::String bankName (int) const = 0;
    virtual juce::String presetTitle (int) const = 0;
    virtual void applyPreset (int) = 0;
    virtual void randomise() = 0;
    virtual void saveExtra (juce::ValueTree&) const {}
    virtual void loadExtra (const juce::ValueTree&) {}
    virtual bool calmTarget (int) const { return false; }                     // diese Ziele bewegt RANDOM in der Schublade nur sanft
    virtual bool skipTarget (int) const { return false; }                     // diese gar nicht
    // Die Presets haben alte Nummern (Bank x 60 + Stimmung x 6 + Rezept). keep() nennt die, die in der Liste stehen, aufsteigend
    static constexpr int perBank = 60, bankCount = 7;
    virtual const std::vector<int>& keep() const = 0;
    int numPresets() const { return (int) keep().size(); }
    int bankOf (int i) const { return keep()[(size_t) i] / perBank; }
    int bankStart (int bank) const { auto& k = keep(); return (int) (std::lower_bound (k.begin(), k.end(), bank * perBank) - k.begin()); }
    int bankSize (int bank) const { return bankStart (bank + 1) - bankStart (bank); }

    //==============================================================================
    void prepareToPlay (double sr, int) override { rate = sr; engineMod.prepare (numOwn, -1); chunkPos = 0; envelope = fast = slow = 0; sinceHit = 1.0e6; ppqFree = 0; prepareEngine (sr); hoodSound.prepare (sr); lowCut.prepare (sr); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o;
    }
    void processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals; midi.clear();
        const int total = audio.getNumSamples(); if (total == 0 || audio.getNumChannels() == 0) return;
        double bpm = 120, ppq = 0; bool playing = false;
        if (auto* ph = getPlayHead()) if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) bpm = juce::jlimit (10.0, 999.0, *b);
            if (auto q = p->getPpqPosition()) { ppq = *q; playing = p->getIsPlaying(); }
        }
        const auto m = modSettings (true); const double perSample = bpm / 60.0 / rate;
        float* left = audio.getWritePointer (0); const bool stereo = audio.getNumChannels() > 1; float* right = stereo ? audio.getWritePointer (1) : nullptr;
        const float relE = (float) std::exp (-1.0 / (0.08 * rate)), relF = (float) std::exp (-1.0 / (0.012 * rate)), attS = 1.0f - (float) std::exp (-1.0 / (0.03 * rate));
        for (int at = 0; at < total;)
        {
            const int n = juce::jmin (32 - chunkPos, total - at);
            for (int i = at; i < at + n; ++i)
            {
                float& l = left[i]; if (! std::isfinite (l)) l = 0; if (stereo && ! std::isfinite (right[i])) right[i] = 0;
                const float a = juce::jmax (std::abs (l), stereo ? std::abs (right[i]) : 0.0f);
                envelope = juce::jmax (a, envelope * relE); fast = juce::jmax (a, fast * relF); slow += (fast - slow) * attS; sinceHit += 1;
                if (fast > 0.02f && fast > slow * 1.9f && sinceHit > 0.07 * rate) { engineMod.hit(); sinceHit = 0; }   // Hit = Anschlag im Eingang
            }
            if (chunkPos == 0)
            {
                engineMod.process (32.0 / rate, m, { playing, ppq + at * perSample, bpm }, juce::jmin (1.0f, envelope));
                for (int t = 0; t < numOwn; ++t) offsets[(size_t) t].store (current[(size_t) t] = engineMod.offset (t), std::memory_order_relaxed);
            }
            if (stereo) render (left + at, right + at, n, current.data());
            else { std::array<float, 32> copy; std::copy (left + at, left + at + n, copy.begin()); render (left + at, copy.data(), n, current.data()); }
            {   // Platine unter der Plakette, ganz am Ende. CLEAN mit NOISE 0 laesst alles, wie es ist
                const bool on = power->load() > 0.5f; float* r = stereo ? right + at : nullptr; hoodSound.begin (on ? hood.mode.load() : 0, on ? hood.noise.load() : 0.0f, n);
                hoodSound.wobble (left + at, r, n); hoodSound.finish (left + at, r, n); lowCut.run (left + at, r, n, hoodSound.active());
            }
            chunkPos = (chunkPos + n) & 31; at += n;
        }
        for (int c = 2; c < audio.getNumChannels(); ++c) audio.clear (c, 0, total);
        for (int c = 0; c < 2; ++c) { auto& p = outPeak[(size_t) c]; p.store (juce::jmax (p.load (std::memory_order_relaxed), audio.getMagnitude (stereo ? c : 0, 0, total)), std::memory_order_relaxed); }   // fuer die Anzeige
    }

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
            auto& p = mods[s]; auto& q = m.slot[s]; q.shape = juce::jlimit (0, milkshake::kNumShapes - 1, juce::roundToInt (p.shape->load())); q.rate = p.rate->load(); q.depth = p.depth->load(); q.sync = p.sync->load() > 0.5f; q.range = 1 + juce::roundToInt (p.range->load());
            q.target = juce::jlimit (0, nT - 1, juce::roundToInt (p.target->load())); for (int t = 0; t < nT; ++t) q.extra[t] = p.extra[(size_t) t]->load();
            if (forAudio && p.on->load() < 0.5f) { q.depth = 0; for (auto& e : q.extra) e = 0; }
        }
        return m;
    }
    void clearMod (int s) { const juce::String id = "mod" + juce::String (s + 1); setParam (id + "Depth", 0); setParam (id + "Range", 0); for (int t = 0; t < targets.size(); ++t) setParam (cellId (s, t), 0); }
    void clearMods() { for (int s = 0; s < 8; ++s) clearMod (s); }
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
        dirty = true;
    }
    void loadPreset (int i)
    {
        presetIndex = (i % numPresets() + numPresets()) % numPresets(); applyPreset (presetIndex); clearMods(); for (int s = 1; s < 9; ++s) setParam ("mod" + juce::String (s) + "On", 1);
        presetName = presetTitle (presetIndex); dirty = false;
    }

    // Projekte bis 1.5: MILK-SHAKE hatte 16 Notenwerte statt 30 und nur NEXT RATE und NEXT DEPTH statt aller acht
    virtual int oldTargets() const = 0;                                       // Zahl der eigenen Ziele damals
    void convertMods (juce::ValueTree& s) const
    {
        if ((int) s.getProperty ("shake", 1) >= 2) return; const int old = oldTargets();
        auto at = [&s] (const juce::String& id) { return s.getChildWithProperty ("id", id); }; auto put = [&] (const juce::String& id, float v) { auto c = at (id); if (! c.isValid()) { c = juce::ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); s.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
        for (int k = 0; k < 8; ++k)
        {
            const juce::String id = "mod" + juce::String (k + 1); const int next = (k + 1) % 8;
            if (auto c = at (id + "Rate"); c.isValid()) if (auto y = at (id + "Sync"); ! y.isValid() || (float) y["value"] > 0.5f) c.setProperty ("value", milkshake::rateFromV1 ((float) c["value"]), nullptr);
            if (auto c = at (id + "Target"); c.isValid()) { const int t = juce::roundToInt ((float) c["value"]); if (t >= old) c.setProperty ("value", (float) (numOwn + next + (t > old ? 8 : 0)), nullptr); }
            for (int d = 0; d < 2; ++d) if (auto c = at (id + (d ? "ToNEXTDEPTH" : "ToNEXTRATE")); c.isValid()) { put (cellId (k, numOwn + 8 * d + next), (float) c["value"]); s.removeChild (c, nullptr); }
        }
    }
    //==============================================================================
    void getStateInformation (juce::MemoryBlock& data) override
    {
        auto s = apvts.copyState(); s.setProperty ("preset", presetIndex, nullptr); s.setProperty ("presetName", presetName, nullptr); s.setProperty ("dirty", dirty, nullptr); s.setProperty ("shake", 2, nullptr);
        s.setProperty ("look", look, nullptr); s.setProperty ("modOpen", modOpen, nullptr); if (cows >= 0) s.setProperty ("cows", cows == 1, nullptr); else s.removeProperty ("cows", nullptr); s.setProperty ("size", sizePercent, nullptr); hood.save (s); saveExtra (s);
        if (auto xml = s.createXml()) copyXmlToBinary (*xml, data);
    }
    void setStateInformation (const void* data, int size) override
    {
        auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
        auto s = juce::ValueTree::fromXml (*xml); convertMods (s); apvts.replaceState (s);
        presetName = s.getProperty ("presetName", "COW").toString(); presetIndex = 0; for (int i = 0; i < numPresets(); ++i) if (presetTitle (i) == presetName) presetIndex = i;   // ueber den Namen, die Nummern koennen sich aendern
        dirty = s.getProperty ("dirty", false);
        look = juce::jlimit (0, 3, (int) s.getProperty ("look", 1)); modOpen = s.getProperty ("modOpen", false); cows = s.hasProperty ("cows") ? ((bool) s["cows"] ? 1 : 0) : -1; sizePercent = juce::jlimit (50, 150, (int) s.getProperty ("size", 90)); hood.load (s); loadExtra (s); history.reset();
    }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "COW"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState apvts;
    const juce::StringArray targets; const int numOwn;
    milkshake::Engine engineMod; std::array<std::atomic<float>, 2> outPeak {};   // Spitze am Ausgang seit der letzten Anzeige
    int presetIndex = 0, look = 0, sizePercent = 90, cows = -1;   // cows: Tiere im Display, -1 = wie zuletzt gewaehlt
    juce::String presetName; bool dirty = false, modOpen = false;
    copycow::HoodState hood; copycow::History history;
    juce::Random random;
    float in (float a, float b) { return a + random.nextFloat() * (b - a); }

private:
    // Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave bei 20 Hz: haelt ihr Rumpeln fern, der Bass bleibt. Laeuft nur mit, wenn sie etwas tut
    struct LowCut
    {
        double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 20 / sr); fade = (float) (1 / (0.03 * sr)); }
        void run (float* l, float* r, int n, bool on)
        {
            if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }
            constexpr double damp = 1.4142136; float* x[2] = { l, r };
            for (int j = 0; j < n; ++j)
            {
                mix = on ? juce::jmin (1.0f, mix + fade) : juce::jmax (0.0f, mix - fade);
                for (int c = 0; c < 2; ++c) if (x[c] != nullptr) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
            }
        }
    } lowCut;
    copycow::HoodSound hoodSound; std::atomic<float>* power = nullptr;
    struct ModParams { std::atomic<float>*shape, *rate, *depth, *target, *sync, *on, *range; std::array<std::atomic<float>*, milkshake::kMaxTargets> extra; };
    std::array<ModParams, 8> mods {};
    std::array<std::atomic<float>, milkshake::kMaxTargets> offsets {}; std::array<float, milkshake::kMaxTargets> current {};
    double rate = 44100, sinceHit = 0, ppqFree = 0; float envelope = 0, fast = 0, slow = 0; int chunkPos = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CowProcessor)
};
