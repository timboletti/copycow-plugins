#include "Engine.h"

namespace fs
{
void Engine::prepare (double sampleRate, int maxBlockSize, bool hqOn)
{
    rate = sampleRate > 0 ? sampleRate : 44100.0;
    maxBlock = std::max (1, maxBlockSize);

    // Normal: 2x, and none at 88.2 kHz and above. HQ: 8x, 4x and 2x, so the filter always runs at 352.8 kHz or more
    // (from 44.1 kHz up).
    const size_t orders[] = { rate < 80000.0 ? 1u : 0u, rate < 80000.0 ? 3u : rate < 160000.0 ? 2u : 1u };
    for (size_t q = 0; q < 2; ++q)
    {
        factors[q] = 1 << orders[q];
        oversamplers[q] = std::make_unique<juce::dsp::Oversampling<float>> (
            2, orders[q], juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        oversamplers[q]->initProcessing ((size_t) maxBlock);
        latencies[q] = juce::roundToInt (oversamplers[q]->getLatencyInSamples());
    }
    hq = hqOn;

    wet.setSize (2, maxBlock);
    dryDelay.setSize (2, std::max (latencies[0], latencies[1]) + maxBlock + 1);
    controls.resize ((size_t) maxBlock);
    reset();
}

void Engine::reset()
{
    for (auto& o : oversamplers) if (o) o->reset();
    swapFade = 1.0f; swapHold = 0;
    dryDelay.clear();
    delayPos = 0;
    for (auto& f : filters) f.prepare (rate * factors[hq ? 1 : 0]);
    sequencer.restart();
    wasPlaying = false; first = true; frozen = true;
    freeSteps = 0; tickCounter = 0;
    shaker.prepare (kNumOwnTargets);
    sinceShake = 0; followPeak = 0.0f; heldValid = false; known = {};
}

/** Moves the modulators and writes the result into `live`. Untouched targets keep their exact value,
    so with all depths at 0 the plugin sounds as it does without MILKSHAKE. */
void Engine::applyModulation (const EngineParams& p, float seconds)
{
    shaker.process (seconds, p.mod, { wasPlaying, position, transport.bpm }, followPeak);
    display.level.store (std::max (followPeak, display.level.load (std::memory_order_relaxed) * std::exp (-seconds / 0.12f)), std::memory_order_relaxed);
    followPeak = 0.0f;
    live = p;

    static const float skew = std::log (0.5f) / std::log (39.0f / 499.0f);      // same curve as the Release knob
    const auto move = [this] (int which, float normalised, auto&& write)
    {
        const bool moved = moves (which);
        const float v = moved ? shaker.apply (which, normalised) : normalised;
        if (moved) write (v);
        display.modded[(size_t) which].store (v, std::memory_order_relaxed);
    };
    move (mtCutoff,    (p.cutoffOffsetSt + 60.0f) / 120.0f, [this] (float v) { live.cutoffOffsetSt = v * 120.0f - 60.0f; });
    move (mtResonance, (p.resonanceOffset + 1.0f) * 0.5f,   [this] (float v) { live.resonanceOffset = v * 2.0f - 1.0f; });
    move (mtDrive,     (p.driveOffset + 1.0f) * 0.5f,       [this] (float v) { live.driveOffset = v * 2.0f - 1.0f; });
    move (mtMorph,     p.morph,                             [this] (float v) { live.morph = v; });
    move (mtGlide,     p.glide,                             [this] (float v) { live.glide = v; });
    move (mtRelease,   std::pow (std::max (0.0f, (p.releaseMs - 1.0f) / 499.0f), skew),
                                                            [this] (float v) { live.releaseMs = 1.0f + 499.0f * std::pow (v, 1.0f / skew); });
    move (mtMix,       p.mix,                               [this] (float v) { live.mix = v; });
    move (mtOutput,    (p.outputDb + 24.0f) / 48.0f,        [this] (float v) { live.outputGain = std::pow (10.0f, (v * 48.0f - 24.0f) * 0.05f); });
    move (mtInput,     (p.inputDb + 24.0f) / 48.0f,         [this] (float v) { live.inputGain = std::pow (10.0f, (v * 48.0f - 24.0f) * 0.05f); });
    move (mtSwing,     (p.seq.swing - 0.5f) * 4.0f,         [this] (float v) { live.seq.swing = 0.5f + 0.25f * v; });
    move (mtLength,    (float) (p.seq.length - 1) / 15.0f,  [this] (float v) { live.seq.length = 1 + (int) std::lround (v * 15.0f); });
    if (p.freeRunning)
    {
        static const float freeSkew = std::log (0.5f) / std::log (4.9f / 39.9f);    // same curve as the Rate knob without HOST SYNC
        move (mtRate, std::pow (std::max (0.0f, (p.freeRateHz - 0.1f) / 39.9f), freeSkew), [this] (float v) { live.freeRateHz = 0.1f + 39.9f * std::pow (v, 1.0f / freeSkew); });
    }
    else
    {
        // The knob runs through a list of note values, so the shaken step is worked out in notes and only shown on the knob
        if (moves (mtRate)) live.seq.stepBeats = shakenStep (p.seq.stepBeats, shaker.offset (mtRate));
        display.modded[(size_t) mtRate].store ((float) stepNoteFor (live.seq.stepBeats) / (float) (kNumStepNotes - 1), std::memory_order_relaxed);
    }
    for (int i = 0; i < milkshake::kMods; ++i) display.modOut[(size_t) i].store (shaker.out[i].load (std::memory_order_relaxed), std::memory_order_relaxed);
}

Engine::Voice Engine::readStep (const PatternStore& store, int i, float& chance, float& gateLength) const noexcept
{
    const Step a = store.get (0, i), b = store.get (1, i);
    const float m = effectiveMorph;
    const auto mixf = [m] (float x, float y) { return x + (y - x) * m; };

    // On/off and probability morph together: a step that exists only in B fades in as "more and more often".
    chance     = mixf (a.enabled ? a.probability : 0.0f, b.enabled ? b.probability : 0.0f);
    gateLength = mixf (a.gate, b.gate);
    return { mixf (a.cutoff, b.cutoff), mixf (a.resonance, b.resonance), mixf (a.drive, b.drive),
             TypeMix::lerp (TypeMix::of (a.type), TypeMix::of (b.type), m) };
}

void Engine::beginStep (const EngineParams& p, const PatternStore& store)
{
    const int step = sequencer.currentStep();
    float chance = 1, gateLength = 1;
    readStep (store, step, chance, gateLength);
    stepPlays = chance > 0.0f && sequencer.shouldPlay (chance);
    glideFrom = base;
    if (stepPlays) heldStep = step;     // a skipped step leaves the filter where it was
    display.step.store (step, std::memory_order_relaxed);
    display.stepPlays.store (stepPlays, std::memory_order_relaxed);
    juce::ignoreUnused (p);
}

void Engine::updateTargets (const EngineParams& p, const PatternStore& store, double progress, bool running)
{
    effectiveMorph = p.morph;

    if (! running) heldStep = std::clamp (p.auditionStep, 0, kNumSteps - 1);

    float chance = 1, gateLength = 1;
    const Voice goal = readStep (store, heldStep, chance, gateLength);

    // Transition between steps, measured in musical position so it follows tempo changes.
    float t = 1.0f;
    if (running && ! first)
    {
        const float span = p.transition == Transition::Smooth ? 0.5f * p.glide
                         : p.transition == Transition::Glide  ? p.glide : 0.0f;
        if (span > 0.001f) t = std::min (1.0f, (float) progress / span);
        if (p.transition == Transition::Smooth) t = t * t * (3.0f - 2.0f * t);
    }
    if (t >= 1.0f) base = goal;
    else base = { glideFrom.cutoff    + (goal.cutoff    - glideFrom.cutoff)    * t,
                  glideFrom.resonance + (goal.resonance - glideFrom.resonance) * t,
                  glideFrom.drive     + (goal.drive     - glideFrom.drive)     * t,
                  TypeMix::lerp (glideFrom.mix, goal.mix, t) };

    target.cutoff    = std::clamp (base.cutoff + p.cutoffOffsetSt / 119.59f, 0.0f, 1.0f);
    target.resonance = std::clamp (base.resonance + p.resonanceOffset, 0.0f, 1.0f);
    target.drive     = std::clamp (base.drive + p.driveOffset, 0.0f, 1.0f);
    target.mix       = base.mix;

    if (! running || p.rest == RestMode::Hold) targetGate = 1.0f;
    else targetGate = stepPlays && (gateLength >= 0.995f || progress < (double) gateLength) ? 1.0f : 0.0f;

    const float settle = first ? 1.0f : pole (15.0) * (float) kTick;
    character.approach (Character::of (p.character), settle);
    if (hq)
    {
        hqCharacter.approach (HqCharacter::of (p.character), settle);
        hqSvf    += (HqCharacter::svfMatch (p.character) - hqSvf) * settle;
        hqLadder += (HqCharacter::ladderMatch (p.character, smooth.resonance) - hqLadder) * settle;
    }

    display.cutoff.store (target.cutoff, std::memory_order_relaxed);
    display.morph.store (effectiveMorph, std::memory_order_relaxed);
    display.running.store (running, std::memory_order_relaxed);
}

void Engine::process (juce::AudioBuffer<float>& buffer, int channels, const EngineParams& p,
                      const Transport& host, const PatternStore& store)
{
    const int total = buffer.getNumSamples();
    channels = std::min ({ channels, buffer.getNumChannels(), 2 });
    if (total == 0 || channels == 0 || oversamplers[0] == nullptr) return;

    transport = host;
    if (! (transport.bpm > 1.0 && transport.bpm < 2000.0)) transport.bpm = 120.0;
    increment = transport.bpm / (60.0 * rate);

    if (resetRequested.exchange (false)) { freeSteps = 0; sequencer.requestResync(); }

    if (host.available && host.playing)
    {
        if (! wasPlaying)
        {
            if (! p.freeRunning)
            {
                sequencer.restart();
                if (p.restartOnPlay) sequencer.requestResync();
            }
        }
        else if (host.ppq < expectedPpq - 0.01 && ! p.freeRunning)
            sequencer.nextPass (p.restartOnPlay);      // host looped or was moved back
        position = host.ppq;
    }
    wasPlaying = host.available && host.playing;

    for (int start = 0; start < total; start += maxBlock)
        processChunk (buffer, start, std::min (maxBlock, total - start), channels, p, store);

    expectedPpq = position;
}

void Engine::processChunk (juce::AudioBuffer<float>& buffer, int start, int n, int channels,
                           const EngineParams& p, const PatternStore& store)
{
    // Quality changes while nothing is heard: fade out, swap, wait until the new path has filled, fade in.
    if (p.hq != hq && (first || swapFade <= 0.0f))
    {
        hq = p.hq;
        const size_t q = hq ? 1 : 0;
        oversamplers[q]->reset();
        for (auto& f : filters) f.prepare (rate * factors[q]);
        hqCharacter.approach (HqCharacter::of (p.character), 1.0f);
        hqSvf = HqCharacter::svfMatch (p.character); hqLadder = HqCharacter::ladderMatch (p.character, smooth.resonance);
        if (! first) swapHold = latencies[q] + (int) (0.005 * rate);
    }
    if (known.hq != hq) { known = {}; known.hq = hq; }
    auto& oversampling = *oversamplers[hq ? 1 : 0];
    const int latency = latencies[hq ? 1 : 0], osFactor = factors[hq ? 1 : 0];
    const auto& shapeOf = hq ? hqCharacter.base : character;

    // Host sync follows the transport. Without any host position (standalone) an internal clock runs.
    const bool running = p.run && (p.freeRunning || ! transport.available || transport.playing);
    const bool wrapLoop = wasPlaying && transport.looping && transport.loopEnd > transport.loopStart + 0.001
                          && position < transport.loopEnd;

    auto seq = p.seq;
    if (p.freeRunning) seq.stepBeats = 1.0;
    if (p.skipMuted)
    {
        const int heardMost = p.morph < 0.5f ? 0 : 1;    // the pattern that dominates decides which steps exist
        seq.playMask = 0;
        for (int i = 0; i < kNumSteps; ++i) if (store.get (heardMost, i).enabled) seq.playMask |= 1u << i;
    }
    if (! heldValid) display.cycle.store (cycleLength (seq), std::memory_order_relaxed);

    const float cFast = pole (1.5), cGain = pole (10.0), cMix = pole (2.5);
    const float cOpen = pole (1.0), cSwift = pole (3.0);
    float cRelease = pole (std::max (1.0f, live.releaseMs)), cMixNow = std::abs (shaker.offset (mtMix)) > 1.0e-6f ? cSwift : cGain,
          cOutNow = std::abs (shaker.offset (mtOutput)) > 1.0e-6f ? cSwift : cGain;
    const float restDryTarget = p.rest == RestMode::Silence ? 0.0f : 1.0f;
    const float osRate = (float) (rate * osFactor), maxHz = std::min (20000.0f, 0.45f * osRate);

    float* io[2] = { buffer.getWritePointer (0, start), channels > 1 ? buffer.getWritePointer (1, start) : nullptr };
    float* w[2]  = { wet.getWritePointer (0), wet.getWritePointer (1) };
    bool usesSvf = false, usesLadder = false;

    // ---- 1. control signals ------------------------------------------------------------
    for (int i = 0; i < n; ++i)
    {
        if (moves (mtInput)) inGain += (live.inputGain - inGain) * cSwift;
        else inGain += (p.inputGain - inGain) * cGain;
        if (first) inGain = p.inputGain;

        float peak = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float x = std::isfinite (io[ch][i]) ? io[ch][i] : 0.0f;
            io[ch][i] = x;
            w[ch][i] = x * inGain;
            peak = std::max (peak, std::abs (w[ch][i]));
        }
        followPeak = std::max (followPeak, std::min (1.0f, peak * p.followGain));

        seqBeats = p.freeRunning ? freeSteps : position;
        bool newStep = false;
        if (running)
        {
            // Modulated step rate, swing and length take effect at the next step, so no step is cut or played twice
            const bool shaken = moves (mtSwing) || moves (mtLength) || (moves (mtRate) && ! p.freeRunning);
            if (! shaken) heldValid = false;
            else if (! heldValid || sequencer.due (seqBeats))
            {
                heldSeq = seq; heldValid = true;
                if (moves (mtSwing))  heldSeq.swing = live.seq.swing;
                if (moves (mtRate) && ! p.freeRunning) heldSeq.stepBeats = live.seq.stepBeats;
                if (moves (mtLength)) { heldSeq.length = live.seq.length; heldSeq.barBeats = p.freeRunning ? 16.0 : heldSeq.stepBeats > 6.0 ? 16.0 * heldSeq.stepBeats : 4.0; }      // starts over with every bar
            }
            newStep = sequencer.advance (seqBeats, shaken ? heldSeq : seq);
            if (newStep)
            {
                beginStep (p, store);
                if (shaken) display.cycle.store (cycleLength (heldSeq), std::memory_order_relaxed);
                // Landing in the middle of a longer step is no hit: DICE on RATE would trigger itself
                const bool lands = shaken && sequencer.currentSlot().start < seqBeats - 2.0 * (p.freeRunning ? live.freeRateHz / rate : increment);
                if (stepPlays && ! lands) shaker.hit();
            }
        }

        if (newStep || first || --tickCounter <= 0)
        {
            tickCounter = kTick;
            applyModulation (p, (float) ((double) std::max (1, sinceShake) / rate));
            sinceShake = 0;
            cRelease = pole (std::max (1.0f, live.releaseMs));
            cMixNow = std::abs (shaker.offset (mtMix)) > 1.0e-6f ? cSwift : cGain;
            cOutNow = std::abs (shaker.offset (mtOutput)) > 1.0e-6f ? cSwift : cGain;
            updateTargets (live, store, sequencer.progress (seqBeats), running);
        }
        ++sinceShake;

        if (first)
        {
            smooth = target; gate = targetGate; restDry = restDryTarget;
            outGain = live.outputGain; mix = live.mix; bypassFade = p.bypass ? 1.0f : 0.0f; safety = p.safety ? 1.0f : 0.0f;
            first = false;
        }

        smooth.cutoff    += (target.cutoff    - smooth.cutoff)    * cFast;
        smooth.resonance += (target.resonance - smooth.resonance) * cFast;
        smooth.drive     += (target.drive     - smooth.drive)     * cFast;
        smooth.mix.lp     += (target.mix.lp     - smooth.mix.lp)     * cMix;
        smooth.mix.hp     += (target.mix.hp     - smooth.mix.hp)     * cMix;
        smooth.mix.bp     += (target.mix.bp     - smooth.mix.bp)     * cMix;
        smooth.mix.ladder += (target.mix.ladder - smooth.mix.ladder) * cMix;
        gate    += (targetGate - gate) * (targetGate > gate ? cOpen : cRelease);
        restDry += (restDryTarget - restDry) * cGain;

        auto& c = controls[(size_t) i];
        const float r = smooth.resonance, d = smooth.drive;
        // Between two steps nothing moves: then the last result is still right, bit for bit
        if (! same (known.cutoff, smooth.cutoff) || ! same (known.maxHz, maxHz))
        {
            known.cutoff = smooth.cutoff; known.maxHz = maxHz;
            const float hertz = std::min (normToHz (smooth.cutoff), maxHz);
            known.g = std::tan (3.14159265f * hertz / osRate);
            if (hq) known.tuned = LadderTuning::at (hertz, osRate);
        }
        if (! same (known.resonance, r) || ! same (known.minK, shapeOf.minK))
        {
            known.resonance = r; known.minK = shapeOf.minK;
            known.k = 1.4142f * std::exp2 (std::log2 (shapeOf.minK / 1.4142f) * r);
            known.bpGain = std::pow (known.k, 0.65f);
        }
        if (! same (known.drive, d))
        {
            known.drive = d;
            known.driveGain = std::exp2 (d * 5.0f);
            known.driveComp = 1.0f / (1.0f + 2.4f * (1.0f - std::exp (-(known.driveGain - 1.0f) * 0.667f)));
        }
        c.g       = known.g;
        c.k       = known.k;
        c.ladderK = 3.9f * r;
        c.bpGain  = known.bpGain;
        c.comp    = 1.0f / (1.0f + 0.45f * r * r);
        c.driveAmount = std::min (1.0f, d * 8.0f);
        c.driveGain   = known.driveGain;
        c.driveComp   = known.driveComp;
        c.gate = gate;
        outGain += (live.outputGain - outGain) * cOutNow;
        mix     += (live.mix - mix) * cMixNow;
        c.wetMix = mix; c.outGain = outGain;
        c.restDry = restDry;
        c.mix = smooth.mix;
        if (hq)
        {
            c.hqG = known.tuned.g; c.hqK = known.tuned.k * hqCharacter.resonance * std::min (1.0f, r);
            c.hqSvf = hqSvf; c.hqLadder = hqLadder;
        }
        usesSvf    |= std::abs (c.mix.lp) + std::abs (c.mix.hp) + std::abs (c.mix.bp) > 1.0e-4f;
        usesLadder |= std::abs (c.mix.ladder) > 1.0e-4f;

        // ---- advance clocks
        position += increment;
        if (wrapLoop && position >= transport.loopEnd)   // host that does not split its buffer at the loop point
        {
            position -= transport.loopEnd - transport.loopStart;
            if (! p.freeRunning) sequencer.nextPass (p.restartOnPlay);
        }
        if (p.freeRunning && running) freeSteps += (moves (mtRate) ? live.freeRateHz : p.freeRateHz) / rate;
    }

    // ---- 2. filter at the oversampled rate ---------------------------------------------
    juce::dsp::AudioBlock<float> block (wet.getArrayOfWritePointers(), 2, (size_t) n);
    if (channels < 2) wet.clear (1, 0, n);
    if (bypassFade < 0.9999f || ! p.bypass)
    {
        auto up = oversampling.processSamplesUp (block);
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& f = filters[(size_t) ch];
            auto* d = up.getChannelPointer ((size_t) ch);
            if (hq)
                for (int i = 0; i < n; ++i)
                {
                    const auto& c = controls[(size_t) i];
                    for (int o = 0; o < osFactor; ++o)
                    {
                        float& s = d[i * osFactor + o];
                        const float driven = ChannelFilter::colour (f.saturate (s, c, hqCharacter.base), hqCharacter);
                        float y = 0.0f;
                        if (usesSvf)    y += f.svf (driven, c, hqCharacter.base) * c.hqSvf;
                        if (usesLadder) y += f.hqLadder (driven, c, hqCharacter) * c.hqLadder;
                        s = y * c.gate + s * (1.0f - c.gate) * c.restDry;
                    }
                }
            else for (int i = 0; i < n; ++i)
            {
                const auto& c = controls[(size_t) i];
                for (int o = 0; o < osFactor; ++o)
                {
                    float& s = d[i * osFactor + o];
                    const float driven = f.saturate (s, c, character);
                    float y = 0.0f;
                    if (usesSvf)    y += f.svf (driven, c, character);
                    if (usesLadder) y += f.ladder (driven, c, character);
                    s = y * c.gate + s * (1.0f - c.gate) * c.restDry;
                }
            }
            if (! usesSvf) f.resetSvf();
            if (! usesLadder) f.resetLadder();
            if (! f.healthy()) { f.reset(); juce::FloatVectorOperations::clear (d, n * osFactor); }
        }
        oversampling.processSamplesDown (block);
    }

    // ---- 3. mix, output, bypass --------------------------------------------------------
    const int size = dryDelay.getNumSamples();
    const float bypassTarget = p.bypass ? 1.0f : 0.0f, safetyTarget = p.safety ? 1.0f : 0.0f;
    const bool swapping = p.hq != hq || swapHold > 0 || swapFade < 1.0f;
    const float swapStep = (float) (1.0 / (0.004 * rate));
    float caught = 0.0f;
    float inNow = inGain;   // smoothed input trim is also applied to the dry part of Mix
    for (int i = 0; i < n; ++i)
    {
        const float mixNow = controls[(size_t) i].wetMix, outNow = controls[(size_t) i].outGain;
        bypassFade += (bypassTarget - bypassFade) * cGain;
        safety     += (safetyTarget - safety) * cGain;
        if (swapping)
        {
            if (swapHold > 0) --swapHold;
            else swapFade = std::clamp (swapFade + (p.hq != hq ? -swapStep : swapStep), 0.0f, 1.0f);
        }
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* ring = dryDelay.getWritePointer (ch);
            ring[delayPos] = io[ch][i];
            const float dry = ring[(delayPos - latency + size) % size];
            float y = (dry * inNow * (1.0f - mixNow) + w[ch][i] * mixNow) * outNow;

            // Safety: untouched up to 0 dBFS, then a soft knee towards +3 dBFS.
            const float a = std::abs (y);
            if (a > 1.0f)
            {
                caught = std::max (caught, a - 1.0f);
                y += safety * (std::copysign (1.0f + 0.4125f * softClip ((a - 1.0f) / 0.4125f), y) - y);
            }

            io[ch][i] = y + (dry - y) * bypassFade;
            if (swapping) io[ch][i] *= swapFade;
        }
        delayPos = (delayPos + 1) % size;
    }
    if (caught > 0.0f && p.safety && ! p.bypass)
        display.safety.store (std::max (display.safety.load (std::memory_order_relaxed), std::min (1.0f, 0.5f + 2.0f * caught)), std::memory_order_relaxed);
    if (p.bypass && bypassFade > 0.9999f)
    {
        bypassFade = 1.0f;
        for (auto& f : filters) f.reset();
        oversampling.reset();
    }
}
} // namespace fs
