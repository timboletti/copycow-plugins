# CC NOSE-RING

*Ring my bull*

Resonator als Effekt und Synth (VST3, macOS, Apple Silicon und Intel) mit Presets in zwoelf Kategorien und acht Modulatoren.
Der Klang beruht auf dem quelloffenen Code von Emilie Gillet fuer Mutable Instruments Rings (MIT-Lizenz).
Eigenstaendige Bearbeitung, nicht von Mutable Instruments gemacht oder empfohlen.

![Metall](docs/screenshots/metall.png)

Holz, Kuhfell und die offene Schublade: `docs/screenshots/`. Anleitung: `docs/ANLEITUNG.txt`.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Braucht Apples Entwicklerwerkzeuge, der Compiler wird geladen.
- Pruefen auf Linux: `scripts/build_linux.sh`, mit `--bilder` entstehen die Bilder neu
- `src/engine.*`: Klang und Modulation, `src/editor.*`: Oberflaeche, `src/bull.h`: der Bulle im Display, `src/native_view.*`: Fenster auf dem Mac, `src/plugin.cpp`: VST3
- Die Version steht nur in `src/version.h`. Parameter-Nummern in `src/params.h` nie aendern.
- `dsp/`: Rings, stmlib und VST3-Schnittstelle, nur die benoetigten Dateien. Eigene Aenderungen sind mit COPYCOW markiert
- `convertOld` in `src/params.h` rechnet Projekte und Presets bis 1.13 um (Ziele, Notenwerte). `test/umrechnen14.cpp` vergleicht den Klang alt gegen neu
- `src/factory_more.inc`: die meisten Presets, erzeugt mit `test/gen.cpp`, danach vier von Hand leiser gestellt
- `design/`: `compose_geraet.py` setzt das Geraet zusammen, `compose_schublade.py` die Schublade. Layouts fuer `render_device.py` aus dem Design-Kit und das Zusammensetzen der Bilder in `assets/`. Die gerenderten Vorlagen liegen nicht im Projekt.
- `lampe/`: die Update-Lampe aus dem Design-Kit (`updatelamp.h`, unveraendert). Nur sie braucht JUCE und liegt als `updatelamp.dylib` im Plugin. Fehlt sie, laeuft alles andere normal
- Nur VST3, kein Audio Unit
