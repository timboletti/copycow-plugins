# Windows-Fassungen

Tims Ausnahme vom 30.12.2026: **Fuer Windows baut GitHub**, weil es auf dem Mac nicht geht. Die Mac-Fassungen baut weiter nur Tims Mac.
Tim kann Windows nicht testen, das macht ein Kollege.

## Ein Plugin zum ersten Mal fuer Windows bauen

1. In `windows/plugins.txt` eine Zeile eintragen, zum Beispiel `deja-moo msvc`. Nach `main` schieben, **ohne** `[skip ci]`.
2. Warten und nachsehen: `gh run list -w Windows`, Fehler mit `gh run view <Nummer> --log-failed`.
3. Baut es nicht, den Code so aendern, dass er auf Mac und Windows geht. Typisch: `__attribute__` und `M_PI`, Arrays mit variabler
   Laenge, `ssize_t`, Mac-Pfade, fehlende `#include`. Am Klang und an Parametern aendert sich nichts. Scheitert msvc an fremdem Code, `clang` eintragen.
   Neu anstossen, ohne etwas zu aendern: `gh api -X POST repos/timboletti/copycow-plugins/actions/workflows/windows.yml/dispatches -f ref=main -f 'inputs[plugin]=deja-moo'`
4. Fertig ist es, wenn der Lauf gruen ist. Dann hat `pluginval` das Plugin geprueft, der Installer liess sich installieren und liegt auf der
   Testseite. Tim den Link geben: https://github.com/timboletti/copycow-plugins/releases/tag/windows-test

Reihenfolge nach Kategorien (Tim, 30.12.2026): erst DELAYS AND REVERB, dann DRUMS, DUCKERS und DISTORTION, SOUND BENDERS, SYNTHS, SEQUENCERS.
NOSE-RING ist ohne JUCE gebaut: Zeile `nose-ring zig`, GitHub ruft dort `nose-ring/scripts/build_windows.sh` auf (Fenster in `src/native_view_win.h`, noch ohne Update-Lampe). OCHS und MILK-BAR brauchen nichts.

## Danach geht alles von selbst

- **Jede neue Version** (Changelog oder Versionsnummer auf `main`) baut GitHub fuer Windows gleich mit. Hatte der Push `[skip ci]`, holt der Abgleich es innerhalb etwa einer Stunde nach.
  Schlaegt es fehl, bleibt die alte Windows-Fassung stehen, die Mac-Version ist davon nicht betroffen. Der Chat sieht nach und behebt es.
- **Homepage:** Der Abgleich setzt auf der Seite des Plugins den Link "Get it for Windows", sobald die Mac-Version dort mindestens genauso neu ist.
  Eine Windows-Fassung ist also nie frueher draussen als die fuer den Mac. Von Hand nichts eintragen.
- **Beta:** Steht so lange dabei, bis der Kollege es geprueft hat und Tim Ja sagt. Dann in der Liste `geprueft` anhaengen: `herd-again msvc geprueft`.

## Dateien

`plugins.txt` Liste, `plan.py` sucht aus, was gebaut wird, `installer.iss` der Installer (Inno Setup), `liste.py` der Text der Testseite,
`.github/workflows/windows.yml` der Ablauf.
