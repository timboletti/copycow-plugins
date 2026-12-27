# Architecture

`Source/ParamDefs.*` holds one table with every parameter: id, name, range, unit, tooltip, group. Host, interface, randomizer and presets all read it.

| Module | File |
| --- | --- |
| Oscillator engine, pseudo saw | `dsp/Oscillator.h` |
| Original modes A to F | `dsp/SyncussionModes.h` |
| Pitch envelope (EG1), hit envelope (EG2) | `dsp/Envelopes.h` |
| WIDTH filter, second filter | `dsp/Filters.h` |
| LFO, S/H source, LFO 2 | `dsp/Lfo.h` |
| Trigger, voices, S/H, extended synthesis, channel output | `dsp/Channel.h` |
| Two channels, note routing, master | `dsp/Engine.h` |
| Randomizer | `Randomizer.*` |
| Presets | `PresetManager.*`, `FactoryPresets.*` (generated from `docs/presets.txt`) |
| Plugin and interface | `PluginProcessor.*`, `PluginEditor.*`, `ui/` |

## Signal path of a channel
oscillators and noise -> WIDTH filter -> *second filter* -> amplifier -> decimation -> *saturation* -> *clip* -> OUTPUT -> pan, *spread*

Parts in italics are extras the original did not have. A test checks for all six modes that the output with neutral extras equals the engine with the extras left out (difference below 1e-6).

## Real time
- Voices run at 4x (44.1 / 48 kHz), 2x (88.2 / 96 kHz) or 1x (176.4 / 192 kHz). Latency is reported to the host: 11, 7 or 0 samples.
- No allocation and no lock in the audio callback (tested by counting allocations). Denormals are flushed.
- Continuous parameters are smoothed over 6 to 10 ms. Notes are sample-accurate. Automation is read once per audio block, then smoothed.
- MIDI CCs are collected on the audio thread and turned into host parameter changes on the message thread, at most 60 times a second.

## Randomizer
Every roll is rendered silently for 0.6 s and rolled again if it would be inaudible. It writes ordinary parameter values through the host's gesture calls.
