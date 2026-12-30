# Changelog

## 1.9.0 (2026-12-30)

### New

- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull
- NOISE on the same board adds soft hiss that follows the music and goes quiet in the gaps. Off by default
- UNDO and REDO, the two arrows in the top right corner of the display. They cover knobs, buttons, presets, RANDOM and MILK-SHAKE, up to 100 steps back
- Click a knob and it lights up red, then set it with the up and down arrow keys. Hold Shift for finer steps
- MAP shows in white what a modulator already moves. Click a white knob to let it go
- A small X next to MAP clears only that one modulator

### Changed

- HQ is now called QUALITY: WHOLE is the normal sound, CREAM is the finest and needs more CPU. Same sound as before
- Needs far less CPU when nothing is playing or when ON is off

### Fixed

- The cow could be missing after reloading a project that was saved before the window had ever been opened

## 1.8.0 (2026-12-30)

### New

- The cow in the display bends the way your effect bends the sound: FOLD folds her like paper, DIODE cuts her flat, TAPE makes her wobble, OCTAVE gives her two humps, GLUE squashes her. The more FAT, the stronger. The sound is the same as before

## 1.7.0 (2026-12-29)

### New

- Added Audio Unit version for Logic Pro and GarageBand. The installer puts it next to the VST3

## 1.6.0 (2026-12-29)

### New

- MILK-SHAKE opens on the right, each modulator sits next to its own knobs
- MILK-SHAKE: much taller curves. The bright one shows what reaches the target, the dim one the full shape
- MILK-SHAKE: every modulator can move RATE and DEPTH of every other one, and its own
- MILK-SHAKE: 30 note values, everything Ableton Live has and a few odd ones like 5/8 and 7/16. Click the time for the whole list
- MILK-SHAKE: a slider next to DEPTH makes a modulator up to four times stronger
- Level meter in its own window next to the display: how loud it comes out, left and right
- COWS switch in the display hides the cows and gives the space to the curves
- Hold the mouse over any knob, button or part of the display and it tells you what you will hear

### Changed

- New layout: every group has its own plate with a label: DRIVE, SHAPE, SPLIT, LUCK and OUTPUT
- Nicer toggle switches, fewer and smaller screws, more room around the labels
- The arrows for the presets stay next to each other in front of the name, so you can click through without moving the mouse
- The update light is always there now: dark when everything is up to date, red when there is something new
- Projects keep their MILK-SHAKE settings and sound the same. Only a modulator that changes the synced time of the next one can step differently, because there are more note values now

## 1.5.1 (2026-12-28)

### Fixed

- No more short loud burst when playback starts or continues after a pause, which could happen with some RANDOM settings
- The presets CROOKED BUFFALO and CROOKED RIBEYE had the same burst. All other presets sound exactly the same

## 1.5.0 (2026-12-28)

### New

- The display now shows every main knob: TILT slopes the meadow, BIAS makes the cow lean, TONE brings out the moon or the sun, SUB KEEP puts earth under her hooves and MIX fades her out

### Changed

- The curve in the display now includes TONE and OUT. The sound is the same as before

## 1.4.0 (2026-12-28)

### New

- A small red light next to the COPYCOW badge tells you when there is an update, and what is new

### Changed

- Fewer presets, but every one of them is different. Your projects and your own presets stay as they are

## 1.3.0 (2026-12-28)

### Changed

- GLUE CALF is now a transistor preamp with an output transformer: two uneven stages, and bass saturates earlier than highs. It works with HQ on or off
- Presets and projects that use GLUE CALF sound slightly different. Everything else stays the same

## 1.2.0 (2026-12-28)

### New

- HQ button at the top right of the display, off by default
- HQ runs everything at 8x oversampling instead of 4x
- HQ turns DIODE into a modelled circuit with a capacitor: how it clips now depends on the frequency
- HQ turns TAPE into a modelled tape with magnetic hysteresis: it remembers where the signal came from

### Changed

- 7 samples more latency, reported to the host and the same with HQ on or off

### Fixed

- TAPE no longer dulls the highs when FAT is at 0
- Switching to GLUE COW no longer clicks

## 1.1.3 (2026-12-27)

- MILK-SHAKE: Etikett sitzt besser, Schrift kleiner mit Abstand zur Naht, Leder tiefer und kürzer

## 1.1.2 (2026-12-27)

- MILK-SHAKE im Kuhfell-Look: kürzeres Leder, passend zur Schrift, Schrift etwas höher

## 1.1.1 (2026-12-27)

- Hinweis TEST TONE im Display entfernt

## 1.1.0 (2026-12-27)

- Drei Tiere im Display: Kalb, Kuh und Bulle fuer CALF, COW und BULL
- Kleine LED neben AUTO GAIN
- Holz und Kuhfell in voller Schaerfe

## 1.0.0 (2026-12-27)

- Erste Version
