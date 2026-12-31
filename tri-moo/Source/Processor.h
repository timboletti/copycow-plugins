#pragma once
#include "CowCore.h"
#include "Engine.h"
#include "history.h"

class TriProcessor : public CowProcessor
{
public:
    TriProcessor();
    static const juce::StringArray& own();                                   // BULL TUNE, BULL HARMO ... FILTER, DRIVE
    static juce::String cid (int cow, const char* what) { return "c" + juce::String (cow + 1) + what; }
    static juce::String soundId (int cow) { return "c" + juce::String (cow + 1) + "Sound1"; }   // die 1 bleibt, damit alte Projekte passen

    void prepareToPlay (double, int) override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    trimoo::Settings settings() const;

    float presetTrim = 1; void setTrim (float v) { presetTrim = v; engine.out.store (v); }   // manche Presets sind zu laut: leiser nur ganz am Ausgang, die Regler bleiben, wie sie sind
    copycow::History* undoList() override { return &history; }
    int numBanks() const override { return 8; } int numPresets() const override; int bankOf (int) const override; void applyRecipe (int);
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    void even() override; float loudest (bool shaken) const;                  // misst den Klang von jetzt unhoerbar aus, Spitze am Ausgang ohne Trim
    bool calmTarget (int t) const override { return t < 24 && (t % 8 == trimoo::Tune || t % 8 == trimoo::Decay); }
    bool skipTarget (int t) const override { return (t < 24 && t % 8 == trimoo::Level) || t == trimoo::kMasterTarget || t >= trimoo::kSoundTarget; }
    bool moved (int target) const { for (auto& m : mods) if (m.on->load() > 0.5f && std::abs (m.extra[(size_t) target]->load() + (juce::roundToInt (m.target->load()) == target ? m.depth->load() : 0.0f)) > 0.004f) return true; return false; }   // haengt ein Modulator daran?
    void convert (juce::ValueTree&) override;
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::AudioProcessorEditor* createEditor() override;

    // Eigene DX7-Baenke (.syx mit 32 Klaengen), je eine fuer FM6 BASS, KEYS und BELL
    bool loadDx7 (int bank, const juce::MemoryBlock& file);
    const juce::uint8* patches (int bank) const { auto* p = engine.bank[bank].load(); return p ? p : trimoo::PlaitsVoice::builtInBank (bank); }
    juce::String patchName (int bank, float harmo) const;

    void hear (int cow) { engine.preview[(size_t) cow].fetch_add (1); }       // Klang einmal anspielen
    void bankTouched() { dirty = true; history.poke(); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }

    trimoo::Engine engine; copycow::HoodState hood;                            // hood: Schalter und NOISE unter der Plakette, kein Parameter
    int moves = -1;                                                           // Schieber COWS im Display: Kuehe zu sehen. -1 = letzte Wahl nehmen
    juce::MidiKeyboardState keyboard;                                         // Tasten im Display
private:
    struct { std::atomic<float>*sound, *v[trimoo::kPerCow], *on, *lock; } p[3];
    std::atomic<float>*filter, *drive, *chase[3], *attack[3], *wide, *master, *pan[3], *mode, *on, *mood[3];
    std::vector<std::unique_ptr<std::array<juce::uint8, 4096>>> bankStore; std::array<juce::String, 3> bankText; float trimNow = -1, trimPace = 0;
    void setBank (int bank, const juce::uint8* data); void useBank (int bank, const juce::String& base64);
    int modAt = 0; bool wasPlaying = false;
public:
    copycow::History history;                                                 // Rueckgaengig und Wiederholen, nach den Parametern
};
