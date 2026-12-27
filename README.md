# COPYCOW Plugins

Ein Ordner je Effekt. Aendert sich ein Ordner auf `main`, baut GitHub nur diesen Effekt
und legt den fertigen Installer unter **Releases** ab.

Neuer Effekt: Ordner anlegen, darin `scripts/build_mac.sh`. Mit `--no-install` muss es
bauen, testen und nach `dist/` schreiben: `<NAME> <VERSION> Installer.pkg`.

Das Projekt ist oeffentlich, Bauen kostet deshalb nichts. Vor dem Hochladen pruefen:
keine Passwoerter, keine privaten Daten, keine fremden Schriftdateien.
Tims eigene Handschrift-Font darf mit hinein.

## Regel fuer Tims Mac

Alles liegt in `Downloads/COPYCOW Plugins`, ein Unterordner je Plugin, benannt wie das Plugin
(`FILTER-FARM`, `PITCH-FORK` ...). Darin liegt genau eine Datei:

- **Normalfall:** der aktuelle Installer, `CC <NAME> <VERSION> Installer.pkg`. Kommt ein neuer, wird
  der alte geloescht. Der Chat baut ihn selbst, ueber GitHub oder im Hintergrund auf dem Mac.
- **Nur wenn das nicht geklappt hat:** `Neu bauen.command` aus `werkzeug/`, fuer alle Plugins dieselbe
  Datei. Sie holt den Quellcode von hier, baut in einem Zwischenordner, installiert, legt den Installer
  in den Ordner und loescht danach alles andere, auch sich selbst.
  Liegt ein aktueller Installer da, gehoert sie nicht dazu.
  Auf dem Mac heisst sie `<NAME> <VERSION> bauen.command`, z. B. `PITCH-FORK 1.9.0 bauen.command`, damit
  klar ist, was gebaut wird. Beim Hinlegen den veralteten Installer und eine aeltere Bau-Datei loeschen.

`werkzeug/Alle Installer packen.command` macht aus den installierten Plugins alle Einzel-Installer und die Suite,
ohne neu zu bauen, und legt sie in den Homepage-Ordner. Hintergruende und Texte stehen in
`werkzeug/installer/look.tgz`, gemacht mit `make_look.py`. Ein neues Plugin dort und in der Liste im Skript eintragen.

`werkzeug/homepage.py` bringt die Homepage (Zweig `gh-pages`, https://timboletti.github.io/copycow-plugins/) auf eine
neue Version: Nummer am Download, Change History, Bilder. Das laeuft einmal am Tag von selbst, sobald ein neuer Installer
in Tims Ordner liegt. Damit es klappt: jede Version mit Datum in `CHANGELOG.md`, auf Englisch, mit `### New`,
`### Changed` oder `### Fixed`, und aktuelle Bilder in `docs/screenshots`. Ein neues Plugin braucht eine eigene Seite,
Quelle in `werkzeug/homepage-quelle`.

Bei Max-for-Live-Devices (`OCHS`) liegt dort statt dessen nur die aktuelle `.amxd`.

Nicht dorthin: Quellcode, Build-Ordner, alte Versionen, lose `.vst3` und `.component`, Zips, Protokolle.
Installierte Plugins gehoeren nach `~/Library/Audio/Plug-Ins`, nicht zusaetzlich nach `/Library`,
sonst tauchen sie in Ableton doppelt auf.
