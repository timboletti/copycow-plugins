# CC MAD-COW

Klangzerstoerer fuer Bassmusik (VST3 und AU, macOS). Sechs Pedale in freier Reihenfolge: RING, SMEAR, CRUSH, MOO (Vokalfilter) und ZAP (gestimmter Kamm).

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Madc Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. Der Sub laeuft phasengleich an den Pedalen vorbei
- `Source/Processor.cpp`: Parameter und Presets. Parameter gehoeren zum Steckplatz, beim Umstecken wandern die Werte
- `Source/Cow*`: Geruest, das FAT-COW genauso benutzt. Aenderungen in beide Ordner uebernehmen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, Rueckgaengig `history.h`, Pfeiltasten `arrowkeys.h`, alle fuer alle Plugins gleich, nicht hier aendern. Hinter der Platine sitzt ein Tiefschnitt bei 20 Hz (`lowCut` in `CowCore.h`), nur wenn sie etwas tut

## CPU

Gemessen am 30.12.2026 bei 48 kHz auf dem Testserver, Anteil an einem Kern, Schwankung etwa 0,5 Punkte.

| | 1.8.0 | 1.9.0 |
|---|---|---|
| Musik, WHOLE, Mittel der Presets | 3,2 % | 2,9 % |
| Musik, CREAM, Mittel der Presets | 6 % | 5,4 % |
| Stille | 2,7 % | 1,3 % |
| ON aus | 2,7 % | 0,6 % |

Nach einer Sekunde Stille oder mit ON aus schlaeft die Klangrechnung (`Nap` in `CowDsp.h`). Kein SKIM: WHOLE liegt im Mittel bei 3 %. SMEAR rechnet links und rechts in einem Rutsch und nur die Stufen, die gerade gebraucht werden. Klang gegen 1.8.0 abgezogen: kein Rest.
