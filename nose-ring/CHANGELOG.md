# Changelog

Aktuelle Version: **1.16.1**

## 1.16.1 (2026-12-31)

### Changed
- NOSE-RING SYNTH is 6 dB quieter at the output, so chords have room and no longer clip. If a song needs the old volume, turn LEVEL up by 6 dB
- 20 loud presets are another 0.5 to 1.5 dB quieter in the synth. With a chord no factory preset goes above -3 dB now
- NOSE-RING as an effect sounds exactly as before

## 1.16.0 (2026-12-31)

### New
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull
- NOISE on the same board adds soft hiss that follows the music and goes quiet in the gaps. Off by default, and old projects sound the same
- UNDO and REDO at the top right of the display. A preset or RANDOM counts as one step
- Click a knob, then move it with the up and down arrow keys. Hold Shift for finer steps. The chosen knob glows red
- MILK-SHAKE has an X next to MAP that clears just that modulator
- Now for Windows too, as a VST3 test version. No update lamp there yet

### Changed
- MAP shows in white what a modulator already moves. Click a white knob to let it go
- The two preset arrows sit side by side, so they stay put when names get longer
- The open window needs about half the CPU. At sample rates other than 48 kHz the sound needs less, too
- The small lamp next to the badge is always visible. It lights up red when there is an update, and only a click on the lamp opens the news

## 1.15.0 (2026-12-29)

### New
- Added Audio Unit version for Logic Pro and GarageBand, effect and synth. The installer puts it next to the VST3
- Logic Pro and GarageBand send no MIDI to effects. To play notes there, use CC NOSE-RING SYNTH

### Fixed
- A new instance always starts from a clean state

## 1.14.0 (2026-12-29)

### New
- MILK-SHAKE opens on the right, with tall curves. The bright one shows what reaches the target, the dim one the full shape
- MILK-SHAKE: every modulator can move RATE and DEPTH of every other one, and its own. Click MAP, then the knob in the drawer
- AUTO, STONED and SPACED OUT can be modulated
- 30 note values, odd ones like 5/8 and 7/16 too. Click the time for the whole list

### Changed
- The MOD switch flips from left to right, just like the drawer
- MILK-SHAKE: the 100 to 400 % slider sits right next to DEPTH, because that is what it multiplies
- Your old projects and presets are converted and sound the same. Only where a modulator pushed the rate of the next one in SYNC, its steps are finer now

### Fixed
- STONED or SPACED OUT at exactly 50 % was missing from saved presets

## 1.13.0 (2026-12-28)

### New
- STONED: notes sink while they ring, darker and longer, and AUTO comes late
- SPACED OUT: echoes in time with your song that swap sides and climb by octaves
- A level meter for left and right next to the display
- BULL switch in the display: turn him off and you see the overtones instead
- Rest the mouse on any control and it tells you what you will hear

### Changed
- New layout with more room: every group of knobs has its own metal plate with a label, and RANDOM has one to itself
- SOURCE is a proper toggle switch now

## 1.12.0 (2026-12-28)

### New
- AUTO GAIN in the display of the effect: it stays about as loud as your dry signal, whatever preset or knob you choose. On in new instances, off in your old projects, so your mixes stay as they are

## 1.11.0 (2026-12-28)

### New
- A small red light next to the COPYCOW badge tells you when there is an update, and what is new

### Changed
- Fewer presets, but every one of them is different. Your projects and your own presets stay as they are

## 1.10.1 (2026-12-27)

- MILK-SHAKE: Prozentzeichen am Schieber in der Handschrift

## 1.10.0 (2026-12-27)

- MILK-SHAKE: Schieber 100 bis 400 % an jedem Modulator, auf TUNE bis zu vier Oktaven hoch und runter

## 1.9.0 (2026-12-27)

- Effekt: Schalter MIDI im Display. HIT stimmt um und schlaegt an wie bisher, TUNE stimmt nur um
- Effekt: die per MIDI gespielte Note zeigt sich am Nasenring und als Leuchtbogen am TUNE-Regler

## 1.8.2 (2026-12-27)

- Synth: die gespielte Note zeigt sich am Nasenring und als Leuchtbogen am TUNE-Regler, TUNE selbst bleibt stehen

## 1.8.1 (2026-12-27)

- Synth: SYMPATHY folgt bei STRUCTURE links jetzt der gespielten Taste
- Synth: Anschlaege sind gleichmaessiger laut, einzelne Toene gehen nicht mehr unter
- Synth: tiefe Toene bei SOURCE INPUT sind lauter. Der Effekt klingt unveraendert

## 1.8.0 (2026-12-27)

- Jeder Drehregler zeigt sich am Bullen: Ring, Augen, Ohrringe, Hoerner, Gras, Dampf

## 1.7.0 (2026-12-27)

- Bulle im Display, sein Nasenring klingt mit. Klick auf den Ring zupft an
- MILK-SHAKE: ON startet mit +40 %, nur ausgeschaltete Modulatoren sind dunkel, Titel und Leder neu gesetzt

## 1.6.0 (2026-12-27)

- In der DAW heissen die Plugins CC NOSE-RING und CC NOSE-RING SYNTH, alte Projekte finden sie weiter
- MILK-SHAKE: ON je Modulator, MAP weist Ziele per Klick zu, Titel mit Bindestrich
- Neue Instanzen oeffnen mit 90 %, ein Klick auf SIZE stellt diese Groesse wieder ein
- Looks wechseln sofort, Versionsnummer beim Zeigen auf die Plakette

## 1.5.0 (2026-12-26)

- Drei Looks: Metall, Holz, Kuhfell. Fusszeile mit SIZE, LOOKS und MOD
- 420 Presets in zwoelf Kategorien

## 1.4.0 (2026-12-26)

- Neue Oberflaeche nach dem gemeinsamen COPYCOW-Design

## 1.3.0 und 1.3.1 (2026-12-26)

- Acht Modulatoren, Tabelle GRID fuer mehrere Ziele, Verkettung ueber NEXT RATE und NEXT DEPTH
- Drei Reglergroessen, Fenstergroesse einstellbar
- Beim Wechsel von MODE verstummt der Klang nicht mehr

## 1.1.0 und 1.2.0 (2026-12-26)

- Schublade MILKSHAKE mit vier Modulatoren
- Presetliste und eigene Presets, DRIVE deutlich staerker

## 1.0.0 (2026-12-26)

- Erste Version
