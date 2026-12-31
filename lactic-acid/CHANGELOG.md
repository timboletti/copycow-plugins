# Changelog

## 1.10.0 (2026-12-31)
### New
- STEPS on the left of the display opens a small list: pick how long your line is, 1 to 16 steps. START and RESET open lists too
- UNDO and REDO, the two arrows at the top right of the display. They cover knobs, notes you draw, RANDOM, presets and MILK-SHAKE, up to 100 steps back
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull
- NOISE on the same board adds soft hiss that follows the music and goes quiet in the gaps. Off by default
- Click a knob, slider or switch and it lights up, then set it with the up and down arrow keys. Hold Shift for finer steps
- MAP shows in white what a modulator already moves. Click a white knob to let it go
- A small X next to MAP clears only that one modulator
### Changed
- Needs less CPU and sounds the same
- The red UNDO button still brings back your line after MUTATE. If there is nothing to bring back, it takes back your last change
- The list of news opens with a click on the small lamp next to the badge, no longer with a click on the badge

## 1.9.0 (2026-12-29)
### New
- WHEY, a sixth CHARACTER: clear and bright, with a filter that lets the highs through. Every BEST BEFORE unit opens it differently
- Three presets with WHEY: CLEAR WHEY, CURDS AND WHEY, WHEY OUT

## 1.8.0 (2026-12-29)
### New
- SNAP, next to DRIVE: a quick kick at the start of every note, so the line bites next to a kick drum. Slides stay smooth, 0 sounds exactly as before

## 1.7.0 (2026-12-29)
### New
- INPUT has a third position, CHORD. Hold a chord and the line plays its notes, rhythm, accents and slides stay. The last chord stays until you play a new one, a single key shifts the line as before
- Direction: play the line forward, backward or back and forth
- START picks the step the line begins with, RESET starts it over every 1 to 16 bars
### Changed
- The MIDI position of INPUT is called NOTES now, because CHORD listens to MIDI too
### Fixed
- A key that shifts the line now counts for the step it is played on, not only for the next one

## 1.6.0 (2026-12-29)
### New
- INPUT switch with SEQ and MIDI. On MIDI the sequencer rests, its display dims and your own notes play the synth, also while the song is running
### Changed
- INPUT replaces the old MIDI / SYNTH switch. Notes still go out to other synths, turn MASTER down if you only want to hear those. Old projects that were silent stay silent

## 1.5.0 (2026-12-29)
### New
- Added Audio Unit version for Logic Pro and GarageBand. The installer puts it next to the VST3

## 1.4.0 (2026-12-29)
### New
- DRUNK, STONED and SPACED OUT are knobs now. Mix them as you like, and MILK-SHAKE can move each one
### Changed
- DOSE is gone, every mood has its own amount. Old projects sound the same as before

## 1.3.1 (2026-12-29)
### Changed
- STYLE, RANDOM and UNDO moved to a plate of their own called NEW LINE. SEQUENCER now only holds the sliders that shape your line

## 1.3.0 (2026-12-28)
### New
- MILK-SHAKE: much taller curves. The bright one shows what reaches the target, the dim one the full shape
- MILK-SHAKE: every modulator can move RATE and DEPTH of every other one
- TONES and STEPS can be modulated
- Many more note values, everything Ableton Live has and a few odd ones like 5/8, 7/16 and 3/16, in MILK-SHAKE, ECHO and PHASER. Click the time in MILK-SHAKE for the whole list
### Changed
- Holding ACCENT is a real fill now: filter, resonance and drive open up further the longer you hold it
- PUNCH is called ACCENT and sits next to DECAY, where it belongs on an acid box
- MILK-SHAKE: the 100 to 400 % slider sits right next to DEPTH, because that is what it multiplies

## 1.2.1 (2026-12-28)
### Changed
- Two screws per plate instead of four, and the labels moved into the free corner

## 1.2.0 (2026-12-28)
### New
- The line can run in triplets: click 1/16 in the display for 8th or 16th triplets. The MIDI clip follows
### Changed
- No more MOTION switch, the cow always stays in motion
- The MOD switch flips from left to right, just like the drawer
- DRUNK, STONED and SPACED OUT sit closer to their switches

## 1.1.0 (2026-12-28)
### New
- Step numbers above the line. Click one and the loop ends there, a green mark shows where TONES starts over
- Triplets and dotted values for ECHO TIME and PHASER RATE, plus three bars for the phaser
- Small red lamps show which of DRUNK, STONED and SPACED OUT are on
### Changed
- MILK-SHAKE opens on the right, each modulator sits next to its own knobs
- The eight BEST BEFORE units really sound different now: dark, thin, sharp, tired, screaming or wobbly
- SUB stays below about 140 Hz and is clean, SQUARE no longer scratches
### Fixed
- The arrows for the presets stay next to each other in front of the name, so you can click through without moving the mouse
- The word SQUARE under the SUB switch disappeared when the switch was down

## 1.0.0 (2026-12-28)
### New
- First version: acid step sequencer with its own synth. Plays the built-in sound, sends its notes to any other synth, or drops them into a track as a MIDI clip
- Draw in the display: click for a note, again for an accent, drag sideways for slides and long notes
- NOTES, ACCENTS and SLIDES add or remove steps one by one and never forget your line. TONES and STEPS can have different lengths, so the line drifts against the beat
- Five STYLEs for RANDOM, MUTATE changes the line a little after every round, UNDO brings yours back, KEEP TONES and KEEP BEAT protect half of it
- Four patterns with their own SHIFT, CHAIN plays them in a row
- Five CHARACTERs, a clean SUB, three kinds of DRIVE, PHASER with LOW CUT, ECHO and REVERB
- BEST BEFORE: eight units from different years, each one sounds a little different
- DRUNK, STONED and SPACED OUT, DOSE sets how far gone. Hold ACCENT for a fill, hold MOO and it moos
- The cow in the second display pulls a face for every knob
- MOTION switches the show in the display off, 60 presets and the MILK-SHAKE modulation
