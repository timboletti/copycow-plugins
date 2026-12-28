# CC MOO-BIUS

Phaser, Flanger, Frequency Shifter und Ringmodulator in einer Kette (VST3, macOS). TWIST faehrt stufenlos hindurch.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Klang. Allpass-Kette, Kamm-Delay, Frequency Shifter und Rueckkopplung liegen fest hintereinander, jede Zone macht nur einen Teil davon wirksam. Es wird nirgends zwischen Effekten ueberblendet. Eine Verschiebung um 0,2 Hz ergibt den endlosen Phaser (Barberpole), 5 bis 150 Hz den Shifter, hoch und runter zugleich den Ringmodulator
- Unter 60 kHz laeuft die Kette doppelt so schnell, damit sich beim Verschieben nichts spiegelt. Das kostet 49 Samples Latenz, sie werden der DAW gemeldet und das Original wird mitverzoegert
- Die Rueckkopplung hat zwei Koepfe: einen engen fuer die Resonanz auf der Note von TUNE, einen fernen fuer ECHO
- TUNE ist bei PHASE stufenlos, sonst auf Halbtonschritte. Eine MIDI-Note geht vor und bleibt stehen, bis die naechste kommt oder jemand TUNE dreht
- Mit SYNC haengen langsame Umlaeufe an der Songposition, dieselbe Stelle klingt beim Export wie beim Hoeren
- `Source/Processor.cpp`: Parameter und Presets. Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- `Source/Editor.cpp`: die Szene. Das Band ist ein echtes Moebiusband, nach einer Runde laeuft die Kuh auf der anderen Seite. Die Kurve rechts zeigt die Kerben des laufenden Klangs
- Ziele der Modulation nie umsortieren, neue ans Ende von `kKnobNames`
- `Source/Cow*`: Geruest aus DEJA-MOO, dazu MIDI-Eingang in `CowCore.h`
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `amarant` und Fell `dexter` stehen in `design/farben.txt`
