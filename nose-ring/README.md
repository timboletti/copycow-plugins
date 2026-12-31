# CC NOSE-RING

*Ring my bull*

Resonator als Effekt und Synth (VST3 und AU fuer macOS, Apple Silicon und Intel, dazu VST3 fuer Windows) mit Presets in zwoelf Kategorien und acht Modulatoren.
Der Klang beruht auf dem quelloffenen Code von Emilie Gillet fuer Mutable Instruments Rings (MIT-Lizenz).
Eigenstaendige Bearbeitung, nicht von Mutable Instruments gemacht oder empfohlen.

![Metall](docs/screenshots/metall.png)

Holz, Kuhfell und die offene Schublade: `docs/screenshots/`. Anleitung: `docs/ANLEITUNG.txt`.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Braucht Apples Entwicklerwerkzeuge, der Compiler wird geladen. Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- Pruefen auf Linux: `scripts/build_linux.sh`, mit `--bilder` entstehen die Bilder neu
- `src/engine.*`: Klang und Modulation, `src/editor.*`: Oberflaeche, `src/bull.h`: der Bulle im Display, `src/board.h`: die Platine unter der Plakette, `src/history.h`: UNDO und REDO, `src/native_view.*`: Fenster auf dem Mac, `src/plugin.cpp`: VST3
- Die Version steht nur in `src/version.h`. Parameter-Nummern in `src/params.h` nie aendern.
- `dsp/`: Rings, stmlib und VST3-Schnittstelle, nur die benoetigten Dateien. Eigene Aenderungen sind mit COPYCOW markiert
- `convertOld` in `src/params.h` rechnet Projekte und Presets bis 1.13 um (Ziele, Notenwerte). `test/umrechnen14.cpp` vergleicht den Klang alt gegen neu
- Lautstaerke im Synth: ganz am Ausgang fest -6 dB (`kSynthOut`), dazu je Preset eine Absenkung in `src/trim.inc`, damit kein Akkord ueber -3 dB geht. Der Effekt bleibt, wie er ist. Nach neuen Presets oder Aenderungen am Klang `test/headroom.cpp` mit `write` laufen lassen, danach ohne
- `src/factory_more.inc`: die meisten Presets, erzeugt mit `test/gen.cpp`, danach vier von Hand leiser gestellt
- `design/`: `compose_geraet.py` setzt das Geraet zusammen, `compose_schublade.py` die Schublade. Layouts fuer `render_device.py` aus dem Design-Kit und das Zusammensetzen der Bilder in `assets/`. Die gerenderten Vorlagen liegen nicht im Projekt.
- `lampe/`: die Update-Lampe aus dem Design-Kit (`updatelamp.h`, unveraendert). Nur sie braucht JUCE und liegt als `updatelamp.dylib` im Plugin. Fehlt sie, laeuft alles andere normal
- Windows: `scripts/build_windows.sh <Ordner>` baut die VST3, bei GitHub oder auf Linux. Fenster: `src/native_view_win.h`, Dateinamen und Preset-Ordner (`%APPDATA%\COPYCOW\NOSE RING`): `src/files.h`. `test/win.cpp` oeffnet das Fenster wie eine DAW, laeuft auch unter Wine. Die Update-Lampe fehlt dort noch
- Platine: `src/hoodsound.h` kommt unveraendert aus dem Design-Kit. `board.h`, `history.h` und die Pfeiltasten in `editor.cpp` bilden `hood.h`, `history.h` und `arrowkeys.h` aus dem Kit nach, weil die JUCE brauchen. Aendert sich dort etwas, hier nachziehen
- Leiern (ANALOG, BARN FIND) geht als Tonhoehe in den Resonator (`Engine::detune`), nicht durch eine Verzoegerung. Dahinter ein Tiefschnitt bei 20 Hz
- CPU geprueft am 31.12.2026 (Linux, ein Kern): Klang etwa 2 bis 3 %, ANALOG und BARN FIND plus 0,4 %. Bei 44,1 und 96 kHz jetzt rund ein Drittel bis die Haelfte weniger, weil die Filter der Umrechnung vorab berechnet werden (Unterschied mindestens 80 dB unter dem Signal, bei 48 kHz Bit fuer Bit gleich). Bild bei offenem Fenster 32 auf 15 %, mit Schublade 53 auf 24 %. Ein Schalter fuer QUALITY lohnt nicht
- AU: `src/au.cpp` legt eine eigene Huelle (ohne JUCE) um dieselbe Klasse wie die VST3, `src/au_abi.h` enthaelt die noetigen Vorgaben von Apple. Eine `.component` mit zwei Plugins: `aufx Nose Cpcw` (Effekt) und `aumu Nosy Cpcw` (Synth). Codes, Bundle-ID und Parameter-IDs nie aendern
- Der Effekt ist `aufx`, obwohl er MIDI-Noten annimmt (Tim, 29.12.2026): `aumf` zeigt Logic nur im Instrument-Slot. Der Schalter MIDI wirkt deshalb nur in der VST3
- `test/au.cpp` vergleicht AU und VST3 Sample fuer Sample, `test/au_abi.c` prueft `au_abi.h` gegen Apples Header, `test/au_fenster.m` holt das Fenster wie ein Host (beide nur Mac)
