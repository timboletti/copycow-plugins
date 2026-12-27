# DSP architecture

```
input -> trim -+-> level for FOLLOW and HIT -> MILK-SHAKE -------+
               |                                                 v
               |   host position -> sequencer -> transition -> offsets  -> de-click
               |                                                 | control signals, per sample
               +-> 2x up -> drive -> SVF / ladder -> gate (dry / silence) -> 2x down -> mix -> output -> safety -> bypass
```

## Files

| File | Content |
| --- | --- |
| `Source/Core/Pattern.h` | Step data, lock-free A/B store, reproducible random numbers |
| `Source/Core/Sequencer.h` | Position to step: swing, direction, loop passes, probability |
| `Source/Core/Filter.h` | Saturation, state-variable filter, ladder, filter characters |
| `Source/Core/Engine.*` | Control signals, oversampling, mixing, transport handling |
| `Source/Core/milkshake.h`, `ModTargets.h` | MILK-SHAKE modulators (shared by the COPYCOW plugins) and the targets in this plugin |
| `Source/Core/Generators.*` | Randomize styles, variation (Amount), pattern names |
| `Source/OldModulation.h` | Converts LFO and envelope settings of versions up to 1.2 into MILK-SHAKE |
| `Source/PluginProcessor.*`, `PresetManager.*` | Host parameters, project state, presets, undo |
| `Source/UI/*` | Interface. `Theme.h` holds colours, fonts and geometry, `Widgets.h` the parts of the device. |
| `Tools/make_presets.py` | Source of the factory presets |

## Sequencer

The step is always calculated from the musical position, never counted. Loops, jumps and tempo changes therefore land on the right step. Step changes are sample-accurate. If a host does not split its buffer at the loop point, the engine wraps the position itself.

Probability and random directions use a hash of seed, step index and loop pass. The pass counter starts at 0 on play and rises at each loop. Each round differs, but a bounce from the same start point is always the same.

With Skip Muted, the counter runs over the active steps only. With "Step 1 On Play", the counter continues when the host loops, so odd cycles shift against the loop.

Drunk returns to step 1 every 64 steps. That keeps the random walk independent of where playback started.

## Filter

- **State-variable filter** (trapezoidal, zero delay). All outputs exist at once, so types are mixed over about 3 ms instead of switched. Morph can travel between types.
- **Resonance** has level-dependent damping: the louder the filter rings, the more it is damped. Damping never drops below a positive minimum, so the filter stays stable.
- **Ladder**: four zero-delay stages, 24 dB per octave, saturating input, resonance just below self-oscillation.
- **Characters** (Clean, Warm, Acid, Grit) are sets of numbers: damping, sharpness, asymmetry, clipping hardness, ladder headroom. They change overtones and resonance, not only the slope.
- **Oversampling**: 2x with linear-phase filters below 80 kHz, none above. Latency is reported to the host (49 samples at 44.1 and 48 kHz).
- **Safety** leaves everything up to 0 dBFS untouched and rounds peaks off below +3 dBFS.

## Control rate and smoothing

Targets are updated every 16 samples and at each step start, independent of the host buffer. Cutoff, resonance and drive then pass a 1.5 ms smoother at audio rate, including in Instant mode. Transition time is measured in musical position and follows tempo.

## MILK-SHAKE

The modulators run every 16 samples and write into a copy of the parameters. The parameters themselves never change, so nothing is written to the host's automation. A target without modulation keeps its exact value: with all depths at 0 the output is bit-identical to the plugin without it. Mix and Output use a 3 ms smoother instead of 10 ms while they are modulated.

A modulator that is switched off (`mod1On` and so on, new in 1.6) reaches the engine with depth and table fields at 0, see `silence` in `ModTargets.h`.

## Threads

The interface writes patterns to atomics; the audio thread reads them. There are no locks or memory allocations in the audio callback (checked by a test). Generators and presets run on the message thread. The interface polls the display values 30 times a second and has no influence on timing.
