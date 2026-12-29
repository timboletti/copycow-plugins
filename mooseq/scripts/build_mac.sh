#!/bin/bash
# Reproduzierbarer Release-Build fuer macOS (Universal: Apple Silicon + Intel).
# Optionen: --no-install  nur bauen, pruefen und verpacken. Ohne: danach geht der Installer auf.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"; NAME="CC MOOSEQ"; BUILD="$ROOT/build"; DIST="$ROOT/dist"; INSTALL=1
[ "${1:-}" = "--no-install" ] && INSTALL=0
VERSION=$(sed -n 's/^project(COPYCOW_MOOSEQ VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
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
printf '#include <algorithm>\n#include <cmath>\n#include <cstdlib>\n#include <string>\nint main() { return 0; }\n' > "$BUILD/probe.cpp"
probe() { /usr/bin/c++ -std=c++17 "$@" -fsyntax-only "$BUILD/probe.cpp" > "$BUILD/probe.txt" 2>&1; }
if ! probe; then
  FIXED=""
  for SDK in "$(xcrun --sdk macosx --show-sdk-path 2>/dev/null || true)" /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk; do
    HEADERS="$SDK/usr/include/c++/v1"
    if [ -f "$HEADERS/algorithm" ] && probe -isysroot "$SDK" -nostdinc++ -isystem "$HEADERS"; then
      echo "Die Entwicklerwerkzeuge sind unvollstaendig, das Skript umgeht das."
      export SDKROOT="$SDK"
      export CXXFLAGS="-nostdinc++ -isystem $HEADERS ${CXXFLAGS:-}" OBJCXXFLAGS="-nostdinc++ -isystem $HEADERS ${OBJCXXFLAGS:-}"
      FIXED=1; break
    fi
  done
  if [ -z "$FIXED" ]; then
    cat "$BUILD/probe.txt"
    echo "Die Entwicklerwerkzeuge sind beschaedigt und muessen neu installiert werden. Ins Terminal kopieren:"
    echo "    sudo rm -rf /Library/Developer/CommandLineTools"
    echo "    xcode-select --install"
    exit 1
  fi
fi
# Reste eines abgebrochenen ersten Laufs entfernen
[ -d "$BUILD/mac/Mooseq_artefacts/Release" ] || rm -rf "$BUILD/mac"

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

echo "== Konfigurieren (laedt beim ersten Mal JUCE) =="
"$CMAKE" -S . -B "$BUILD/mac" -DCMAKE_BUILD_TYPE=Release
echo "== Bauen, das dauert einige Minuten =="
"$CMAKE" --build "$BUILD/mac" --config Release --parallel "$(sysctl -n hw.ncpu)"

echo "== Tests =="
(cd "$BUILD/mac" && "$(dirname "$CMAKE")/ctest" -C Release --output-on-failure)

echo "== Signieren (ad hoc) =="
# VST3 und AU-Instrument, dazu dieselbe Kuhherde als MIDI-Effekt fuer Logic (nur AU)
MIDI="CC MOOSEQ MIDI"
VST3="$BUILD/mac/Mooseq_artefacts/Release/VST3/$NAME.vst3"
AU="$BUILD/mac/Mooseq_artefacts/Release/AU/$NAME.component"
AUMIDI="$BUILD/mac/MooseqMidi_artefacts/Release/AU/$MIDI.component"
for P in "$VST3" "$AU" "$AUMIDI"; do
  xattr -cr "$P"; codesign --force --deep --sign - "$P"; codesign --verify --deep --strict "$P"
  E="$(basename "$P")"; lipo "$P/Contents/MacOS/${E%.*}" -verify_arch arm64 x86_64   # Apple Silicon und Intel
done

echo "== Apples AU-Pruefung (auval) =="
# macOS prueft nur, was in einem Plug-in-Ordner liegt. Die Kopie liegt dort nur fuer die Dauer der Pruefung.
# Ohne bestandene Pruefung entsteht kein Installer.
K="$HOME/Library/Audio/Plug-Ins/Components"; mkdir -p "$K"
trap 'rm -rf "$K/$NAME.component" "$K/$MIDI.component"' EXIT
trap 'exit 1' INT TERM HUP
pruefe() {   # Datei, Typ, Code
  local PROBE F="$BUILD/auval-$2.txt" BESTANDEN=0 V; PROBE="$K/$(basename "$1")"
  rm -rf "$PROBE"; ditto "$1" "$PROBE"
  for V in 1 2 3 4; do   # kurz nach dem Kopieren kennt macOS die AU manchmal noch nicht
    killall -9 AudioComponentRegistrar 2>/dev/null || true; sleep 4
    if auval -v "$2" "$3" Cpcw > "$F" 2>&1; then BESTANDEN=1; break; fi
    grep -qi "didn't find the component" "$F" || break
  done
  if [ $BESTANDEN = 0 ] || ! grep -q "AU VALIDATION SUCCEEDED" "$F"; then
    grep -n -i -B3 "error\|fail" "$F" | head -60 || true; tail -40 "$F"
    echo "auval NICHT bestanden ($2 $3), es entsteht kein Installer."; exit 1
  fi
  if grep -q "Component Version:" "$F" && ! grep "Component Version:" "$F" | grep -qF "$VERSION"; then
    grep "Component Version:" "$F"; echo "auval hat eine andere Version geprueft als $VERSION."; exit 1
  fi
  rm -rf "$PROBE"; echo "auval bestanden: $2 $3"
}
pruefe "$AU" aumu Carp
pruefe "$AUMIDI" aumi Carm
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo "== Verpacken =="
rm -rf "$DIST"; mkdir -p "$DIST"
STAGE=$(mktemp -d)
P="$STAGE/pkg/Library/Audio/Plug-Ins"
mkdir -p "$P/VST3" "$P/Components" "$STAGE/zip" "$STAGE/scripts"
ditto "$VST3" "$P/VST3/$NAME.vst3"; ditto "$AU" "$P/Components/$NAME.component"; ditto "$AUMIDI" "$P/Components/$MIDI.component"
# Ohne diese Datei wuerde der Installer eine vorhandene Kopie an anderer Stelle ueberschreiben
pkgbuild --analyze --root "$STAGE/pkg" "$STAGE/components.plist" >/dev/null
for I in 0 1 2; do plutil -replace $I.BundleIsRelocatable -bool NO "$STAGE/components.plist"; done
# Bis 0.3.0 hiess das Plugin anders. Zwei Kopien mit derselben Kennung verwirren den Host.
printf '#!/bin/bash\nrm -rf "/Library/Audio/Plug-Ins/VST3/COPYCOW MOOSEQ.vst3"\nexit 0\n' > "$STAGE/scripts/preinstall"
# Liegt dasselbe Plugin noch im Benutzerordner, taucht es doppelt auf oder die alte Version wird geladen
cat > "$STAGE/scripts/postinstall" <<S
#!/bin/sh
U="\$(stat -f %Su /dev/console 2>/dev/null)"
H="\$(dscl . -read "/Users/\$U" NFSHomeDirectory 2>/dev/null | sed 's/^NFSHomeDirectory: //')"
[ -n "\$H" ] && [ -d "\$H/Library/Audio/Plug-Ins" ] && rm -rf "\$H/Library/Audio/Plug-Ins/VST3/$NAME.vst3" "\$H/Library/Audio/Plug-Ins/Components/$NAME.component" "\$H/Library/Audio/Plug-Ins/Components/$MIDI.component"
killall -9 AudioComponentRegistrar 2>/dev/null
exit 0
S
chmod +x "$STAGE/scripts/preinstall" "$STAGE/scripts/postinstall"
pkgbuild --root "$STAGE/pkg" --scripts "$STAGE/scripts" --component-plist "$STAGE/components.plist" --identifier com.copycow.mooseq.vst3 --version "$VERSION" --install-location / "$DIST/$NAME $VERSION Installer.pkg"
ditto "$VST3" "$STAGE/zip/$NAME.vst3"; ditto "$AU" "$STAGE/zip/$NAME.component"; ditto "$AUMIDI" "$STAGE/zip/$MIDI.component"; cp docs/ANLEITUNG.txt "$STAGE/zip/"
ditto -c -k --norsrc "$STAGE/zip" "$DIST/$NAME $VERSION macOS.zip"
rm -rf "$STAGE"

echo; echo "FERTIG. Dateien zum Weitergeben: $DIST"
if [ $INSTALL = 1 ]; then open "$DIST/$NAME $VERSION Installer.pkg"; echo "Der Installer geht auf. Danach in Ableton: Einstellungen > Plug-Ins > neu scannen."; fi
