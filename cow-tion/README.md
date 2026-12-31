# COW-TION

Max-for-Live-Device (Audio-Effekt, als letztes auf den Master): meldet, welche Spur ueber 0 dB geht. Sees red before you do.

![COW-TION](docs/screenshots/metall.png)

**Das Paket liegt wie bei COW-BOY direkt auf der Homepage, nicht im Google Drive.** `CC COW-TION.zip` in diesem Ordner ist das Original.
Der Abgleich kopiert es nach `gh-pages/download/` und legt das Release an.

Neue Version, immer alle Schritte:

1. `VERSION` erhoehen, Eintrag oben in `CHANGELOG.md` (Englisch)
2. `python3 Source/build.py`, `python3 Tests/check_amxd.py`, `node Tests/live_sim.js`, `python3 Tests/draw.py`
3. `python3 Source/paket.py` baut `CC COW-TION.zip`
4. Nach `main` schieben, Tim die `.amxd` in `COPYCOW Plugins/COW-TION` legen

- `Source/brain.js`: liest alle 100 ms `output_meter_level` (Live haelt den Spitzenwert 1 s), Popup, Knoepfe. `Source/screen.js`: Anzeige und Popup
- Live sagt nicht, welcher Meterwert 0 dB ist. COW-TION hoert am Master dasselbe Signal, vergleicht und lernt die Skala. Gemerkt in `COW-TION meter.txt` neben der `.amxd`
- Behoben heisst: 8 s Signal ohne Clip. Ein gestoppter Song behebt nichts. ALLOW gilt, bis es 3 dB lauter wird, oder bis CLEAR
- `Source/calf.js`: Messfuehler `CC COW-TION CALF` fuer einzelne Geraete. Wird mitgebaut, aber nicht veroeffentlicht (Tim, 31.12.2026: "brauch ich nicht, vielleicht spaeter")
- Gehaeuse: `Source/make_case.py` rendert es aus der Mockup-Seite
