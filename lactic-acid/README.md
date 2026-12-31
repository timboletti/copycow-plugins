# CC LACTIC-ACID

Acid-Sequencer mit eigenem Synth (VST3 und AU, macOS). Spielt selbst, schickt Noten an andere Synths und gibt die Line als MIDI-Clip her.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben). Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Lact Cpcw`, gibt auch MIDI aus. Codes und Parameter-IDs nie aendern. Eine eigene MIDI-Effekt-Fassung gibt es bewusst nicht (Tim, 29.12.2026)
- `Source/Seq.h`: Lines. Jeder Schritt hat drei feste Zufallszahlen fuer Note, Accent und Slide, NOTES, ACCENTS und SLIDES sind nur Schwellen darueber. Zurueckdrehen bringt deshalb dieselbe Line. `cook` sind die fuenf STYLEs, gleicher Wurf und anderer STYLE ergibt eine verwandte Line
- `Source/Engine.h`: Klang. Saege oder Rechteck, Diodenleiter mit vierfacher Abtastung, eigene kurze Huellkurve fuer Accents, SUB an Filter und DRIVE vorbei mit eigener Huellkurve und 24 dB/Oktave ab 140 Hz, dann PHASER (nur ueber LOW CUT), ECHO, REVERB nach dem Griesinger-Aufbau aus Mutable Instruments (MIT-Lizenz, Text im Code). Lautheit je CHARACTER und TYPE steht in einer Tabelle, bei Aenderungen am DRIVE neu messen
- `Source/Processor.cpp`: Noten werden eine Drittel-Sechzehntel im Voraus geplant, damit DRUNK auch zu frueh spielen kann. Gleichzeitig: erst die neue Note an, dann die alte aus, sonst binden Slides in anderen Synths nicht
- Laeuft der Song, verschieben MIDI-Tasten die Line (C3 = unveraendert). Steht er, spielen sie den Synth
- Raster (`div`): 4, 3 oder 6 Schritte je Viertel. Presets lassen es in Ruhe
- MUTATE nimmt fuer die Modulation den hoechsten Stand der Runde. Sonst steht eine Welle im Takt genau am Rundenanfang auf null und es passiert nie etwas
- Presets fassen Tonart, MASTER, MIDI/SYNTH und Exemplar nicht an. Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- Ziele der Modulation (`Target`) nie umsortieren, neue ans Ende
- `Source/Editor.cpp`: `Stage` ist das Sequencer-Feld, `Cow` das Gesicht aus 80 x 100 Punkten, `Nose` der Klickschalter, `Fader` der Raster-Schieber
- `Source/Cow*`: Geruest aus MOO-BIUS, Fenstergroesse stufenlos wie in TRI-MOO. Die Schublade klappt hier rechts auf, 424 x 885, die Zeilen im Display liegen auf der Hoehe ihrer Platten
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Fell `saeure` ist gelb-schwarz wie der Acid-Smiley, der gelbe Lack steht im Layout
- Keine fremden Marken- oder Geraetenamen in Texten verwenden
- Taktwerte von ECHO und PHASER: Presets zaehlen nach der alten Liste aus 1.0.0 (`kEchoV1`, `kSweepV1`), Projekte mit `timings` unter 6 werden beim Laden umgerechnet
- Exemplare (`kUnit`): letzte Zahl ist der Lautheitsausgleich, nach Aenderungen neu messen
- Kein Schalter fuer Animationen: Tim will hier keinen, die Kuh gehoert immer dazu (28.12.2026)
- INPUT (`input`): 0 SEQ, 1 NOTES, 2 CHORD (Reihenfolge nie aendern, 1 hiess in 1.6 MIDI). CHORD: ab drei Tasten, `readChord`, Grundton der Line wird der Grundton des Akkords, jeder Ton faellt auf den naechsten Akkordton (`Play::above0`). Die Tonhoehe steht erst in `fire` fest, damit ein Akkord auf dem Schlag sofort gilt
- Richtung, START und RESET: `walk` in `Seq.h`. Ohne sie laeuft exakt der alte Weg (`Play::plain`)
- Bei NOTES laeuft der Sequencer nicht, Tasten spielen den Synth direkt. `synth` (bis 1.5 der Schalter MIDI/SYNTH) hat keinen Schalter mehr, bleibt aber fuer alte Automationen
- UNDO (`history.h`): ausser den Parametern laufen die eigenen Lines (`original`) mit, nicht das, was MUTATE daraus macht. HOLD, MOO und die Wahl von A bis D zaehlen nicht. Der rote Knopf holt erst die eigene Line zurueck, sonst wie der Pfeil
- Platine: das Leiern sitzt als `Tone::cents` auf der Tonhoehe, der Rest vor MASTER, dahinter der Tiefschnitt ab 20 Hz (`LowCut`) und ein Lautheitsausgleich (`lift`)
- Aufklapplisten im Display: `list`, `paintDrop`, `clickDrop`. STEPS setzt dort TONES mit

## CPU

Geprueft am 31.12.2026 (Linux-Server, 48 kHz), Prozent eines Kerns, nur der Klang, 1.9.0 gegen 1.10.0:
Startklang 7,8 auf 4,7, ohne SUB und Effekte 6,2 auf 3,1, KEFIR mit FOLD 8,8 auf 5,3, BLUE mit DRIVE voll 9,2 auf 4,8.
Gespart: Filter startet mit dem Verlauf der letzten Werte und hoert auf, wenn es passt, Kehrwerte laufen gleichzeitig, eigene schnelle Funktionen fuer tanh, sin und 2 hoch x, FIR in Achterbloecken.
Rest gegen 1.9.0 unter -130 dB, mit MOO -91, bei POWDER -79 (dort rundet der Klang selbst auf Stufen).
Kein SKIM, dafuer braucht es zu wenig. Kein CREAM: bis 110 Hz liegen Spiegelfrequenzen unter -80 dB, bei 440 Hz um -50 dB, achtfache Abtastung bringt erst darueber etwas.
