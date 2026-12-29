#!/bin/bash
# Macht aus einem fertigen Plugin einen Mac-Installer im Copycow-Look, auch ohne Mac (Linux).
# Aufruf: pkg_ohne_mac.sh <NAME> <KENNUNG> <VERSION> <Ordner mit CC NAME.vst3 und evtl. .component> <Ausgabe.pkg>
# Beispiel: pkg_ohne_mac.sh FILTER-FARM filterfarm.pkg 1.8.0 dist "CC FILTER-FARM 1.8.0 Installer.pkg"
# KENNUNG wie in der Liste in "Suite-Installer packen.command". Braucht mkbom (hogliux/bomutils), xar (mackyle/xar), cpio.
set -euo pipefail
NAME="$1"; ID="com.copycow.$2"; V="$3"; SRC="$(realpath "$4")"; OUT="$(realpath -m "$5")"; N="CC $NAME"; HIER="$(cd "$(dirname "$0")" && pwd)"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT; P="$T/flat/$NAME.pkg"; mkdir -p "$P" "$T/scripts" "$T/flat/Resources"
for k in VST3:vst3 Components:component; do
  Q="$SRC/$N.${k##*:}"; [ -d "$Q" ] || continue
  grep -q "<string>$V</string>" "$Q/Contents/Info.plist" || { echo "$Q ist nicht Version $V"; exit 1; }
  mkdir -p "$T/root/Library/Audio/Plug-Ins/${k%%:*}"; cp -r "$Q" "$T/root/Library/Audio/Plug-Ins/${k%%:*}/"
done
[ -d "$T/root/Library/Audio/Plug-Ins/VST3/$N.vst3" ] || { echo "$N.vst3 fehlt in $SRC"; exit 1; }
find "$T/root" -type d -exec chmod 755 {} +; find "$T/root" -type f -exec chmod 644 {} +; find "$T/root" -path '*/MacOS/*' -type f -exec chmod 755 {} +
# Vorher die alte Fassung weg, auch unter dem frueheren Namen. Danach Kopien im Benutzerordner weg, sonst taucht das Plugin doppelt auf.
cat > "$T/scripts/preinstall" <<S
#!/bin/sh
P="\${3%/}/Library/Audio/Plug-Ins"
for N in "CC $NAME" "COPYCOW $NAME"; do rm -rf "\$P/VST3/\$N.vst3" "\$P/Components/\$N.component"; done
exit 0
S
cat > "$T/scripts/postinstall" <<S
#!/bin/sh
U="\$(stat -f %Su /dev/console 2>/dev/null)"
H="\$(dscl . -read "/Users/\$U" NFSHomeDirectory 2>/dev/null | sed 's/^NFSHomeDirectory: //')"
[ -n "\$H" ] && [ -d "\$H/Library/Audio/Plug-Ins" ] && rm -rf "\$H/Library/Audio/Plug-Ins/VST3/CC $NAME.vst3" "\$H/Library/Audio/Plug-Ins/Components/CC $NAME.component"
exit 0
S
chmod 755 "$T"/scripts/*; sh -n "$T/scripts/preinstall"; sh -n "$T/scripts/postinstall"
(cd "$T/root" && find . | LC_ALL=C sort | cpio -o --quiet --format odc -R 0:0 | gzip -9c > "$P/Payload")
(cd "$T/scripts" && find . | cpio -o --quiet --format odc -R 0:0 | gzip -9c > "$P/Scripts")
mkbom -u 0 -g 0 "$T/root" "$P/Bom"
FILES=$(find "$T/root" | wc -l); KB=$(du -sk "$T/root" | cut -f1)
cat > "$P/PackageInfo" <<X
<?xml version="1.0" encoding="utf-8"?>
<pkg-info overwrite-permissions="false" relocatable="false" identifier="$ID" postinstall-action="none" version="$V" format-version="2" install-location="/" auth="root">
    <payload numberOfFiles="$FILES" installKBytes="$KB"/>
    <scripts><preinstall file="./preinstall"/><postinstall file="./postinstall"/></scripts>
</pkg-info>
X
# SCHLICHT=1: ohne Bild und Texte, sieht aus wie die Installer, die build_mac.sh auf dem Mac macht
if [ "${SCHLICHT:-0}" = 1 ]; then (cd "$P" && xar --compression none -cf "$T/fertig.pkg" *); cp "$T/fertig.pkg" "$OUT"; echo "$OUT"; exit 0; fi
B=""
if tar xzf "$HIER/look.tgz" -C "$T" && L="$(dirname "$(find "$T" -name "$NAME-hell.jpg" | head -1)")" && [ -f "$L/$NAME-start.html" ]; then
  cp "$L/$NAME-hell.jpg" "$L/$NAME-dunkel.jpg" "$L/$NAME-start.html" "$L/$NAME-ende.html" "$T/flat/Resources/"
  B="  <background file=\"$NAME-hell.jpg\" mime-type=\"image/jpeg\" alignment=\"bottomleft\" scaling=\"proportional\"/>
  <background-darkAqua file=\"$NAME-dunkel.jpg\" mime-type=\"image/jpeg\" alignment=\"bottomleft\" scaling=\"proportional\"/>
  <welcome file=\"$NAME-start.html\" mime-type=\"text/html\"/>
  <conclusion file=\"$NAME-ende.html\" mime-type=\"text/html\"/>"
else echo "Hinweis: fuer $NAME gibt es noch keinen Look in look.tgz, der Installer wird schlicht."; rmdir "$T/flat/Resources" 2>/dev/null || true; fi
cat > "$T/flat/Distribution" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>$N $V</title>
$B
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
  <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
  <choices-outline><line choice="$NAME"/></choices-outline>
  <choice id="$NAME" title="$NAME $V"><pkg-ref id="$ID"/></choice>
  <pkg-ref id="$ID" version="$V" installKBytes="$KB" onConclusion="none">#$NAME.pkg</pkg-ref>
</installer-gui-script>
X
python3 -c "import sys,xml.dom.minidom as m; [m.parse(f) for f in sys.argv[1:]]" "$T/flat/Distribution" "$P/PackageInfo"
(cd "$T/flat" && xar --compression none -cf "$T/fertig.pkg" *)  # xar stuerzt auf manchen Netzlaufwerken ab, darum erst hier bauen
cp "$T/fertig.pkg" "$OUT"
echo "$OUT"
