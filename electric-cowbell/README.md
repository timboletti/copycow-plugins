# CC ELECTRIC-COWBELL 2.2.1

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
| every other key | what the CHANNEL switch says: channel 1, both, or channel 2, melodically; C3 (60) is the TUNE pitch. Channels switched off stay silent |

- The lower plate holds extras the 1979 instrument did not have. At their defaults they are neutral: the output then equals the bare original circuit.
- **CHANNEL** (1, 1+2, 2) decides which channel the keys play and the lower plate edits. On 1+2 the lower knobs move both channels and keep the distance between them. On 1 or 2 the switch follows the channel you touch.
- **WIDTH** (master): 0 % is mono, 100 % leaves the sound alone. Above that, channel 1 moves left, channel 2 moves right and a running LFO swings them. The small buttons **1 / 1+2 / 2** below RANDOM choose which channels it rolls.
- **LOOKS** 1, 2, 3 at the bottom: metal, wood, cowhide with leather. Kept in the project, not in presets, and not a parameter. **SIZE** changes the window in steps, a click on the word goes back to the standard 90 % (1008 points wide), the size new windows open in.
- **MILK-SHAKE** (MOD, bottom right) opens a drawer with eight modulators: shape, SYNC or FREE, RATE, target, DEPTH and ON. **MAP** picks the target on the instrument: click MAP, then a control with a ring; SHIFT adds more targets, Esc stops. For PUNCH, NOISE and CUTOFF of the other channel click its name first. Targets per channel: TUNE (semitones), DECAY, WIDTH, RANGE (sweep), PUNCH, NOISE, CUTOFF, PAN, then NEXT RATE and NEXT DEPTH for the modulator to the right. GRID shows all amounts as a table. Every note or HIT counts as a hit for HIT and DICE. The knobs stay where they are; a glowing arc shows the movement. With all amounts at 0 the sound is bit-identical to the plain instrument. Code: `Source/dsp/milkshake.h`, `Source/dsp/Modulation.h`, `Source/ui/Milkshake.*`.
- **RANDOM** rolls with the settings of the screen. Every roll gets a made-up name, which SAVE suggests. **UNDO** goes back up to 200 steps, bit-exact.
- **Locks:** group buttons on the screen lock on the chosen channels; right-click locks a single control.
- Point at a control to read its value on the screen. Double-click a control to type a value. Right-click for reset, lock and lists. Shift-drag is fine adjustment.

## Good to know
- Undo is the plugin's own. Live records RANDOM as many separate parameter changes; use the plugin's UNDO rather than Live's.
- With automation recording armed, RANDOM writes every changed control into its lane. Existing automation wins over RANDOM on playback.
- Live shows a new plugin's parameters only after you press *Configure* and touch them, or for smaller plugins automatically.
- MIDI CC: channel 1 uses 20 to 31, channel 2 uses 102 to 113, mute 80 and 81. See `docs/PARAMETERS.md`.
- User presets are in `~/Library/Audio/Presets/COPYCOW/Electric Cowbell`.
- Channels have no separate outputs yet; use two instances for separate processing.

## Licences
JUCE is available under AGPLv3 or a commercial licence. Check which one fits before you distribute the plugin. Fonts: VT323 (SIL Open Font License), BILLE-Tim (Tim's own). The title is an outline set in Heavitas; the font itself is not included. The panel is rendered with `design/render_zap.py`.

More: `docs/HARDWARE_RESEARCH.md`, `docs/ARCHITECTURE.md`, `docs/PARAMETERS.md`.
