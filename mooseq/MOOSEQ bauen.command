#!/bin/bash
# Doppelklick: baut CC MOOSEQ auf diesem Mac und oeffnet den Installer.
"$(dirname "$0")/scripts/build_mac.sh"
read -r -p "Enter zum Schliessen."
