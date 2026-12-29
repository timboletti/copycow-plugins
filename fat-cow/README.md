# CC FAT-COW

Verzerrer fuer Bassmusik (VST3 und AU, macOS). Ein grosser FAT-Knopf, fuenf Kennlinien, drei Haerten (CALF, COW, BULL), wahlweise drei Baender.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Fatc Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. 4-fach ueberabgetastet, dazu Anti-Aliasing ueber Stammfunktionen (ADAA). Sub, Dry und Wet laufen durch dieselben Filter und bleiben phasengleich
- `Source/Analog.h`: HQ-Fassungen von DIODE (Schaltung, `Libs/chowdsp_wdf`, BSD) und TAPE (Hysterese nach Jiles und Atherton, eigene Umsetzung, kein GPL-Code). HQ rechnet 8-fach. Dazu der Transistor-Preamp mit Uebertrager fuer GLUE CALF, mit und ohne HQ
- `Source/Processor.cpp`: Parameter und Presets
- `Source/Cow*`: Geruest, das MAD-COW genauso benutzt. Aenderungen in beide Ordner uebernehmen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
