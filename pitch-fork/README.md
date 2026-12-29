# CC PITCH-FORK 1.14.0

Rhythmischer Pitch-Modulationseffekt für macOS (VST3 und AU, Apple Silicon und Intel). Eine gezeichnete Kurve steuert im Takt die Tonhöhe.

## Bauen und installieren

1. Zip entpacken.
2. `PITCHFORK bauen.command` mit Rechtsklick > Öffnen starten. Blockiert macOS die Datei, unter Systemeinstellungen > Datenschutz & Sicherheit „Trotzdem öffnen“ wählen.
3. Fehlen Apples Entwicklerwerkzeuge, öffnet sich deren Installation. Danach Schritt 2 wiederholen.
4. In Ableton unter Einstellungen > Plug-Ins neu scannen.

Das Skript lädt JUCE 9.0.7, Signalsmith Stretch und bei Bedarf CMake, baut, führt alle Tests aus, installiert in `~/Library/Audio/Plug-Ins` und legt in `dist` einen Installer und ein Zip zum Weitergeben ab.

Alternative ohne eigenen Mac-Build: Projekt zu GitHub hochladen, `.github/workflows/build.yml` baut dort dieselben Dateien.
Xcode-Projekt: `cmake -S . -B build/xcode -G Xcode`.

## Struktur

| Ordner | Inhalt |
|---|---|
| `Source/dsp` | Kurve, Modulation, Pitch-Engines. Reines C++, ohne JUCE testbar |
| `Source/plugin` | Parameter, Presets, Prozessor |
| `Source/ui` | Oberfläche |
| `Tests` | DSP-Tests und Plugin-Tests |
| `research` | Vergleich der Pitch-Verfahren mit Messwerten |
| `design` | Skripte, die das Gerätebild rendern und in Plugin-Grafiken umwandeln |
| `docs` | Architektur und DSP, Bedienung, Testbericht, Lizenzen, Installation |
