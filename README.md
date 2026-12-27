# COPYCOW Plugins

Ein Ordner je Effekt. Aendert sich ein Ordner auf `main`, baut GitHub nur diesen Effekt
und legt den fertigen Installer unter **Releases** ab.

Neuer Effekt: Ordner anlegen, darin `scripts/build_mac.sh`. Mit `--no-install` muss es
bauen, testen und nach `dist/` schreiben: `<NAME> <VERSION> Installer.pkg`.

Bauen kostet Mac-Minuten. Deshalb nur fertige Versionen auf `main` schieben.
