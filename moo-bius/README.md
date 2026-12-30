# CC MOO-BIUS

Phaser, Flanger, Frequency Shifter und Ringmodulator in einer Kette (VST3 und AU, macOS). TWIST faehrt stufenlos hindurch.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: normaler Effekt, `aufx Mbiu Cpcw`, obwohl das Plugin MIDI-Noten annimmt (Tim, 29.12.2026). `aumf` zeigt Logic nur im Instrument-Slot, der Ton muesste per Side Chain hinein. TUNE spielt man deshalb nur in der VST3 mit Noten. Codes, Bundle-ID und Parameter-IDs nie aendern. Ein zusaetzlicher `aumf`-Eintrag waere spaeter moeglich
- Mono hinein, Stereo heraus gibt es nur in der AU (`isBusesLayoutSupported`), damit die VST3 sich nicht aendert
- `Source/Engine.h`: Klang. Allpass-Kette, Kamm-Delay, Frequency Shifter und Rueckkopplung liegen fest hintereinander, jede Zone macht nur einen Teil davon wirksam. Es wird nirgends zwischen Effekten ueberblendet. Eine Verschiebung um 0,2 Hz ergibt den endlosen Phaser (Barberpole), 5 bis 150 Hz den Shifter, hoch und runter zugleich den Ringmodulator
- Unter 60 kHz laeuft die Kette doppelt so schnell, damit sich beim Verschieben nichts spiegelt. Das kostet 49 Samples Latenz, sie werden der DAW gemeldet und das Original wird mitverzoegert
- Die Rueckkopplung liest auf der Note von TUNE. Wiederholungen gibt es nur bei SPACED OUT, mit SYNC im Takt
- Waerme: `soft` nach jeder zweiten Allpass-Stufe, `tube` am Eingang, gerade Obertoene nur bis FLANGE (danach gaebe der Gleichanteil einen Fremdton). Nicht in die Rueckfuehrung der Stufen legen, dort verzerrt es tiefe Toene stark
- Ein dritter Kanal rechnet rechts ohne WIDE und DRUNK mit, daraus kommt unter etwa 150 Hz der Bass. Bei RING abgeschaltet. Ohne WIDE und DRUNK ruht er, spart ein Drittel CPU
- TWIST ist ein Klickschalter mit gerenderter Nase (`Assets/nase.jpg`, 7 x 7 Bilder, `steps`/`strip` in `CowUi.h`, gerendert mit `design/render_nase.py`). Der Parameter bleibt stufenlos, damit Modulation und Automation gleiten
- TUNE ist bei PHASE stufenlos, sonst auf Halbtonschritte. Eine MIDI-Note geht vor und bleibt stehen, bis die naechste kommt oder jemand TUNE dreht
- Mit SYNC haengen langsame Umlaeufe an der Songposition, dieselbe Stelle klingt beim Export wie beim Hoeren
- SPEED hat einen Kranz aus 15 kleinen Lampen (`ringLamp`, `tickRing` in `Editor.cpp`, Loecher in `design/layout_geraet.json`), auf demselben Winkel wie der Strich am Knopf. Er zeigt den bewegten Wert, also auch MILK-SHAKE
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, wirkt auf alles. Dahinter der sanfte Tiefschnitt bei 25 Hz (`LowCut` in `Engine.h`), nur wenn die Platine etwas tut
- UNDO und REDO: `history.h`. Pfeiltasten: `arrowkeys.h`, TWIST geht dabei von Stellung zu Stellung. Diese Dateien sind in allen Plugins gleich, hier nichts aendern
- `Source/Processor.cpp`: Parameter und Presets. Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- `Source/Editor.cpp`: die Szene. Das Band ist ein echtes Moebiusband, nach einer Runde laeuft die Kuh auf der anderen Seite. Die Kurve rechts zeigt die Kerben des laufenden Klangs
- COWS im Display ist kein Parameter, sondern wie LOOKS im Projekt und als letzte Wahl gespeichert (`cows` in `CowCore.h`)
- Ziele der Modulation nie umsortieren, neue ans Ende von `kKnobNames`
- DRUNK, STONED und SPACED OUT sind seit 1.3.0 Regler. `MooProcessor::convert` rechnet Projekte bis 1.2.1 um (Schalter mal AMOUNT, 16 Notenwerte, NEXT RATE und NEXT DEPTH), erkannt an der fehlenden Eigenschaft `shake`
- `Source/Cow*`: Geruest aus DEJA-MOO, Schublade aus LACTIC-ACID 1.3.0, Hinweise aus COW-RUS, dazu MIDI-Eingang in `CowCore.h`. Hinweistexte in `tipFor` (`Editor.cpp`)
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `amarant` und Fell `dexter` stehen in `design/farben.txt`

## CPU

Gemessen in der Cloud bei 48 kHz, 31.12.2026, das ganze Plugin ohne Bild. Grundpreset 2,9 % eines Kerns (vorher 3,7), teuerster Fall 3,7 % (vorher 5,9).
Nach 1,3 Sekunden Stille ruht die Kette ganz (`doze`), vorher kostete auch Stille 2,9 bis 5,2 %. Die Umlaeufe gehen dabei weiter.
Wie: Links und rechts laufen nebeneinander (`Two`, SSE2 oder NEON), Potenzen im Regelteil werden nur bei Aenderung neu gerechnet, `bent` ersetzt `std::tanh`.
Unterschied zu 1.4.0 in zwoelf Faellen hoechstens -143 dB. Fuer SKIM, WHOLE, CREAM ist das zu wenig, es gibt keinen Schalter.
Das Bild kostet 3 bis 4 ms (JUCE-Software-Renderer, 100 %).
