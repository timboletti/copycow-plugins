#include "ArpEngine.h"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace copycow
{
namespace
{
    // Hosts round their position. Up to this difference (in quarter notes) a block
    // counts as the seamless continuation of the previous one.
    constexpr double continuityTolerance = 0.01;
    // In steps. Both ends of the window use it, so each step belongs to exactly one block.
    constexpr double gridEpsilon = 1.0e-7;
    // A key pressed this late after a step still triggers that step.
    constexpr double lateNoteSeconds = 0.025;
    constexpr int never = 0x7fffffff;

    double wrap (double x, double length) noexcept
    {
        const double m = std::fmod (x, length);
        return m < 0 ? m + length : m;
    }
}

Herd ArpEngine::herd (const ArpSettings& s) const noexcept
{
    Herd h;
    if (held.size() == 0)
    {
        if (s.jam)
        {
            h.size = 4;                      // A minor seventh
            h.note = { 57, 60, 64, 67 };
            h.velocity.fill (100);
            h.pressed = { 0, 1, 2, 3 };
        }
        return h;
    }
    h.size = std::min (held.size(), maxCows);
    for (int i = 0; i < h.size; ++i)
    {
        h.note[(size_t) i] = (uint8_t) held.note (i);
        h.velocity[(size_t) i] = (uint8_t) held.velocity (i);
    }
    int n = 0;
    for (int i = 0; i < held.size() && n < h.size; ++i)
        if (held.pressed (i) < h.size)
            h.pressed[(size_t) n++] = (uint8_t) held.pressed (i);
    return h;
}

/** Delay of a step in steps. Every second one swings. */
double ArpEngine::swingOf (double number, const ArpSettings& s) noexcept
{
    const bool odd = std::lround (wrap (number, 2.0)) % 2 != 0;
    if (! shaking)
        return (odd ? 0.5 * s.swing : 0.0) + moodShift (s, loop, std::llround (number));

    auto& p = placed[(size_t) std::lround (wrap (number, 4.0)) % placed.size()];
    if (! p.valid || std::abs (p.number - number) > 0.5 || std::abs (clock - p.clock) > 4.0 * s.stepLength + 1.0)
    {
        auto ahead = shaker;
        const auto moved = ahead.step (number, s.stepLength, bpm, s.mods);
        p = { number, (odd ? 0.5 * std::clamp (s.swing + moved.offset[targetSwing], 0.0, 1.0) : 0.0) + moodShift (s, loop, std::llround (number), moved), clock, true };
    }
    return p.swing;
}

/** STUTTER: the step that is played instead. */
int64_t ArpEngine::stuttered (double number, const ArpSettings& s) noexcept
{
    const auto n = (int64_t) std::llround (number);
    return s.stutter > 0 ? s.stutterFrom + (int64_t) std::llround (wrap ((double) (n - s.stutterFrom), s.stutter)) : n;
}

std::array<float, 9> ArpEngine::modulated (const ArpSettings& s) const noexcept
{
    const auto now = [&] (double knob, Target t) { return (float) std::clamp (knob + (shaking ? shake.offset[(size_t) t] : 0.0f), 0.0, 1.0); };
    return { now (s.gate, targetGate), now (s.swing, targetSwing), now (s.wild, targetWild), now (s.marbles, targetMarbles), now (s.memory, targetMemory),
             now (s.drunk, targetDrunk), now (s.stoned, targetStoned), now (s.spaced, targetSpaced), now (s.length / (double) (lengths.size() - 1), targetLength) };
}

int64_t ArpEngine::roundToKeep (const ArpSettings& s) const noexcept
{
    const int length = loopOf (s).length;
    const double place = wrap (enteredNumber, length);
    const auto start = (int64_t) std::llround (enteredNumber - place);
    return place < 0.5 * length && start >= length ? start - length : start;
}

bool ArpEngine::isSame (const Mark& m, double ppq, double clockOfStep, double stepLength) noexcept
{
    return m.valid && std::abs (m.ppq - ppq) < 1.0e-6 && std::abs (clockOfStep - m.clock) < 0.75 * stepLength;
}

void ArpEngine::restartPattern() noexcept
{
    numPending = 0;
    playhead = -1;
    entered.valid = played.valid = false;
    shaker.rest();
    shake = {};
    enteredNumber = -1.0;
    for (auto& p : placed)
        p.valid = false;
}

void ArpEngine::beginBlock (const HostBlock& b) noexcept
{
    out.beginBlock();
    shownCount = 0;
    ppqPerSample = b.bpm / 60.0 / b.sampleRate;
    bpm = b.bpm;

    if (resetPending)
    {
        out.releaseAll (0);
        numPending = 0;
        resetPending = false;
        wasPlaying = false;
        freeRunning = false;
        entered.valid = played.valid = false;
        playhead = -1;
    }
}

void ArpEngine::trackTransport (const HostBlock& b) noexcept
{
    if (b.playing != wasPlaying)
    {
        out.releaseAll (0);
        restartPattern();
        // After a stop only a newly pressed key starts the free clock. Otherwise the
        // clip notes the host is about to release would cause a stray note.
        freeRunning = false;
        expectedPpq = b.ppq;
    }
    wasPlaying = b.playing;

    numSegments = 0;
    stepCursorValid = false;
    hasNextStep = false;
    stepSegment = 0;

    if (! b.playing)
        return;

    // Continue exactly where the last window ended, unless the host really jumped.
    windowStart = std::abs (b.ppq - expectedPpq) < continuityTolerance ? expectedPpq : b.ppq;

    segments[0] = { 0, b.ppq };
    numSegments = 1;

    const bool validLoop = b.looping && b.loopEnd - b.loopStart > 1.0e-3;
    int sample = 0;
    double ppq = b.ppq;

    while (validLoop && ppq < b.loopEnd && numSegments < maxSegments)
    {
        const int length = std::max (1, (int) std::ceil ((b.loopEnd - ppq) / ppqPerSample - 1.0e-6));
        if (sample + length > b.numSamples)
            break;

        const double overshoot = std::max (0.0, ppq + length * ppqPerSample - b.loopEnd);
        sample += length;
        ppq = b.loopStart + overshoot;

        if (sample == b.numSamples)
            break;
        segments[(size_t) numSegments++] = { sample, ppq };
    }

    const auto& last = segments[(size_t) numSegments - 1];
    blockEndPpq = sample == b.numSamples ? ppq
                                         : last.startPpq + (b.numSamples - last.startSample) * ppqPerSample;
    expectedPpq = blockEndPpq;
}

double ArpEngine::ppqAt (int sample) const noexcept
{
    int s = numSegments - 1;
    while (s > 0 && segments[(size_t) s].startSample > sample)
        --s;
    const auto& seg = segments[(size_t) s];
    return seg.startPpq + (sample - seg.startSample) * ppqPerSample;
}

void ArpEngine::findNextGridStep (const HostBlock& b, const ArpSettings& s) noexcept
{
    hasNextStep = false;

    for (; stepSegment < numSegments; ++stepSegment, stepCursorValid = false)
    {
        const auto& seg = segments[(size_t) stepSegment];
        const bool isLast = stepSegment == numSegments - 1;
        const int endSample = isLast ? b.numSamples : segments[(size_t) stepSegment + 1].startSample;

        double endPpq = seg.startPpq + (endSample - seg.startSample) * ppqPerSample;
        // Steps at or behind the loop end belong to the next pass.
        if (b.looping && seg.startPpq < b.loopEnd && (! isLast || blockEndPpq < seg.startPpq))
            endPpq = std::min (endPpq, b.loopEnd);

        if (! stepCursorValid)
        {
            // The wrap lands up to one sample behind the loop start; include it.
            segmentStart = (stepSegment == 0 ? windowStart : std::min (seg.startPpq, b.loopStart)) / s.stepLength - gridEpsilon;
            // One step earlier: with swing it may still be due.
            stepCursor = std::ceil (segmentStart) - 1.0;
            stepCursorValid = true;
        }

        for (;; stepCursor += 1.0)
        {
            const double position = stepCursor + swingOf (stepCursor, s);
            if (position < segmentStart)
                continue;
            if (position >= endPpq / s.stepLength - gridEpsilon)
                break;

            const auto offset = (int) std::lround ((position * s.stepLength - seg.startPpq) / ppqPerSample);
            nextStepSample = std::clamp (seg.startSample + offset, seg.startSample, endSample - 1);
            nextStepNumber = stepCursor;
            stepCursor += 1.0;
            hasNextStep = true;
            return;
        }
    }
}

void ArpEngine::enterStep (double number, const ArpSettings& s) noexcept
{
    if (shaking)
        shake = shaker.step (number, s.stepLength, bpm, s.mods);
    playhead = loop.index[(size_t) (std::lround (wrap ((double) stuttered (number, s), loop.length)) % loop.length)];
    enteredNumber = number;
}

void ArpEngine::playStep (int sample, double clockOfStep, double number, const ArpSettings& s) noexcept
{
    auto& r = shownSteps[(size_t) std::min (shownCount, (int) shownSteps.size() - 1)];
    shownCount = std::min (shownCount + 1, (int) shownSteps.size());
    r.sample = sample;
    r.offset = shaking ? shake.offset : std::array<float, numTargets> {};
    serve (s, loop, herd (s), treats, shaking ? shake : Shake {}, stuttered (number, s), r.serving);

    // At least one sample long, measured from the moment the note really starts.
    const double now = clock + sample * ppqPerSample;
    for (int i = 0; i < r.serving.count; ++i)
    {
        const auto& b = r.serving.bites[(size_t) i];
        const double at = clockOfStep + b.at * s.stepLength, release = at + b.length * s.stepLength;
        if (at <= now + 0.5 * ppqPerSample)
            out.noteOn (sample, b.pitch, b.velocity, std::max (now + ppqPerSample, release));
        else if (numPending < maxPending)
            pending[(size_t) numPending++] = { at, release, b.pitch, b.velocity };
    }
}

void ArpEngine::applyInput (const MidiIn& e, const HostBlock& b, const ArpSettings& s) noexcept
{
    const bool wasEmpty = held.size() == 0;
    held.handle (e);

    if (held.size() == 0)
    {
        if (freeRunning)
            playhead = -1;
        freeRunning = false;
        return;
    }

    if (e.type != MidiIn::Type::noteOn)
        return;

    const double now = clock + e.sample * ppqPerSample;
    if (b.playing || freeRunning)
        shaker.key (e.value);

    if (! b.playing)
    {
        if (! freeRunning)
        {
            restartPattern();
            freeRunning = true;
            freeNumber = 0.0;
            shaker.key (e.value);
            nextFreeStep = now;
        }
        return;
    }

    if (! wasEmpty)
        return;

    // First key, just missed the grid: play the step now instead of leaving a hole.
    const double position = ppqAt (e.sample) / s.stepLength;
    double number = std::floor (position + gridEpsilon);
    double late = position - number - swingOf (number, s);
    if (late < -gridEpsilon)
        return;                              // this step swings and is still to come
    late = std::max (0.0, late) * s.stepLength;

    const double limit = std::min (lateNoteSeconds * b.bpm / 60.0, 0.5 * s.stepLength);
    const double stepPpq = number * s.stepLength, stepClock = now - late;

    if (late < limit && ! isSame (played, stepPpq, stepClock, s.stepLength))
    {
        // Mark first: the regular step at this very sample must not double it.
        if (! isSame (entered, stepPpq, stepClock, s.stepLength))
        {
            enterStep (number, s);
            entered = { stepPpq, stepClock, true };
        }
        played = { stepPpq, stepClock, true };
        pendingLateStep = true;
        pendingLateSample = e.sample;
        pendingLateNumber = number;
        pendingLateClock = stepClock;
    }
}

void ArpEngine::process (const HostBlock& b, const ArpSettings& s, const MidiIn* in, int numIn) noexcept
{
    beginBlock (b);

    if (wasBypassed)
    {
        out.releaseAll (0);   // notes that were passed through while bypassed
        wasBypassed = false;
        wasPlaying = false;
    }

    held.setLatch (s.hold);
    shaking = Shaker::isActive (s.mods);
    loop = loopOf (s);
    for (size_t i = 0; i < treats.size(); ++i)
        if (clock >= treatEnds[i])
            treats[i] = 0;
    if (freeRunning && held.size() == 0)
    {
        freeRunning = false;
        playhead = -1;
    }

    trackTransport (b);
    pendingLateStep = false;

    if (b.numSamples <= 0)
    {
        for (int i = 0; i < numIn; ++i)
            applyInput (in[i], b, s);
        pendingLateStep = false;             // can't be rendered without samples
        return;
    }

    if (b.playing)
        findNextGridStep (b, s);

    int nextIn = 0;

    for (;;)
    {
        const int inSample = nextIn < numIn ? std::clamp (in[nextIn].sample, 0, b.numSamples - 1) : never;

        int offSample = never;
        const int offNote = out.nextRelease();
        if (offNote >= 0)
        {
            const double delta = std::ceil ((out.releaseTime (offNote) - clock) / ppqPerSample - 1.0e-6);
            if (delta < b.numSamples)
                offSample = std::max (0, (int) delta);
        }

        // Several may fall on one sample. They need an order of their own, or the block size would decide
        int pendingSample = never, due = -1;
        for (int i = 0; i < numPending; ++i)
        {
            const auto& p = pending[(size_t) i];
            const double delta = std::ceil ((p.at - clock) / ppqPerSample - 1.0e-6);
            if (delta >= b.numSamples)
                continue;
            const int sample = std::max (0, (int) delta);
            if (due < 0 || std::tie (sample, p.pitch, p.velocity) < std::tie (pendingSample, pending[(size_t) due].pitch, pending[(size_t) due].velocity))
            {
                due = i;
                pendingSample = sample;
            }
        }

        int stepSample = never;
        const double freeStepClock = nextFreeStep + (freeRunning ? swingOf (freeNumber, s) : 0.0) * s.stepLength;
        if (pendingLateStep)
        {
            stepSample = pendingLateSample;
        }
        else if (b.playing)
        {
            if (hasNextStep)
                stepSample = nextStepSample;
        }
        else if (freeRunning)
        {
            const double delta = std::ceil ((freeStepClock - clock) / ppqPerSample - 1.0e-6);
            if (delta < b.numSamples)
                stepSample = std::max (0, (int) delta);
        }

        const int now = std::min (std::min (inSample, pendingSample), std::min (offSample, stepSample));
        if (now == never)
            break;

        // Same sample: first the keys, then releases, then notes on their way, then the new step.
        if (inSample == now)
        {
            auto e = in[nextIn++];
            e.sample = now;
            applyInput (e, b, s);
        }
        else if (offSample == now)
        {
            out.noteOff (now, offNote);
        }
        else if (pendingSample == now)
        {
            const auto p = pending[(size_t) due];
            pending[(size_t) due] = pending[(size_t) --numPending];
            out.noteOn (now, p.pitch, p.velocity, std::max (clock + (now + 1) * ppqPerSample, p.release));
        }
        else if (pendingLateStep)
        {
            pendingLateStep = false;
            playStep (now, pendingLateClock, pendingLateNumber, s);
        }
        else if (b.playing)
        {
            const double stepClock = clock + now * ppqPerSample;
            const double stepPpq = nextStepNumber * s.stepLength;

            // If the host didn't wrap where its loop points said, the same step shows
            // up twice in a row. Play it once.
            if (! isSame (entered, stepPpq, stepClock, s.stepLength))
            {
                enterStep (nextStepNumber, s);
                entered = { stepPpq, stepClock, true };
            }
            if ((held.size() > 0 || s.jam) && ! isSame (played, stepPpq, stepClock, s.stepLength))
            {
                playStep (now, stepClock, nextStepNumber, s);
                played = { stepPpq, stepClock, true };
            }
            findNextGridStep (b, s);
        }
        else
        {
            enterStep (freeNumber, s);
            playStep (now, freeStepClock, freeNumber, s);
            freeNumber += 1.0;
            nextFreeStep += s.stepLength;
        }
    }

    clock += b.numSamples * ppqPerSample;
}

void ArpEngine::processBypassed (const HostBlock& b, const MidiIn* in, int numIn) noexcept
{
    beginBlock (b);
    playhead = -1;

    if (! wasBypassed)
    {
        out.releaseAll (0);
        numPending = 0;
        wasBypassed = true;
        freeRunning = false;
        held.setLatch (false);
    }

    for (int i = 0; i < numIn; ++i)
    {
        const bool wasHeld = held.contains (in[i].note);
        held.handle (in[i]);

        if (in[i].type == MidiIn::Type::noteOn)
            out.noteOn (in[i].sample, in[i].note, in[i].value, 1.0e300);
        else if (in[i].type == MidiIn::Type::noteOff && wasHeld && ! held.contains (in[i].note))
            out.noteOff (in[i].sample, in[i].note);
        else
            for (int n = 0; n < 128; ++n)
                if (out.isSounding (n) && ! held.contains (n))
                    out.noteOff (in[i].sample, n);
    }

    clock += b.numSamples * ppqPerSample;
}
}
