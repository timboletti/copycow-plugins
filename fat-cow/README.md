# CC FAT-COW

Verzerrer fuer Bassmusik (VST3, macOS). Ein grosser FAT-Knopf, fuenf Kennlinien, drei Haerten (CALF, COW, BULL), wahlweise drei Baender.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Klang. 4-fach ueberabgetastet, dazu Anti-Aliasing ueber Stammfunktionen (ADAA). Sub, Dry und Wet laufen durch dieselben Filter und bleiben phasengleich
- `Source/Processor.cpp`: Parameter und 420 Presets
- `Source/Cow*`: Geruest, das MAD-COW genauso benutzt. Aenderungen in beide Ordner uebernehmen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
