#!/bin/bash
# COPYCOW: baut ein Plugin neu. Doppelklick genuegt.
# Fuer alle Plugins dieselbe Datei. Welches gebaut wird, sagt der Name des Ordners, in dem sie liegt
# (z. B. "COPYCOW Plugins/FILTER-FARM"). Sie holt den Quellcode von GitHub, baut und prueft in einem
# Zwischenordner, installiert das Plugin, legt den neuen Installer hierher, loescht den alten Installer
# dieses Plugins und raeumt danach alles wieder weg, am Ende auch sich selbst.
set -o pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; NAME="$(basename "$HERE")"; P="$(printf '%s' "$NAME" | tr '[:upper:]' '[:lower:]')"
LOG="$HERE/Fehlerprotokoll.txt"
echo; echo "=== $NAME ==="
if ! xcode-select -p >/dev/null 2>&1; then
  echo "Apples Entwicklerwerkzeuge fehlen. Bitte im Fenster auf Installieren klicken und danach diese Datei noch einmal doppelklicken."
  xcode-select --install; exit 1
fi
# Startet immer sofort, auch wenn gerade ein anderes Plugin gebaut wird

T="$(mktemp -d "${TMPDIR:-/tmp}/copycow-$P.XXXXXX")" || exit 1
trap 'rm -rf "$T"' EXIT            # raeumt immer auf, auch bei Fehlern und wenn das Fenster geschlossen wird
trap 'exit 1' INT TERM HUP

echo "Quellcode laden ..."
curl -fL --progress-bar -o "$T/q.tar.gz" https://github.com/timboletti/copycow-plugins/archive/refs/heads/main.tar.gz \
  || { echo "Laden hat nicht geklappt. Ist das Internet an?"; exit 1; }
tar xzf "$T/q.tar.gz" -C "$T" "copycow-plugins-main/$P" 2>/dev/null; rm -f "$T/q.tar.gz"
D="$T/copycow-plugins-main/$P"
[ -x "$D/scripts/build_mac.sh" ] || { echo "Auf GitHub gibt es zu \"$NAME\" nichts zu bauen. Heisst der Ordner genau wie das Plugin?"; exit 1; }

VERSION="$(tr '\n' ' ' < "$D/CMakeLists.txt" | sed -n 's/.*[Pp][Rr][Oo][Jj][Ee][Cc][Tt] *([^)]*VERSION  *\([0-9][0-9.]*\).*/\1/p')"
echo; echo "=== $NAME $VERSION ==="
echo "Bauen und pruefen. Das dauert einige Minuten, der Mac darf dabei benutzt werden."
if ! "$D/scripts/build_mac.sh" --no-install 2>&1 | tee "$T/log.txt"; then
  cp "$T/log.txt" "$LOG"
  echo; echo "NICHT GEKLAPPT. Am bisherigen Installer hat sich nichts geaendert."
  echo "Der Grund steht in Fehlerprotokoll.txt, gleich hier im Ordner."; exit 1
fi
NEU="$(ls "$D"/dist/*Installer.pkg 2>/dev/null | head -1)"
[ -n "$NEU" ] || { cp "$T/log.txt" "$LOG"; echo "Es ist kein Installer entstanden, siehe Fehlerprotokoll.txt."; exit 1; }

# Erst den neuen Installer herlegen, dann den alten dieses Plugins loeschen
cp "$NEU" "$HERE/.neu.pkg" || { echo "Der Installer liess sich nicht hierher kopieren."; exit 1; }
rm -f "$HERE/CC $NAME"*Installer.pkg "$LOG"
mv "$HERE/.neu.pkg" "$HERE/$(basename "$NEU")"

# Fuer den Download auf der Homepage: ohne Versionsnummer, damit der Link im Google Drive gleich bleibt.
# Ist Google Drive auf dem Mac eingerichtet, direkt dorthin (hineinschreiben, nicht loeschen), sonst in den Sammelordner
IMDRIVE=0
for D in "${CLOUD:-$HOME/Library/CloudStorage}"/GoogleDrive-*/*/"COPYCOW PLUGINS"/"CC $NAME Installer.pkg"; do
  [ -f "$D" ] && cat "$NEU" > "$D" && cmp -s "$NEU" "$D" && IMDRIVE=1
done
G="$(dirname "$HERE")/Fuer Google Drive"
if [ $IMDRIVE = 1 ]; then rm -f "$G/CC $NAME Installer.pkg"; else mkdir -p "$G" && cp "$NEU" "$G/CC $NAME Installer.pkg"; fi

# Fuer den ganzen Mac installieren (/Library), dafuer fragt macOS nach dem Passwort
OK=0
echo; echo "Installieren, macOS fragt nach dem Passwort ..."
if osascript -e 'on run argv' -e 'do shell script "/usr/sbin/installer -pkg " & quoted form of (item 1 of argv) & " -target /" with administrator privileges' -e 'end run' "$NEU" >/dev/null; then
  OK=1
  # Kopie desselben Plugins im Benutzerordner weg, sonst taucht es doppelt auf
  for F in "VST3/CC $NAME.vst3" "Components/CC $NAME.component"; do
    [ -e "/Library/Audio/Plug-Ins/$F" ] && rm -rf "$HOME/Library/Audio/Plug-Ins/$F"
  done
  killall -9 AudioComponentRegistrar 2>/dev/null
fi
[ $OK = 1 ] || echo "Nicht installiert. Bitte den Installer hier im Ordner doppelklicken."

echo; echo "FERTIG: $(basename "$NEU" " Installer.pkg")"
[ $OK = 1 ] && echo "Das Plugin ist installiert."
echo "Der neue Installer liegt hier im Ordner, alles andere ist wieder weg, auch diese Bau-Datei."
if [ $IMDRIVE = 1 ]; then echo "Der Download im Google Drive ist auch neu."
else echo "Fuer die Homepage: die Datei aus \"Fuer Google Drive\" in den Drive-Ordner COPYCOW PLUGINS ziehen und \"Vorhandene Datei ersetzen\" waehlen."; fi
echo "Danach dem Chat Bescheid geben, er bringt die Homepage auf den Stand."
echo "In Ableton: Einstellungen > Plug-Ins > neu scannen."
rm -f "$HERE/$(basename "$0")"; exit 0
