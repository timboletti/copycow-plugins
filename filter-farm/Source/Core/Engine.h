#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Filter.h"
#include "Sequencer.h"
#include "ModTargets.h"
#include "StepNotes.h"

namespace fs
{
enum class Transition : int { Instant = 0, Smooth, Glide };
enum class RestMode : int { Dry = 0, Silence, Hold };

/** Plain snapshot of all global controls, taken once per block. */
struct EngineParams
{
    bool run = true, freeRunning = false, restartOnPlay = false, skipMuted = false;
    float freeRateHz = 4.0f;
    SequencerSettings seq;
    Transition transition = Transition::Smooth;
    float glide = 0.5f;            // fraction of the step used for the transition
    RestMode rest = RestMode::Dry;
    float releaseMs = 15.0f;
    float morph = 0.0f;
    int   character = 0;
    float cutoffOffsetSt = 0, resonanceOffset = 0, driveOffset = 0;

    float followGain = 2.0f;       // input sensitivity of the FOLLOW shape

    float inputGain = 1.0f, outputGain = 1.0f, mix = 1.0f;
    float inputDb = 0.0f, outputDb = 0.0f;
    milkshake::Settings mod;
    bool  safety = true, bypass = false, hq = false;
    int   auditionStep = 0;        // step that is heard while the sequencer is stopped
};

struct Transport
{
    bool available = false;        // host delivers a musical position
    bool playing = false;
    double ppq = 0.0, bpm = 120.0;
    bool looping = false;
    double loopStart = 0.0, loopEnd = 0.0;
};

/** Written by the audio thread, read by the interface. */
struct Display
{
    std::atomic<int> step { 0 }, cycle { 16 };
    std::atomic<bool> running { false }, stepPlays { true };
    std::atomic<float> cutoff { 0 }, level { 0 }, morph { 0 };
    std::atomic<float> safety { 0 };                             // how hard SAFETY has caught a peak, 0..1; the interface takes it down
    std::array<std::atomic<float>, kNumOwnTargets> modded {};   // knob position 0..1 including MILKSHAKE
    std::array<std::atomic<float>, milkshake::kMods> modOut {};
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize, bool hqOn);
    void reset();
    void process (juce::AudioBuffer<float>&, int numChannels, const EngineParams&, const Transport&, const PatternStore&);
    int  latencySamples (bool hqOn) const noexcept { return latencies[hqOn ? 1 : 0]; }
    void requestReset() noexcept { resetRequested.store (true); }

    Display display;
    const milkshake::Engine& modulators() const noexcept { return shaker; }      // for the drawer

private:
    static constexpr int kTick = 16;   // control interval in samples, independent of host buffer size

    struct Voice { float cutoff = 0.75f, resonance = 0.2f, drive = 0.0f; TypeMix mix; };

    void processChunk (juce::AudioBuffer<float>&, int start, int n, int channels, const EngineParams&, const PatternStore&);
    void beginStep (const EngineParams&, const PatternStore&);
    void updateTargets (const EngineParams&, const PatternStore&, double progress, bool running);
    Voice readStep (const PatternStore&, int step, float& chance, float& gate) const noexcept;
    void applyModulation (const EngineParams&, float seconds);
    bool moves (int which) const noexcept { return std::abs (shaker.offset (which)) > 1.0e-6f; }
    float pole (double ms) const noexcept { return 1.0f - (float) std::exp (-1000.0 / (ms * rate)); }

    double rate = 44100.0;
    int maxBlock = 0;
    // [0] normal quality, [1] HQ. Both are ready all the time, so switching needs no memory.
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 2> oversamplers;
    std::array<int, 2> latencies {}, factors { 1, 1 };
    bool hq = false;
    float swapFade = 1.0f; int swapHold = 0;      // switching fades out, changes over and fades in again
    juce::AudioBuffer<float> wet, dryDelay;
    std::vector<Control> controls;
    int delayPos = 0;

    std::array<ChannelFilter, 2> filters;
    Character character = Character::of (0);
    HqCharacter hqCharacter = HqCharacter::of (0);
    float hqSvf = 1.0f, hqLadder = 1.0f;

    Sequencer sequencer;
    Transport transport;
    bool wasPlaying = false, first = true, frozen = true;
    double expectedPpq = 0.0, position = 0.0, increment = 0.0, freeSteps = 0.0;
    double seqBeats = 0.0;
    int tickCounter = 0, heldStep = 0;
    bool stepPlays = true;

    Voice glideFrom, base, target;      // step values before modulation
    float targetGate = 1.0f, gate = 1.0f, restDry = 1.0f;
    Voice smooth;                       // after modulation, de-clicked
    /** The expensive part of the filter settings, kept while cutoff, resonance and drive stand still. */
    struct Known { float cutoff = -1, maxHz = -1, resonance = -1, minK = -1, drive = -1, g = 0, k = 1, bpGain = 1, driveGain = 1, driveComp = 1; LadderTuning tuned { 0, 0 }; bool hq = false; } known;
    float effectiveMorph = 0.0f;
    float inGain = 1.0f, outGain = 1.0f, mix = 1.0f, bypassFade = 0.0f, safety = 1.0f;

    milkshake::Engine shaker;           // MILKSHAKE; its result is a modulated copy of the parameters
    EngineParams live;
    SequencerSettings heldSeq; bool heldValid = false;      // step rate, swing and length while they are modulated: change only between two steps
    int sinceShake = 0;
    float followPeak = 0.0f;

    std::atomic<bool> resetRequested { false };
};
} // namespace fs
