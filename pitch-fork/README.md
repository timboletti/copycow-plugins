# CC PITCH-FORK 1.15.0

Rhythmischer Pitch-Modulationseffekt für macOS (VST3 und AU, Apple Silicon und Intel). Eine gezeichnete Kurve steuert im Takt die Tonhöhe.

## Bauen und installieren

1. Zip entpacken.
2. `PITCHFORK bauen.command` mit Rechtsklick > Öffnen starten. Blockiert macOS die Datei, unter Systemeinstellungen > Datenschutz & Sicherheit „Trotzdem öffnen“ wählen.
3. Fehlen Apples Entwicklerwerkzeuge, öffnet sich deren Installation. Danach Schritt 2 wiederholen.
4. In Ableton unter Einstellungen > Plug-Ins neu scannen.

Das Skript lädt JUCE 9.0.7, Signalsmith Stretch und bei Bedarf CMake, baut, führt alle Tests aus, installiert in `~/Library/Audio/Plug-Ins` und legt in `dist` einen Installer und ein Zip zum Weitergeben ab.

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

## CPU

Geprüft am 31.12.2026, Prozent eines Kerns, Linux-Server, 48 kHz, Puffer 256.

| Fall | 1.14.0 | 1.15.0 |
|---|---|---|
| Startpreset (ganzes Plugin) | | 0,8 |
| BALANCED, LINK an | 1,2 | 0,8 |
| BALANCED, LINK aus oder FORMANT verstellt | 9,0 | 2,9 |
| BALANCED, alles an, acht Modulatoren | 10,4 | 3,8 |
| HIGH QUALITY | 6,3 | 4,2 |
| HIGH QUALITY, alles an | 16,4 | 8,8 |
| Stille, LINK aus | 4,9 | 1,8 |
| BARN FIND mit NOISE | | + 0,5 |
| Schublade MILK-SHAKE zeichnen (Software-Renderer) | 10,0 | 4,1 |

- Größter Posten war das Formantfilter: jetzt reelle FFTs halber Länge statt sechs voller, die Filtermischung nur einmal je Sample, bei Stille keine Rechnung. Dazu Lesekopf acht Werte auf einmal, DRIVE merkt sich Verstärkung und Ausgleich, die Schublade zeichnet nur noch die Kurven neu.
- Klang: 242 Projekte (alle Presets und 60 gewürfelte Modulationen) gegen 1.14.0, größter Unterschied -122 dB.
- Kein Schalter SKIM, WHOLE, CREAM: Im Alltag liegt alles unter 5 %, und QUALITY gibt es schon.
