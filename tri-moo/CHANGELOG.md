# Changelog

## 2.4.5 (2026-12-31)

### Changed
- Preset files now carry the plugin in their name, like FAT UDDER - TRI-MOO.moo, so your friends see where they belong. Older files keep working and get the new name when you SAVE them again

## 2.4.4 (2026-12-31)

### Changed
- The display now says MODE in front of STACK, SPLIT and PASS, right in the middle

## 2.4.3 (2026-12-31)

### Changed
- Three preset buttons that stay in place: SAVE, FOLDER, DELETE. SHARE is gone, because FOLDER shows you the same .moo file, ready to send
- DELETE is dimmed until you pick one of your own presets
- DELETE asks before it throws a preset away

## 2.4.2 (2026-12-31)

### New
- FOLDER next to SAVE opens the folder with your presets. Files you put in there show up under USER by themselves

## 2.4.1 (2026-12-31)

### Fixed
- SAVE said COULD NOT SAVE on some Macs, because another installer had locked the shared preset folder. Your presets now live in a folder of their own, and if that is locked too, TRI-MOO finds another place

## 2.4.0 (2026-12-31)

### New
- Save your own presets. Click the preset name, then SAVE. They live in the new group USER at the top of the list, with the name of who made them
- SHARE makes a small .moo file you can send to a friend. It lands in your Music folder, in COPYCOW Presets
- Got a .moo file? Drop it anywhere on TRI-MOO. It plays right away and stays under USER
- Pitch bend, two semitones up and down
- The mod wheel adds vibrato and opens TIMBRE
- The sustain pedal holds your notes. You hear it most with DECAY all the way up

### Changed
- RANDOM, also the one in MILK-SHAKE, checks how loud the new sound is and turns it down if it would be too loud
- The arrows next to the preset name also go through your own presets

## 2.3.4 (2026-12-31)

### Fixed
- The eleven presets that got quieter in 2.3.3 sound and look like before again. They are only up to 3 dB quieter now, at the very output, and no knob is moved for it. Load the preset again if you saved a song with 2.3.3

## 2.3.3 (2026-12-31)

### Changed
- Eleven presets were too loud and are turned down, so their peaks stay below -3 dB: TIPSY AURORA, SHINY BAREFOOT, DARK THREE IDIOTS, SHINY PROCESSION, PLAIN CAMPFIRE, LOST CALF, SLEEPY LULLABY, SLEEPY GRANDMA, HAY FEVER, HUNGRY SUNDAY and SHINY MOONSHINE. Songs you already have keep their levels

## 2.3.2 (2026-12-31)

### New
- A new preset to start with: FRESH MILK. The bull plays VCF SAW, the cow TWO SAWS an octave up, and the calf puts airy STRINGS on top. It is the first one in the TECHNO list

### Changed
- A new TRI-MOO now starts in STACK, so every key plays all three. Songs you already have keep the mode they were saved with

## 2.3.1 (2026-12-31)

### Changed
- With DECAY all the way up, every sound that holds now rings out for several seconds after you let go. Only STRINGS did that before. Songs and presets that use it get a longer tail, turn DECAY down for a shorter one
- UNDO and REDO are bigger, each in its own box, and sit in the top right corner of the display, away from the presets
- The COWS switch moved a little to the left to make room

## 2.3.0 (2026-12-30)

### New
- MILK-SHAKE can turn the SOUND wheels. Every new note picks up the sound the wheel is on at that moment, notes that are still ringing keep theirs. Try DICE on it for a different sound with every note
- MILK-SHAKE shows clearly what a modulator already moves: while you use MAP it glows white, everything else stays green. Click a white one again and the modulator lets go of it
- CLEAR for a single modulator: CLEAR X under its curve, or CLEAR in the display while you use MAP
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull
- NOISE on the same board adds a soft hiss that follows the music and goes quiet in the gaps. It is off at first, and presets and RANDOM leave the board alone
- UNDO and REDO, the two small arrows next to the preset name. They cover knobs, switches, presets, RANDOM, MILK-SHAKE and DX7 banks, up to 100 steps back
- Two arrows next to the keys of each cow step through her sounds
- Click a knob and it lights up, then set it with the up and down arrow keys. Hold Shift for finer steps

### Changed
- The two preset arrows sit side by side in front of the name, so they stay put when the name gets longer
- Needs about half the CPU while nothing is playing
- The list of news now opens with a click on the small lamp next to the badge, no longer with a click on the badge

### Fixed
- STRINGS with DECAY all the way up rings out for a few seconds after you let go. It used to stop sooner than with DECAY just below

## 2.2.0 (2026-12-29)

### New
- Added Audio Unit version for Logic Pro and GarageBand. The installer puts it next to the VST3
- DRUNK: the cows miss their notes, find them and sway on, each in her own way
- STONED: late, dull and sinking. Now and then a cow gets stuck on her note and slides way down
- SPACED OUT: notes come back as echoes in time with the song, an octave up each time, from cow to cow and side to side
- A new group of presets called MOOD
- MILK-SHAKE can move all three
- You can see it: the cows stagger, chew with red eyes or float above the meadow

### Changed
- EFFECT, LUCK and OUTPUT moved closer together to make room. Your songs sound the same as before

### Fixed
- MILK-SHAKE: the shapes that react to hits stopped working when you played keys. They do again

## 2.1.0 (2026-12-29)

### New
- MILK-SHAKE opens on the right now, with tall curves and every modulator next to its own knobs
- MILK-SHAKE: every modulator can move RATE and DEPTH of every other one, and a slider makes it up to four times stronger
- MILK-SHAKE: 30 note values instead of 16, from 8 bars to 1/64, with odd ones like 5/8 and 7/16. Click the time for the list
- ATTACK, CHASE and MASTER can be modulated

### Changed
- The level meter has its own display at the top, as wide as one cow
- Two screws per plate instead of four, small signs say what each plate is for, and there is more room between the knobs
- COWS off hides the cows completely. The waves, the keys and the meter stay
- The waves sit in the middle of the picture

### Fixed
- Extra MILK-SHAKE targets on AUX, now called BLEND, got lost in projects from 1.4.0 and older

## 2.0.0 (2026-12-28)

### New
- ATTACK for each cow, right next to DECAY. It fades notes in, for pads and soft starts
- A stereo level meter next to MASTER. Click it for the loudest peak
- The COWS slider in the display lets them move or stand still
- The keys in the display light up for what each cow plays, and they play the cow they sit under

### Changed
- TRI-MOO is a pure synth now: the sequencer is gone, and with it RUN, SEQ, SWING and the scale. Songs that used it keep their sound, but need MIDI notes from now on
- CHASE has its own knob for COW and for CALF
- The bottom row is split into small plates
- Presets that only differed in their steps are gone

## 1.4.1 (2026-12-28)

### Changed
- AUX is called BLEND now. It fades to a second version of the sound, and when you hover over it, it tells you which one
- DECAY moved up next to HARMO, TIMBRE and MORPH. All four are the same size now

## 1.4.0 (2026-12-28)

### New
- MASTER sets the overall volume, up to +6 dB, with a red light that warns you when it gets too loud. Presets and RANDOM leave it alone
- Every knob, button and field explains itself when you hover over it. HARMO, TIMBRE and MORPH tell you what they do for the chosen sound

### Changed
- The bottom row follows the sound now: how the cows play, then the tone, then RANDOM, and MASTER last. AUX sits before DECAY
- The update light next to the badge is always there now: dark when you are up to date, glowing red when there is something new

## 1.3.0 (2026-12-28)

### New
- A small red light next to the COPYCOW badge tells you when there is an update, and what is new

### Changed
- Fewer presets, but every one of them is different. Your projects stay as they are

## 1.2.0 (2026-12-27)

- Ein Klang je Kuh, die vier Klangfaecher sind weg
- Schritte und Tasten im Display fast doppelt so hoch
- Drei Preset-Teile an den einen Klang angepasst

## 1.1.3 (2026-12-27)

- Presets und RANDOM lassen STACK, SPLIT und PASS so, wie sie eingestellt sind

## 1.1.2 (2026-12-27)

- MILK-SHAKE-Schriftzug: Untertitel so breit wie der Name und kraeftiger, Leder im Kuhfell-Look passend dazu

## 1.1.1 (2026-12-27)

- Startet mit den Tasten statt mit dem Sequencer. RUN oder SEQ schaltet ihn ein
- Presets und RANDOM lassen RUN und SEQ, wie sie sind
- SPLIT von den Tasten: tief BULL, Mitte COW, hoch CALF
- Fenster laesst sich an der Ecke stufenlos groesser und kleiner ziehen
- Sequencer an: steht noch PASS, springt es auf SPLIT
- Text zu STACK, SPLIT und PASS steht nur noch einmal im Display

## 1.1.0 (2026-12-27)

- PAN je Kuh, auch als Ziel im MILK-SHAKE
- WIDE fuer alle drei zusammen, Tiefen bleiben in der Mitte, in Mono hebt es sich auf
- Alle Presets und RANDOM stellen PAN und WIDE mit ein

## 1.0.1 (2026-12-27)

- MILK-SHAKE im Kuhfell-Look: kürzeres Leder, passend zur Schrift, Schrift etwas höher

## 1.0.0 (2026-12-27)

- Erste Version
