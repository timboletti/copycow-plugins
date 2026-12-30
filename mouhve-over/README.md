# CC MOUHVE-OVER 0.9.0

Spektraler Sidechain-Ducker für macOS (VST3 und AU, Apple Silicon und Intel). Senkt nur die Frequenzen ab, die sich mit dem Sidechain überschneiden.

![MOUHVE-OVER](docs/screenshots/metall.png)

- Bedienung: `docs/ANLEITUNG.txt`
- Aufbau und Klangverarbeitung: `docs/TECHNIK.md`
- Bauen und installieren: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/space`: das Plugin, `Source/shared`: Oberfläche und Presets, gleich wie in `pump-house`. Änderungen dort in beiden Ordnern machen. Maße des Geräts stehen in `Source/space/DeviceSize.h`
- `Tests`: Testprogramm, läuft beim Bauen mit
- `design`: Skripte für die Gerätebilder

Früher SPACE DUCK und MOOVE OVER. Im Code heißt es weiter SpaceDuck. Parameter-IDs, Plugin-Code `Spdk`, Hersteller-Code `Tmbo` und Bundle-ID nicht ändern, sonst finden alte Projekte das Plugin nicht mehr.

## Bekannte Grenzen

- 43 ms Latenz, die DAW gleicht sie beim Mischen aus
- Unter etwa 60 Hz ist die Frequenzauflösung begrenzt

## Platine unter der Plakette

Das Leiern (`wobble`) fehlt hier absichtlich, es würde das Timing um bis zu 18 ms verschieben. BARN FIND klingt deshalb dumpf und gesättigt, aber nicht verstimmt.

## CPU

Geprüft am 30.12.2026 mit 0.9.0, 48 kHz, Linux, ein Kern. Selbst messen: `DuckTests bench`.

- Klang: 3,5 % eines Kerns. Rund 80 % davon ist die Fourier-Rechnung in JUCEs Ersatzfassung. Auf dem Mac nimmt JUCE dafür Apples Accelerate, dort wird es deutlich weniger sein (nicht gemessen)
- Der eigene Code ist mit unter 20 % schon klein, daran wurde nichts geändert. Unter 5 % lohnt sich nach `QUALITAET.md` weder SKIM noch CREAM
- Bild: etwa 3 ms je Bild ohne Grafikkarte

## Lizenzen

JUCE 9 steht wahlweise unter AGPLv3 oder der JUCE-Lizenz. Vor einer Veröffentlichung oder einem Verkauf die Bedingungen auf juce.com prüfen. Display-Schrift: VT323, SIL Open Font License (`Resources/VT323-OFL.txt`). Titel, Beschriftung und Logo sind Bilder.

Nur lokal signiert, nicht von Apple notarisiert.
