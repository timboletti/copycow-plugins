#!/bin/bash
# Baut COPYCOW OCHS (Max-for-Live-Device), prueft es und verpackt es nach dist/.
# Optionen: --no-install  nur bauen, pruefen und verpacken
# Es wird nichts kompiliert, ein Mac wird nur fuer den Installer gebraucht.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"; NAME="COPYCOW OCHS"; VERSION=$(cat VERSION); BUILD="$ROOT/build"; DIST="$ROOT/dist"; INSTALL=1
[ "${1:-}" = "--no-install" ] && INSTALL=0
ZIEL="Music/Ableton/User Library/Presets/MIDI Effects/Max MIDI Effect"
trap 'echo; echo "ABGEBROCHEN. Die Meldung direkt darueber zeigt den Grund."' ERR
[ "$(uname)" = Darwin ] || { echo "Dieses Skript laeuft nur auf macOS."; exit 1; }
if ! xcode-select -p >/dev/null 2>&1; then
  echo "Apples Entwicklerwerkzeuge fehlen. Bitte im Fenster auf Installieren klicken und danach dieses Skript erneut starten."
  xcode-select --install || true
  exit 0
fi

echo "== Bauen =="
rm -rf "$BUILD"; mkdir -p "$BUILD"
python3 Source/build.py

echo "== Tests =="
python3 Tests/check_amxd.py
if command -v node >/dev/null; then node Tests/engine_test.js; node Tests/look_test.js
else echo "Node fehlt, Rechen- und Look-Tests uebersprungen."; fi

echo "== Verpacken =="
rm -rf "$DIST"; mkdir -p "$DIST"
STAGE=$(mktemp -d); mkdir -p "$STAGE/root" "$STAGE/zip"
cp "$BUILD/$NAME.amxd" "$STAGE/root/"; cp "$BUILD/$NAME.amxd" docs/ANLEITUNG.txt "$STAGE/zip/"
xattr -cr "$STAGE"
pkgbuild --root "$STAGE/root" --identifier com.copycow.ochs.pkg --version "$VERSION" --install-location "/$ZIEL" "$STAGE/ochs.pkg"
# Installiert in den Benutzerordner, dort liegt Abletons User Library
cat > "$STAGE/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
  <title>$NAME $VERSION</title>
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_currentUserHome="true" enable_localSystem="false"/>
  <choices-outline><line choice="ochs"/></choices-outline>
  <choice id="ochs" title="$NAME"><pkg-ref id="com.copycow.ochs.pkg"/></choice>
  <pkg-ref id="com.copycow.ochs.pkg" version="$VERSION">ochs.pkg</pkg-ref>
</installer-gui-script>
XML
PKG="$DIST/$NAME $VERSION Installer.pkg"
productbuild --distribution "$STAGE/distribution.xml" --package-path "$STAGE" "$PKG"
ditto -c -k --norsrc "$STAGE/zip" "$DIST/$NAME $VERSION.zip"
rm -rf "$STAGE"

# Auf dem Baurechner von GitHub: Installer wirklich ausfuehren und Ergebnis vergleichen
if [ "${GITHUB_ACTIONS:-}" = true ]; then
  installer -pkg "$PKG" -target CurrentUserHomeDirectory
  cmp "$BUILD/$NAME.amxd" "$HOME/$ZIEL/$NAME.amxd"
  echo "Installer legt die Datei richtig ab"
fi

if [ $INSTALL = 1 ]; then
  mkdir -p "$HOME/$ZIEL"; cp "$BUILD/$NAME.amxd" "$HOME/$ZIEL/"
  echo "Installiert: ~/$ZIEL"
fi
echo; echo "FERTIG. Dateien zum Weitergeben: $DIST"
