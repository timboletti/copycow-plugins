# CC GRAZE

Drum-Pattern-Generator (VST3 und AU, macOS). Eine Kuh laeuft ueber eine Weide mit 64 Patterns, in den Ecken stehen vier von 16 Genres.
Prinzip angelehnt an Mutable Instruments Grids, eigener Code. Quellen der Patterns stehen in `docs/ANLEITUNG.txt` unter LIZENZEN (CC BY 4.0).

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Pattern-Logik ohne JUCE, `Source/PresetData.h`: Genres und 420 Presets, erzeugt mit `design/make_presets.js`
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
- `docs/ANLEITUNG.txt`: alle Regler, `docs/screenshots/`: Bilder der Oberflaeche in doppelter Groesse
- Bilder neu machen: `GrazeTests --bilder docs/screenshots`

![CC GRAZE](docs/screenshots/metall.png)
