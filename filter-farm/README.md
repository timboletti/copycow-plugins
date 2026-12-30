# COPYCOW FILTER-FARM 1.14

**Cultivate Your Groove**

A 16-step filter sequencer for macOS (VST3 and AU, Apple Silicon and Intel). Every step has its own cutoff, resonance, filter type, drive, probability and gate.

![Metal](docs/screenshots/metall.png)

More pictures: [wood](docs/screenshots/holz.png), [cowhide](docs/screenshots/fell.png), [MILK-SHAKE](docs/screenshots/milkshake.png), [without bottles](docs/screenshots/no_milk.png). Deutsche Anleitung: [docs/ANLEITUNG.txt](docs/ANLEITUNG.txt)

## Get the installer

Download `CC FILTER-FARM <version> Installer.pkg` from the Releases of this repository, or build it on a Mac:

```
./scripts/build_mac.sh
```

This needs Apple's Command Line Tools. CMake and JUCE are downloaded if they are missing. It builds VST3 and AU, runs the tests and Apple's `auval`, writes the installer to `dist` and opens it. With `--no-install` it stops after packing.

## Install and use in Ableton Live

1. Double-click the `.pkg`. It is not signed with a paid Apple certificate, so macOS blocks it at first. Open **System Settings > Privacy & Security**, scroll down and click **Open Anyway**. Anyone you send it to has to do the same.
2. In Live, open **Settings > Plug-Ins**. Switch on **Use VST3 Plug-In System Folders** (and **Use Audio Units v3/v2** if you want the AU), then click **Rescan**.
3. In the browser, go to **Plug-Ins > VST3 > COPYCOW** and drag FILTER-FARM onto an audio track, or behind an instrument.
4. Press play. In Host Sync the sequencer moves only while Live plays.

Manual install: copy the `.vst3` to `/Library/Audio/Plug-Ins/VST3` and the `.component` to `/Library/Audio/Plug-Ins/Components`.

**Logic Pro and GarageBand:** the installer brings the Audio Unit along. FILTER-FARM is an audio effect, listed under **Audio Units > COPYCOW**.

**Automation:** click **Configure** on the device in Live, move a control in FILTER-FARM, and it appears in Live's list.

## Quick guide

Everything that has a value is shown on the display. Point at a knob to see its value at the top right. Drag to turn it, double-click to reset it, right-click to type a value. Or click it and use the up and down arrow keys, with Shift for finer steps; the chosen knob glows red.

| Area | What it does |
| --- | --- |
| Step grid (display) | Drag to change a value, sweep sideways to draw across steps. Click the number to switch a step on or off. Click the type to choose a filter. Double-click resets a value. Right-click to copy, paste, shift, or apply a value to all steps. |
| Pink and cyan text (display) | Click to choose: step length (31 values from 8 bars to 1/64, T is a triplet, D is dotted), direction, transition, filter character and so on |
| Milk bottles | One for each step. The milk stands as high as the cutoff and shakes when the step plays. Resonance makes bubbles, drive makes strawberry milk, a muted step is an empty bottle. |
| MILK | Turns the bottles off. The cutoff then runs through the bar as one line. Steps, position and values stay, and so does the sound. Saved with the project, new instances start with your last choice. |
| Level display | IN after the Input knob, OUT at the end. One bar is 2 dB, pink starts at 0 dB. |
| Yellow arrows / cyan line | Cutoff right now, including modulation / what you hear when Morph has moved it away from the pattern you see |
| Pink number | Current step. Faint pink means the step was skipped. |
| Off Steps | What you hear when a step is off, skipped by probability, or its gate has closed: **Dry**, **Silence** or **Hold** (filter stays where it was, gates are ignored) |
| Start | **Song Position** keeps the pattern locked to the bars. **Step 1 On Play** begins at step 1 when you press play and runs on through loops. |
| Transition, Glide time | Instant, Smooth (eased, up to half a step) or Glide (straight line, up to the whole step) |
| Host Sync / Free | Lever up: follows the song, and Rate sets the step length. Down: runs freely, and Rate sets the speed. |
| Edit A / Edit B | Chooses the pattern you see. **Morph** decides which one you hear. |
| Randomize, Amount | One button for new patterns. Choose a style on the display, or let **Surprise Me** decide. Amount 100 %: completely new. Lower: your pattern stays and is varied. Each result gets its own name, which Save suggests as the preset name. |
| Mini display | The step that the knobs below it edit: number, pattern, filter type, on or muted. The arrows move to the next step. |
| Skip Muted | Muted steps are left out of the count. 16 steps with 3 muted become a cycle of 13. |
| Odd lengths in a loop | Set Start to **Step 1 On Play**. The pattern then runs on through Live's loop and shifts against it. With **Song Position** it starts over with every loop. |
| MOD | Opens **MILK-SHAKE**, the modulation section on the right |
| - SIZE + | Window size. New instances open at 90 % (1116 x 812); a click on the word returns to it. The size is saved with the project. |
| Seed, Lock | The same seed and style always give the same pattern. Lock keeps the seed. |
| Quality | WHOLE is the normal sound, CREAM the finest, see below. New instances start with WHOLE. Presets leave it alone. |
| Curved arrows | At the top right of the display: UNDO and REDO for knobs, steps, presets, Randomize and MILK-SHAKE, 100 steps. |
| COPYCOW badge | Point at it: below is a small board with name and version, a switch (CLEAN, ANALOG, BARN FIND) and NOISE. Saved with the project, not in presets. |
| Safety | On from the start. Rounds off peaks above 0 dB. Its lamp glows while it is on and flashes when it catches one. |
| All steps | Cutoff, Resonance and Drive move all steps together. Made for automation. |

### Quality: CREAM

Called HQ up to 1.13. The parameter is still `hq`: off is WHOLE, on is CREAM.

- The filter runs at 352.8 kHz or more: 8x oversampling at 44.1 and 48 kHz, 4x at 88.2 and 96 kHz, 2x at 176.4 and 192 kHz.
- The ladder saturates in each of its four stages (after Huovilainen, DAFx 2004). Its coefficients are solved so that the resonance stays on the cutoff: in the tests the peak is at most 40 cents low, and closer near full resonance.
- Resonance stops just below self-oscillation, so it always dies away.
- Clean stays clean. Warm adds even harmonics, Acid has a sharp peak, thinner bass and an 18 dB slope, Grit clips hard. This works even with Drive at 0.
- Loudness is matched to normal quality: over 140 presets the mean difference is 0.2 dB, the largest 2.2 dB.
- Latency at 48 kHz: 65 samples instead of 49. Live compensates for it. It is not automatable, because switching changes the latency.

### MILK-SHAKE

Eight modulators move the knobs for you. A cyan arc around a knob shows where it is right now; the knob itself stays put.

- **Shape:** SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, RANDOM, WANDER, FOLLOW (input level), HIT (kicks in on every played step), DICE (a new value on every played step). Click the curve or the name to choose. The bright curve is what arrives at the target, the faint one the whole shape.
- **Timing:** SYNC follows the song, FREE runs in Hz. Click to switch. RATE sets the speed, or click the time to pick one of 30 note values.
- **Target:** Cutoff, Resonance, Drive, Morph, Glide Time, Release, Mix, Output, Input, Rate, Swing, Length, and RATE and DEPTH of all eight modulators, its own included. Rate, Swing and Length change only between two steps. While Length moves, the pattern starts over with every bar.
- **DEPTH:** middle = no effect.
- **ON:** switches a modulator off and on. Its settings stay. If it has no effect yet, the click starts it at +40 %.
- **MAP:** click it, then the knob that should move. Hold Shift to add more knobs. Esc or a click elsewhere cancels. White means it is being moved already, click it again to let go.
- **X** next to MAP clears only this modulator.
- **GRID:** all modulators (columns) and all targets (rows). Click a field to add it, drag up or down, double-click for 0.
- **RANDOM** mixes a new shake, **CLEAR** turns everything off. The big RANDOMIZE button leaves MILK-SHAKE alone.

**FOLLOW** on the main display sets how strongly the FOLLOW shape reacts to the input.

Up to version 1.2 the device had its own LFO and envelope follower. MILK-SHAKE has replaced them. Older projects and presets are converted when they load. Two things differ: S&H rolls other random values, and the follower always reacts within 5 ms. Live automation of the old LFO and envelope controls no longer has an effect.

Your own presets are stored in `~/Library/Audio/Presets/COPYCOW/FILTER-FARM`. The factory presets are built into the plugin, sorted into Acid, Bass, Broken, Chords, Drums, Dub, Experimental, Mix, Odd Time, Pads, Shaken (with MILK-SHAKE) and Vocals. A project made with a preset that is no longer in the list keeps its name and its sound. Click the preset name to open the list on the display. It stays open while you try sounds.

The 26 presets from earlier versions are unchanged. The others are written by `Tools/make_presets.py` from the names in `Tools/preset_names.txt` and the recipes in `Tools/more_presets.py`. Only the ones in `Tools/preset_keep.txt` go into the plugin: `Tools/compare_presets.py` measures which presets sound alike.

### Updates

A red light next to the COPYCOW badge comes on when there is a newer version. Click it to see what is new. The plugin looks at most once a day, for all COPYCOW plugins together, and never downloads or installs anything by itself. Right-click the badge to switch this off.

## Not included or different from the brief

- **Single step values are not host parameters.** That would add over 200 entries to Live's list. Automate Morph and the All Steps knobs instead. All global controls (not Quality) and all MILK-SHAKE settings are automatable.
- **Randomize cannot be triggered by automation.** It is a button, and undoable.
- **Character Generator and Stitch are part of Randomize** since version 1.1: the characters are styles, and Stitch is what happens when Amount is below 100 %. Limiting it to a section of steps was dropped.
- **Copy protection, notarisation and a Windows build** were not requested and are not included.

## CPU

Checked once on 2026-12-30, percent of one core at 48 kHz, 256 samples, on the Linux test machine (`FilterFarmTests --cpu`):

| | 1.13.0 | 1.14.0 |
| --- | --- | --- |
| WHOLE, start preset | 2.3 | 2.1 |
| WHOLE, average over a third of the presets | 2.5 | 2.3 |
| CREAM, start preset | 7.0 | 6.3 |

The filter settings (`tan`, `exp`, `pow`) are only worked out while cutoff, resonance or drive move; every bit of the sound is the same as before. The rest is oversampling. WHOLE is far below 5 percent, so there is no SKIM. Nothing left to do here.

## Step length

`stepLength` (new in 1.14, version hint 5) holds the 31 values from `Source/Core/StepNotes.h`. The old parameters `division` and `feel` are no longer on the device, but they still work: when automation in an older project moves one of them, it takes over until `stepLength` is touched. Project files have `version="4"`; older ones and older presets are converted when they load. MILK-SHAKE on RATE halves and doubles the step as before.

## Testing

182 automated checks cover filter response, stability, host sync, loops, tempo changes, probability, click-free changes, generators, project recall, presets, memory use in the audio thread, modulation and the interface. They pass on Linux, as does pluginval at strictness level 5 on the Linux VST3. `scripts/build_mac.sh` runs all of them except the interface ones on a Mac, then checks the Audio Unit (`aufx Flfm Cpcw`) with Apple's `auval`. If anything fails, there is no installer.

`FilterFarmTests --look folder` runs only the interface checks and saves screenshots. `FilterFarmTests --pictures folder` makes the pictures in `docs/screenshots`.

`Installer/` holds the scripts that build the Mac plugin without a Mac compiler, in a Linux workspace with Apple's SDK.

## Design

In the DAW and as a file the plugin is called `CC FILTER-FARM` (since 1.5.2; before that `COPYCOW FILTER-FARM`). Its plugin code, bundle ID and parameter IDs are unchanged, so older projects find it. Remove the old file, or the plugin shows up twice. Pointing at the plaque uncovers the board with name and version (`Source/UI/hood.h`, `hoodsound.h`, shared by all plugins, never changed here).

The footer has SIZE (window size), LOOKS (1 painted metal, 2 wood, 3 cowhide with leather) and MOD (opens MILK-SHAKE). Look and window size are saved with the project, never in presets, and are not host parameters. Looks switch at once. New instances start with the last look. A missing or unknown look means metal.

All housings are 3D renders. `Design/layout.json` and `Design/drawer.json` hold the positions, `Design/render_device.py` renders them, and `Design/make_assets.py` turns the renders into the pictures in `Design/assets`. Positions in `Source/UI/PluginEditor.cpp` and `Source/UI/Drawer.cpp` must match the layout files. The title is stored as an outline (`Design/make_title.py`).

## Licence note

VT323 is under the SIL Open Font License (`Design/licences`). The handwriting font and the logo belong to COPYCOW.

The plugin uses JUCE 8. Before you sell or publicly share it, choose a JUCE licence at [juce.com](https://juce.com/get-juce/): either the open-source AGPLv3 (your source must be public too) or one of JUCE's own licences.
