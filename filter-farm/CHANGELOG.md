# Changelog

## 1.14.0 (2026-12-30)
### New
- 31 step lengths instead of 18, all in one list: from 8 BARS to 1/64T, with odd ones like 5/8 and 7/16. Turn RATE or click STEP on the display
- There is something under the COPYCOW badge. Move the mouse over it for a small circuit board with a switch: CLEAN is the plugin as you know it, ANALOG is warmer and a little uneven, BARN FIND wobbles, drifts out of tune and sounds dull. NOISE adds soft hiss that follows the music
- UNDO and REDO now cover everything: knobs, steps, presets, RANDOMIZE and MILK-SHAKE, up to 100 steps back. They are the two arrows at the top right of the display
- Click a knob and it lights up, then set it with the up and down arrow keys. Hold Shift for finer steps
- MILK-SHAKE: a small X next to MAP clears just that modulator, and so does CLEAR in the MAP line
### Changed
- The clock lever has a name for both positions: HOST SYNC and FREE
- The arrows for the next and previous preset stay side by side in one place
- In MAP, white means this knob is already being moved. Click it again to let go
- HQ is now called QUALITY: WHOLE is the normal sound, CREAM is what HQ was
- FEEL is gone, because STEP has all triplet and dotted notes. Older projects and presets open with the right length, and their automation still works
- Needs a little less CPU and sounds the same

## 1.13.0 (2026-12-29)
### New
- Added Audio Unit version for Logic Pro and GarageBand. The installer puts it next to the VST3

## 1.12.0 (2026-12-29)
### New
- MILK-SHAKE opens on the right, each modulator sits next to its own knobs, with much bigger curves
- 30 note values instead of 16, with odd ones like 5/8 and 7/16. Click the time to pick one from the list
- Every modulator can move RATE and DEPTH of every other one, and its own
- New targets: INPUT, RATE, SWING and LENGTH. They change from step to step, so nothing plays twice
### Changed
- NEXT RATE and NEXT DEPTH are gone, older projects are converted. Where NEXT RATE moved a synced modulator, it lands on the new note values and can sound a little different
- The MOD lever lies on its side: right is open

## 1.11.1 (2026-12-28)
### Changed
- The row of red lights between the display and the plates is gone. The display shows the current step anyway, so the window is a little shorter
- A step that is skipped lights up faintly in the display

## 1.11.0 (2026-12-28)
### New
- MILK switch on the display: turn the bottles off and see the cutoff as one calm line. Your choice is saved with the project, and new instances start with your last one
- Level display next to the big one, showing what goes in and what comes out
- Every control now tells you what it does when you point at it
### Changed
- Five separate metal plates with black labels: PATTERN, ALL STEPS, STEP, CLOCK and OUTPUT
- The window is a little taller. The sound and your projects stay as they are

## 1.10.0 (2026-12-28)
### New
- A small red light next to the COPYCOW badge tells you when there is an update, and what is new
### Changed
- Fewer presets, but every one of them is different. Your projects and your own presets stay as they are

## 1.9.0 (2026-12-28)
### New
- HQ button on the display: cleaner highs, and a ladder filter that saturates in every stage. Clean, Warm, Acid and Grit now sound clearly different
- HQ is as loud as normal quality, so you can compare them fairly. It needs more CPU and is saved with the project. Presets leave it alone
- A small red lamp next to SAFETY: it glows while SAFETY is on and flashes when it catches a peak
### Changed
- With HQ off, everything sounds exactly as before. Old projects load with HQ off

## 1.8.0 (2026-12-27)

- Milchflaschen statt Kuh: jeder Step ist eine Flasche, der Füllstand ist der Cutoff. Es bewegt sich nur die Flasche, die gerade spielt
- Resonance macht Blasen, Drive macht Erdbeermilch, stumme Steps sind leere Flaschen
- Klang unverändert

## 1.7.0 (2026-12-27)

- Eine Kuh läuft über die Cutoff-Linie: springt über stumme Steps, torkelt bei Drunk, wird rot bei viel Drive und grast bei Stopp
- MILK-SHAKE: Klick auf ON startet mit +40 %, wenn der Modulator noch keine Wirkung hat
- MILK-SHAKE: nur ausgeschaltete Modulatoren sind gedimmt, die Kurven laufen auch bei DEPTH 0
- Kuhfell: Lederstücke der Schublade sitzen gleichmäßiger um die Schrift

## 1.6.1 (2026-12-27)

- Neue Instanzen starten ohne Drive: alle Steps in Muster A und B stehen auf 0
- Presets und Projekte bleiben unverändert

## 1.6.0 (2026-12-27)

- MILK-SHAKE: ON schaltet jeden Modulator aus und ein, seine Einstellungen bleiben stehen
- MAP weist Ziele per Klick auf den Regler zu, mit Umschalttaste kommen weitere dazu
- Neue Instanzen öffnen mit 90 % (1116 x 736), ein Klick auf SIZE stellt diese Größe wieder ein
- Der Installer entfernt auch die alte COPYCOW FILTER-FARM

## 1.5.3 (2026-12-27)

- Kleinere Startgröße, die Modulations-Schublade heißt jetzt MILK-SHAKE

## 1.5.2 (2026-12-27)

- Name in der DAW und als Datei: CC FILTER-FARM. Alte Projekte finden das Plugin weiter
- Looks wechseln sofort, die Plakette zeigt beim Zeigen Name und Version

## 1.5.1 (2026-12-27)

- Presetliste bleibt nach dem Loslassen der Maus offen, kein doppelter Text mehr bei PRESET

## 1.5.0 (2026-12-26)

- Drei Looks: Metall, Holz und Kuhfell. Fußzeile mit SIZE, LOOKS und MOD
- 420 Presets in 12 Kategorien

## 1.0 bis 1.4 (25. und 26.12.2026)

- 1.4: Gehäuse wahlweise in Holz
- 1.3: MILK-SHAKE ersetzt den eigenen LFO und Envelope Follower. Alte Projekte und Presets werden beim Laden umgerechnet
- 1.1: Ein Randomize-Knopf mit eigenen Namen, stumme Steps lassen sich überspringen
- 1.0: Erste Version, damals FILTERSTEP
