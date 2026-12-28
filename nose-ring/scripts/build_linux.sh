#!/bin/bash
# Test-Build auf Linux: Plugin bauen, Oberflaeche und Plugin-Datei pruefen, Bilder fuer docs/screenshots erzeugen (--bilder).
# Braucht: pip install ziglang==0.17.1, fuer --bilder zusaetzlich pillow
set -euo pipefail
cd "$(dirname "$0")/.."
. scripts/quellen.sh
Z="python3 -m ziglang c++"; B="build/linux/CC NOSE-RING.vst3/Contents/x86_64-linux"
mkdir -p "$B" build/test
$Z -target x86_64-linux-gnu.2.31 $FLAGS $QUELLEN -o "$B/CC NOSE-RING.so"
$Z $TESTFLAGS test/ui113.cpp src/editor.cpp src/engine.cpp src/presets.cpp $RINGS -o build/test/ui
$Z $TESTFLAGS test/plugin.cpp -ldl -o build/test/plugin
(cd build/test && ./ui)
./build/test/plugin "$B/CC NOSE-RING.so"
if [ "${1:-}" = --bilder ]; then
  $Z $TESTFLAGS test/bilder.cpp src/editor.cpp src/engine.cpp src/presets.cpp $RINGS -o build/test/bilder
  (cd build/test && ./bilder)
  python3 test/bilder.py build/test docs/screenshots
fi
