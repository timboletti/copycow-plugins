# CC COWA-BONGO

Drum-Synth mit Sequencer (VST3 und AU, macOS): eine Kuh trommelt auf fuenf Milchkannen.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben). Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Cbon Cpcw`. Codes und Parameter-IDs nie aendern. Sie hat nur den Stereo-Ausgang: JUCE schaltet in einer AU immer alle Ausgaenge ein, mit Einzelausgaengen fehlten im Hauptausgang alle Drums (`outputs` in `Processor.cpp`)
- `Source/Engine.h`: der ganze Klang, ohne JUCE, alles eigener Code. Je Schlag eine Stimme mit vierfacher Abtastrate: zwei Sinus mit Phasenmodulation, Wavefolder, Lowpass Gate mit traegem Vactrol, dazu Eigenschwingungen je Fuellung und gefiltertes Rauschen. Schnelle Schlaege auf dieselbe Kanne klingen laenger und heller (`charge`)
- `Source/Seq.h`: Beat, Drums, Tonleitern, Stimmungen (`kVibe`) und SEQ (`groove`). Waehlbar sind nur die 19 aus `kPerc`, die anderen (KICK, SNARE, CLAP, HAT ...) bleiben in `kDrum`, weil alte Projekte sie kennen. Milchhoehe und TUNE werden erst zusammengezaehlt und rasten dann gemeinsam auf der Leiter ein, das Schild an der Kanne zeigt den klingenden Ton
- `Source/Processor.cpp`: `strike` macht aus einem Schlag alle Wiederholungen (DRIPS, SPACED OUT), `fire` liest die Regler erst im Moment des Schlags. So trifft MILK-SHAKE jeden Schlag einzeln
- SOUR: je Kanne zwei Saetze Parameter (`d1tune`, `s1tune` ...), nur LEVEL (`lvl1`) gibt es einmal. `grab`, `turnBy`, `release` sind eine Bewegung mit der Maus und schreiben immer in den naeheren Satz. Mit SHIFT gehen alle fuenf denselben Weg, auch ueber den Anschlag hinaus und zurueck
- RANDOM: `randomise (parts, only)`, Teile `Seq`, `Sounds`, `Melody`. SOUND haelt die Noten, indem Milch und TUNE sich ausgleichen (`rollSound`). VIBE und WILD stehen im Projekt, sind aber keine Parameter
- MUTE, die Lautstaerken und PAN (`mute1`, `lvl1`, `pan1` ...) fassen weder Presets noch RANDOM an, nur eine eigene Drum bringt ihre Lautstaerke mit
- PAN: `panOf` ist der Platz ab Werk. Die Parameter stehen ganz am Ende. Das Ziel `TPan` hat RATE und DEPTH um eine Stelle verschoben, `convert` gleicht das bei Projekten vor 1.5.0 aus
- Eigene Presets: `Source/userpresets.h` ist der gemeinsame Baustein, hier nicht aendern. Was nicht in die Datei kommt, steht im Konstruktor (`fixed`). Fuer UNDO merkt sich `watch` den Stand davor, `watched` macht den Schritt daraus
- Preset-Liste: alle Baenke auf einen Blick, je Bank ein Block mit hoechstens 7 (`Screen::cell`)
- Steht der Song, spielt `taste` den neuen Beat einmal vor. `hush` raeumt den vorigen weg
- UNDO: `mark` macht vor jeder Aenderung einen Schnappschuss von Reglern, Beats und Drums, `settle` wirft ihn nach einem Klick ohne Wirkung wieder weg. Neue Bedienteile muessen `mark` selbst rufen, fuer Mausrad und Pfeiltasten `nudge` (schnelle Schritte zaehlen als einer). Die Platine meldet sich ueber `hoodMoved`
- Platine: `circuit` und `lowCut` im Prozessor, einmal fuer den Hauptausgang und je einmal fuer die Einzelausgaenge, jeder mit eigenem Rauschen. Geleiert wird je Kanne ueber die Tonhoehe (`engine.lean`), nicht ueber eine Verzoegerung. Tiefschnitt bei 25 Hz, weil CREAM und Toms weit hinuntergehen
- Pfeiltasten im Display: `Stage::choose` merkt sich, was angefasst wurde, `Stage::step` bewegt es. `screenAreas` zeigt MAP, wo die Ziele im Display liegen, und muss zu `screenTarget` passen
- Pegel: `kTrim` (3 dB) ganz am Ausgang hinter Platine und Tiefschnitt, auch an den Einzelausgaengen. Die Anzeige misst dahinter. Gemessen mit 1.4.0: Presets mittig -5,5 dB, lautestes -3,5, 80 Wuerfe RANDOM hoechstens -3,5, 80 der Schublade hoechstens -3,2
- Neue eingebaute Drum: Hat jemand eine eigene mit demselben Namen, bekommt die eigene beim Lesen eine Nummer (`readShelf`)
- Eigene Drums liegen in `Application Support/COPYCOW/COWA-BONGO Drums.xml`, gemeinsam fuer alle Projekte. Der Klang steht trotzdem ganz im Projekt
- Einzelausgaenge `Can 1` bis `Can 5` gibt es nur in der VST3, ab Werk aus. Wer an ist, fehlt im Hauptausgang, bekommt sein eigenes PUNCH, und ROOM bleibt im Hauptausgang
- Ziele der Modulation (`Target`) nie umsortieren, neue ans Ende. Presets und Drums nie umbenennen, Projekte finden sie ueber den Namen
- DRAG WAV rechnet mit einem zweiten Exemplar zwei Durchgaenge und nimmt den zweiten, so klingt der Schwanz vorn weiter
- MIDI: C1 bis E1 sind die Kannen, ab C2 spielt die zuletzt angefasste Kanne chromatisch, C3 ist ihr eigener Ton
- Der COW-Schalter im Display ist zugleich der Schalter fuer Animationen
- `Source/Editor.cpp`: `Stage` ist das Display, `canKnob` baut die Regler auf den Platten der Drums. Namen, Trefferlinie und MUTE malt `paintPanel`, neu gezeichnet wird nur das Stueck, das sich aendert (`tickPanel`)
- `Source/Cow*`: Geruest aus LACTIC-ACID. Neu: `KnobSpec` kann eigene Funktionen statt eines Parameters bedienen, MAP darf auch ins Display zeigen, UNDO, der Wert statt des Namens beim Drehen
- `design/`: Layouts fuer `render_device.py`, Lack milchblau. Seit 1.6.0 lila umgefaerbt: `python3 werkzeug/umfaerben.py cowa-bongo lila c7192424 cowa-bongo/Assets`, danach dasselbe mit `schublade` am Ende fuer MILK-SHAKE

## CPU (30.12.2026, 1.3.0)

Prozent eines Kerns bei 48 kHz auf dem Linux-Rechner, messen mit `CowTests cpu`. Auf Tims Mac nicht gemessen.

| | 1.2.0 | 1.3.0 |
|---|---|---|
| Start-Preset | 8,9 | 4,0 |
| Nichts spielt | 1,3 | 0,2 |
| Teuerstes Preset | 40,6 | etwa 17 |

- Gespart: vier Samples auf einmal (`F4`), Stimmen in Bloecken von 32, Huellkurven ohne `exp`, Teile unter -100 dB und der leere Raum werden nicht mehr gerechnet
- Gleicher Klang: Gegen 1.2.0 bleibt ein Rest von -33 bis -71 dB. Er kommt vom Rundungsfehler der alten Phase, mit genauer Phase weicht 1.2.0 fast genauso weit von sich selbst ab
- Kein Schalter fuer die Qualitaet: Das Start-Preset liegt unter 5 %. Darueber liegen nur Presets, in denen fast alle 28 Stimmen klingen. Reicht das auf dem Mac nicht, waere 2-fache Ueberabtastung der Weg zu SKIM
- Bild (1.4.0): 4 bis 7 ms je Bild, fast alles sind Kuh und Kannen. Bei verdecktem Fenster wird nicht gemalt
