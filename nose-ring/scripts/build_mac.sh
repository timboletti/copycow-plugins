#!/bin/bash
# Reproduzierbarer Release-Build fuer macOS (Universal: Apple Silicon + Intel).
# Optionen: --no-install  nur bauen, pruefen und verpacken
# Gebaut wird mit dem Compiler aus dem Python-Paket ziglang (feste Version, Pruefsumme in scripts/ziglang.txt).
set -euo pipefail
cd "$(dirname "$0")/.."
. scripts/quellen.sh
ROOT="$PWD"; NAME="CC NOSE-RING"; BUILD="$ROOT/build"; DIST="$ROOT/dist"; INSTALL=1
[ "${1:-}" = "--no-install" ] && INSTALL=0
trap 'echo; echo "ABGEBROCHEN. Die Meldung direkt darueber zeigt den Grund."' ERR
[ "$(uname)" = Darwin ] || { echo "Dieses Skript laeuft nur auf macOS."; exit 1; }

if ! xcode-select -p >/dev/null 2>&1; then
  echo "Apples Entwicklerwerkzeuge fehlen. Bitte im Fenster auf Installieren klicken und danach dieses Skript erneut starten."
  xcode-select --install || true
  exit 0
fi

mkdir -p "$BUILD"
# Zwischenspeicher des Compilers im Projektordner lassen, nicht im Benutzerordner
export ZIG_GLOBAL_CACHE_DIR="$BUILD/zig" ZIG_LOCAL_CACHE_DIR="$BUILD/zig"
PY="$BUILD/venv/bin/python3"
if ! "$PY" -m ziglang version >/dev/null 2>&1; then
  echo "== Compiler laden (bleibt im Projektordner) =="
  python3 -m venv --clear "$BUILD/venv"
  laden() { "$PY" -m pip install --quiet --disable-pip-version-check --no-cache-dir --only-binary :all: --require-hashes -r scripts/ziglang.txt; }
  laden || { echo "Zweiter Versuch mit neuerem pip ..."; "$PY" -m pip install --quiet --upgrade pip; laden; }
fi

echo "== Bauen, das dauert einige Minuten =="
rm -rf "${BUILD:?}/mac"
VST3="$BUILD/mac/$NAME.vst3"; C="$VST3/Contents"
mkdir -p "$C/MacOS" "$C/Resources" "$BUILD/test"
for A in aarch64 x86_64; do
  "$PY" -m ziglang c++ -target $A-macos.11.0 $FLAGS $QUELLEN "-Wl,-install_name,@loader_path/$NAME" -o "$BUILD/mac/$A.dylib"
done
lipo -create "$BUILD/mac/aarch64.dylib" "$BUILD/mac/x86_64.dylib" -output "$C/MacOS/$NAME"
sed "s/@VERSION@/$VERSION/" packaging/Info.plist > "$C/Info.plist"
sed "s/@VERSION@/$VERSION/" packaging/CREDITS.txt > "$C/Resources/CREDITS.txt"
printf 'BNDL????' > "$C/PkgInfo"

echo "== Signieren (ad hoc) =="
xattr -cr "$VST3"
codesign --force --deep --sign - --identifier com.copycow.nosering "$VST3"
codesign --verify --deep --strict "$VST3"

echo "== Tests =="
HOST=$(uname -m); [ "$HOST" = arm64 ] && HOST=aarch64
"$PY" -m ziglang c++ -target $HOST-macos.11.0 $TESTFLAGS test/ui17.cpp src/editor.cpp src/engine.cpp src/presets.cpp $RINGS -o "$BUILD/test/ui"
"$PY" -m ziglang c++ -target $HOST-macos.11.0 $TESTFLAGS test/plugin.cpp -o "$BUILD/test/plugin"
(cd "$BUILD/test" && ./ui)
"$BUILD/test/plugin" "$C/MacOS/$NAME"

echo "== Verpacken =="
rm -rf "${DIST:?}"
mkdir -p "$DIST"
STAGE=$(mktemp -d)
mkdir -p "$STAGE/pkg/Library/Audio/Plug-Ins/VST3" "$STAGE/zip"
ditto "$VST3" "$STAGE/pkg/Library/Audio/Plug-Ins/VST3/$NAME.vst3"
# Ohne diese Datei wuerde der Installer eine vorhandene Kopie an anderer Stelle ueberschreiben
pkgbuild --analyze --root "$STAGE/pkg" "$STAGE/components.plist" >/dev/null
plutil -replace 0.BundleIsRelocatable -bool NO "$STAGE/components.plist"
pkgbuild --root "$STAGE/pkg" --component-plist "$STAGE/components.plist" --identifier com.copycow.nosering.pkg --version "$VERSION" --install-location / "$DIST/$NAME $VERSION Installer.pkg"
ditto "$VST3" "$STAGE/zip/$NAME.vst3"
cp docs/ANLEITUNG.txt "$STAGE/zip/"
ditto -c -k --norsrc "$STAGE/zip" "$DIST/$NAME $VERSION macOS.zip"
rm -rf "${STAGE:?}"

if [ $INSTALL = 1 ]; then
  echo "== Installieren fuer diesen Benutzer =="
  P="$HOME/Library/Audio/Plug-Ins/VST3"
  mkdir -p "$P"
  rm -rf "${P:?}/${NAME:?}.vst3"
  ditto "$VST3" "$P/$NAME.vst3"
fi
echo; echo "FERTIG. Dateien zum Weitergeben: $DIST"
[ $INSTALL = 1 ] && echo "In Ableton: Einstellungen > Plug-Ins > neu scannen." || true
