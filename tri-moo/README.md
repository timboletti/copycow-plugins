# CC TRI-MOO

Synthesizer mit drei Stimmen (VST3 und AU, macOS). BULL, COW und CALF spielen je 24 Klaenge.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Trim Cpcw`. Codes und Parameter-IDs nie aendern
- `ThirdParty/`: Klangkern von Emilie Gillet (MIT). Eigene Aenderungen sind mit `TRI-MOO:` markiert
- `Source/PlaitsVoice.*`: eine Stimme, 48 kHz in Bloecken zu 12, danach Umrechnung auf die Samplerate des Hosts
- `Source/Engine.h`: Tasten, Mischung, Filter, Drive und die Stimmungen DRUNK, STONED, SPACED OUT. Stehen sie auf 0, wird nichts gewuerfelt und nichts verschoben, der Klang ist dann Sample fuer Sample wie in 2.1.0. Echos laufen in eigenen Stimmen (`echo`), die nur rechnen, solange sie klingen
- `Source/Processor.cpp`: Parameter und Presets
- `Source/Stage.h`: Display. `Source/Cow*`: Geruest, stammt aus FAT-COW
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
- Rueckgaengig: `history.h` aus HERD-AGAIN, nicht hier aendern. Nimmt auch Preset-Name, Platine und DX7-Baenke mit zurueck
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, `arrowkeys.h` und `updatelamp.h` stammen aus HERD-AGAIN, nicht hier aendern. Geleiert wird je Stimme ueber die Tonhoehe (`hood.cents`). Dahinter ein Tiefschnitt bei 22 Hz (`LowCut`)

## CPU

Geprueft am 30.12.2026 fuer 2.3.0, ein Kern bei 48 kHz: beim Spielen 1,0 bis 3,0 %, ohne Noten 0,6 % (vorher 1,1 %).
Stimmen, die seit einer halben Sekunde still sind, schlafen bis zum naechsten Anschlag, und DRIVE auf 0 rechnet keine Kennlinie.
Wegen frei laufender Phasen und Zufall laesst sich das nach einer Pause nicht auf null abziehen: Lautheit bei 52 von 55 Presets auf 0,5 dB
gleich, bei den drei verrauschten so verschieden wie sonst zwei Noten. Kein SKIM und kein CREAM: unter 5 %, und der Klangkern laeuft ohnehin fest mit 48 kHz.
