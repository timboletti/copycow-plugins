#include "ArpEngine.h"
#include <algorithm>
#include <cmath>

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

int ArpEngine::pitchOf (const HeldNotes& chord, int degree) noexcept
{
    const int size = chord.size();
    if (size == 0 || degree < 0)
        return -1;

    // A single key would climb five octaves; keep it within three.
    const int d = size == 1 ? degree % 3 : degree;
    int pitch = chord.note (d % size) + 12 * (d / size);
    while (pitch > 127)
        pitch -= 12;
    return pitch;
}

int ArpEngine::indexOf (double number) const noexcept
{
    return loop[(size_t) (std::lround (wrap (number, loopLength)) % loopLength)];
}

/** Delay of a step in steps. Every second one swings. */
double ArpEngine::swingOf (double number, const ArpSettings& s) noexcept
{
    if (std::lround (wrap (number, 2.0)) % 2 == 0)
        return 0.0;
    if (! shaking)
        return 0.5 * s.swing;

    auto& p = placed[(size_t) std::lround (wrap (number, 4.0)) % placed.size()];
    if (! p.valid || std::abs (p.number - number) > 0.5 || std::abs (clock - p.clock) > 4.0 * s.stepLength + 1.0)
    {
        auto ahead = shaker;
        const float moved = ahead.step (number, s.stepLength, bpm, s.mods).offset[targetSwing];
        p = { number, 0.5 * std::clamp (s.swing + moved, 0.0, 1.0), clock, true };
    }
    return p.swing;
}

void ArpEngine::prepareBase (const ArpSettings& s) noexcept
{
    base = s.steps;
    if (s.style != 0)
    {
        std::array<float, numSteps> dice {};
        if (s.style == (int) Style::dice)
            for (int i = 0; i < numSteps; ++i)
                dice[(size_t) i] = marbles.melody (i);
        applyStyle (base, (Style) s.style, held, dice);
    }

    loopLength = 0;
    for (int i = 0; i < numSteps; ++i)
        if (! s.skip || base[(size_t) i].degree >= 0)
            loop[(size_t) loopLength++] = (uint8_t) i;
    if (loopLength == 0)
    {
        loop[0] = 0;
        loopLength = 1;
    }
}

Step ArpEngine::shape (const ArpSettings& s, int index, const Shake& by, double& gate, bool* byMarble) const noexcept
{
    const auto& drawn = base[(size_t) index];
    auto step = drawn;
    if (s.marble && ! (s.skip && drawn.degree < 0))
        step = marbles.get (base, index, std::clamp (s.wild + by.offset[targetWild], 0.0, 1.0));
    if (byMarble != nullptr)
        *byMarble = step != drawn;

    if (shaking && step.degree >= 0)
    {
        step.degree   = std::clamp (step.degree + (int) std::lround (by.offset[targetNote] * 10.0f), 0, numDegrees - 1);
        step.velocity = std::clamp (step.velocity + (int) std::lround (by.offset[targetVelocity] * 126.0f), 1, 127);
        step.chance   = std::clamp (step.chance + (int) std::lround (by.offset[targetChance] * 100.0f), 0, 100);
    }
    gate = (shaking ? std::clamp (s.gate + by.offset[targetGate], 0.01, 1.0) : s.gate) * step.length * 0.01;
    return step;
}

void ArpEngine::preview (const ArpSettings& s, Preview& p) const noexcept
{
    p.base = p.heard = base;
    p.loopLength = loopLength;
    p.marbles = 0;
    p.shake = shake;
    const auto now = [&] (double knob, Target t) { return (float) std::clamp (knob + (shaking ? shake.offset[(size_t) t] : 0.0f), 0.0, 1.0); };
    p.now = { now (s.gate, targetGate), now (s.swing, targetSwing), now (s.wild, targetWild), now (s.memory, targetMemory) };

    auto ahead = shaker;
    for (int k = 0; k < loopLength; ++k)
    {
        // The step under the playhead first, then the ones to come
        const double number = enteredNumber + k;
        const int index = indexOf (number);
        const auto by = ! shaking ? Shake {} : k == 0 ? shake : ahead.step (number, s.stepLength, bpm, s.mods);
        double gate = 0;
        bool rolled = false;
        auto step = shape (s, index, by, gate, &rolled);
        if (shaking && step.degree >= 0)
            step.length = std::clamp ((int) std::lround (gate / s.gate * 100.0), 5, 200);
        p.marbles += rolled ? 1 : 0;
        p.heard[(size_t) index] = step;
    }
}

bool ArpEngine::isSame (const Mark& m, double ppq, double clockOfStep, double stepLength) noexcept
{
    return m.valid && std::abs (m.ppq - ppq) < 1.0e-6 && std::abs (clockOfStep - m.clock) < 0.75 * stepLength;
}

void ArpEngine::restartPattern (const ArpSettings& s) noexcept
{
    marbles.restart (s.seed);
    roundStarted = false;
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
    ppqPerSample = b.bpm / 60.0 / b.sampleRate;
    bpm = b.bpm;

    if (resetPending)
    {
        out.releaseAll (0);
        resetPending = false;
        wasPlaying = false;
        freeRunning = false;
        entered.valid = played.valid = false;
        playhead = -1;
    }
}

void ArpEngine::trackTransport (const HostBlock& b, const ArpSettings& s) noexcept
{
    if (b.playing != wasPlaying)
    {
        out.releaseAll (0);
        restartPattern (s);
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
    const int index = indexOf (number);
    if (shaking)
        shake = shaker.step (number, s.stepLength, bpm, s.mods);

    // A new round begins whenever the pattern starts over, also after a loop jump.
    if (roundStarted && index <= playhead)
    {
        marbles.nextRound (s.seed, shaking ? std::clamp (s.memory + shake.offset[targetMemory], 0.0, 1.0) : s.memory);
        if (s.style == (int) Style::dice)
            prepareBase (s);
    }
    roundStarted = true;
    playhead = index;
    enteredNumber = number;
}

void ArpEngine::playStep (int sample, double clockOfStep, int index, const ArpSettings& s) noexcept
{
    double gate = 0;
    const auto step = shape (s, index, shake, gate);
    const int pitch = pitchOf (held, step.degree);
    if (pitch < 0 || marbles.dice (index) * 100.0f >= (float) step.chance)
        return;

    // The keys keep their dynamics: played at 100, the step sounds as drawn.
    const int size = held.size();
    const int keyVelocity = held.velocity ((size == 1 ? 0 : step.degree) % size);
    const int velocity = std::clamp ((step.velocity * keyVelocity + 50) / 100, 1, 127);

    // At least one sample long, measured from the moment the note really starts.
    const double earliest = clock + (sample + 1) * ppqPerSample;
    out.noteOn (sample, pitch, velocity,
                std::max (earliest, clockOfStep + gate * s.stepLength));
}

void ArpEngine::applyInput (const MidiIn& e, const HostBlock& b, const ArpSettings& s) noexcept
{
    const bool wasEmpty = held.size() == 0;
    held.handle (e);
    if (s.style != 0)
        prepareBase (s);                     // the melody runs through the new chord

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
            restartPattern (s);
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
        const int index = indexOf (number);
        if (! isSame (entered, stepPpq, stepClock, s.stepLength))
        {
            enterStep (number, s);
            entered = { stepPpq, stepClock, true };
        }
        played = { stepPpq, stepClock, true };
        pendingLateStep = true;
        pendingLateSample = e.sample;
        pendingLateIndex = index;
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
    prepareBase (s);
    if (freeRunning && held.size() == 0)
    {
        freeRunning = false;
        playhead = -1;
    }

    trackTransport (b, s);
    pendingLateStep = false;
    if (marbles.currentSeed() != s.seed)
        marbles.restart (s.seed);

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

        const int now = std::min (inSample, std::min (offSample, stepSample));
        if (now == never)
            break;

        // Same sample: first the keys, then releases, then the new step.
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
        else if (pendingLateStep)
        {
            pendingLateStep = false;
            playStep (now, pendingLateClock, pendingLateIndex, s);
        }
        else if (b.playing)
        {
            const double stepClock = clock + now * ppqPerSample;
            const double stepPpq = nextStepNumber * s.stepLength;
            const int index = indexOf (nextStepNumber);

            // If the host didn't wrap where its loop points said, the same step shows
            // up twice in a row. Play it once.
            if (! isSame (entered, stepPpq, stepClock, s.stepLength))
            {
                enterStep (nextStepNumber, s);
                entered = { stepPpq, stepClock, true };
            }
            if (held.size() > 0 && ! isSame (played, stepPpq, stepClock, s.stepLength))
            {
                playStep (now, stepClock, index, s);
                played = { stepPpq, stepClock, true };
            }
            findNextGridStep (b, s);
        }
        else
        {
            enterStep (freeNumber, s);
            playStep (now, freeStepClock, playhead, s);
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
