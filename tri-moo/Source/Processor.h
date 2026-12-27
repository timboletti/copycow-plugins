#pragma once
#include "CowCore.h"
#include "Engine.h"

class TriProcessor : public CowProcessor
{
public:
    TriProcessor();
    static const juce::StringArray& own();                                   // BULL TUNE, BULL HARMO ... FILTER, DRIVE
    static juce::String cid (int cow, const char* what) { return "c" + juce::String (cow + 1) + what; }
    static juce::String slotId (int cow, int slot) { return "c" + juce::String (cow + 1) + "Sound" + juce::String (slot + 1); }
    static juce::String activeId (int cow, int slot) { return "c" + juce::String (cow + 1) + "Slot" + juce::String (slot + 1); }

    void prepareToPlay (double, int) override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    trimoo::Settings settings() const;

    int numBanks() const override { return bankCount; }
    juce::String bankName (int) const override;
    juce::String presetTitle (int) const override;
    void applyPreset (int) override;
    void randomise() override;
    bool calmTarget (int t) const override { return t < 24 && (t % 8 == trimoo::Tune || t % 8 == trimoo::Decay); }
    bool skipTarget (int t) const override { return t < 24 && t % 8 == trimoo::Level; }
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::AudioProcessorEditor* createEditor() override;

    // Eigene DX7-Baenke (.syx mit 32 Klaengen), je eine fuer FM6 BASS, KEYS und BELL
    bool loadDx7 (int bank, const juce::MemoryBlock& file);
    const juce::uint8* patches (int bank) const { auto* p = engine.bank[bank].load(); return p ? p : trimoo::PlaitsVoice::builtInBank (bank); }
    juce::String patchName (int bank, float harmo) const;

    bool seqOn (int cow) const { return value ("run") > 0.5f && value (cid (cow, "Seq")) > 0.5f; } void switchSeq (int cow); void switchRun(); void leavePass();
    void hear (int cow) { engine.preview[(size_t) cow].fetch_add (1); }       // Klang anspielen, wenn gerade nichts laeuft
    void patternTouched() { dirty = true; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }

    trimoo::Engine engine;
    std::array<std::atomic<int>, 3> slot {};                                   // der Slot, den das SOUND-Rad stellt
    juce::MidiKeyboardState keyboard;                                         // Tasten im Display
private:
    struct { std::atomic<float>*sound[4], *active[4], *v[trimoo::kPerCow], *on, *seq, *cud, *lock, *dir, *speed, *ear, *length; } p[3];
    std::atomic<float>*filter, *drive, *chase, *swing, *wide, *pan[3], *mode, *scale, *root, *run, *on;
    std::vector<std::unique_ptr<std::array<juce::uint8, 4096>>> bankStore; std::array<juce::String, 3> bankText;
    void setBank (int bank, const juce::uint8* data);
    int modAt = 0;
};
