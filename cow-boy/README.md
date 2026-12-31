# COW-BOY

Max-for-Live-Device (MIDI-Effekt): legt einen MIDI-Controller automatisch auf das angeklickte Plugin. Rounds up every knob.

![COW-BOY](docs/screenshots/metall.png)

**Das Paket liegt direkt auf der Homepage, nicht im Google Drive** (Tim, 31.12.2026: "mach es immer so"). `CC COW-BOY.zip` in diesem Ordner
ist das Original. Der Abgleich kopiert es bei jedem Push auf `main` nach `gh-pages/download/` und legt das Release an.

Neue Version, immer alle Schritte:

1. `VERSION` erhoehen, Eintrag oben in `CHANGELOG.md` (Englisch)
2. `python3 Source/build.py`, `node Tests/live_sim.js`, `python3 Tests/draw.py`
3. `python3 docs/pdf.py` und `python3 docs/pdf.py en`
4. `python3 Source/paket.py` baut `CC COW-BOY.zip`
5. Nach `main` schieben, Tim die `.amxd` in `COPYCOW Plugins/COW-BOY` legen

- `Source/brain.js`: Bedienung, Controller, Lichter. `Source/screen.js`: Anzeige und Fenster. `Source/maps_data.js`: Belegung aller Cows
- `Source/configs.py`: erzeugt je Cow die Datei, mit der Live ihre Regler zeigt (VST3 und AU). **Neue Cow oder neue Regler: hier, in `maps_data.js` und in `Source/params/` nachtragen**
- Liegt neben der `.amxd` eine Datei `COW-BOY log.txt`, schreibt COW-BOY dort ein Protokoll hinein
- Der Twister nimmt Farben nur auf dem Kanal an, auf dem das Druecken des Reglers sendet. Bankwechsel kommen auf seinem System-Kanal
