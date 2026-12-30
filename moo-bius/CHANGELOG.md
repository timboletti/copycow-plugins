# Changelog

## 1.5.0 (2026-12-31)
### New
- A ring of lights around SPEED shows how far and which way it moves: from STILL at the top, left to DOWN or right to UP. A bright spot wanders along it once per turn. DOWN, STILL and UP are still there to click
- UNDO and REDO, the two small arrows at the top right of the display. They cover knobs, buttons, presets, RANDOM and MILK-SHAKE, up to 100 steps back
- Click a knob and it lights up, then set it with the up and down arrow keys. Hold Shift for finer steps
- MAP shows in white what a modulator already moves. Click a white knob to let it go
- A small X next to MAP clears only that one modulator
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull
- NOISE on the same board adds soft hiss that follows the music and goes quiet in the gaps. Off by default, and old projects sound the same
### Changed
- Needs up to a third less CPU and sounds the same. When nothing is playing it rests
- A click on the badge no longer opens the news, the small light next to it does

## 1.4.0 (2026-12-29)
### New
- Added Audio Unit version for Logic Pro and GarageBand. The installer puts it next to the VST3
- On a mono track in Logic Pro, choose Mono to Stereo to get the full width
### Fixed
- The cows no longer go missing when a project was saved before the window had been opened

## 1.3.0 (2026-12-29)
### New
- DRUNK, STONED and SPACED OUT are knobs now, each with its own amount, instead of three switches sharing one AMOUNT. MILK-SHAKE can move each one on its own
- MILK-SHAKE opens on the right: big curves show the shape and what really arrives at the knob
- MILK-SHAKE: 30 note values to pick from a list, odd ones like 5/8 and 7/16 too
- MILK-SHAKE: every modulator can move RATE and DEPTH of every other one, and its own. Click MAP, then the knob in the drawer
- Hover over a knob, a button or the display for a short explanation
### Changed
- The arrows for the presets stay next to each other, so you can click through without moving the mouse
- The window can be resized by dragging its corner
- Your projects are converted and sound the same. Only a synced modulator whose RATE is moved by another one steps through more note values than before

## 1.2.1 (2026-12-28)
### Fixed
- The words below the curve looked like a second preset name. Now they plainly say what the curve does: RISING, FALLING or STILL
### Changed
- More room around every label, knob and switch. The device is a little taller for that
- Fewer screws, and RANDOM and OUTPUT swapped places: MIX and ON are on the far right now

## 1.2.0 (2026-12-28)
### New
- Level meter in its own window next to the display: IN on the left, effect on the right
- DOWN, STILL and UP lamps above SPEED blink with every turn. Click them to flip the direction or stop
- COWS switch in the display folds the cows away and gives the whole screen to the curves
- Every plate has a label: EFFECT, MOTION, SOUND, MOOD, OUTPUT, LUCK
### Changed
- Warmer sound: gentle saturation between the phaser stages, and the stages are spread like in a real pedal
- WIDE and DRUNK keep the bass together, so it stays solid in mono. At RING, WIDE is still a clean interval
- New layout: big SPEED next to TWIST, FEEDBACK, TUNE, FOLLOW and WIDE as a group, MIX next to ON, RANDOM on its own

## 1.1.0 (2026-12-28)
### New
- TWIST is a rotary switch now: click for the next effect, drag to pick one, hold SHIFT for everything in between
- SPACED OUT follows the tempo when SYNC is on
### Changed
- New layout: SPEED sits next to SYNC, the moods next to AMOUNT, RANDOM and ON are bigger
- ECHO is gone, SPACED OUT does the repeats. The presets that used it are reworked, ECHO UDDER is now CLIMBING UDDER and JET ECHO is JET STAIRS

## 1.0.0 (2026-12-28)
### New
- First version: phaser, flanger, frequency shifter and ring modulator in one effect. TWIST turns one into the next without a jump
- SPEED rises or falls forever and stands still in the middle. SYNC locks it to the song
- TUNE sets the pitch in every zone. At FLANGE and SHIFT with a lot of FEEDBACK your drums pluck a tuned string
- Play TUNE with MIDI notes: send a MIDI track to MOO-BIUS
- ECHO turns the feedback into repeats that run through the effect again and again
- WIDE lets the right side go its own way, FOLLOW moves with the loudness
- DRUNK, STONED and SPACED OUT, mix them as you like, AMOUNT sets how far gone
- Drag in the display: sideways for TWIST, up and down for SPEED
- Presets, RANDOM and the MILK-SHAKE modulation
