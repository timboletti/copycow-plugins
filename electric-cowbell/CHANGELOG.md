# CC ELECTRIC-COWBELL

## 2.8.0 (2026-12-31)
### New
- With the preset list open, the arrow keys browse and load. Up and down go one preset on, left and right one column, SHIFT a whole group. ENTER or ESC closes the list
### Changed
- New look in black and orange, like the newer COPYCOW plugins: dark plates without screws and signs, light writing, orange frames around the displays. Metal, wood and fur all follow, and so does MILK-SHAKE
- The displays are calmer: orange for what moves, white and grey for the rest
- The sound is unchanged

## 2.7.2 (2026-12-31)
### Changed
- RANDOM and the RANDOM in MILK-SHAKE no longer roll sounds that are too loud. After a roll the plugin checks the level and turns it down only if it has to. The sound itself stays the same
- The thirteen presets from 2.7.1 are turned down at the very end of the output now, so VOLUME is back where it was. They are as loud as in 2.7.1

## 2.7.1 (2026-12-31)
### Changed
- Thirteen presets were too loud and are turned down, so their peaks stay below -3 dB: Bottle Cap, Canoe, Closed Tin Hat, Fuse Box, Golf Audience, Knuckle Kick, Pasture Bongo, Rust Burst, Shaker of Seeds, Snappy Lunch, Snare by Halves, Table Tennis and Wet Clay. Songs you already have keep their levels

## 2.7.0 (2026-12-30)
### New
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND drifts out of tune and sounds dull
- NOISE on the same board adds soft hiss that follows the sound and goes quiet in the gaps
- UNDO and REDO as two arrows in the right display. They cover everything you change at the panel, also presets and MILK-SHAKE
- Click a knob, then use the up and down arrow keys. SHIFT is finer
- A small X next to MAP empties only this one modulator
### Changed
- More compact: everything that belongs to a channel is on one plate
- OSC MODE is a nose you turn, with a light for every letter
- One ON switch per channel. Off means silent and off the keys, so SELECT is gone. Existing projects are converted
- The level is shown inside the display now, left and right
- OUTPUT is called VOLUME and sits next to PAN
- SENSE and PEDAL are gone from the panel. Projects that use them sound the same, and automation still works
- MAP shows what a modulator already moves in white. Click it again to let it go
- The arrows for the presets sit side by side
- The moving pictures need less CPU

## 2.6.0 (2026-12-29)
### New
- MILK-SHAKE opens to the right, with a big screen that shows what every modulator does
- Every modulator can move RATE and DEPTH of all eight, and a slider makes it up to four times stronger
- 30 note values instead of 16, from 8 bars to 1/64 triplets
- A narrow level screen next to each display
- BELLS in the right display lets the drawn bells swing or hang still
### Changed
- The controls sit on separate plates, each with a small sign that says what it is for
- The red level lights are gone
- MODs that moved NEXT RATE or NEXT DEPTH now name the modulator they move. Projects and presets are converted

## 2.5.0 (2026-12-28)
### New
- New layout: one block per channel with its own screen, meter and controls, side by side
- A cowbell drawn in lines swings next to each waveform
- RANDOM has its own strip: pick the channel and the kind of sound, set AMOUNT and choose what to KEEP
### Changed
- Much simpler: second filter, SAT, CLIP, DRIFT, PUNCH, extra envelope controls, second LFO, SPREAD, PHASE, S/H extras, master WIDTH and VELOCITY are gone
- One WAVE knob per channel instead of one per oscillator
- SWEEP and LFO are off when RANGE or DEPTH is at zero
- MILK-SHAKE moves MIX and FM instead of PUNCH and CUTOFF
- Existing projects and your own presets still open, but sound different if they used something that is gone
- Factory presets are adapted to the new layout, and those that no longer worked are gone

## 2.4.0 (2026-12-28)
### New
- A small red light next to the COPYCOW badge tells you when there is an update, and what is new
### Changed
- Fewer presets, but every one of them is different. Your projects and your own presets stay as they are

## 2.3.0 (2026-12-27)
### Changed
- SAT and CLIP sound cleaner: far fewer harsh, out-of-tune overtones on high and bright sounds
- Sounds that use SAT or CLIP change slightly in existing projects. With both at 0, everything sounds exactly as before
- Factory presets with SAT or CLIP are level-matched to the previous version

## 2.2.1 (27.12.2026)
- MILK-SHAKE im Kuhfell-Look: kürzeres Leder, passend zur Schrift, Schrift etwas höher

## 2.2.0 (27.12.2026)
- Jeder Kanal hat eine Kuhglocke im Display, die beim Anschlag schwingt
- Klang, Parameter und Presets unveraendert

## 2.1.0 (27.12.2026)
- Modulations-Schublade heisst MILK-SHAKE, jeder Modulator mit ON und MAP
- Oeffnet mit 90 % (1008 Punkte breit)
- Ziele heissen wie die Regler (RANGE statt SWEEP), alte Projekte laden weiter
- Laeuft auf Apple Silicon und Intel
- Anleitung und Bilder der Oberflaeche in docs/

## 2.0.x (26. und 27.12.2026)
- 420 Presets in 15 Kategorien, drei Looks, Fusszeile mit SIZE, LOOKS und MOD
- Name in der DAW: CC ELECTRIC-COWBELL
