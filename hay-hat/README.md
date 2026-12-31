# CC HAY-HAT

Hihat-Instrument mit Sequencer (VST3 und AU, macOS): offen und geschlossen, ohne MILK-SHAKE.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben). Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Hayh Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang, ohne JUCE. Doppelte Abtastrate, je Schlag eine Stimme, mit WIDE zwei. Alle Stimmen teilen sich einen Zufall, die Reihenfolge der `rnd()`-Aufrufe in `trigger` gehoert deshalb zum Klang
- LAYER 1 und 2 (`Settings::ly`) sind zusaetzliche Stimmen auf jedem offenen Schlag, auch in Echos. LEVEL 0 heisst aus und kostet nichts. Die geschlossene hat bewusst keine
- CUT (`cutSet`, `makeup`): 24 dB je Oktave von 20 bis 1,1 kHz, der Tiefschnitt der Hat rutscht mit. `makeup` gleicht je Typ die Lautstaerke aus, gemessen. Ganz rechts laeuft es nicht mit und kostet nichts
- UNDO: `rest` merkt sich im Fenster laufend den Stand, `settle` vergleicht nach jeder Bedienung und legt den alten ab. Neue Regler sind von selbst dabei, eigene Zustaende muessen in `Snap`
- PAN (`spot`): Mitte ist genau 1, nach aussen rueckt die Breite aus WIDE zusammen, damit keine Hat verloren geht
- Platine unter der Plakette: Klang `Source/hoodsound.h`, Bild `Source/hood.h`, beide fuer alle Plugins gleich. Liegt auf dem ganzen Ausgang, dahinter bei BARN FIND 4,5 dB Ausgleich und der Tiefschnitt `LowCut` (1000 Hz, nur wenn die Platine etwas tut). Stellung steht in `HoodState`, kein Parameter, nicht im UNDO
- Pegel: `kRoom` macht alles 4 dB leiser, ganz am Ende hinter Begrenzer und Platine. LEVEL zeigt dieselben Werte, die Anzeige misst dahinter. Gemessen: Presets ueblich -5,2, hoechstens -4,2 dB, RANDOM ueblich -4,8, hoechstens -4,1 dB
- Look: hellblau umgefaerbt, nicht gerendert, mit `python3 werkzeug/umfaerben.py hay-hat eis 71537e0e hay-hat/Assets`. Farben im Code stehen oben in `CowUi.h` und `Editor.cpp`: orange ist offen, gelb geschlossen
- Pfeiltasten: `arrowkeys.h`, fuer alle Plugins gleich. `nudged` meldet sie dem UNDO, schnelles Tippen ist ein Schritt. Cmd+Z nicht abfangen, das gehoert der DAW
- `Source/Beat.h`: aus Muster und Reglern werden Schlaege (`events`). Dieselbe Rechnung fuer Ton, Display und DRAG MIDI, haengt nur an Takt und Schritt. So klingt ein Export jedes Mal gleich
- `Source/Processor.cpp`: plant einen halben Schritt voraus, damit DRUNK und HUMAN auch zu frueh kommen koennen, ohne Latenz. Warteschlange in Schritten statt Samples, Tempowechsel und Loops gehen dadurch von selbst
- Steht der Song, spielt `preview` einen Takt als Kostprobe, GO laeuft, solange man drueckt
- MIDI: C, F# und G# sind die geschlossene, D und A# die offene, in jeder Oktave
- MOVE, FILL EVERY, CHOKE, LEVEL und SEQ bleiben bei Presets und RANDOM stehen
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- Beschriftung schwarz direkt auf dem Blech, ohne schwarze Schilder (Tim, 29.12.2026)
- `Source/CowUi.*`: Geruest aus BUCK-IT. `design/layout_geraet.json`: Layout fuer `render_device.py`

## CPU (30.12.2026, 1.4.0)

Prozent eines Kerns bei 48 kHz auf dem Linux-Rechner, nur die Engine. Auf Tims Mac nicht gemessen.

| | 1.3.3 | 1.4.0 |
|---|---|---|
| Normales Muster | 1,35 | 1,28 |
| SWIRL und WIDE, langes DECAY | 6,5 | 5,9 |
| Teuerster Klang, zwei Layer | 16,6 | 15,1 |

- Gespart: Nenner der Filter je Stimme gemerkt (`tune`), Halbbandfilter am Stueck. Klang gegen 1.3.3 Bit fuer Bit gleich, fuenf Testklaenge
- Oszillatoren ohne Verzweigung haben nichts gebracht
- Kein Schalter fuer die Qualitaet. Reicht es auf dem Mac nicht, waere der Weg zu SKIM: Stimmen ohne doppelte Abtastrate
