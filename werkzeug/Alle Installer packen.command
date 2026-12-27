#!/bin/bash
# Doppelklick genuegt: macht aus den fertigen CC-Plugins im Plug-Ins-Ordner je einen Installer (ohne neu zu bauen)
# dazu einen Suite-Installer mit allen zusammen, und legt alles samt Links in den Homepage-Ordner.
set -o pipefail
DL="${DL:-$HOME/Downloads}"; ZIEL="$DL/COPYCOW Plugins"; HP="$DL/copycow-homepage"
NUTZER="${NUTZER:-$HOME/Library/Audio/Plug-Ins}"; MAC="${MAC:-/Library/Audio/Plug-Ins}"
T=$(mktemp -d) || exit 1; trap 'rm -rf "$T"' EXIT
FEHLER=0; WAHL=""; LISTE=""; WEB="${WEB:-https://raw.githubusercontent.com/timboletti/copycow-plugins/main}"
aktuell() { curl -fsL --max-time 20 "$WEB/$1/CHANGELOG.md" 2>/dev/null | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' | head -1; }  # neueste Version auf GitHub
# Hintergruende und Texte fuer die Installer
curl -fsL --max-time 60 -o "$T/look.tgz" "$WEB/werkzeug/installer/look.tgz" && mkdir "$T/look" && tar xzf "$T/look.tgz" -C "$T/look" || { rm -rf "$T/look"; echo "Der Look liess sich nicht laden (Internet?), die Installer werden schlicht."; }
schick() {  # Name, Titel, Auswahl erlauben, Zieldatei. Braucht $LISTE_X und $WAHL_X
  local L="$T/look" R="$T/res-$1" B=""
  rm -rf "$R"; mkdir -p "$R"
  if [ -d "$L" ]; then
    cp "$L/$1-hell.jpg" "$L/$1-dunkel.jpg" "$L/$1-start.html" "$L/$1-ende.html" "$R/" || return 1
    B="  <background file=\"$1-hell.jpg\" mime-type=\"image/jpeg\" alignment=\"bottomleft\" scaling=\"proportional\"/>
  <background-darkAqua file=\"$1-dunkel.jpg\" mime-type=\"image/jpeg\" alignment=\"bottomleft\" scaling=\"proportional\"/>
  <welcome file=\"$1-start.html\" mime-type=\"text/html\"/>
  <conclusion file=\"$1-ende.html\" mime-type=\"text/html\"/>
"
  fi
  cat > "$T/$1.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>$2</title>
$B  <options customize="$3" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
  <choices-outline>
$LISTE_X  </choices-outline>
$WAHL_X</installer-gui-script>
X
  productbuild --distribution "$T/$1.xml" --resources "$R" --package-path "$T/suite" "$T/fertig.pkg" >/dev/null && mv -f "$T/fertig.pkg" "$4"
}
version() { plutil -extract CFBundleShortVersionString raw "$1/Contents/Info.plist" 2>/dev/null; }

packen() {  # Name, Kennung
  local N="CC $1" Q="" V A Z R="$T/$1/pkg" P K i=0
  for P in "$NUTZER" "$MAC"; do [ -z "$Q" ] && [ -d "$P/VST3/$N.vst3" ] && Q="$P"; done
  [ -n "$Q" ] || { echo "FEHLT        $1: nicht installiert"; return 1; }
  V="$(version "$Q/VST3/$N.vst3")"; [ -n "$V" ] || { echo "FEHLT        $1: Version nicht lesbar"; return 1; }
  A="$(aktuell "$(echo "$1" | tr 'A-Z' 'a-z')")"
  if [ -z "$A" ]; then A="nicht geprueft, GitHub nicht erreichbar"
  elif [ "$A" != "$V" ]; then
    echo "VERALTET     $1: installiert ist $V, neu ist $A. Bitte im Ordner $1 \"Neu bauen.command\" doppelklicken."
    mkdir -p "$ZIEL/$1"
    [ -f "$ZIEL/$1/Neu bauen.command" ] || { curl -fsL --max-time 20 -o "$ZIEL/$1/Neu bauen.command" "$WEB/werkzeug/Neu%20bauen.command" && chmod +x "$ZIEL/$1/Neu bauen.command"; }
    return 1
  else A="aktuell"; fi
  Z="$ZIEL/$1/$N $V Installer.pkg"
  # Immer frisch einpacken, die Suite braucht jedes Plugin einzeln
  mkdir -p "$ZIEL/$1" "$T/suite" "$R/Library/Audio/Plug-Ins/VST3"
  ditto "$Q/VST3/$N.vst3" "$R/Library/Audio/Plug-Ins/VST3/$N.vst3" || return 1
  K="$Q/Components/$N.component"
  if [ -d "$K" ] && [ "$(version "$K")" = "$V" ]; then
    mkdir -p "$R/Library/Audio/Plug-Ins/Components"; ditto "$K" "$R/Library/Audio/Plug-Ins/Components/$N.component" || return 1
  fi
  xattr -cr "$R"
  for P in "$R"/Library/Audio/Plug-Ins/*/*; do
    codesign --verify --deep --strict "$P" || { echo "FEHLER       $1 ist unvollstaendig. Laeuft gerade ein Bau?"; return 1; }
  done
  pkgbuild --analyze --root "$R" "$T/teile.plist" >/dev/null || return 1
  while plutil -extract $i xml1 -o /dev/null "$T/teile.plist" >/dev/null 2>&1; do
    plutil -replace $i.BundleIsRelocatable -bool NO "$T/teile.plist"; i=$((i+1)); done
  pkgbuild --root "$R" --component-plist "$T/teile.plist" --identifier "com.copycow.$2" --version "$V" --install-location / "$T/suite/$1.pkg" >/dev/null \
    || { echo "FEHLER       $1 liess sich nicht packen"; return 1; }
  WAHL_X="  <choice id=\"$1\" title=\"$1 $V\"><pkg-ref id=\"com.copycow.$2\"/></choice>
  <pkg-ref id=\"com.copycow.$2\" version=\"$V\">$1.pkg</pkg-ref>
"
  LISTE_X="    <line choice=\"$1\"/>
"
  WAHL="$WAHL$WAHL_X"; LISTE="$LISTE$LISTE_X"
  schick "$1" "$N $V" never "$T/neu.pkg" || { echo "FEHLER       $1 liess sich nicht packen"; return 1; }
  rm -f "$ZIEL/$1/$N "*Installer.pkg; mv "$T/neu.pkg" "$Z" || return 1
  echo "gepackt      $1 $V ($A)"
  rm -f "$ZIEL/$1/Neu bauen.command"
  # Fuer die Homepage: Name ohne Leerzeichen, Version und Link eintragen
  if [ -d "$HP/downloads" ]; then
    rm -f "$HP/downloads/CC-$1-"*Installer.pkg
    cp "$Z" "$HP/downloads/CC-$1-$V-Installer.pkg" || return 1
    S="$(echo "$1" | tr 'A-Z' 'a-z')" V="$V" D="downloads/CC-$1-$V-Installer.pkg" \
      perl -pi -e 's/^(\s*\x27\Q$ENV{S}\E\x27:\s*)\{[^}]*\}/$1\{ version: \x27$ENV{V}\x27, datei: \x27$ENV{D}\x27 }/' "$HP/js/downloads.js"
  fi
}

echo "Installer packen ..."; echo
while read -r N K; do packen "$N" "$K" || FEHLER=1; done <<L
ELECTRIC-COWBELL zapstock.pkg
FAT-COW fatcow.pkg
FILTER-FARM filterfarm.pkg
GRAZE graze.pkg
MAD-COW madcow.pkg
MOOSEQ mooseq.vst3
MOUH-SAIC moosaic.pkg
MOUHVE-OVER mouhveover.pkg
NOSE-RING nosering.pkg
PITCH-FORK pitchfork.pkg
PUMP-HOUSE pumphouse.pkg
L

# Suite: ein Installer mit allen Plugins, unter "Anpassen" einzeln abwaehlbar
if [ $FEHLER = 0 ]; then
  SUITE="$ZIEL/COPYCOW Suite Installer.pkg"
  WAHL_X="$WAHL"; LISTE_X="$LISTE"
  if schick SUITE "COPYCOW Suite" allow "$SUITE"; then
    echo "Suite        alle zusammen in einem Installer"
    [ -d "$HP/downloads" ] && { cp "$SUITE" "$HP/downloads/COPYCOW-Suite-Installer.pkg" || FEHLER=1; }
  else echo "FEHLER       Die Suite liess sich nicht packen"; FEHLER=1; fi
else
  echo "Suite        nicht gepackt, erst muss oben alles stimmen"
fi
echo
[ $FEHLER = 0 ] && echo "FERTIG: alle Installer und die Suite liegen in copycow-homepage > downloads" || echo "Nicht alles hat geklappt, siehe oben."
open "$HP/downloads"
