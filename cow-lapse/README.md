# CC COW-LAPSE

Glitch-Effekt (VST3 und AU, macOS). Schneidet die letzten 1, 2 oder 4 Takte in Chops, sortiert sie um und verbiegt sie einzeln.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Klang. Der Eingang laeuft in ein Band, 64 Marken je Fenster merken sich, wo jede Stelle zuletzt und davor liegt. Was rueckwaerts oder schneller laufen muss, nimmt die Aufnahme aus dem Durchlauf davor. Deshalb 0 Samples Latenz
- `makeFrame` (Schnitte, Reihenfolge) und `makePieces` (ein Chop als Stuecke) benutzen Klang und Bild gemeinsam. Aendert sich dort etwas, stimmt beides weiter ueberein
- SHUFFLE und TWINS liegen ueber der Reihenfolge von Hand und veraendern sie nicht. Erst wenn man einen Chop zieht, werden sie fest (`bake`)
- MIX mischt nur neue gegen alte Reihenfolge, DRY/WET nur die Effekte
- Der festgehaltene Loop steht als FLAC im Projekt
- MILK-SHAKE: HIT und DICE loesen bei jedem Chop aus, nicht beim Eingang
- MILK-SHAKE nach LACTIC-ACID 1.3.0: alle 22 Regler sind Ziele, dahinter MOD1 bis MOD8 RATE und DEPTH. Die Liste nie umsortieren, Projekte aus 1.0.0 rechnet `convert` um
- Gehaeuse: `design/`, gerendert mit `render_device.py` aus dem Design-Kit und den Zusaetzen in `design/farben.txt`
- MASTER sitzt hinter allem, nicht in Presets, RANDOM oder DRAG OUT. 0,75 = 0 dB
- Schalter COW: an die Kuh, aus die Wellenform (`paintWave`). Beide zeichnen aus denselben Spalten (`col`)
- Drei Platten: EFFECTS, CHOPS, PLAY. Der Parameter von LOOP heisst wegen alter Projekte weiter `catch`
- Keine Schrauben und keine schwarzen Schilder auf den Platten, nur Schrift, von Tim so gewuenscht (28.12.2026)
- AU: `aufx Lpse Cpcw`. `build_mac.sh` prueft sie mit auval, vorher entsteht kein Installer. Codes, Bundle-ID und Parameter-IDs nie aendern
- Tests: `-DCOW_TESTS=ON`, mit Ordner als Argument auch Bilder und Bedienung
