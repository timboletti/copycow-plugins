#!/bin/bash
# Doppelklick genuegt: baut nacheinander jedes Plugin, in dessen Ordner noch eine Bau-Datei liegt.
# Ist der Installer dort schon aktuell, wird nur die ueberfluessige Bau-Datei geloescht.
HIER="$(cd "$(dirname "$0")" && pwd)"; case "$(basename "$HIER")" in _*) HIER="$(dirname "$HIER")";; esac; WEB="https://raw.githubusercontent.com/timboletti/copycow-plugins/main"
GUT=""; SCHLECHT=""
for F in "$HIER"/*/*bauen.command; do
  [ -f "$F" ] || continue
  D="$(dirname "$F")"; N="$(basename "$D")"; case "$N" in _*) continue;; esac
  V="$(curl -fsL --max-time 20 "$WEB/$(printf '%s' "$N" | tr '[:upper:]' '[:lower:]')/CHANGELOG.md" 2>/dev/null | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' | head -1)"
  if [ -n "$V" ] && [ -f "$D/CC $N $V Installer.pkg" ]; then rm -f "$F"; echo "$N $V ist schon aktuell."; continue; fi
  if bash "$F" </dev/null; then GUT="$GUT $N"; else SCHLECHT="$SCHLECHT $N"; fi
done
echo; echo "=============================="
[ -n "$GUT" ] && echo "Neu gebaut:$GUT"
if [ -n "$SCHLECHT" ]; then echo "Nicht geklappt:$SCHLECHT (siehe Fehlerprotokoll.txt im jeweiligen Ordner)"; exit 1; fi
echo "FERTIG: alles aktuell."
