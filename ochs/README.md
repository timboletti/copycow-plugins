# COPYCOW OCHS

Acht frei laufende LFOs fuer Ableton Live, als Max-for-Live-Device (MIDI-Effekt). Eight stomachs, no sync.
Prinzip angelehnt an Instruō/DivKid ochd samt Expander, eigener Code.

![OCHS](docs/screenshots/metall.png)

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- Nur die `.amxd`, auf jedem System: `python3 Source/build.py`, Ergebnis in `build/`
- `Source/engine.py`: Berechnung (GenExpr), `Source/map.js`: Mapping, RANDOM, LOOKS und SIZE
- `Source/panel.js`, `Source/screen.js`: Oberflaeche, `Source/layout.py`: Masse
- `design/`: Gehaeuse rendern (`render.py`), beschriften (`bake.py`), Bilder fuer die Doku (`screenshots.py`)

Versionsnummer steht in `VERSION`. Anleitung: `docs/ANLEITUNG.txt`
