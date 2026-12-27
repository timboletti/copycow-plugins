# CC GRAZE

Drum-Pattern-Generator (VST3 und AU, macOS). Eine Kuh laeuft ueber eine Weide mit sechs Grooves, dazwischen mischt sich der Beat.
Prinzip angelehnt an Mutable Instruments Grids, eigener Code und eigene Patterns.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Pattern-Logik ohne JUCE, `Source/PresetData.h`: Grooves und 420 Presets
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
- `docs/ANLEITUNG.txt`: alle Regler, `docs/screenshots/`: Bilder der Oberflaeche in doppelter Groesse
- Bilder neu machen: `GrazeTests --bilder docs/screenshots`

![CC GRAZE](docs/screenshots/metall.png)
