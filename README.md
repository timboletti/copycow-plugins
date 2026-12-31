# COPYCOW Plugins

Ein Ordner je Effekt. **Gebaut wird nur auf Tims Mac, nicht mehr bei GitHub** (Tim, 28.12.2026). GitHub hebt Quellcode
und fertige Installer (**Releases**) auf und haelt die Homepage aktuell.
Ausnahme seit 30.12.2026: Die **Windows-Fassungen** baut GitHub, siehe `windows/README.md`.

Neuer Effekt: Ordner anlegen, darin `scripts/build_mac.sh`. Mit `--no-install` muss es
bauen, testen und nach `dist/` schreiben: `CC <NAME> <VERSION> Installer.pkg`.

## Immer VST3 und AU (Tim, 29.12.2026, am 30.12.2026 nochmal bestaetigt)

Jedes Plugin gibt es als VST3 und als Audio Unit, beide fuer Apple Silicon und Intel. Neue Plugins von Anfang an, fertige
beim naechsten Update (Liste in `OFFEN.md`). Vorbild: `pump-house` fuer Effekte, `graze` fuer Instrumente.

- AU-Typ: Effekt `aufx`, Instrument `aumu`, Effekt mit MIDI-Eingang `aumf`. Ausnahme: MOO-BIUS und NOSE-RING sind `aufx`,
  weil Logic `aumf` nur im Instrument-Slot zeigt (Tim, 29.12.2026). Gibt das Plugin MIDI aus oder ist es anders
  aufgebaut als ueblich, erst Tim erklaeren, was in Logic und GarageBand geht, und sein Okay abwarten.
- Plugin-Code, Herstellercode, Bundle-ID und Parameter-IDs fertiger Plugins nie aendern, sonst gehen alte Projekte kaputt.
  Jeder Plugin-Code nur einmal. Passt ein Code nicht fuer AU oder GarageBand, erst Tim fragen.
- `build_mac.sh` prueft die AU mit Apples `auval`. Ohne bestandene Pruefung kein Installer.
- Der Installer legt beide Fassungen ab (Pfade unten) und ersetzt alte von beiden.
- Anleitung, README und Homepage nennen beide Formate.

## Jede neue Version, immer alle Schritte

Zuerst in `OFFEN.md` nachsehen: Dort stehen neue Regeln, die diesem Plugin noch fehlen. Sie kommen gleich mit hinein.

1. Versionsnummer im Quellcode erhoehen, Eintrag mit Datum oben in `CHANGELOG.md` (Englisch, `### New`, `### Changed`
   oder `### Fixed`), sichtbare Aenderungen auch in `docs/screenshots`. `python3 werkzeug/abgleich.py pruefen` muss durchlaufen.
2. Nach `main` schieben.
3. Auf dem Mac bauen, siehe naechster Abschnitt. Die Bau-Datei legt den Installer auch gleich ins Google Drive.
   Baut der Chat selbst, danach `Homepage aktualisieren.command` doppelklicken (lassen).
4. Den Rest macht `.github/workflows/abgleich.yml` bis zu zweimal in der Stunde von selbst: Liegt im Drive eine neuere Version, kommen
   Nummer, Change History, Bilder und Update-Lampe auf die Homepage, und der Installer wird als Release abgelegt.
5. Haben sich Regler oder Texte geaendert: Seite in einem Zweig `homepage-<plugin>-<version>` anpassen (von `gh-pages`
   abzweigen, erst `homepage.py neu` laufen lassen) und hochschieben. Er wird uebernommen, sobald die Version im Drive
   liegt. Dieselben Texte in `werkzeug/homepage-quelle/inhalt.py` nachtragen.
   `index.html` nie anfassen: Die Startseite zeigt nur die Karten der Herde und entsteht im Abgleich von selbst.

Was noch fehlt, steht unter Actions > Abgleich in der Uebersicht des letzten Laufs.
Neue Plugins brauchen einmal von Hand eine eigene Seite und den Drive-Link in `js/downloads.js`.

Das Projekt ist oeffentlich, Bauen kostet deshalb nichts. Vor dem Hochladen pruefen:
keine Passwoerter, keine privaten Daten, keine fremden Schriftdateien.
Tims eigene Handschrift-Font darf mit hinein.

## Neuer Look: umfaerben statt rendern (Tim, 31.12.2026)

Rendern dauert zu lange. Soll ein Plugin anders aussehen, zuerst die vorhandenen Bilder umfaerben: `werkzeug/umfaerben.py`, dauert Sekunden.
Fehlt eine Flaeche, eine passende Metallplatte aus einem anderen Plugin nehmen und notfalls etwas stauchen oder minimal strecken.
**Achtung, Lampen und Leuchttaster nie nur umfaerben** (Tim bei TRI-MOO, 31.12.2026: "sehen mist aus"). Dabei gehen Woelbung und Glanz verloren,
ausgeschaltet wird die Farbe braun, und an den Raendern bleiben Flecken. `umfaerben.py` trennt deshalb Farbe und Glanz: Es nimmt die echte Kappe aus dem alten roten Bild
und tauscht nur die Farbe, Spiegelung und Schatten bleiben. Frei gezeichnete Kappen (blasse Scheiben mit Lichtpunkt) fand Tim auch seltsam, das nicht noch einmal versuchen.
Der Lichtschein darf den Chromring nicht einfaerben, er faengt erst ausserhalb davon an: `CowEditor::light` in `tri-moo/Source/CowUi.cpp`, ab TRI-MOO 2.5.0.
Vor dem Mockup jeden Taster einmal gross ansehen, an und aus: satte Farbe, sauberer Ring, keine Flecken.
Neu gerendert wird nur, wenn beides nicht geht, und dann vorher sagen, dass es dauert. Erst das Mockup zeigen, dann das Plugin aendern.

## Regel fuer Tims Mac

Alles liegt in `Downloads/COPYCOW Plugins`, ein Unterordner je Plugin, benannt wie das Plugin
(`FILTER-FARM`, `PITCH-FORK` ...). Darin liegt genau eine Datei:

- **Normalfall:** der aktuelle Installer, `CC <NAME> <VERSION> Installer.pkg`. Kommt ein neuer, wird
  der alte geloescht. Der Chat baut ihn selbst im Hintergrund auf dem Mac.
- **Nur wenn das nicht geklappt hat:** `Neu bauen.command` aus `werkzeug/`, fuer alle Plugins dieselbe
  Datei. Sie holt den Quellcode von hier, baut in einem Zwischenordner, installiert fuer den ganzen Mac, legt den Installer
  in den Ordner und loescht danach alles andere, auch sich selbst.
  Liegt ein aktueller Installer da, gehoert sie nicht dazu.
  Auf dem Mac heisst sie `<NAME> <VERSION> bauen.command`, z. B. `PITCH-FORK 1.9.0 bauen.command`, damit
  klar ist, was gebaut wird. Beim Hinlegen den veralteten Installer und eine aeltere Bau-Datei loeschen.

**Platz in der Shell auf Tims Mac:** Alle Chats teilen sich dort 10 GB, am 29.12.2026 waren sie voll, vermutlich weil viele
Chats eine Kopie des Projekts (335 MB) liegen liessen. Deshalb das Projekt dort nie entpacken oder klonen, gearbeitet wird in der Cloud.
Fuer eine einzelne Datei reicht, ohne Zwischenspeichern:
`curl -fsS -H "Accept: application/vnd.github.raw" "https://api.github.com/repos/timboletti/copycow-plugins/contents/werkzeug/Neu%20bauen.command?ref=main" > "<Ziel>"`
Danach pruefen, dass die Datei nicht leer ist. Wer doch etwas zwischenlagert, loescht es im selben Schritt wieder
(`trap 'rm -rf "$T"' EXIT`) und raeumt am Ende eigene Reste in `$HOME` und `/tmp` weg, nie etwas in `$HOME/mnt`.

Den Suite-Installer will Tim nicht (28.12.2026), die Datei also nicht auf seinen Mac legen.
`werkzeug/Suite-Installer packen.command` macht aus den installierten Plugins alle Einzel-Installer und die Suite,
ohne neu zu bauen, und legt sie in den Homepage-Ordner. Hintergruende und Texte stehen in
`werkzeug/installer/look.tgz`, gemacht mit `make_look.py`. Ein neues Plugin dort und in der Liste im Skript eintragen.

Dateien zum Anklicken, die nicht zu einem einzelnen Plugin gehoeren, liegen auf dem Mac nur in
`COPYCOW Plugins/_COPYCOW WERKZEUGE`, nie lose daneben, und heissen so, dass Tim sofort sieht, was sie tun.
`Homepage aktualisieren.command` (frueher `Drive abgleichen`, Vorlage in `werkzeug/`) bleibt dort dauerhaft,
ebenso `Neue Versionen bauen.command`, das alle Bau-Dateien nacheinander ausfuehrt. Sie vergleicht jeden
Plugin-Ordner mit dem Drive und ersetzt nur Aelteres. Geschrieben wird in die vorhandene Datei, nie loeschen und neu anlegen,
sonst aendert sich der Download-Link. Chats koennen in den Drive-Ordner nicht selbst schreiben, nur lesen.

`werkzeug/homepage.py` ist das Werkzeug fuer die Homepage (Zweig `gh-pages`, https://timboletti.github.io/copycow-plugins/),
`werkzeug/abgleich.py` ruft es auf. Nie eine Version auf die Homepage bringen, die noch nicht im Drive liegt,
sonst meldet die Update-Lampe etwas, das man noch nicht laden kann.

Bei Max-for-Live-Devices (`OCHS`) liegt dort statt dessen nur die aktuelle `.amxd`.
Ausnahme COW-BOY und COW-TION: Ihr Paket liegt nie im Drive, sondern direkt auf der Homepage, siehe `cow-boy/README.md`.

Nicht dorthin: Quellcode, Build-Ordner, alte Versionen, lose `.vst3` und `.component`, Zips, Protokolle.

## Wo die Plugins installiert werden (seit 28.12.2026)

Nur im Ordner fuer den **ganzen Mac**. Die beiden Pfade unterscheiden sich nur am Anfang:

| Pfad | Ordner | |
|---|---|---|
| `/Library/Audio/Plug-Ins` | ganzer Mac | hierhin, VST3 und AU |
| `~/Library/Audio/Plug-Ins`, also `/Users/<Name>/Library/...` | nur der Benutzer | **nicht** mehr hierhin |

Liegt ein Plugin in beiden, taucht es in Ableton doppelt auf oder die alte Version wird geladen.

- Chats kopieren keine Plugins in den Benutzerordner. Sie legen den fertigen Installer in
  `Downloads/COPYCOW Plugins/<NAME>`, Tim installiert ihn per Doppelklick (macOS fragt nach dem Passwort).
- `scripts/build_mac.sh` immer mit `--no-install` aufrufen. Ohne diese Angabe installieren die meisten
  noch in den Benutzerordner.
- Jeder Installer loescht nach dem Installieren die Kopie **desselben** Plugins aus dem Benutzerordner.
  Vorlage ist das `postinstall` in `werkzeug/installer/pkg_ohne_mac.sh`. Fehlt es in `scripts/build_mac.sh`,
  beim naechsten ohnehin faelligen Update ergaenzen, nicht eigens dafuer eine Version herausgeben.
- Nur Dateien mit genau demselben Namen loeschen. `CC ELECTRIC-COWBELL TEST` ist ein eigenes Plugin und bleibt.
