#!/bin/bash
# COPYCOW: Doppelklick genuegt. Legt aus jedem Plugin-Ordner den aktuellen Installer ins Google Drive.
# Liegt dauerhaft in "COPYCOW Plugins", Ordner "_COPYCOW WERKZEUGE". Es wird nur ersetzt, was dort aelter ist, und zwar in die
# vorhandene Datei hinein, damit die Download-Links gleich bleiben. Homepage und GitHub ziehen danach selbst nach.
HIER="$(cd "$(dirname "$0")" && pwd)"; case "$(basename "$HIER")" in _*) HIER="$(dirname "$HIER")";; esac; FEHLER=0; NEU=0
for Z in "${CLOUD:-$HOME/Library/CloudStorage}"/GoogleDrive-*/*/"COPYCOW PLUGINS"; do [ -d "$Z" ] && break; done
[ -d "$Z" ] || { echo "Der Ordner COPYCOW PLUGINS im Google Drive ist nicht da. Bitte die App Google Drive starten und noch einmal doppelklicken."; exit 1; }
version() { python3 - "$1" 2>/dev/null <<'P'
import sys,struct,zlib
import xml.etree.ElementTree as E
b=open(sys.argv[1],'rb').read(); h=struct.unpack('>H',b[4:6])[0]; c=struct.unpack('>Q',b[8:16])[0]
for f in E.fromstring(zlib.decompress(b[h:h+c])).iter('file'):
    if f.findtext('name')=='PackageInfo':
        d=f.find('data'); o=h+c+int(d.findtext('offset')); x=b[o:o+int(d.findtext('length'))]
        print(E.fromstring(zlib.decompress(x) if 'gzip' in d.find('encoding').get('style') else x).get('version')); break
P
}
echo; echo "=== Homepage aktualisieren ==="; echo
for D in "$HIER"/*/; do
  N="$(basename "$D")"; case "$N" in _*|"Fuer Google Drive") continue;; esac
  Q="$(ls "$D"CC\ "$N"\ *Installer.pkg 2>/dev/null | sort -V | tail -1)"; F="$Z/CC $N Installer.pkg"
  if [ -z "$Q" ]; then Q="$(ls "$D"*.amxd 2>/dev/null | head -1)"; F="$Z/$(basename "$Q")"; fi
  [ -n "$Q" ] || continue
  cmp -s "$Q" "$F" && continue
  V=""
  if [ "${Q##*.}" = pkg ]; then
    V="$(version "$Q")"; A=""; [ -f "$F" ] && A="$(version "$F")"
    if [ -z "$V" ]; then echo "FEHLER    $N: der Installer ist nicht lesbar"; FEHLER=1; continue; fi
    if [ -n "$A" ] && [ "$A" != "$V" ] && [ "$(printf '%s\n%s\n' "$A" "$V" | sort -V | tail -1)" = "$A" ]; then
      echo "bleibt    $N: im Drive liegt schon $A, hier nur $V"; continue; fi
    V="$V${A:+ (vorher $A)}"
  fi
  if cat "$Q" > "$F" && cmp -s "$Q" "$F"; then echo "ersetzt   $N $V"; NEU=$((NEU+1)); else echo "FEHLER    $N liess sich nicht ins Drive schreiben"; FEHLER=1; fi
done
echo
if [ $FEHLER = 0 ]; then
  rm -rf "$HIER/Fuer Google Drive"       # der alte Sammelordner wird nicht mehr gebraucht
  [ $NEU = 0 ] && echo "FERTIG: im Drive war schon alles aktuell." || echo "FERTIG: $NEU neu im Drive. Die Homepage zieht in der naechsten Stunde von selbst nach."
else echo "Nicht alles hat geklappt, siehe oben. Einfach noch einmal doppelklicken."; exit 1; fi
