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
- `Source/Beat.h`: aus Muster und Reglern werden Schlaege (`events`). Dieselbe Rechnung fuer Ton, Display und DRAG MIDI, haengt nur an Takt und Schritt. So klingt ein Export jedes Mal gleich
- `Source/Processor.cpp`: plant einen halben Schritt voraus, damit DRUNK und HUMAN auch zu frueh kommen koennen, ohne Latenz. Warteschlange in Schritten statt Samples, Tempowechsel und Loops gehen dadurch von selbst
- Steht der Song, spielt `preview` einen Takt als Kostprobe, GO laeuft, solange man drueckt
- MIDI: C, F# und G# sind die geschlossene, D und A# die offene, in jeder Oktave
- MOVE, FILL EVERY, CHOKE, LEVEL und SEQ bleiben bei Presets und RANDOM stehen
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- Beschriftung schwarz direkt auf dem Blech, ohne schwarze Schilder (Tim, 29.12.2026)
- `Source/CowUi.*`: Geruest aus BUCK-IT. `design/layout_geraet.json`: Layout fuer `render_device.py`
