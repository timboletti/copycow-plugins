# CC RUMP-SHOT

Clap, Snare und Rimshot in einem Instrument (VST3 und AU, macOS), eine Note spielt alle drei, ohne MILK-SHAKE.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben). Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Rump Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang, ohne JUCE. Doppelte Abtastrate, mit HQ vierfache. Alle Stimmen teilen sich einen Zufall, die Reihenfolge der `rnd()`-Aufrufe gehoert deshalb zum Klang
- `Source/Tables.h`: die Typen. `LG` gleicht die Lautstaerke je Typ aus, gemessen
- `design/rs6.js` ist dieselbe Rechnung aus dem Mockup, `Tests/vergleich.js` vergleicht beide Probe fuer Probe
- Verzoegerung: 35 Samples, mit und ohne HQ gleich, dem Host gemeldet
- Reihen im Code: 0 Clap, 1 Rim, 2 Snare. Am Geraet von links: Clap, Snare, Rim
- MIDI: C1 (36) Clap, D1 (38) Snare, E1 (40) Rim, alle anderen Tasten alle drei. Was mit ON schlaeft, bleibt auch dort still
- SYNC steht im Klangteil umgekehrt als `edge` (1 - SYNC)
- CROWD: erste Hand auf der Note und in der Mitte, die anderen zufaellig danach. Das Prinzip stammt aus dem Max-for-Live-Device Palmas von Bill Bowen, eigener Code und eigener Klang, keine Aufnahmen daraus
- `trim`: Presets und RANDOM messen sich nach dem Laden selbst (`even`) und kommen aehnlich laut heraus
- `design/presets.js` schreibt `Source/Presets.h`. Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- `Source/Cows.h`: die drei Kuehe. `Ink` bildet die Canvas-Befehle des Mockups nach
- `Source/CowUi.*`: Geruest aus HAY-HAT. UNDO: alle Parameter, neue Regler sind von selbst dabei
- `design/layout_geraet.json` und `render_geraet.py`: das Gehaeuse
