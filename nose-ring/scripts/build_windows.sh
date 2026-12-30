#!/bin/bash
# Windows-Fassung bauen, auf Windows (GitHub) oder Linux: scripts/build_windows.sh <Ordner>. Dort entsteht "CC NOSE-RING.vst3".
# Derselbe Compiler wie auf dem Mac (ziglang), kein Visual Studio noetig.
set -euo pipefail
ZIEL="$(cd "$1" && pwd)"; cd "$(dirname "$0")/.."
. scripts/quellen.sh
PY=$(command -v python3 || command -v python); B="$ZIEL/CC NOSE-RING.vst3/Contents"; mkdir -p "$B/x86_64-win" "$B/Resources"
"$PY" -m ziglang c++ $WINFLAGS -shared -s $QUELLEN -lgdi32 -luser32 -lshell32 -o "$B/x86_64-win/CC NOSE-RING.vst3"
rm -f "$B/x86_64-win/"*.pdb "$B/x86_64-win/"*.lib
sed "s/@VERSION@/$VERSION/" packaging/CREDITS.txt > "$B/Resources/CREDITS.txt"
ls -la "$B/x86_64-win"
