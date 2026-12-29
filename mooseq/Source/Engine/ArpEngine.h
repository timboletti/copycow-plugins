#pragma once
#include "HeldNotes.h"
#include "Herd.h"
#include "NoteOutput.h"
#include "Shaker.h"
#include <cmath>

namespace copycow
{
/** Arpeggiator that feeds the held chord from a belt with 16 places.

    Host playing: steps sit on the song grid and depend on the song position alone.
    Host stopped: the first key starts a free-running clock at host tempo.
    No allocation, no locks, no system timers. */
class ArpEngine
{
public:
    /** Events must be sorted by sample position. */
    void process (const HostBlock&, const ArpSettings&, const MidiIn* in, int numIn) noexcept;

    /** Bypass: releases arp notes, then hands the incoming notes straight through. */
    void processBypassed (const HostBlock&, const MidiIn* in, int numIn) noexcept;

    /** Release everything at the start of the next block and forget all keys. */
    void panic() noexcept                 { held.clear(); numPending = 0; resetPending = true; }

    const NoteOutput& output() const noexcept   { return out; }
    const HeldNotes& heldNotes() const noexcept { return held; }
    /** Pattern step the playhead is on, or -1. */
    int currentStep() const noexcept            { return playhead; }
    /** The herd as it is right now, the built-in chord of JAM included. */
    Herd herd (const ArpSettings&) const noexcept;
    /** GATE, SWING, WILD, MARBLES, MEMORY, DRUNK, STONED, SPACED OUT, LENGTH as modulated right now, and all modulators. */
    std::array<float, 9> modulated (const ArpSettings&) const noexcept;
    const Shake& shakeNow() const noexcept      { return shake; }
    /** Number of the step that was entered last. */
    int64_t stepNumber() const noexcept         { return (int64_t) std::llround (enteredNumber); }
    /** Start of the round KEEP should repeat: the last one that was heard for the most part. */
    int64_t roundToKeep (const ArpSettings&) const noexcept;

    /** Hands a cow a treat for two bars, on top of the ones she has. EMPTY takes them away. */
    void treat (int cow, Food f) noexcept       { treats[(size_t) cow] = f == empty ? Foods (0) : with (treats[(size_t) cow], f); treatEnds[(size_t) cow] = clock + 8.0; }
    const Treats& currentTreats() const noexcept { return treats; }

    /** Steps of this block, for the display. */
    struct Shown { int sample; Serving serving; std::array<float, numTargets> offset; };
    int numShown() const noexcept               { return shownCount; }
    const Shown& shown (int i) const noexcept   { return shownSteps[(size_t) i]; }

private:
    struct Segment { int startSample; double startPpq; };
    struct Mark { double ppq = 0, clock = 0; bool valid = false; };

    void beginBlock (const HostBlock&) noexcept;
    void trackTransport (const HostBlock&) noexcept;
    void restartPattern() noexcept;
    double ppqAt (int sample) const noexcept;
    void findNextGridStep (const HostBlock&, const ArpSettings&) noexcept;
    void applyInput (const MidiIn&, const HostBlock&, const ArpSettings&) noexcept;
    void enterStep (double number, const ArpSettings&) noexcept;
    static int64_t stuttered (double number, const ArpSettings&) noexcept;
    double swingOf (double number, const ArpSettings&) noexcept;
    void playStep (int sample, double clockOfStep, double number, const ArpSettings&) noexcept;
    static bool isSame (const Mark&, double ppq, double clockOfStep, double stepLength) noexcept;

    HeldNotes held;
    NoteOutput out;

    // Notes that are still to come: fast bites and echoes
    struct Pending { double at, release; int pitch, velocity; };
    static constexpr int maxPending = 256;
    std::array<Pending, maxPending> pending {};
    int numPending = 0;

    Treats treats {};
    std::array<double, maxCows> treatEnds {};
    std::array<Shown, 16> shownSteps {};
    int shownCount = 0;
    Shaker shaker;
    Shake shake;                   // at the step the playhead is on
    bool shaking = false;
    double bpm = 120.0;

    Loop loop;

    // SWING and the moods may be modulated. Once a step has its place, it keeps it.
    struct Placed { double number = 0, swing = 0, clock = 0; bool valid = false; };
    std::array<Placed, 4> placed {};
    double enteredNumber = -1.0;

    double clock = 0.0;            // quarter notes since start, never jumps
    double ppqPerSample = 0.0;

    int playhead = -1;

    // Host grid
    bool wasPlaying = false;
    double expectedPpq = 0.0;
    Mark entered, played;

    // Block split at loop boundaries
    static constexpr int maxSegments = 64;
    std::array<Segment, maxSegments> segments {};
    int numSegments = 0;
    double windowStart = 0.0;      // may differ minimally from the first segment's ppq
    double blockEndPpq = 0.0;

    // Cursor over the grid steps of this block
    int stepSegment = 0;
    double stepCursor = 0.0;       // next step number in the current segment
    bool stepCursorValid = false;
    double segmentStart = 0.0;
    int nextStepSample = 0;
    double nextStepNumber = 0.0;
    bool hasNextStep = false;

    // Free running
    bool freeRunning = false;
    double nextFreeStep = 0.0;     // straight position on `clock`, without swing
    double freeNumber = 0.0;

    // A step played late because its key arrived just after the grid
    bool pendingLateStep = false;
    int pendingLateSample = 0;
    double pendingLateNumber = 0.0;
    double pendingLateClock = 0.0;

    bool resetPending = false;
    bool wasBypassed = false;
};
}
