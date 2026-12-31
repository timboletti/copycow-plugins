# CC ELECTRIC-COWBELL 2.8.0

*Zappel Beeple Blub Blub Boink*

Formerly ZAPSTOCK. The internal plugin codes are unchanged, so projects made with ZAPSTOCK load it; remove the old ZAPSTOCK files. Presets are copied over on first start.

Two-channel percussion synthesizer after the Pearl Syncussion SY-1 of 1979. VST3 and AU for macOS on Apple Silicon and Intel. No samples.

![Metal look](docs/screenshots/metall.png)

Wood, cowhide and the open MILK-SHAKE drawer: `docs/screenshots/`. German manual: `docs/ANLEITUNG.txt`.

Not made or endorsed by Pearl or Behringer. "Syncussion" is their name; consider renaming the preset category "Classic Syncussion" before selling the plugin.

## Status
| | |
| --- | --- |
| Engine, interface, presets, randomizer | done |
| Engine and plugin tests, pluginval at strictness 10 (VST3) | passed **on Linux** |
| macOS build (VST3, AU, Apple Silicon and Intel) | done, cross-compiled with clang 19 against Apple's SDK 15.5, ad-hoc signed |
| Ableton Live on Apple Silicon | in use |
| `auval`, Intel Macs | **not tested yet**; `scripts/build_mac.sh` runs `auval` |

## Build on macOS
`scripts/build_mac.sh` builds, tests and packs everything into `dist/`; with `--no-install` it leaves your plug-in folders alone. By hand: Apple's Command Line Tools and CMake 3.22 or newer. JUCE 8.0.15 is downloaded automatically.

    cmake -B build -DCMAKE_BUILD_TYPE=Release -DZAP_TESTS=ON
    cmake --build build --config Release -j8

Result: `build/ZAPSTOCK_artefacts/Release/VST3/CC ELECTRIC-COWBELL.vst3` and `.../AU/CC ELECTRIC-COWBELL.component`.

Tests: `ZAPSTOCK_PRESETS=/tmp/zap-test build/zap_plugin_tests` and `build/zap_dsp_tests`.

Installer without a Mac: `SCHLICHT=1 werkzeug/installer/pkg_ohne_mac.sh ELECTRIC-COWBELL zapstock.pkg <version> <folder> <out>`. Always SCHLICHT, so it looks like the installers of the other plugins.

## Install
| File | Folder |
| --- | --- |
| `CC ELECTRIC-COWBELL.vst3` | `~/Library/Audio/Plug-Ins/VST3` |
| `CC ELECTRIC-COWBELL.component` | `~/Library/Audio/Plug-Ins/Components` |

In Ableton Live: Settings > Plug-Ins, switch the VST3 and AU folders on, Rescan. CC ELECTRIC-COWBELL is an instrument, so it goes on a MIDI track.

The plugin is not signed with an Apple developer certificate. On other people's Macs, macOS may block a downloaded copy.

## Play
| Note | Hits |
| --- | --- |
| C1 (36) | channel 1 |
| D1 (38) | channel 2 |
| C#1 (37) | both (these three only with KEYS on Drums + keys) |
| every other key | the channels that are switched on, melodically; C3 (60) is the TUNE pitch. Channels switched off stay silent |

- One plate per channel below its own screen, which also shows the level left and right. **ON** switches a channel: off is silent and off the keys. The hidden parameter `play` still exists for old automation; switching a channel on sets it back to 1 + 2. `sense` and `pedal` are parameters without a control since 2.7.
- **Under the COPYCOW badge**: CLEAN, ANALOG, BARN FIND and NOISE (`hood.h`, `hoodsound.h`, the same files in every plugin). Every voice drifts on its own pitch, so hits stay on time. A 20 Hz low cut behind it removes rumble. CLEAN with NOISE at 0 is bit-identical to 2.6. Kept in the project, not a parameter.
- **Arrow keys**: click a control, then up and down, SHIFT is finer.
- **SOUND** (WAVE, MIX, DETUNE, FM, NOISE) is what the 1979 instrument did not have. In its default position it is neutral.
- SWEEP is off with RANGE at zero, the LFO with DEPTH at zero.
- **LOOKS** 1, 2, 3 at the bottom: metal, wood, cowhide with leather. Kept in the project, not in presets, and not a parameter. **SIZE** changes the window in steps, a click on the word goes back to the standard 90 % (1008 points wide), the size new windows open in.
- **MILK-SHAKE** (MOD, bottom right) opens a drawer to the right with eight modulators: shape, SYNC or FREE (30 note values), RATE, target, DEPTH, a range slider (100 to 400 %) and ON. **MAP** picks the target on the instrument: click MAP, then a control with a ring; SHIFT adds more targets, a click on a white one lets it go, Esc stops. X beside MAP empties this modulator. Targets per channel: TUNE (semitones), DECAY, WIDTH, RANGE (sweep), MIX, NOISE, FM, PAN, then RATE and DEPTH of all eight modulators. GRID shows all amounts as a table. Every note or HIT counts as a hit for HIT and DICE. The knobs stay where they are; a glowing arc shows the movement. With all amounts at 0 the sound is bit-identical to the plain instrument. Code: `Source/dsp/milkshake.h`, `Source/dsp/Modulation.h`, `Source/ui/Milkshake.*`.
- **RANDOM** rolls with the settings of its strip: CHANNEL, RANDOM TYPE (any, or a kind such as kick or laser), AMOUNT (left: small changes, right: a new sound, far right: no rules) and KEEP, which protects TUNE, DECAY, TONE (OSC MODE, WIDTH, SOUND) or MOVE (SWEEP, LFO, S/H). Every roll gets a made-up name, which SAVE suggests. **UNDO** and **REDO** (arrows in the right display) go through up to 100 steps, bit-exact.
- **BELLS** in the right display stops the drawn bells. Kept in the project; new instances start with the last choice.
- Point at a control to read its value on the screen. Double-click a control to type a value. Right-click for reset and lists. Shift-drag is fine adjustment.

## Good to know
- Undo is the plugin's own. Live records RANDOM as many separate parameter changes; use the plugin's UNDO rather than Live's.
- With automation recording armed, RANDOM writes every changed control into its lane. Existing automation wins over RANDOM on playback.
- Live shows a new plugin's parameters only after you press *Configure* and touch them, or for smaller plugins automatically.
- MIDI CC: channel 1 uses 20 to 31, channel 2 uses 102 to 113, mute 80 and 81. See `docs/PARAMETERS.md`.
- User presets are in `~/Library/Audio/Presets/COPYCOW/Electric Cowbell`.
- Channels have no separate outputs yet; use two instances for separate processing.

## Projects from before 2.5
They open, but second filter, SAT, CLIP, DRIFT, PUNCH, envelope extras, LFO 2, SPREAD, PHASE, S/H extras, master WIDTH and VELOCITY no longer exist, so sounds that used them change. Automation of these controls does nothing. If the two oscillators had different waveforms, the more audible one stays. Do not install two versions side by side: they are the same plugin to the host.

## Level
No factory preset and no roll of RANDOM or MILK-SHAKE goes above about -3 dB (velocity 100, LEVEL at 0 dB). Loud ones are turned down at the very end, behind the circuit under the badge, so their sound stays the same and VOLUME and LEVEL keep their values. Factory presets carry the amount in `docs/preset_levels.txt` (fourth column, dB). After a roll the plugin plays the sound to itself (`ZapProcessor::tame`, silent, about 0.1 s) and only ever turns it down. The amount is kept in projects and in your own presets, and UNDO knows it.

## CPU
Checked once for 2.7 (rule "SKIM, WHOLE, CREAM"), percent of one core at 48 kHz, all factory presets, on a busy 2-core Linux machine:

| | mean | highest |
| --- | --- | --- |
| VOICES 1 (default) | 2.6 % | 4.6 % |
| VOICES 8 | 10 % | 20 % |
| no notes | 0.1 % | |

Silent voices are not calculated, and 4x oversampling is already the least that keeps the oscillators clean. At the default setting this is below the 5 % where a quality switch would pay off, so there is none. The picture was the bigger part: it now runs at 40 instead of 60 frames, and only the channel that moves is drawn again.

## Licences
JUCE is available under AGPLv3 or a commercial licence. Check which one fits before you distribute the plugin. Fonts: VT323 (SIL Open Font License), BILLE-Tim (Tim's own). The panel is rendered with `design/render_zap.py`; the black and orange look since 2.8 comes from `design/umfaerben.py`, which recolours those renders before `design/make_assets.py`.

More: `docs/HARDWARE_RESEARCH.md`, `docs/ARCHITECTURE.md`, `docs/PARAMETERS.md`.
