# CC PUMP-HOUSE 0.6.3

Takt-Ducker mit zeichenbarer Kurve für macOS (VST3 und AU, Apple Silicon und Intel). Ohne Sidechain und ohne Latenz.

![PUMP-HOUSE](docs/screenshots/metall.png)

- Bedienung: `docs/ANLEITUNG.txt`
- Aufbau und Klangverarbeitung: `docs/TECHNIK.md`
- Bauen und installieren: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/time`: das Plugin, `Source/shared`: Oberfläche und Presets, gleich wie in `mouhve-over`. Änderungen dort in beiden Ordnern machen
- `Tests`: Testprogramm, läuft beim Bauen mit
- `design`: Skripte für die Gerätebilder

Früher TIME DUCK und PUMP HOUSE. Im Code heißt es weiter TimeDuck. Parameter-IDs, Plugin-Code `Tmdk`, Hersteller-Code `Tmbo` und Bundle-ID nicht ändern, sonst finden alte Projekte das Plugin nicht mehr.

## Bekannte Grenzen

- Mit aktivem LOW CUT oder HIGH CUT dreht sich die Phase um die Trennfrequenz leicht
- Der Takt zählt in Vierteln ab Songanfang. Bei anderen Taktarten als 4/4 liegt 1/1 nicht auf dem Taktstrich

## Lizenzen

JUCE 9 steht wahlweise unter AGPLv3 oder der JUCE-Lizenz. Vor einer Veröffentlichung oder einem Verkauf die Bedingungen auf juce.com prüfen. Display-Schrift: VT323, SIL Open Font License (`Resources/VT323-OFL.txt`). Titel, Beschriftung und Logo sind Bilder. Titelschrift: Heavitas von Deepak Singh Dogra, kostenlos nur für private Nutzung. Vor Verkauf oder Veröffentlichung eine Lizenz für Software und Produktnamen beim Autor klären. Die Schriftdatei liegt nicht bei.

Nur lokal signiert, nicht von Apple notarisiert.
