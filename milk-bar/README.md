# MILK-BAR

Acht Modulatoren fuer jeden Regler in Ableton Live, als Max-for-Live-Device (MIDI-Effekt). Serves the whole herd.
Die eigenstaendige Fassung der MILK-SHAKE-Schublade.

![MILK-BAR](docs/screenshots/metall.png)

**Laden:** `CC MILK-BAR.amxd` auf eine MIDI-Spur in Ableton ziehen, fertig. Kein Installer, kein Mac-Bau.

- Nach Aenderungen: `python3 Source/build.py`, dann `build/CC MILK-BAR.amxd` hierher kopieren
- Pruefen: `python3 Tests/check_amxd.py`, `node Tests/ui_test.js`
- `Source/engine.py`: Berechnung (GenExpr), `Source/map.js`: Bedienung und Mapping, `panel.js` und `screen.js`: Oberflaeche
- `design/`: Gehaeuse rendern (`render.py`), beschriften (`bake.py`), Bilder (`screenshots.py`)
