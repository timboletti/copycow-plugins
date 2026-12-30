# Changelog

## 1.12.0 (2026-12-30)
### New
- DRUNK, STONED and SPACED OUT are knobs now, so you can have just a little of each. Fully left is off, the middle is as strong as the switches were, fully right is twice as much
- SPACED OUT starts with the last echoes and reaches the earlier ones as you turn it up. Past the middle some more of them climb a fifth
- MILK-SHAKE can move DRUNK, STONED and SPACED OUT
- MAP shows in white what a modulator already moves. Click a white knob to let it go
- A small X next to MAP clears only that one modulator
### Changed
- UNDO and REDO moved to the top right corner of the display, away from the presets
- ANALOG, BARN FIND and NOISE no longer add rumble below 20 Hz
- Projects and presets sound the same as before

## 1.11.1 (2026-12-30)
### New
- UNDO and REDO, the two small arrows at the top of the display. They cover knobs, switches, presets, RANDOM and MILK-SHAKE, up to 100 steps back
- Click a knob and it lights up, then set it with the up and down arrow keys. Hold Shift for finer steps

## 1.10.0 (2026-12-30)
### New
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull
- NOISE on the same board adds soft hiss that follows the music and goes quiet in the gaps. Off by default, and old projects sound the same
### Changed
- The list of news now opens with a click on the small lamp next to the badge, no longer with a click on the badge

## 1.9.0 (2026-12-29)
### New
- Added Audio Unit version for Logic Pro and GarageBand. The installer puts it next to the VST3
### Fixed
- When an echo dropped out while DIRT, DIGI, STONED or the preset changed in the same moment, its filter could run away and leave noise or silence
- A project saved before the window was ever open no longer comes back with COWS switched off

## 1.8.0 (2026-12-29)
### New
- LINK is a slider between TIME A and TIME B now: SAME, 3:4, 2:3, GOLD (the echoes never land together) and FLIP (A longer makes B shorter)
- AUTO, a small knob next to each TIME. Left of the middle the time drifts and bends the pitch, right of it the time jumps in time with the song
- TIME goes from 1/64 to 2 bars, with odd values like 5/16 and 7/16. Without SYNC from 10 ms to 4 seconds
### Fixed
- No more clicks when echoes are pitched and many notes come in a row. You heard it most in MOON and UFO
- Changing MODE while it plays no longer puts a click on the tape that comes back with every echo
- DUCK, LOW CUT, HIGH CUT and MIX move without a faint crackle, also when MILK-SHAKE pulls at them

## 1.7.0 (2026-12-29)
### New
- MILK-SHAKE opens on the right and has tall curves. The bright one shows what reaches the knob, the dim one the full shape
- MILK-SHAKE: every modulator can move RATE and DEPTH of every other one
- Many more note values in MILK-SHAKE, up to 8 bars and with a few odd ones like 5/8 and 7/16. Click the time for the whole list
- Drag the corner of the window to resize it
### Changed
- WIDE and DUCK moved to SOUND, since both shape the echoes. OUTPUT is just MIX and ON now
- MILK-SHAKE: the 100 to 400 % slider sits right next to DEPTH, because that is what it multiplies

## 1.6.0 (2026-12-28)
### New
- LOW CUT and HIGH CUT for the echoes, each with its own knob. They replace TONE, which could only do one of the two
### Changed
- OUTPUT with WIDE, DUCK, MIX and ON sits at the bottom right, as on the other devices
- DIGI moved next to MODE, and DRUNK, STONED and SPACED OUT are evenly spaced
- The presets use the new filters, so some of them sound a little different

## 1.5.0 (2026-12-28)
### New
- A small level display next to the big one: IN is your sound, FX the echoes. It replaces the row of red lamps
### Changed
- OUTPUT with WIDE, DUCK, MIX and ON now sits at the bottom left
- The arrows for the next and previous preset stay in one place while you click
- More room around every label, two screws per plate, and better looking switches

## 1.4.0 (2026-12-28)
### Changed
- The controls sit on eight separate plates, each with a sign: ROUTE, ECHO, BEND, PLAY, SOUND, MOOD, OUTPUT and LUCK. The device is a little taller for that
- With COWS off the rings light up on their own, without beads on them

## 1.3.0 (2026-12-28)
### New
- COWS, a small switch in the display. Off shows only the echoes: one ring each, lit exactly while it sounds, fading with it. Beads on the rings show the pitch
- Every knob, button and switch explains itself when you rest the mouse on it
### Changed
- The half circles behind the cows now follow the real loudness of each echo
- RANDOM in MILK-SHAKE no longer picks MIX
### Fixed
- MIX all the way right is only echoes now, even when MILK-SHAKE moves MIX
- The scenes follow PITCH again: balloons, ball, moon jump and UFO beams bend up or down

## 1.2.1 (2026-12-28)
### Changed
- The update light next to the badge is always there now: dark when you are up to date, glowing red when there is something new

## 1.2.0 (2026-12-28)
### New
- A small red light next to the COPYCOW badge tells you when there is an update, and what is new
### Changed
- Fewer presets, but every one of them is different. Your projects and your own presets stay as they are

## 1.1.0 (2026-12-28)
### New
- Pull the picture: drag a side outwards for a longer TIME, up or down for PITCH. Drag the middle outwards for WIDE, up or down for REPEATS. The figures stretch, squash and spring back. Double-click a side to set PITCH back to steady
- New cows, reduced to simple flat shapes
### Changed
- Every note sends off its own cow, ball or light, and each one arrives exactly when its echo sounds
- The half circles are clearer, so you can read the rhythm of the echoes
### Fixed
- PONG: the ball also flies when nothing is playing, and with pads that have no clear attack
- Sound unchanged

## 1.0.1 (2026-12-28)
### New
- Half circles behind every scene: one per echo, on the side where it plays, running outwards. Each one lights up when its echo sounds
### Changed
- The display runs at up to 60 frames per second instead of 30
- Cow and ball finish their trip before the next one starts, so they no longer jump back on every note
- Only what you play starts something new on the display. Echoes that run back onto the tape do not
- Pictures glide when you turn a knob, and the torn tape look of DIRT only starts above 50 %
- Sound unchanged

## 1.0.0 (2026-12-28)
### New
- First version: a dual looping delay with four modes and a scene for each. SKY is dual, PONG bounces, MOON runs A into B, UFO swaps the sides
- PITCH bends the echoes up or down, and the later the echo, the further it goes. SCALE makes little melodies out of it
- LOOP, REVERSE and HALF for each side, plus OVERDUB
- Tape or DIGI: turn TIME on tape and the pitch follows, DIRT is worn tape or bitcrush
- SPEED, SMEAR, DUCK, LAST NOTE and TAPE STOP
- DRUNK, STONED and SPACED OUT, in any combination
- 420 presets, RANDOM and the MILK-SHAKE modulation
- Built for sound: pitched echoes stay clean even on held chords, high notes do not fold back, drums keep their punch
- DIRT is a modelled tape with magnetic hysteresis, running at 8x oversampling. No latency on your dry signal
