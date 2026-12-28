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
  Datei. Sie holt den Quellcode von hier, baut in einem Zwischenordner, installiert fuer den ganzen Mac, legt den Installer
  in den Ordner und loescht danach alles andere, auch sich selbst.
  Liegt ein aktueller Installer da, gehoert sie nicht dazu.
  Auf dem Mac heisst sie `<NAME> <VERSION> bauen.command`, z. B. `PITCH-FORK 1.9.0 bauen.command`, damit
  klar ist, was gebaut wird. Beim Hinlegen den veralteten Installer und eine aeltere Bau-Datei loeschen.

`werkzeug/Alle Installer packen.command` macht aus den installierten Plugins alle Einzel-Installer und die Suite,
ohne neu zu bauen, und legt sie in den Homepage-Ordner. Hintergruende und Texte stehen in
`werkzeug/installer/look.tgz`, gemacht mit `make_look.py`. Ein neues Plugin dort und in der Liste im Skript eintragen.

`werkzeug/homepage.py` bringt die Homepage (Zweig `gh-pages`, https://timboletti.github.io/copycow-plugins/) auf eine
neue Version: Nummer am Download, Change History, Bilder. **Seit 28.12.2026 gehoert das zu jeder neuen Version dazu**
(Tims Wunsch, vorher nur auf Ansage). Reihenfolge, sonst meldet die Update-Lampe etwas, das man noch nicht laden kann:

1. Installer als `CC <NAME> Installer.pkg` (ohne Version) nach `Downloads/COPYCOW Plugins/Fuer Google Drive` legen.
   `Neu bauen.command` macht das selbst, oder schreibt direkt ins Drive, wenn Google Drive auf dem Mac eingerichtet ist.
2. Er kommt in den Drive-Ordner COPYCOW PLUGINS, Tim waehlt dort "Vorhandene Datei ersetzen". So bleibt der Link gleich.
3. Erst dann `homepage.py neu` und nach `gh-pages`. Haben sich Regler geaendert, auch den Anleitungstext auf der Seite
   und in `werkzeug/homepage-quelle/inhalt.py` anpassen.

Damit es klappt: jede Version mit Datum in `CHANGELOG.md`, auf Englisch, mit `### New`,
`### Changed` oder `### Fixed`, und aktuelle Bilder in `docs/screenshots`. Ein neues Plugin braucht eine eigene Seite,
Quelle in `werkzeug/homepage-quelle`.

Bei Max-for-Live-Devices (`OCHS`) liegt dort statt dessen nur die aktuelle `.amxd`.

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
