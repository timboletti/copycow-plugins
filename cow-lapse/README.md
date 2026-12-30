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
- UNDO, REDO und BACK: `history.h`, das Muster laeuft als Binaerblock mit. `catch` (LOOP) und `on` zaehlen nicht. Wer das Muster aendert, ruft danach `keep()`
- Platine: `hoodsound.h` hinter der Engine und vor MASTER, danach `RumbleCut` bei 22 Hz. Leiert auf allem, DRAG OUT bleibt ohne
- `Backdrop` in `CowUi.h` haelt das fertige Gehaeuse als Bild. Aendert sich etwas daran, `redraw()` aufrufen, sonst bleibt das alte stehen
- Tests: `-DCOW_TESTS=ON`, mit Ordner als Argument auch Bilder und Bedienung

## CPU

Gemessen am 30.12.2026 unter Linux bei 48 kHz, in Prozent eines Kerns. Auf dem Mac sind die Zahlen kleiner oder groesser, das Verhaeltnis zaehlt.

| | vorher | 1.3.0 |
|---|---|---|
| Klang, Start-Preset und teuerstes | 0,3 bis 0,4 | 0,3 bis 0,4 |
| Klang, alles auf einmal voll | 0,9 | 0,9 |
| Fenster offen, 90 % | 54 | 11 |
| Fenster offen, doppelte Aufloesung | 105 | 26 |
| dazu MILK-SHAKE offen, 90 % | 94 | 19 |

Teuer war nur das Bild: Unter dem Display wurde das ganze Gehaeuse 30-mal je Sekunde neu gerechnet, dazu jede Spalte der Kuh.
Jetzt kommt das Gehaeuse aus dem Speicher, und nur geaenderte Spalten werden gerechnet. Am Klang ist nichts zu holen, deshalb kein SKIM.
CREAM auch nicht: Der Sinc mit 48 Punkten ist schon sauber. Nachmessen: `CowTests <Ordner> cpu`.
