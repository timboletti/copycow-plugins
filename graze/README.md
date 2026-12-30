# CC GRAZE

Drum-Pattern-Generator (VST3 und AU, macOS). Eine Kuh laeuft ueber ein Land mit 64 bepflanzten Feldern, jedes ist ein Pattern, in den Ecken stehen vier von 16 Genres.
Prinzip angelehnt an Mutable Instruments Grids, eigener Code. Quellen der Patterns stehen in `docs/ANLEITUNG.txt` unter LIZENZEN (CC BY 4.0).

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Pattern-Logik ohne JUCE, `Source/PresetData.h`: Genres und Presets, erzeugt mit `design/make_presets.js`
- `Source/Field.h`: Pflanzen, Land in Schraegsicht und Kuh, alles im Code gezeichnet. `Source/Screen.h`: das ganze Display
- Unveraenderte Bausteine aus `herd-again/Source`: `hood.h`, `hoodsound.h`, `updatelamp.h`, `history.h`, `arrowkeys.h`
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
- `docs/ANLEITUNG.txt`: alle Regler, `docs/screenshots/`: Bilder der Oberflaeche in doppelter Groesse
- Bilder neu machen: `GrazeTests --bilder docs/screenshots`

## CPU

Gemessen in der Cloud bei 48 kHz, 30.12.2026, nur der Klangteil: Stille 0.4 % (vorher 0.9), ein normaler Beat 1.9 % (vorher 2.5), alle elf Trommeln
auf jedem Sechzehntel 5.2 % eines Kerns. Rauschen, Blech und die Filterwerte werden nur noch gerechnet, wenn eine Trommel sie braucht. Gegen
2.4.0 abgezogen bleibt nichts uebrig, Bit fuer Bit gleich bei 44.1, 48 und 96 kHz. Fuer einen Schalter SKIM, WHOLE, CREAM ist das zu wenig, es gibt keinen.

![CC GRAZE](docs/screenshots/metall.png)
