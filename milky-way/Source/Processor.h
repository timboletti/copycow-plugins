#pragma once
#include "CowCore.h"
#include "MilkCore.h"
#include "history.h"
#include "hoodsound.h"

// Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave bei 22 Hz. Laeuft nur mit, wenn sie etwas tut
struct LowCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 22 / sr); fade = (float) (1 / (0.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
        }
    }
};

class MilkProcessor : public CowProcessor, private milky::MilkCore::Source
{
public:
    MilkProcessor();
    static const juce::StringArray& own();                 // BOW, BLOW ... TUNE, gleiche Reihenfolge wie milky::Param
    static const juce::StringArray& labels();              // was auf dem Geraet steht, dieselbe Reihenfolge
    juce::String shownName (int t) const override { return t < milky::kParams ? labels()[t] : targets[t]; }
    static juce::String pid (int p) { return own()[p].toLowerCase(); }

    void prepareToPlay (double, int) override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    double getTailLengthSeconds() const override { return 20.0; }

    int numBanks() const override { return 7; }
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    int numPresets() const override;
    int bankOf (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    void modsChanged (bool rolled) override;
    float chordPeak (int tries = 6);                                  // Spitze eines vollen Akkords bei Anschlag 100, unhoerbar in einer Kopie gespielt, ohne Absenkung
    float quiet() const { return quietSound.load() * quietMods.load(); }   // Absenkung ganz am Ausgang, kein Regler: Klang und Modulationen getrennt
    bool calmTarget (int t) const override { return t == milky::Tune || t == milky::Damp || t == milky::Space; }
    bool skipTarget (int t) const override { return t == milky::Level || t == milky::Attack || t == milky::Release; }
    juce::AudioProcessorEditor* createEditor() override;

    float shownValue (int p) const { return juce::jlimit (0.0f, 1.0f, normal (p) + liveOffset (p)); }   // samt Modulation, fuer das Display
    int shownTune() const { return juce::roundToInt (raw[(size_t) milky::Tune]->load()); }
    float normal (int p) const { const float v = raw[(size_t) p]->load(); return p == milky::Tune ? v / 48.0f + 0.5f : v; }

    milky::MilkCore core; juce::MidiKeyboardState keyboard; copycow::HoodState hood;   // hood: Schalter und NOISE unter der Plakette, kein Parameter
    copycow::History history;                                                          // Rueckgaengig und Wiederholen, nach den Parametern
private:
    milky::Controls next() override;
    std::array<std::atomic<float>*, milky::kParams> raw {}; std::atomic<float>*mode = nullptr, *hold = nullptr, *say = nullptr, *on = nullptr, *autoGain = nullptr, *master = nullptr;
    void saveExtra (juce::ValueTree& s) const override { hood.save (s); s.setProperty ("quietSound", quietSound.load(), nullptr); s.setProperty ("quietMods", quietMods.load(), nullptr); } void loadExtra (const juce::ValueTree& s) override { hood.load (s); quietSound = juce::jlimit (0.05f, 1.0f, (float) s.getProperty ("quietSound", 1.0f)); quietMods = juce::jlimit (0.05f, 1.0f, (float) s.getProperty ("quietMods", 1.0f)); history.reset(); }
    std::atomic<float> quietSound { 1 }, quietMods { 1 }; float quietNow = 1;
    copycow::HoodSound hoodSound; LowCut lowCut; milky::Controls base; milkshake::Settings shake; double songPpq = 0, songBpm = 120, songStep = 0; bool playing = false; int blocks = 0, heard = 0;
};
