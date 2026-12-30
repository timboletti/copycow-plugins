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

CMAKE=$(command -v cmake || true)
[ -z "$CMAKE" ] && [ -x /Applications/CMake.app/Contents/bin/cmake ] && CMAKE=/Applications/CMake.app/Contents/bin/cmake
if [ -z "$CMAKE" ]; then
  V=3.31.6; SUM=330b9514f5112e5ed4fb08b8b05803b776fd9b539a6ae12927d14dcc0ee2ba8d; T="$BUILD/tools"
  CMAKE="$T/cmake-$V-macos-universal/CMake.app/Contents/bin/cmake"
  if [ ! -x "$CMAKE" ]; then
    echo "Lade CMake $V (bleibt im Projektordner) ..."
    mkdir -p "$T"
    curl -fL --progress-bar -o "$T/cmake.tar.gz" "https://github.com/Kitware/CMake/releases/download/v$V/cmake-$V-macos-universal.tar.gz"
    echo "$SUM  $T/cmake.tar.gz" | shasum -a 256 -c -
    tar xzf "$T/cmake.tar.gz" -C "$T"
  fi
fi
echo "== Update-Lampe bauen (laedt beim ersten Mal JUCE) =="
# Nach macOS-Updates bleiben manchmal unvollstaendige C++-Dateien zurueck ("algorithm file not found").
# Dann werden die vollstaendigen aus dem SDK vorgezogen, wie bei den anderen Plugins. Nur fuer die Lampe
# (deshalb die Klammern): Der Compiler fuer den Rest bringt seine eigenen Dateien mit. Am System wird nichts geaendert.
(
  HIER_SDK=$(xcrun --show-sdk-path)
  printf '#include <algorithm>\n#include <cmath>\n#include <string>\nint main() { return (int) std::string().size() + std::max (0, (int) std::floor (0.5)); }\n' > "$BUILD/probe.cpp"
  compiler_ok() { clang++ -std=c++20 -isysroot "$HIER_SDK" "$BUILD/probe.cpp" -o "$BUILD/probe" >"$BUILD/probe.txt" 2>&1; }
  if ! compiler_ok; then
    export CPLUS_INCLUDE_PATH="$HIER_SDK/usr/include/c++/v1" OBJCPLUS_INCLUDE_PATH="$HIER_SDK/usr/include/c++/v1"
    if compiler_ok; then echo "Die Entwicklerwerkzeuge sind unvollstaendig, das Skript umgeht das."
    else
      cat "$BUILD/probe.txt"
      echo "Die Entwicklerwerkzeuge sind beschaedigt und muessen neu installiert werden. Ins Terminal kopieren:"
      echo "    sudo rm -rf /Library/Developer/CommandLineTools"
      echo "    xcode-select --install"
      exit 1
    fi
  fi
  "$CMAKE" -S lampe -B "$BUILD/lampe" -DCMAKE_BUILD_TYPE=Release
  "$CMAKE" --build "$BUILD/lampe" --config Release --target updatelamp --parallel "$(sysctl -n hw.ncpu)"
)

echo "== AU-Vorgaben mit Apples Headern vergleichen =="
SDK=$(xcrun --show-sdk-path)
for A in arm64 x86_64; do clang -std=c11 -arch $A -mmacosx-version-min=11.0 -isysroot "$SDK" -Wno-deprecated-declarations -fsyntax-only test/au_abi.c; done

echo "== Bauen, das dauert einige Minuten =="
rm -rf "${BUILD:?}/mac"
VST3="$BUILD/mac/$NAME.vst3"; C="$VST3/Contents"
mkdir -p "$C/MacOS" "$C/Resources" "$C/Frameworks" "$BUILD/test"
cp "$BUILD/lampe/updatelamp.dylib" "$C/Frameworks/"
strip -x "$C/Frameworks/updatelamp.dylib"
for A in aarch64 x86_64; do
  "$PY" -m ziglang c++ -target $A-macos.11.0 $FLAGS $QUELLEN "-Wl,-install_name,@loader_path/$NAME" -o "$BUILD/mac/$A.dylib"
done
AU="$BUILD/mac/$NAME.component"; K="$AU/Contents"
mkdir -p "$K/MacOS" "$K/Resources" "$K/Frameworks"
cp "$C/Frameworks/updatelamp.dylib" "$K/Frameworks/"
for A in aarch64 x86_64; do
  "$PY" -m ziglang c++ -target $A-macos.11.0 $FLAGS $AUQUELLEN "-Wl,-install_name,@loader_path/$NAME" -o "$BUILD/mac/au-$A.dylib"
done
lipo -create "$BUILD/mac/au-aarch64.dylib" "$BUILD/mac/au-x86_64.dylib" -output "$K/MacOS/$NAME"
NUMMER=$(echo "$VERSION" | awk -F. '{print $1*65536+$2*256+$3}')
sed -e "s/@VERSION@/$VERSION/" -e "s/@NUMMER@/$NUMMER/" packaging/Info-AU.plist > "$K/Info.plist"
sed "s/@VERSION@/$VERSION/" packaging/CREDITS.txt > "$K/Resources/CREDITS.txt"
printf 'BNDL????' > "$K/PkgInfo"
lipo -create "$BUILD/mac/aarch64.dylib" "$BUILD/mac/x86_64.dylib" -output "$C/MacOS/$NAME"
sed "s/@VERSION@/$VERSION/" packaging/Info.plist > "$C/Info.plist"
sed "s/@VERSION@/$VERSION/" packaging/CREDITS.txt > "$C/Resources/CREDITS.txt"
printf 'BNDL????' > "$C/PkgInfo"

echo "== Signieren (ad hoc) =="
for P in "$VST3" "$AU"; do
  xattr -cr "$P"
  codesign --force --sign - --identifier com.copycow.nosering.updatelamp "$P/Contents/Frameworks/updatelamp.dylib"
  codesign --force --sign - --identifier com.copycow.nosering "$P"
  codesign --verify --deep --strict "$P"
  lipo "$P/Contents/MacOS/$NAME" -verify_arch arm64 x86_64   # Apple Silicon und Intel
done

echo "== Tests =="
HOST=$(uname -m); [ "$HOST" = arm64 ] && HOST=aarch64
"$PY" -m ziglang c++ -target $HOST-macos.11.0 $TESTFLAGS test/ui113.cpp src/editor.cpp src/engine.cpp src/presets.cpp $RINGS -o "$BUILD/test/ui"
"$PY" -m ziglang c++ -target $HOST-macos.11.0 $TESTFLAGS test/neu116.cpp src/editor.cpp src/engine.cpp src/presets.cpp $RINGS -o "$BUILD/test/neu"
"$PY" -m ziglang c++ -target $HOST-macos.11.0 $TESTFLAGS test/plugin.cpp -o "$BUILD/test/plugin"
(cd "$BUILD/test" && ./ui && ./neu)
"$BUILD/test/plugin" "$C/MacOS/$NAME"
"$PY" -m ziglang c++ -target $HOST-macos.11.0 $TESTFLAGS test/au.cpp -o "$BUILD/test/au"
"$BUILD/test/au" "$K/MacOS/$NAME" "$C/MacOS/$NAME"
clang -fobjc-arc -isysroot "$SDK" -Wno-deprecated-declarations test/au_fenster.m -framework Cocoa -framework AudioToolbox -framework AudioUnit -o "$BUILD/test/au_fenster"
"$BUILD/test/au_fenster" "$K/MacOS/$NAME"
# Oeffnet kurz echte Fenster, deshalb nur auf GitHub
if [ -n "${CI:-}" ]; then
  clang++ -std=c++17 -fobjc-arc -Wno-deprecated-declarations -DRELEASE=1 -Idsp test/fenster.mm -framework Cocoa -framework QuartzCore -o "$BUILD/test/fenster"
  "$BUILD/test/fenster" "$C/MacOS/$NAME" "$BUILD/test"
fi

echo "== Apples AU-Pruefung (auval), Effekt und Synth =="
# macOS prueft nur, was in einem Plug-in-Ordner liegt. Die Kopie liegt dort nur fuer die Dauer der Pruefung.
# Ohne bestandene Pruefung entsteht kein Installer.
PROBE="$HOME/Library/Audio/Plug-Ins/Components/$NAME.component"
trap 'rm -rf "$PROBE"' EXIT
trap 'exit 1' INT TERM HUP
mkdir -p "$(dirname "$PROBE")"; rm -rf "$PROBE"; ditto "$AU" "$PROBE"
for TYP in "aufx Nose" "aumu Nosy"; do
  LOG="$BUILD/auval-${TYP#* }.txt"; BESTANDEN=0
  for V in 1 2 3 4; do   # kurz nach dem Kopieren kennt macOS die AU manchmal noch nicht
    if [ "$TYP" = "aufx Nose" ] || [ $V -gt 1 ]; then killall -9 AudioComponentRegistrar 2>/dev/null || true; sleep 4; fi
    if auval -v $TYP Cpcw > "$LOG" 2>&1; then BESTANDEN=1; break; fi
    grep -qi "didn't find the component" "$LOG" || break
  done
  if [ $BESTANDEN = 0 ] || ! grep -q "AU VALIDATION SUCCEEDED" "$LOG"; then
    grep -n -i -B3 "error\|fail" "$LOG" | head -60 || true; tail -40 "$LOG"
    echo "auval NICHT bestanden ($TYP), es entsteht kein Installer."; exit 1
  fi
  if grep -q "Component Version:" "$LOG" && ! grep "Component Version:" "$LOG" | grep -qF "$VERSION"; then
    grep "Component Version:" "$LOG"; echo "auval hat eine andere Version geprueft als $VERSION."; exit 1
  fi
  grep -i "warn" "$LOG" || true
  echo "auval bestanden: $TYP"
done
rm -rf "$PROBE"; killall -9 AudioComponentRegistrar 2>/dev/null || true

echo "== Verpacken =="
rm -rf "${DIST:?}"
mkdir -p "$DIST"
STAGE=$(mktemp -d)
mkdir -p "$STAGE/pkg/Library/Audio/Plug-Ins/VST3" "$STAGE/pkg/Library/Audio/Plug-Ins/Components" "$STAGE/zip"
ditto "$VST3" "$STAGE/pkg/Library/Audio/Plug-Ins/VST3/$NAME.vst3"
ditto "$AU" "$STAGE/pkg/Library/Audio/Plug-Ins/Components/$NAME.component"
# Ohne diese Datei wuerde der Installer eine vorhandene Kopie an anderer Stelle ueberschreiben
pkgbuild --analyze --root "$STAGE/pkg" "$STAGE/components.plist" >/dev/null
for I in 0 1; do plutil -replace $I.BundleIsRelocatable -bool NO "$STAGE/components.plist"; done
# Eine Kopie im Benutzerordner waere sonst doppelt da
mkdir -p "$STAGE/scripts"
cat > "$STAGE/scripts/postinstall" <<'S'
#!/bin/sh
U="$(stat -f %Su /dev/console 2>/dev/null)"
H="$(dscl . -read "/Users/$U" NFSHomeDirectory 2>/dev/null | sed 's/^NFSHomeDirectory: //')"
[ -n "$H" ] && [ -d "$H/Library/Audio/Plug-Ins" ] && rm -rf "$H/Library/Audio/Plug-Ins/VST3/CC NOSE-RING.vst3" "$H/Library/Audio/Plug-Ins/Components/CC NOSE-RING.component"
exit 0
S
chmod 755 "$STAGE/scripts/postinstall"
pkgbuild --root "$STAGE/pkg" --component-plist "$STAGE/components.plist" --identifier com.copycow.nosering.pkg --version "$VERSION" --scripts "$STAGE/scripts" --install-location / "$DIST/$NAME $VERSION Installer.pkg"
ditto "$VST3" "$STAGE/zip/$NAME.vst3"; ditto "$AU" "$STAGE/zip/$NAME.component"
cp docs/ANLEITUNG.txt "$STAGE/zip/"
ditto -c -k --norsrc "$STAGE/zip" "$DIST/$NAME $VERSION macOS.zip"
rm -rf "${STAGE:?}"

if [ $INSTALL = 1 ]; then
  echo "== Installieren fuer diesen Benutzer =="
  trap - EXIT   # sonst raeumt die Pruefung die installierte AU wieder weg
  P="$HOME/Library/Audio/Plug-Ins"
  mkdir -p "$P/VST3" "$P/Components"
  rm -rf "$P/VST3/$NAME.vst3" "$P/Components/$NAME.component"
  ditto "$VST3" "$P/VST3/$NAME.vst3"; ditto "$AU" "$P/Components/$NAME.component"
  killall -9 AudioComponentRegistrar 2>/dev/null || true
fi
echo; echo "FERTIG. Dateien zum Weitergeben: $DIST"
[ $INSTALL = 1 ] && echo "In Ableton: Einstellungen > Plug-Ins > neu scannen." || true
