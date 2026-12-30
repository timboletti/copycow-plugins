# Changelog

## 1.3.1 (2026-12-31)
### Changed
- UNDO and REDO are bigger and each sits in its own box, so you can spot them right away. Bright means there is something to take back, pale means there is not

## 1.3.0 (2026-12-30)
### New
- UNDO and REDO, the two small arrows at the top right of the display. They cover knobs, chops you moved, painted effects, presets, RANDOM and MILK-SHAKE, up to 100 steps back. LOOP is left alone, so you never lose the loop you caught
- Click a knob or slider and it lights up, then set it with the up and down arrow keys. Hold Shift for finer steps
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull
- NOISE on the same board adds soft hiss that follows the music and goes quiet in the gaps. Off by default, and old projects sound the same
- MAP shows in white what a modulator already moves. Click a white knob to let it go
- A small X next to MAP clears only that one modulator
### Changed
- The window needs much less CPU and looks the same
- BACK does the same as UNDO now, so it also takes back MILK-SHAKE, the part you picked and MASTER
- The preset arrows sit side by side and stay in place
- The list of news opens with a click on the small lamp next to the badge, no longer with a click on the badge
### Fixed
- A project saved before the window was ever open no longer forgets that you switched the cow off

## 1.2.0 (2026-12-29)
### New
- Added Audio Unit version for Logic Pro and GarageBand. The sound, the presets and your old projects stay the same

## 1.1.1 (2026-12-29)
### Changed
- Brighter metal plates, so knobs and buttons stand out more
- In MILK-SHAKE the slider from 100 to 400 % stands right next to DEPTH, the knob it makes stronger

## 1.1.0 (2026-12-29)
### New
- COW, a small switch in the display. Off shows the chopped sound itself as fine lines. Pink is what you hear right now
- MASTER in its own slim display, with a level meter for left and right. Click the meter to clear the peak
- Drag the corner of the window to any size
- MILK-SHAKE moves every knob now, also CHUNKS, STRETCH, CURVE, HOLES and all AMOUNTs. And every modulator can move RATE and DEPTH of all eight
- 30 note values for the modulators, with triplets and odd ones like 5/8 or 7/16. Click the time to pick one
### Changed
- MILK-SHAKE opens to the right and shows big curves, every modulator sits next to its knobs. Old projects sound the same
- CATCH is now called LOOP. The display always tells you if you hear LIVE or LOOP, click it to switch
- DRAG OUT works right away, it switches LOOP on by itself
- A new housing without screws: effects, chops and buttons each have their own plate
### Fixed
- A loud click that could happen when MILK-SHAKE made chops extremely short

## 1.0.0 (2026-12-28)
### New
- First version: chops the last 1, 2 or 4 bars into 2 to 32 pieces and falls apart in time
- Seven effects per chop: REPEAT, REVERSE, HALF, PITCH, STOP, CRUSH and MUTE. Each has an AMOUNT and a TWEAK, and you can stack them
- SHUFFLE mixes the order, TWINS lets chops come twice, MUTATE changes the loop every round. Or drag the chops by hand
- CATCH holds what you just heard. Pull the edges to loop only a part. The caught loop is saved with your project
- CUT on an even grid, on the hits (good for vocals) or free by hand, with SHIFT to slide all cuts
- FX OFF takes all effects out, the shuffle keeps going
- DRAG OUT pulls the caught loop onto a track as audio
- Presets, RANDOM, BACK and the MILK-SHAKE modulation. No latency
