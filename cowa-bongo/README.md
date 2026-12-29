# CC COWA-BONGO

Drum-Synth mit Sequencer (VST3, macOS): eine Kuh trommelt auf fuenf Milchkannen.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben)
- `Source/Engine.h`: der ganze Klang, ohne JUCE, alles eigener Code. Je Schlag eine Stimme mit vierfacher Abtastrate: zwei Sinus mit Phasenmodulation, Wavefolder, Lowpass Gate mit traegem Vactrol, dazu Eigenschwingungen je Fuellung und gefiltertes Rauschen. Schnelle Schlaege auf dieselbe Kanne klingen laenger und heller (`charge`)
- `Source/Seq.h`: Beat, 24 Drums, Tonleitern. Milchhoehe und TUNE werden erst zusammengezaehlt und rasten dann gemeinsam auf der Leiter ein, das Schild an der Kanne zeigt den klingenden Ton
- `Source/Processor.cpp`: `strike` macht aus einem Schlag alle Wiederholungen (DRIPS, SPACED OUT), `fire` liest die Regler erst im Moment des Schlags. So trifft MILK-SHAKE jeden Schlag einzeln
- FRESH und SOUR sind je Kanne zwei Saetze Parameter (`d1tune`, `s1tune` ...). `turn` schreibt immer in den naeheren. Bei ALL verschieben sich alle um denselben Weg, auch ueber den Anschlag hinaus und zurueck
- Ziele der Modulation (`Target`) nie umsortieren, neue ans Ende. Presets und Drums nie umbenennen, Projekte finden sie ueber den Namen
- DRAG WAV rechnet mit einem zweiten Exemplar zwei Durchgaenge und nimmt den zweiten, so klingt der Schwanz vorn weiter
- MIDI: C1 bis E1 sind die Kannen, ab C2 spielt die gewaehlte Kanne chromatisch, C3 ist ihr eigener Ton
- Der COW-Schalter im Display ist zugleich der Schalter fuer Animationen
- `Source/Cow*`: Geruest aus LACTIC-ACID. Neu: `KnobSpec` kann eigene Funktionen statt eines Parameters bedienen, MAP darf auch ins Display zeigen
- `design/`: Layouts fuer `render_device.py`, Lack milchblau
