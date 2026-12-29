#!/bin/bash
# Reproduzierbarer Release-Build fuer macOS (Universal: Apple Silicon + Intel).
# Optionen: --no-install  nur bauen, pruefen und verpacken
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"; NAME="CC MOUH-SAIC"; BUILD="$ROOT/build"; DIST="$ROOT/dist"; INSTALL=1
[ "${1:-}" = "--no-install" ] && INSTALL=0
VERSION=$(sed -n 's/^project(MOOSAIC VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
trap 'echo; echo "ABGEBROCHEN. Die Meldung direkt darueber zeigt den Grund."' ERR
[ "$(uname)" = Darwin ] || { echo "Dieses Skript laeuft nur auf macOS."; exit 1; }

if ! xcode-select -p >/dev/null 2>&1; then
  echo "Apples Entwicklerwerkzeuge fehlen. Bitte im Fenster auf Installieren klicken und danach dieses Skript erneut starten."
  xcode-select --install || true
  exit 0
fi

# Nach macOS-Updates bleiben manchmal unvollstaendige C++-Dateien zurueck ("algorithm file not found").
# Dann werden die vollstaendigen aus dem SDK vorgezogen. Am System wird nichts geaendert.
mkdir -p "$BUILD"
printf '#include <algorithm>\n#include <cmath>\n#include <string>\nint main() { return (int) std::string().size() + std::max (0, (int) std::floor (0.5)); }\n' > "$BUILD/probe.cpp"
SDK=$(xcrun --show-sdk-path)
compiler_ok() { clang++ -std=c++17 -isysroot "$SDK" "$BUILD/probe.cpp" -o "$BUILD/probe" >"$BUILD/probe.txt" 2>&1; }
if ! compiler_ok; then
  export CPLUS_INCLUDE_PATH="$SDK/usr/include/c++/v1" OBJCPLUS_INCLUDE_PATH="$SDK/usr/include/c++/v1"
  if compiler_ok; then echo "Die Entwicklerwerkzeuge sind unvollstaendig, das Skript umgeht das."
  else
    cat "$BUILD/probe.txt"
    echo "Die Entwicklerwerkzeuge sind beschaedigt und muessen neu installiert werden. Ins Terminal kopieren:"
    echo "    sudo rm -rf /Library/Developer/CommandLineTools"
    echo "    xcode-select --install"
    exit 1
  fi
fi
# Reste eines abgebrochenen ersten Laufs entfernen
[ -d "$BUILD/mac/MOOSAIC_artefacts/Release" ] || rm -rf "$BUILD/mac"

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

JOBS=$(sysctl -n hw.ncpu)
echo "== Konfigurieren (laedt beim ersten Mal JUCE) =="
"$CMAKE" -S . -B "$BUILD/mac" -DCMAKE_BUILD_TYPE=Release -DMOO_TESTS=ON
echo "== Bauen, das dauert einige Minuten =="
"$CMAKE" --build "$BUILD/mac" --config Release --target MOOSAIC_VST3 MOOSAIC_AU moo_dsp_tests moo_plugin_tests --parallel "$JOBS"

echo "== Tests =="
"$BUILD/mac/moo_dsp_tests" > "$BUILD/dsp-tests.txt" || { grep FAIL "$BUILD/dsp-tests.txt" || tail -5 "$BUILD/dsp-tests.txt"; false; }
tail -1 "$BUILD/dsp-tests.txt"
# eigener Ordner fuer Presets: die Tests duerfen den echten nie anfassen
MOOSAIC_PRESETS="$BUILD/test-presets/MOOSAIC" "$BUILD/mac/moo_plugin_tests" > "$BUILD/plugin-tests.txt" 2>&1 || { grep FAIL "$BUILD/plugin-tests.txt" || tail -5 "$BUILD/plugin-tests.txt"; false; }
tail -1 "$BUILD/plugin-tests.txt"

echo "== Signieren (ad hoc) und verpacken =="
VST3="$BUILD/mac/MOOSAIC_artefacts/Release/VST3/$NAME.vst3"
AU="$BUILD/mac/MOOSAIC_artefacts/Release/AU/$NAME.component"
for P in "$VST3" "$AU"; do
  xattr -cr "$P"; codesign --force --deep --sign - "$P"; codesign --verify --deep --strict "$P"
  lipo "$P/Contents/MacOS/$NAME" -verify_arch arm64 x86_64   # Apple Silicon und Intel
done

echo "== Apples AU-Pruefung (auval) =="
# macOS prueft nur, was in einem Plug-in-Ordner liegt. Die Kopie liegt dort nur fuer die Dauer der Pruefung.
# Ohne bestandene Pruefung entsteht kein Installer.
PROBE="$HOME/Library/Audio/Plug-Ins/Components/$NAME.component"
trap 'rm -rf "$PROBE"' EXIT
trap 'exit 1' INT TERM HUP
mkdir -p "$(dirname "$PROBE")"; rm -rf "$PROBE"; ditto "$AU" "$PROBE"
BESTANDEN=0
for V in 1 2 3 4; do   # kurz nach dem Kopieren kennt macOS die AU manchmal noch nicht
  killall -9 AudioComponentRegistrar 2>/dev/null || true; sleep 4
  if auval -v aufx Moos Copy > "$BUILD/auval.txt" 2>&1; then BESTANDEN=1; break; fi
  grep -qi "didn't find the component" "$BUILD/auval.txt" || break
done
if [ $BESTANDEN = 0 ] || ! grep -q "AU VALIDATION SUCCEEDED" "$BUILD/auval.txt"; then
  grep -n -i -B3 "error\|fail" "$BUILD/auval.txt" | head -60 || true; tail -40 "$BUILD/auval.txt"
  echo "auval NICHT bestanden, es entsteht kein Installer."; exit 1
fi
if grep -q "Component Version:" "$BUILD/auval.txt" && ! grep "Component Version:" "$BUILD/auval.txt" | grep -qF "$VERSION"; then
  grep "Component Version:" "$BUILD/auval.txt"; echo "auval hat eine andere Version geprueft als $VERSION."; exit 1
fi
echo "auval bestanden"
rm -rf "$PROBE"; killall -9 AudioComponentRegistrar 2>/dev/null || true
rm -rf "$DIST"; mkdir -p "$DIST"
STAGE=$(mktemp -d)
mkdir -p "$STAGE/pkg/Library/Audio/Plug-Ins/VST3" "$STAGE/pkg/Library/Audio/Plug-Ins/Components" "$STAGE/zip"
ditto "$VST3" "$STAGE/pkg/Library/Audio/Plug-Ins/VST3/$NAME.vst3"
ditto "$AU" "$STAGE/pkg/Library/Audio/Plug-Ins/Components/$NAME.component"
# Ohne diese Datei wuerde der Installer eine vorhandene Kopie an anderer Stelle ueberschreiben
pkgbuild --analyze --root "$STAGE/pkg" "$STAGE/components.plist" >/dev/null
for I in 0 1; do plutil -replace $I.BundleIsRelocatable -bool NO "$STAGE/components.plist"; done
# Nach dem Installieren die Kopie desselben Plugins aus dem Benutzerordner nehmen, sonst taucht es doppelt auf
mkdir -p "$STAGE/scripts"
cat > "$STAGE/scripts/postinstall" <<S
#!/bin/sh
U="\$(stat -f %Su /dev/console 2>/dev/null)"
H="\$(dscl . -read "/Users/\$U" NFSHomeDirectory 2>/dev/null | sed 's/^NFSHomeDirectory: //')"
[ -n "\$H" ] && [ -d "\$H/Library/Audio/Plug-Ins" ] && rm -rf "\$H/Library/Audio/Plug-Ins/VST3/$NAME.vst3" "\$H/Library/Audio/Plug-Ins/Components/$NAME.component"
exit 0
S
chmod 755 "$STAGE/scripts/postinstall"; sh -n "$STAGE/scripts/postinstall"
pkgbuild --root "$STAGE/pkg" --scripts "$STAGE/scripts" --component-plist "$STAGE/components.plist" --identifier com.copycow.moosaic.pkg --version "$VERSION" --install-location / "$DIST/$NAME $VERSION Installer.pkg"
ditto "$VST3" "$STAGE/zip/$NAME.vst3"; ditto "$AU" "$STAGE/zip/$NAME.component"; cp docs/MANUAL.txt "$STAGE/zip/"
ditto -c -k --norsrc "$STAGE/zip" "$DIST/$NAME $VERSION macOS.zip"
rm -rf "$STAGE"

if [ $INSTALL = 1 ]; then
  echo "== Installieren fuer diesen Benutzer =="
  P="$HOME/Library/Audio/Plug-Ins"; mkdir -p "$P/VST3" "$P/Components"
  rm -rf "$P/VST3/$NAME.vst3" "$P/Components/$NAME.component"
  ditto "$VST3" "$P/VST3/$NAME.vst3"; ditto "$AU" "$P/Components/$NAME.component"
  killall -9 AudioComponentRegistrar 2>/dev/null || true
  echo "== Apples AU-Pruefung =="
  if auval -v aufx Moos Copy > "$BUILD/auval.txt" 2>&1; then echo "auval bestanden"; else echo "ACHTUNG: auval meldet Fehler, siehe build/auval.txt"; fi
fi
echo; echo "FERTIG. Dateien zum Weitergeben: $DIST"
[ $INSTALL = 1 ] && echo "In Ableton: Einstellungen > Plug-Ins > neu scannen." || true
