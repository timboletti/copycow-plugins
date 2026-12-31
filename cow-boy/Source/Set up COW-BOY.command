#!/bin/bash
# Puts COW-BOY into Live's library and shows Live the knobs of all Cows. Files that are already there are backed up first.
cd "$(dirname "$0")" || exit 1
LIB="$HOME/Music/Ableton/User Library"
CFG=$(ls -td "$HOME/Library/Preferences/Ableton/Live "*/ 2>/dev/null | head -1)Library.cfg
if [ -f "$CFG" ]; then
  N=$(grep -aoE '<ProjectName Value="[^"]*"' "$CFG" | head -1 | cut -d'"' -f2); P=$(grep -aoE '<ProjectPath Value="[^"]*"' "$CFG" | head -1 | cut -d'"' -f2)
  [ -n "$N" ] && [ -d "$P/$N" ] && LIB="$P/$N"
fi
echo; echo "COW-BOY setup"; echo "Library: $LIB"; echo
if [ ! -d "$LIB" ]; then echo "Live's library was not found. Please start Live once and try again."; read -r -p "Press Enter to close this window."; exit 1; fi
D="$LIB/Defaults/Plug-In Configurations"; S="$LIB/Defaults/Plug-In Configurations Backup $(date +%Y-%m-%d_%H-%M-%S)"
for f in "Knob lists"/*/COPYCOW/*/Default.appc; do
  r="${f#Knob lists/}"
  if [ -f "$D/$r" ] && ! cmp -s "$f" "$D/$r"; then mkdir -p "$S/$(dirname "$r")"; cp -p "$D/$r" "$S/$r"; fi
  mkdir -p "$D/$(dirname "$r")" && cp "$f" "$D/$r" || { echo "Could not copy $r."; read -r; exit 1; }
done
M="$LIB/Presets/MIDI Effects/Max MIDI Effect"; mkdir -p "$M" && cp "CC COW-BOY.amxd" "$M/" || { echo "Could not copy COW-BOY."; read -r; exit 1; }
echo "Done. In the browser of Live: User Library > Presets > MIDI Effects > Max MIDI Effect > CC COW-BOY"
[ -d "$S" ] && echo "Your earlier knob lists are in: $S"
echo "Last step in Live: Settings > Tempo & MIDI > choose MaxForLive (see the manual)."
read -r -p "Press Enter to close this window."
