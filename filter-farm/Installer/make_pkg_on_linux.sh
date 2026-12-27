#!/bin/bash
# Packs a finished .vst3 into a Mac installer on Linux. Usage: make_pkg_on_linux.sh <folder with the .vst3> <version> <out.pkg>
# Needs mkbom (github.com/hogliux/bomutils), xar (github.com/mackyle/xar) and cpio in the PATH.
set -euo pipefail
SRC="$1"; VERSION="$2"; OUT="$(realpath -m "$3")"; N="CC FILTER-FARM"; ID=com.copycow.filterfarm.vst3.pkg
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT; DEST=Library/Audio/Plug-Ins/VST3
mkdir -p "$T/root/$DEST" "$T/scripts" "$T/flat/vst3.pkg"
cp -r "$SRC/$N.vst3" "$T/root/$DEST/"
find "$T/root" -type d -exec chmod 755 {} +; find "$T/root" -type f -exec chmod 644 {} +; chmod 755 "$T/root/$DEST/$N.vst3/Contents/MacOS/$N"
# Remove the previous version first, also under its old name (two copies would show up twice): leftovers would break the signature, and a copied one may be quarantined.
cat > "$T/scripts/preinstall" <<'S'
#!/bin/sh
rm -rf "$3/Library/Audio/Plug-Ins/VST3/CC FILTER-FARM.vst3" "$3/Library/Audio/Plug-Ins/VST3/COPYCOW FILTER-FARM.vst3" "$3/Library/Audio/Plug-Ins/Components/COPYCOW FILTER-FARM.component" 2>/dev/null
exit 0
S
sed -i 's#"$3/Library#"${3%/}/Library#g' "$T/scripts/preinstall"; chmod 755 "$T/scripts/preinstall"
P="$T/flat/vst3.pkg"
(cd "$T/root" && find . | LC_ALL=C sort | cpio -o --quiet --format odc -R 0:0 | gzip -9c > "$P/Payload")
(cd "$T/scripts" && find . | cpio -o --quiet --format odc -R 0:0 | gzip -9c > "$P/Scripts")
mkbom -u 0 -g 0 "$T/root" "$P/Bom"
FILES=$(find "$T/root" | wc -l); KB=$(du -sk "$T/root" | cut -f1)
cat > "$P/PackageInfo" <<X
<?xml version="1.0" encoding="utf-8"?>
<pkg-info overwrite-permissions="false" relocatable="false" identifier="$ID" postinstall-action="none" version="$VERSION" format-version="2" install-location="/" auth="root">
    <payload numberOfFiles="$FILES" installKBytes="$KB"/>
    <scripts><preinstall file="./preinstall"/></scripts>
</pkg-info>
X
cat > "$T/flat/Distribution" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
    <title>$N $VERSION</title>
    <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_localSystem="true"/>
    <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
    <choices-outline><line choice="default"><line choice="$ID"/></line></choices-outline>
    <choice id="default"/>
    <choice id="$ID" visible="false"><pkg-ref id="$ID"/></choice>
    <pkg-ref id="$ID" version="$VERSION" installKBytes="$KB" onConclusion="none">#vst3.pkg</pkg-ref>
</installer-gui-script>
X
(cd "$T/flat" && xar --compression none -cf "$OUT" Distribution vst3.pkg)
