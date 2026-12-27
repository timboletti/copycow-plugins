# CC MOUHVE-OVER 0.7.0

Spektraler Sidechain-Ducker für macOS (VST3 und AU, Apple Silicon und Intel). Senkt nur die Frequenzen ab, die sich mit dem Sidechain überschneiden.

![MOUHVE-OVER](docs/screenshots/metall.png)

- Bedienung: `docs/ANLEITUNG.txt`
- Aufbau und Klangverarbeitung: `docs/TECHNIK.md`
- Bauen und installieren: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/space`: das Plugin, `Source/shared`: Oberfläche und Presets, gleich wie in `pump-house`. Änderungen dort in beiden Ordnern machen
- `Tests`: Testprogramm, läuft beim Bauen mit
- `design`: Skripte für die Gerätebilder

Früher SPACE DUCK und MOOVE OVER. Im Code heißt es weiter SpaceDuck. Parameter-IDs, Plugin-Code `Spdk`, Hersteller-Code `Tmbo` und Bundle-ID nicht ändern, sonst finden alte Projekte das Plugin nicht mehr.

## Bekannte Grenzen

- 43 ms Latenz, die DAW gleicht sie beim Mischen aus
- Unter etwa 60 Hz ist die Frequenzauflösung begrenzt

## Lizenzen

JUCE 9 steht wahlweise unter AGPLv3 oder der JUCE-Lizenz. Vor einer Veröffentlichung oder einem Verkauf die Bedingungen auf juce.com prüfen. Display-Schrift: VT323, SIL Open Font License (`Resources/VT323-OFL.txt`). Titel, Beschriftung und Logo sind Bilder. Titelschrift: Heavitas von Deepak Singh Dogra, kostenlos nur für private Nutzung. Vor Verkauf oder Veröffentlichung eine Lizenz für Software und Produktnamen beim Autor klären. Die Schriftdatei liegt nicht bei.

Nur lokal signiert, nicht von Apple notarisiert.
