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
