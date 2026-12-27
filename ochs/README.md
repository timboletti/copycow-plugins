# COPYCOW OCHS

Acht frei laufende LFOs fuer Ableton Live, als Max-for-Live-Device (MIDI-Effekt). Eight stomachs, no sync.
Prinzip angelehnt an Instruō/DivKid ochd samt Expander, eigener Code.

![OCHS](docs/screenshots/metall.png)

**Laden:** [COPYCOW OCHS.amxd](https://github.com/timboletti/copycow-plugins/raw/main/ochs/COPYCOW%20OCHS.amxd), auf eine MIDI-Spur in Ableton ziehen, fertig.

- Kein Installer und kein Mac-Bau noetig, es wird nichts kompiliert
- Nach Aenderungen am Code: `python3 Source/build.py`, dann `build/COPYCOW OCHS.amxd` hierher kopieren
- Pruefen: `python3 Tests/check_amxd.py`, `node Tests/engine_test.js`, `node Tests/look_test.js`
- `Source/engine.py`: Berechnung (GenExpr), `Source/map.js`: Mapping, RANDOM, LOOKS und SIZE
- `Source/panel.js`, `Source/screen.js`: Oberflaeche, `Source/layout.py`: Masse
- `design/`: Gehaeuse rendern (`render.py`), beschriften (`bake.py`), Bilder fuer die Doku (`screenshots.py`)

Versionsnummer steht in `VERSION`. Anleitung: `docs/ANLEITUNG.txt`
