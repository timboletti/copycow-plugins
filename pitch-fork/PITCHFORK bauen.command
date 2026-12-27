#!/bin/bash
# Doppelklick genuegt: baut VST3 + AU, prueft sie, installiert sie und legt Dateien zum Weitergeben in "dist".
# Das komplette Protokoll steht danach in build/protokoll.txt
cd "$(dirname "$0")" || exit 1
mkdir -p build
set -o pipefail
./scripts/build_mac.sh "$@" 2>&1 | tee build/protokoll.txt
CODE=$?
echo "Ende mit Code $CODE" | tee -a build/protokoll.txt
exit $CODE
