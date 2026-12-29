#pragma once
#include "PitchForkCore.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace pitchfork
{
namespace id
{
#define PR_ID(x) inline constexpr const char* x = #x;
PR_ID(quality) PR_ID(character) PR_ID(range) PR_ID(fine) PR_ID(depth) PR_ID(motion) PR_ID(scale)
PR_ID(sync) PR_ID(rate) PR_ID(feel) PR_ID(length) PR_ID(freeRate) PR_ID(phase) PR_ID(trigger) PR_ID(threshold) PR_ID(loop) PR_ID(every)
PR_ID(attack) PR_ID(release) PR_ID(smoothing) PR_ID(freeze)
PR_ID(mutate) PR_ID(randomAmount) PR_ID(humanize) PR_ID(drift) PR_ID(stepChance) PR_ID(seed) PR_ID(seedLock)
PR_ID(stereoOffset) PR_ID(stereoSpread)
PR_ID(lfoDepth) PR_ID(lfoShape) PR_ID(lfoSync) PR_ID(lfoRate) PR_ID(lfoNote)
PR_ID(formant) PR_ID(formantLink) PR_ID(drive) PR_ID(mix) PR_ID(gain) PR_ID(bypass) PR_ID(drunk) PR_ID(stoned) PR_ID(spaced)
#undef PR_ID
/** MILKSHAKE: modulator 1..8, was = Shape, Rate, Depth, Target, Sync, On, Range */
juce::String mod (int modulator, const char* what);
/** Tabellenfeld: Staerke von Modulator 1..8 auf ein Ziel */
juce::String modTo (int modulator, int target);
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

/** Uebersetzt Klartextwerte aus Version 1 (Range in Kommazahlen, Offset in Halbtoenen, Rate erst ab 8 Bars). */
void migrateFromV1 (std::map<juce::String, float>& values);
/** Bis 1.12: 16 statt 30 Notenwerte, und ein Modulator konnte nur den naechsten bewegen (NEXT RATE, NEXT DEPTH). Ziele stehen hier noch als alte Nummer. */
void migrateToV4 (std::map<juce::String, float>& values);
/** Alte Nummer eines Ziels aus seinem Namen, -1 = unbekannt. */
int oldTargetIndex (const juce::String& name);

/** Haelt die atomaren Rohwerte und baut daraus pro Block die DSP-Parameter. */
class ParameterReader
{
public:
    explicit ParameterReader (juce::AudioProcessorValueTreeState&);
    CoreParams read (double beatsPerBar) const;
    void readShake (milkshake::Settings&) const;   // Einstellungen wie im Display, auch von ausgeschalteten Modulatoren
    bool modOn (int modulator) const { return mods[modulator].on->load (std::memory_order_relaxed) > .5f; }   // 0 bis 7
private:
    struct { std::atomic<float>*shape, *rate, *depth, *target, *sync, *on, *range, *to[kAllTargets]; } mods[milkshake::kMods] {};
    std::atomic<float>*quality, *character, *range, *fine, *depth, *motion, *scale, *sync, *rate, *feel, *length, *freeRate, *phase, *trigger, *threshold,
        *loop, *every, *attack, *release, *smoothing, *freeze, *mutate, *humanize, *drift, *stepChance, *seed, *stereoOffset, *stereoSpread,
        *lfoDepth, *lfoShape, *lfoSync, *lfoRate, *lfoNote, *formant, *formantLink, *drive, *mix, *gain, *bypass, *drunk, *stoned, *spaced;
};
} // namespace pitchfork
