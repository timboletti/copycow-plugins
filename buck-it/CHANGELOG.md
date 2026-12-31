# Changelog

## 1.10.0 (2026-12-31)
### Changed
- A new look in graphite. Dark plates, white writing, no screws, and one single orange for everything that is on. Wood is charcoal now, and the cowhide is black with orange spots. The sound stays the same

## 1.9.0 (2026-12-31)
### New
- Browse the open preset list with the arrow keys. Left and right go one preset, up and down go one row, and at the edge you land in the next group. Hold Shift to jump a whole group. Return or Escape closes the list

## 1.8.0 (2026-12-31)
### New
- Save your own presets. Click the preset name, then SAVE. They live in the new group USER at the top of the list, with the name of who made them
- FOLDER opens the folder with your presets. Every preset is a small .moo file you can send to a friend
- Got a .moo file? Drop it anywhere on BUCK-IT. It plays right away and stays under USER
- DELETE throws one of your own presets away. It asks first, and UNDO brings it back

## 1.7.0 (2026-12-31)
### New
- SHORTBRED, WELLBRED and LONGBRED: 120 new presets bred from the traced kicks, sorted from short to long. Clean and punchy, and no two are alike

## 1.6.0 (2026-12-31)
### New
- VELO, next to KEYS in the display. On is how it always was: soft notes are quieter and cleaner. Off, every note hits at full strength

## 1.5.0 (2026-12-31)
### New
- TRACED: 20 presets that follow the measured pitch and volume of real kicks. All knobs still bend them
- CROSSBRED: 40 presets that sit between two traced kicks
- DRY/WET, the small fader on the WEIGHT plate. It mixes DRIVE, BOOM, COMP and RUMBLE with the plain kick
### Changed
- The output is 3 dB lower, the same for every preset and for DRAG WAV. Your projects get 3 dB quieter too

## 1.4.0 (2026-12-30)
### New
- Move the mouse over the COPYCOW badge: there is a small circuit board underneath. CLEAN is the plugin as it is, ANALOG is warmer and a little uneven, BARN FIND wobbles and is out of tune from kick to kick. NOISE adds soft hiss that follows the kick
- UNDO and REDO, the two arrows at the top right of the display. They cover knobs, switches, presets and RANDOM, up to 100 steps back
- Click a knob and it lights up, then set it with the up and down arrow keys. Hold Shift for finer steps
### Changed
- HQ is called QUALITY now: CREAM is what HQ was, WHOLE is the normal sound with less CPU. Your projects keep their setting, and exports use the one you picked
- The display needs less CPU while nothing is playing
### Fixed
- When the audio engine restarts, the first kick no longer carries a trace of an older RUMBLE setting

## 1.3.0 (2026-12-29)
### New
- Added Audio Unit version for Logic Pro and GarageBand. The installer puts it next to the VST3

## 1.2.0 (2026-12-28)
### New
- OUTPUT with LEVEL and ON. LEVEL goes up to +6 dB, presets and RANDOM leave it alone
- Every plate has a sign: CIRCUIT, BODY, WEIGHT, LUCK and OUTPUT
### Changed
- New layout with a wider display and more room around every knob and label, two screws per plate
- VARY moved to LUCK. OUT is gone from the device, LEVEL takes over. Old projects keep their loudness

## 1.1.2 (2026-12-28)
### Changed
- Needs less than half the CPU, and next to nothing between the kicks. It sounds the same
- HQ is 8 times oversampling now, 4 times when it is off. More made no audible difference. DRAG WAV still uses 16
### Fixed
- The first milliseconds after switching presets already use the new settings

## 1.1.1 (2026-12-28)
### Fixed
- No more click at the end of very short kicks. SKIN was cut off while the drum skin was still ringing

## 1.1.0 (2026-12-28)
### New
- 53 more presets, 92 in total: most of them clean and punchy, short and tight or deep and round
### Fixed
- The arrows next to the preset name stay where they are, so you can click through the presets without moving the mouse

## 1.0.0 (2026-12-28)
### New
- First version: a kick drum with eight circuits, from real drum skin to 909 and 808. A big wheel picks one
- SWEEP, SNAP and HOLD shape the fall and the punch, CLICK and ATTACK the first milliseconds
- DRIVE, BOOM and COMP make it fat. RUMBLE fills the space between the kicks and ducks out of the way
- Drag the points in the display to shape the kick, or the ones in the three band EQ
- KEYS lets your notes set the pitch, overlapping notes glide
- DRAG WAV puts the finished kick into your project
- No latency, 16 times oversampling with HQ
- 39 presets, most of them clean and tight
- RANDOM has its own wheel: pick what it may come up with, from CLEAN to ODD, or SIMILAR for a variation of what you have
- No sense of humour? The COW switch sends her out of the display
