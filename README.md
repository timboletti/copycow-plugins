# COPYCOW Plugins

Ein Ordner je Effekt. Aendert sich ein Ordner auf `main`, baut GitHub nur diesen Effekt
und legt den fertigen Installer unter **Releases** ab.

Neuer Effekt: Ordner anlegen, darin `scripts/build_mac.sh`. Mit `--no-install` muss es
bauen, testen und nach `dist/` schreiben: `<NAME> <VERSION> Installer.pkg`.

Das Projekt ist oeffentlich, Bauen kostet deshalb nichts. Vor dem Hochladen pruefen:
keine Passwoerter, keine privaten Daten, keine Schriftdatei von Heavitas (nur als Bild).
Tims eigene Handschrift-Font darf mit hinein.

## Regel fuer Tims Mac

Alles liegt in `Downloads/COPYCOW Plugins`, ein Unterordner je Plugin, benannt wie das Plugin
(`FILTER-FARM`, `PITCH-FORK` ...). Darin nur zwei Dateien:

- der aktuelle Installer, `CC <NAME> <VERSION> Installer.pkg`. Kommt ein neuer, wird der alte geloescht.
- `Neu bauen.command`, fuer alle Plugins dieselbe Datei aus `werkzeug/`. Sie holt den Quellcode von
  hier, baut in einem Zwischenordner, installiert, tauscht den Installer aus und raeumt alles andere weg.

Bei Max-for-Live-Devices (`OCHS`) liegt dort statt dessen nur die aktuelle `.amxd`.

Nicht dorthin: Quellcode, Build-Ordner, alte Versionen, lose `.vst3` und `.component`, Zips, Protokolle.
Installierte Plugins gehoeren nach `~/Library/Audio/Plug-Ins`, nicht zusaetzlich nach `/Library`,
sonst tauchen sie in Ableton doppelt auf.
