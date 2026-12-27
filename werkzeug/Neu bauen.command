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
# Zwei Bauten gleichzeitig bremsen den Mac aus: warten, bis der andere fertig ist
baut_noch() { pgrep -f '^(/bin/)?bash [^ ].*/scripts/build_mac[.]sh( --no-install)?$' >/dev/null 2>&1; }
if baut_noch; then
  echo "Es wird gerade noch ein anderes Plugin gebaut. Ich warte, bis es fertig ist (hoechstens 30 Minuten) ..."
  for _ in $(seq 360); do baut_noch || break; sleep 5; done
fi

T="$(mktemp -d "${TMPDIR:-/tmp}/copycow-$P.XXXXXX")" || exit 1
trap 'rm -rf "$T"' EXIT            # raeumt immer auf, auch bei Fehlern und wenn das Fenster geschlossen wird
trap 'exit 1' INT TERM HUP

echo "Quellcode laden ..."
curl -fL --progress-bar -o "$T/q.tar.gz" https://github.com/timboletti/copycow-plugins/archive/refs/heads/main.tar.gz \
  || { echo "Laden hat nicht geklappt. Ist das Internet an?"; exit 1; }
tar xzf "$T/q.tar.gz" -C "$T" "copycow-plugins-main/$P" 2>/dev/null; rm -f "$T/q.tar.gz"
D="$T/copycow-plugins-main/$P"
[ -x "$D/scripts/build_mac.sh" ] || { echo "Auf GitHub gibt es zu \"$NAME\" nichts zu bauen. Heisst der Ordner genau wie das Plugin?"; exit 1; }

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

# Plugin aus dem Installer nehmen und in den Plugin-Ordner dieses Benutzers legen, dafuer braucht es kein Passwort
OK=0
if pkgutil --expand-full "$HERE/$(basename "$NEU")" "$T/pkg" >/dev/null 2>&1; then
  while IFS= read -r Q; do
    case "$Q" in *.vst3) ZIEL=VST3;; *) ZIEL=Components;; esac
    Z="$HOME/Library/Audio/Plug-Ins/$ZIEL"; B="$(basename "$Q")"; mkdir -p "$Z"
    ditto "$Q" "$Z/.neu-$B" && rm -rf "$Z/$B" && mv "$Z/.neu-$B" "$Z/$B" && OK=1
  done < <(find "$T/pkg" -type d \( -name '*.vst3' -o -name '*.component' \) -prune)
  killall -9 AudioComponentRegistrar 2>/dev/null
fi
[ $OK = 1 ] || echo "Automatisch installieren ging nicht. Bitte den Installer hier im Ordner doppelklicken."

# Liegt dasselbe Plugin noch im Ordner fuer den ganzen Mac, taucht es doppelt auf
DOPPELT=""
for F in "VST3/CC $NAME.vst3" "Components/CC $NAME.component"; do
  [ -e "$HOME/Library/Audio/Plug-Ins/$F" ] && [ -e "/Library/Audio/Plug-Ins/$F" ] && DOPPELT="$DOPPELT '/Library/Audio/Plug-Ins/$F'"
done
if [ -n "$DOPPELT" ]; then
  echo; echo "Eine aeltere Kopie liegt noch im Ordner fuer den ganzen Mac. Zum Entfernen fragt macOS nach dem Passwort."
  osascript -e "do shell script \"rm -rf$DOPPELT\" with administrator privileges" >/dev/null 2>&1 \
    || echo "Nicht entfernt. $NAME taucht in Ableton vielleicht doppelt auf."
fi
echo; echo "FERTIG: $(basename "$NEU" " Installer.pkg")"
[ $OK = 1 ] && echo "Das Plugin ist installiert."
echo "Der neue Installer liegt hier im Ordner, alles andere ist wieder weg, auch diese Bau-Datei."
echo "In Ableton: Einstellungen > Plug-Ins > neu scannen."
rm -f "$HERE/$(basename "$0")"; exit 0
