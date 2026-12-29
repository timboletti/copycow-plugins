# CC COWA-BONGO

Drum-Synth mit Sequencer (VST3 und AU, macOS): eine Kuh trommelt auf fuenf Milchkannen.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben). Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Cbon Cpcw`. Codes und Parameter-IDs nie aendern. Sie hat nur den Stereo-Ausgang: JUCE schaltet in einer AU immer alle Ausgaenge ein, mit Einzelausgaengen fehlten im Hauptausgang alle Drums (`outputs` in `Processor.cpp`)
- `Source/Engine.h`: der ganze Klang, ohne JUCE, alles eigener Code. Je Schlag eine Stimme mit vierfacher Abtastrate: zwei Sinus mit Phasenmodulation, Wavefolder, Lowpass Gate mit traegem Vactrol, dazu Eigenschwingungen je Fuellung und gefiltertes Rauschen. Schnelle Schlaege auf dieselbe Kanne klingen laenger und heller (`charge`)
- `Source/Seq.h`: Beat, 24 Drums, Tonleitern. Milchhoehe und TUNE werden erst zusammengezaehlt und rasten dann gemeinsam auf der Leiter ein, das Schild an der Kanne zeigt den klingenden Ton
- `Source/Processor.cpp`: `strike` macht aus einem Schlag alle Wiederholungen (DRIPS, SPACED OUT), `fire` liest die Regler erst im Moment des Schlags. So trifft MILK-SHAKE jeden Schlag einzeln
- SOUR: je Kanne zwei Saetze Parameter (`d1tune`, `s1tune` ...), nur LEVEL (`lvl1`) gibt es einmal. `grab`, `turnBy`, `release` sind eine Bewegung mit der Maus und schreiben immer in den naeheren Satz. Mit SHIFT gehen alle fuenf denselben Weg, auch ueber den Anschlag hinaus und zurueck
- UNDO: `mark` macht vor jeder Aenderung einen Schnappschuss von Reglern, Beats und Drums, `settle` wirft ihn nach einem Klick ohne Wirkung wieder weg. Neue Bedienteile muessen `mark` selbst rufen
- Eigene Drums liegen in `Application Support/COPYCOW/COWA-BONGO Drums.xml`, gemeinsam fuer alle Projekte. Der Klang steht trotzdem ganz im Projekt
- Einzelausgaenge `Can 1` bis `Can 5` gibt es nur in der VST3, ab Werk aus. Wer an ist, fehlt im Hauptausgang, bekommt sein eigenes PUNCH, und ROOM bleibt im Hauptausgang
- Ziele der Modulation (`Target`) nie umsortieren, neue ans Ende. Presets und Drums nie umbenennen, Projekte finden sie ueber den Namen
- DRAG WAV rechnet mit einem zweiten Exemplar zwei Durchgaenge und nimmt den zweiten, so klingt der Schwanz vorn weiter
- MIDI: C1 bis E1 sind die Kannen, ab C2 spielt die zuletzt angefasste Kanne chromatisch, C3 ist ihr eigener Ton
- Der COW-Schalter im Display ist zugleich der Schalter fuer Animationen
- `Source/Editor.cpp`: `Stage::units` malt den Klang je Kanne. Die Kurve ist ein Bild aus den Reglern, nicht das echte Signal
- `Source/Cow*`: Geruest aus LACTIC-ACID. Neu: `KnobSpec` kann eigene Funktionen statt eines Parameters bedienen, MAP darf auch ins Display zeigen, UNDO, der Wert statt des Namens beim Drehen
- `design/`: Layouts fuer `render_device.py`, Lack milchblau
