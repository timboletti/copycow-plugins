#pragma once
#include "HeldNotes.h"
#include "Marbles.h"
#include "NoteOutput.h"
#include "Shaker.h"
#include "Styles.h"

namespace copycow
{
/** 16-step arpeggiator over the held chord, with marbles that may take over steps.

    Host playing: steps sit on the song grid, step n of the song is pattern step n % 16
    (or the n-th of the steps that are on, with SKIP MUTED).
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
    void panic() noexcept                 { held.clear(); resetPending = true; }

    const NoteOutput& output() const noexcept   { return out; }
    const HeldNotes& heldNotes() const noexcept { return held; }
    /** Pattern step the playhead is on, or -1. */
    int currentStep() const noexcept            { return playhead; }
    /** The coming round as it will sound, for the display and for KEEP. */
    struct Preview
    {
        Steps base {}, heard {};                  // pattern with the ARP melody, and with marbles and modulators
        int marbles = 0, loopLength = numSteps;   // steps the marbles have changed, steps in the loop
        std::array<float, 4> now {};              // GATE, SWING, WILD, MEMORY as modulated right now
        Shake shake;
    };
    void preview (const ArpSettings&, Preview&) const noexcept;
    /** Pitch of a degree for the held chord, or -1 without a chord. */
    static int pitchOf (const HeldNotes&, int degree) noexcept;

private:
    struct Segment { int startSample; double startPpq; };
    struct Mark { double ppq = 0, clock = 0; bool valid = false; };

    void beginBlock (const HostBlock&) noexcept;
    void trackTransport (const HostBlock&, const ArpSettings&) noexcept;
    void restartPattern (const ArpSettings&) noexcept;
    double ppqAt (int sample) const noexcept;
    void findNextGridStep (const HostBlock&, const ArpSettings&) noexcept;
    void applyInput (const MidiIn&, const HostBlock&, const ArpSettings&) noexcept;
    void enterStep (double number, const ArpSettings&) noexcept;
    void prepareBase (const ArpSettings&) noexcept;
    int indexOf (double number) const noexcept;
    double swingOf (double number, const ArpSettings&) noexcept;
    /** One step as it sounds. gate: its length as a share of the grid. */
    Step shape (const ArpSettings&, int index, const Shake&, double& gate, bool* byMarble = nullptr) const noexcept;
    void playStep (int sample, double clockOfStep, int index, const ArpSettings&) noexcept;
    static bool isSame (const Mark&, double ppq, double clockOfStep, double stepLength) noexcept;

    HeldNotes held;
    NoteOutput out;
    Marbles marbles;
    Shaker shaker;
    Shake shake;                   // at the step the playhead is on
    bool shaking = false;
    double bpm = 120.0;

    Steps base {};                 // the pattern with the melody of the ARP knob
    std::array<uint8_t, numSteps> loop {};
    int loopLength = numSteps;

    // SWING may be modulated. Once a step has its place, it keeps it.
    struct Placed { double number = 0, swing = 0, clock = 0; bool valid = false; };
    std::array<Placed, 4> placed {};
    double enteredNumber = -1.0;

    double clock = 0.0;            // quarter notes since start, never jumps
    double ppqPerSample = 0.0;

    int playhead = -1;
    bool roundStarted = false;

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
    int pendingLateIndex = 0;
    double pendingLateClock = 0.0;

    bool resetPending = false;
    bool wasBypassed = false;
};
}
