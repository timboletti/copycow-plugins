#!/bin/bash
# Reproduzierbarer Release-Build fuer macOS (Universal: Apple Silicon + Intel).
# Optionen: --no-install  nur bauen, pruefen und verpacken
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"; NAME="CC ELECTRIC-COWBELL"; BUILD="$ROOT/build"; DIST="$ROOT/dist"; INSTALL=1
[ "${1:-}" = "--no-install" ] && INSTALL=0
VERSION=$(sed -n 's/^project(ZAPSTOCK VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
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
[ -d "$BUILD/mac/ZAPSTOCK_artefacts/Release" ] || rm -rf "$BUILD/mac"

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
"$CMAKE" -S . -B "$BUILD/mac" -DCMAKE_BUILD_TYPE=Release -DZAP_TESTS=ON
echo "== Bauen, das dauert einige Minuten =="
"$CMAKE" --build "$BUILD/mac" --config Release --target ZAPSTOCK_VST3 ZAPSTOCK_AU zap_dsp_tests zap_plugin_tests --parallel "$JOBS"

echo "== Tests =="
"$BUILD/mac/zap_dsp_tests" > "$BUILD/dsp-tests.txt" || { grep FAIL "$BUILD/dsp-tests.txt"; false; }
tail -1 "$BUILD/dsp-tests.txt"
# eigener Ordner fuer Presets: die Tests duerfen den echten nie anfassen
ZAPSTOCK_PRESETS="$BUILD/test-presets" "$BUILD/mac/zap_plugin_tests" > "$BUILD/plugin-tests.txt" 2>&1 || { grep FAIL "$BUILD/plugin-tests.txt" || tail -5 "$BUILD/plugin-tests.txt"; false; }
tail -1 "$BUILD/plugin-tests.txt"

echo "== Signieren (ad hoc) und verpacken =="
VST3="$BUILD/mac/ZAPSTOCK_artefacts/Release/VST3/$NAME.vst3"
AU="$BUILD/mac/ZAPSTOCK_artefacts/Release/AU/$NAME.component"
for P in "$VST3" "$AU"; do
  xattr -cr "$P"; codesign --force --deep --sign - "$P"; codesign --verify --deep --strict "$P"
  lipo "$P/Contents/MacOS/$NAME" -verify_arch arm64 x86_64
done

echo "== Apples AU-Pruefung, ohne sie gibt es keinen Installer =="
# auval findet nur angemeldete AUs. Die Kopie im Benutzerordner ist nur fuer diese Pruefung da und kommt immer wieder weg
PROBE="$HOME/Library/Audio/Plug-Ins/Components/$NAME.component"
probe_weg() { rm -rf "$PROBE"; killall -9 AudioComponentRegistrar 2>/dev/null || true; }
trap probe_weg EXIT
mkdir -p "$(dirname "$PROBE")"; rm -rf "$PROBE"; ditto "$AU" "$PROBE"
killall -9 AudioComponentRegistrar 2>/dev/null || true
for I in 1 2 3 4 5 6 7 8 9 10; do sleep 2; auval -a 2>/dev/null | grep "aumu Zapk Copy" >/dev/null && break; done
pruefe() { # Name, Aufruf davor
  local F="$BUILD/auval-$1.txt"; shift
  "$@" auval -v aumu Zapk Copy > "$F" 2>&1 || { cat "$F"; echo "auval NICHT bestanden ($F)"; return 1; }
  local HEX; HEX=$(echo "$VERSION" | awk -F. '{ printf "0x%x", $1 * 65536 + $2 * 256 + $3 }')
  grep -iqE "Component Version: *($VERSION|$HEX)|$HEX" "$F" || { cat "$F"; echo "auval hat eine andere Version geprueft als $VERSION"; return 1; }
}
pruefe "$(uname -m)" env; echo "auval bestanden ($(uname -m))"
if [ "$(uname -m)" = arm64 ] && arch -x86_64 /usr/bin/true 2>/dev/null; then pruefe x86_64 arch -x86_64; echo "auval bestanden (x86_64, ueber Rosetta)"; else echo "auval fuer Intel nicht geprueft, Rosetta fehlt"; fi
probe_weg; trap - EXIT
rm -rf "$DIST"; mkdir -p "$DIST"
STAGE=$(mktemp -d)
mkdir -p "$STAGE/pkg/Library/Audio/Plug-Ins/VST3" "$STAGE/pkg/Library/Audio/Plug-Ins/Components" "$STAGE/zip"
ditto "$VST3" "$STAGE/pkg/Library/Audio/Plug-Ins/VST3/$NAME.vst3"
ditto "$AU" "$STAGE/pkg/Library/Audio/Plug-Ins/Components/$NAME.component"
# Ohne diese Datei wuerde der Installer eine vorhandene Kopie an anderer Stelle ueberschreiben
pkgbuild --analyze --root "$STAGE/pkg" "$STAGE/components.plist" >/dev/null
for I in 0 1; do plutil -replace $I.BundleIsRelocatable -bool NO "$STAGE/components.plist"; done
mkdir -p "$STAGE/scripts"
cat > "$STAGE/scripts/preinstall" <<'S'
#!/bin/sh
P="${3%/}/Library/Audio/Plug-Ins"
rm -rf "$P/VST3/CC ELECTRIC-COWBELL.vst3" "$P/Components/CC ELECTRIC-COWBELL.component"
exit 0
S
# Kopie im Benutzerordner weg, sonst taucht das Plugin doppelt auf (Regel in der README)
cat > "$STAGE/scripts/postinstall" <<'S'
#!/bin/sh
U="$(stat -f %Su /dev/console 2>/dev/null)"
H="$(dscl . -read "/Users/$U" NFSHomeDirectory 2>/dev/null | sed 's/^NFSHomeDirectory: //')"
[ -n "$H" ] && [ -d "$H/Library/Audio/Plug-Ins" ] && rm -rf "$H/Library/Audio/Plug-Ins/VST3/CC ELECTRIC-COWBELL.vst3" "$H/Library/Audio/Plug-Ins/Components/CC ELECTRIC-COWBELL.component"
killall -9 AudioComponentRegistrar 2>/dev/null
exit 0
S
chmod 755 "$STAGE/scripts/preinstall" "$STAGE/scripts/postinstall"
pkgbuild --root "$STAGE/pkg" --scripts "$STAGE/scripts" --component-plist "$STAGE/components.plist" --identifier com.copycow.zapstock.pkg --version "$VERSION" --install-location / "$DIST/CC ELECTRIC-COWBELL $VERSION Installer.pkg"
ditto "$VST3" "$STAGE/zip/$NAME.vst3"; ditto "$AU" "$STAGE/zip/$NAME.component"; cp docs/INSTALLATION.txt docs/ANLEITUNG.txt "$STAGE/zip/"
ditto -c -k --norsrc "$STAGE/zip" "$DIST/$NAME $VERSION macOS.zip"
rm -rf "$STAGE"

if [ $INSTALL = 1 ]; then
  echo "== Installieren fuer diesen Benutzer =="
  P="$HOME/Library/Audio/Plug-Ins"; mkdir -p "$P/VST3" "$P/Components"
  rm -rf "$P/VST3/$NAME.vst3" "$P/Components/$NAME.component"
  ditto "$VST3" "$P/VST3/$NAME.vst3"; ditto "$AU" "$P/Components/$NAME.component"
  killall -9 AudioComponentRegistrar 2>/dev/null || true
fi
echo; echo "FERTIG. Dateien zum Weitergeben: $DIST"
[ $INSTALL = 1 ] && echo "In Ableton: Einstellungen > Plug-Ins > neu scannen." || true
