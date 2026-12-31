#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine/ArpEngine.h"
#include "Engine/Presets.h"
#include "Engine/Voices.h"
#include "history.h"
#include "hoodsound.h"
#include "ShakeBank.h"

/** What the audio thread reports to the UI. Written there, only read here. */
struct LiveView
{
    struct Step
    {
        int64_t number = 0;                                          // counted from the start of the song
        int index = 0, foods = 0, say = 0, mouths = 0, octave = 0;
        bool swapped = false, marble = false;
        float seconds = 0.125f;
        std::array<float, copycow::numTargets> offset {};            // what MILK-SHAKE added
    };
    std::array<Step, 64> steps;                                      // through the fifo: every step that was played
    juce::AbstractFifo fifo { 64 };

    std::atomic<uint32_t> blocks { 0 };
    std::atomic<int> playhead { -1 };
    std::atomic<int> cows { 0 };                                     // size of the herd
    std::array<std::atomic<int>, copycow::maxCows> notes {}, pressed {};
    std::array<std::atomic<int>, copycow::maxCows> treats {};
    std::atomic<bool> ownChord { false };                            // JAM's
    std::atomic<bool> shaking { false };                             // MILK-SHAKE does something
    std::array<std::atomic<float>, 9> now {};                        // GATE, SWING, WILD, MARBLES, MEMORY, DRUNK, STONED, SPACED OUT, LENGTH as modulated
    std::array<std::atomic<float>, milkshake::kMods> out {}, rate {}, depth {};
};

class MooseqProcessor final : public juce::AudioProcessor
{
public:
    MooseqProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypass; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                      { return true; }
    const juce::String getName() const override          { return JucePlugin_Name; }
    bool acceptsMidi() const override                    { return true; }
    bool producesMidi() const override                   { return true; }
    bool isMidiEffect() const override                   { return JucePlugin_IsMidiEffect; }
    // Tells Live never to put this plugin to sleep. Logic would take it as the length of a bounce.
    double getTailLengthSeconds() const override         { return wrapperType == wrapperType_AudioUnit ? 2.0 : std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override                        { return 1; }
    int getCurrentProgram() override                     { return 0; }
    void setCurrentProgram (int) override                {}
    const juce::String getProgramName (int) override     { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Belt and herd (message thread)
    void randomise();
    void loadPreset (int);
    /** The recipe of RANDOM. Cooks the last throw again, unless its food or figures were changed by hand. */
    void setStyle (int);
    int style() const                                   { return recipe; }
    int presetIndex() const                             { return preset; }
    juce::String presetName() const                     { return name + (dirty ? " *" : ""); }
    void setFoods (int place, copycow::Foods);
    copycow::Foods foods (int place) const              { return belt[(size_t) place].load(); }

    // The pattern: one to four rounds, each in 1, 2 or 4 parts, every part with a figure of its own (message thread)
    int bars() const                                    { return numBars; }
    int split() const                                   { return partsPerBar; }
    int numParts() const                                { return bars() * split(); }
    int figure (int part) const                         { return part == 0 ? readOrder() : (int) figs[(size_t) part].load(); }
    void setFigure (int part, int figure);
    /** New rounds begin as copies of the ones before. */
    void setBars (int);
    void setSplit (int);
    int rung (int bar, int place) const                 { return drawing[(size_t) bar][(size_t) place].load(); }
    void draw (int bar, int place, int rung);
    int way (bool high) const                           { return high ? highWay.load() : lowWay.load(); }
    void setWay (bool high, int way)                    { (high ? highWay : lowWay) = way; changed(); }
    /** While a finger is down: another figure for everything, or the last steps again and again. Nothing of it is saved. */
    void holdFigure (int figure)                        { over = figure; }
    void stutter (int steps)                            { stutterWish = steps; }
    void repeatBar (bool on)                            { barWish = on; }

    /** All settings as the engine reads them. Any thread. */
    copycow::ArpSettings readSettings() const;
    /** Who stands where, for the cows that are there: ranks by pitch from left to right. */
    std::vector<int> herdLine() const;
    /** Puts the cow at one place to another; the ones between close up. */
    void moveCow (int from, int to);
    bool isAsleep (int rank) const                      { return (asleep.load() >> rank & 1) != 0; }
    void toggleSleep (int rank);
    void treat (int rank, copycow::Food f)              { treatRequests[(size_t) rank] = (int) f + 1; }
    void setValue (const char* id, float value)         { change (*state.getParameter (id), value); }
    float value (const char* id) const                  { return state.getRawParameterValue (id)->load(); }
    /** While a hand draws or drags, everything it does is one step for UNDO. */
    void holdHistory (bool on, bool withFigure = false);
    copycow::History history;
    copycow::HoodState hood;                            // under the badge: CLEAN, ANALOG, BARN FIND and NOISE
    /** Four bars of what is set now, as a MIDI file to drag into a clip. */
    juce::File writeMidiClip();

    // MILK-SHAKE (message thread)
    enum ModPart { modShape, modRate, modDepth, modTarget, modSync, modTo, /* targets */ modOn = modTo + copycow::allTargets, modRange, numModParts };
    juce::RangedAudioParameter& modParameter (int modulator, int part) const { return *mods[(size_t) modulator][(size_t) part]; }
    /** Changes a parameter like a hand would, only if it differs. */
    static void change (juce::RangedAudioParameter&, float value);
    ModSet readMods() const;
    void applyMods (const ModSet&);
    /** MAP: makes a target the main one, or adds it. */
    void assign (int modulator, int target, bool add);
    void letGo (int modulator, int target);
    void clearModulator (int);
    void selectShake (int);
    void randomShake();
    void clearShake();
    /** Files changes made with the knobs. Called when no mouse button is down. */
    void syncShake()                    { if (shakes.sync (readMods())) updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }

    juce::AudioProcessorValueTreeState state;
    ShakeBank shakes;
    LiveView view;

    // Saved with the project, but no parameters. 0 = not chosen yet
    std::atomic<int> look { 0 }, sizePercent { 0 };
    std::atomic<int> cows { -1 };                                   // COWS: 0 or 1, -1 as chosen last
    std::atomic<bool> modOpen { false };
    /** Without keys the herd plays a chord of its own, until the first key arrives. */
    std::atomic<bool> jam { true };
    /** Goes up when a project or preset was loaded. */
    std::atomic<uint32_t> loads { 0 };

private:
    void run (juce::AudioBuffer<float>&, juce::MidiBuffer&, bool bypassed);
    copycow::HostBlock readHost (int numSamples);
    void tellHostAboutChange();

    void apply (const copycow::presets::Preset&, bool withRate);
    void changed()                                      { dirty = true; tellHostAboutChange(); }
    void byHand()                                       { untouched = false; changed(); }
    void cookThrow();
    juce::String readExtras() const;
    void applyExtras (const juce::String&);
    void render (juce::AudioBuffer<float>&, const copycow::NoteOutput&, bool audible, bool bypassed);

    struct Raw { std::atomic<float> *rate, *gate, *swing, *wild, *marbles, *memory, *restart, *hold, *skip, *order, *climb, *drunk, *stoned, *spaced, *keep, *sound, *length; } raw {};
    juce::AudioParameterBool* bypass;

    // Belt and herd: no parameters, but saved. Written by the message thread
    static constexpr uint32_t sorted = 0x2c688;                     // three bits per place: 0 1 2 3 4 5
    std::array<std::atomic<uint8_t>, copycow::numSteps> belt {};
    std::atomic<uint32_t> line { sorted }, seed { 1 };
    std::atomic<uint8_t> asleep { 0 };
    std::array<std::atomic<int>, copycow::maxCows> treatRequests {};
    std::atomic<int> numBars { 1 }, partsPerBar { 1 }, lowWay { copycow::wayUp }, highWay { copycow::wayDown }, over { -1 }, stutterWish { 0 };
    std::atomic<bool> barWish { false };
    std::array<std::atomic<uint8_t>, copycow::maxParts> figs {};    // [0] is the parameter
    std::array<std::array<std::atomic<uint8_t>, copycow::numSteps>, copycow::maxBars> drawing {};
    std::atomic<bool> steady { true };                              // off in projects from before 1.3, so that they sound as they did
    int readOrder() const;
    juce::int64 stutterEnd = 0;                                     // audio thread
    bool stuttering = false;
    std::atomic<juce::int64> keepFrom { 0 };
    std::atomic<bool> keepIsSet { false };                          // keepFrom belongs to the KEEP that is on
    std::atomic<uint64_t> lastLow { 0 }, lastHigh { 0 };            // the last chord, for the clip

    int preset = 0;
    juce::String name;
    bool dirty = false;
    struct Pattern { int bars = 1, split = 1, low = copycow::wayUp, high = copycow::wayDown; bool steady = true; std::array<uint8_t, copycow::maxParts> figs {}; std::array<std::array<uint8_t, copycow::numSteps>, copycow::maxBars> drawing {}; };
    Pattern readPattern() const;
    void applyPattern (const Pattern&);
    static void convert (juce::XmlElement&, const juce::XmlElement* extra);
    int recipe = copycow::presets::classic;                         // STYLE
    uint32_t thrown = 0;                                            // seed of the last RANDOM, 0: none yet
    bool untouched = false;                                         // what it cooked is still on the belt
    bool busyHand = false, figureHeld = false;

    std::array<std::array<juce::RangedAudioParameter*, numModParts>, milkshake::kMods> mods {};
    std::array<std::array<std::atomic<float>*, numModParts>, milkshake::kMods> modValues {};

    copycow::ArpEngine engine;
    copycow::Voices voices;
    copycow::HoodSound hoodSound;
    copycow::LowCut lowCut;
    std::array<copycow::MidiIn, 1024> input;
    juce::MidiBuffer output;
    double lastBpm = 120.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MooseqProcessor)
};
