# CC MAD-COW

Klangzerstoerer fuer Bassmusik (VST3 und AU, macOS). Sechs Pedale in freier Reihenfolge: RING, SMEAR, CRUSH, MOO (Vokalfilter) und ZAP (gestimmter Kamm).

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Madc Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. Der Sub laeuft phasengleich an den Pedalen vorbei
- `Source/Processor.cpp`: Parameter und Presets. Parameter gehoeren zum Steckplatz, beim Umstecken wandern die Werte
- `Source/Cow*`: Geruest, das FAT-COW genauso benutzt. Aenderungen in beide Ordner uebernehmen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
