# CC FAT-COW

Verzerrer fuer Bassmusik (VST3 und AU, macOS). Ein grosser FAT-Knopf, fuenf Kennlinien, drei Haerten (CALF, COW, BULL), wahlweise drei Baender.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Fatc Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. 4-fach ueberabgetastet, dazu Anti-Aliasing ueber Stammfunktionen (ADAA). Sub, Dry und Wet laufen durch dieselben Filter und bleiben phasengleich
- `Source/Analog.h`: CREAM-Fassungen (Parameter `hq`) von DIODE (Schaltung, `Libs/chowdsp_wdf`, BSD) und TAPE (Hysterese nach Jiles und Atherton, eigene Umsetzung, kein GPL-Code). CREAM rechnet 8-fach. Dazu der Transistor-Preamp mit Uebertrager fuer GLUE CALF, in WHOLE und CREAM
- `Source/Processor.cpp`: Parameter und Presets
- `Source/Cow*`: Geruest, das MAD-COW genauso benutzt. Aenderungen in beide Ordner uebernehmen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, Rueckgaengig `history.h`, Pfeiltasten `arrowkeys.h`, alle fuer alle Plugins gleich, nicht hier aendern. Hinter der Platine sitzt ein Tiefschnitt bei 20 Hz (`lowCut` in `CowCore.h`), nur wenn sie etwas tut

## CPU

Gemessen am 30.12.2026 bei 48 kHz auf dem Testserver, Anteil an einem Kern, Schwankung etwa 0,5 Punkte.

| | 1.8.0 | 1.9.0 |
|---|---|---|
| Musik, WHOLE, Mittel der Presets | 4,5 % | 4,5 % |
| Musik, CREAM, Mittel der Presets | 10 % | 10 % |
| Stille | 4,1 % | 1,3 % |
| ON aus | 4,0 % | 0,4 % |

Nach einer Sekunde Stille oder mit ON aus schlaeft die Klangrechnung (`Nap` in `CowDsp.h`). Kein SKIM: WHOLE liegt im Mittel unter 5 %, eine Sparstufe wuerde vor allem mehr Aliasing bringen. Klang gegen 1.8.0 abgezogen: Rest hoechstens -85 dB.
