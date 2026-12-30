# CC PUMP-HOUSE 0.9.0

Takt-Ducker mit zeichenbarer Kurve für macOS (VST3 und AU, Apple Silicon und Intel). Ohne Sidechain und ohne Latenz.

![PUMP-HOUSE](docs/screenshots/metall.png)

- Bedienung: `docs/ANLEITUNG.txt`
- Aufbau und Klangverarbeitung: `docs/TECHNIK.md`
- Bauen und installieren: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/time`: das Plugin, `Source/shared`: Oberfläche und Presets, gemeinsam mit `mouhve-over`. Dort fehlt noch der Stand von 0.9.0 (Platine, Pfeile, Schilder), beim nächsten Update von `mouhve-over` übernehmen. Maße des Geräts stehen in `Source/time/DeviceSize.h`
- `Tests`: Testprogramm, läuft beim Bauen mit
- `design`: Skripte für die Gerätebilder

Früher TIME DUCK und PUMP HOUSE. Im Code heißt es weiter TimeDuck. Parameter-IDs, Plugin-Code `Tmdk`, Hersteller-Code `Tmbo` und Bundle-ID nicht ändern, sonst finden alte Projekte das Plugin nicht mehr.

## Bekannte Grenzen

- Mit aktivem LOW CUT oder HIGH CUT dreht sich die Phase um die Trennfrequenz leicht
- Der Takt zählt in Vierteln ab Songanfang. Bei anderen Taktarten als 4/4 liegt 1/1 nicht auf dem Taktstrich

## CPU

Geprüft am 30.12.2026 mit 0.9.0, 48 kHz, Linux, ein Kern. Selbst messen: `DuckTests time-bench`.

- Klang: 0,3 % eines Kerns, mit SKEW, LOW CUT und HIGH CUT 0,45 %. So wenig, dass sich weder ein Umbau noch SKIM oder CREAM lohnt. Es gibt keine Überabtastung und keine Latenz, ein feinerer Klang wäre nicht zu hören
- Bild: kostet deutlich mehr als der Ton. Linien werden nur noch neu berechnet, wenn sich die Kurve ändert, das Spektrum nur, wenn CUTS offen ist. Das spart rund ein Drittel der Zeichenarbeit (gezählte Rechenschritte, 21,9 auf 14,3 Milliarden für 480 Bilder)
- ANALOG, BARN FIND und NOISE kosten zusätzlich etwa 0,5 %

## Platine unter der Plakette

Das Leiern (`wobble`) fehlt hier absichtlich, es würde den Takt um bis zu 18 ms verschieben. BARN FIND klingt deshalb dumpf und gesättigt, aber nicht verstimmt.

## Lizenzen

JUCE 9 steht wahlweise unter AGPLv3 oder der JUCE-Lizenz. Vor einer Veröffentlichung oder einem Verkauf die Bedingungen auf juce.com prüfen. Display-Schrift: VT323, SIL Open Font License (`Resources/VT323-OFL.txt`). Titel, Beschriftung und Logo sind Bilder.

Nur lokal signiert, nicht von Apple notarisiert.
