#!/usr/bin/env bash
# Builds Libella-<version>-Linux-x86_64.tar.gz (user install, no root) and libella_<version>_amd64.deb
#   packaging/linux/build_packages.sh <version> [build-dir]
set -euo pipefail
VERSION="${1:?version}"
BUILD="${2:-build}"
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
ART="$BUILD/Libella_artefacts/Release"
[ -d "$ART" ] || ART="$BUILD/Libella_artefacts"
OUT="$BUILD/installer"
ARCH_DEB="amd64"; ARCH_TAR="$(uname -m)"
rm -rf "$OUT"; mkdir -p "$OUT"

# ---------------------------------------------------------------- tar.gz (installs into $HOME)
T="$OUT/Libella-$VERSION-Linux-$ARCH_TAR"
mkdir -p "$T"
cp -R "$ART/VST3/Libella.vst3" "$T/"
[ -d "$ART/LV2/Libella.lv2" ] && cp -R "$ART/LV2/Libella.lv2" "$T/"
cp "$ART/Standalone/Libella" "$T/libella"
cp "$HERE/libella.desktop" "$T/"
cp "$ROOT/assets/fiftyone3_logo.png" "$T/libella.png"
cp "$HERE/install.sh" "$HERE/uninstall.sh" "$T/"
chmod +x "$T/install.sh" "$T/uninstall.sh" "$T/libella"
tar -C "$OUT" -czf "$OUT/Libella-$VERSION-Linux-$ARCH_TAR.tar.gz" "$(basename "$T")"

# ---------------------------------------------------------------- .deb (system-wide)
D="$OUT/deb"
mkdir -p "$D/DEBIAN" "$D/usr/lib/vst3" "$D/usr/lib/lv2" "$D/usr/bin" "$D/usr/share/applications" "$D/usr/share/icons/hicolor/256x256/apps"
cp -R "$ART/VST3/Libella.vst3" "$D/usr/lib/vst3/"
[ -d "$ART/LV2/Libella.lv2" ] && cp -R "$ART/LV2/Libella.lv2" "$D/usr/lib/lv2/"
install -m 755 "$ART/Standalone/Libella" "$D/usr/bin/libella"
install -m 644 "$HERE/libella.desktop" "$D/usr/share/applications/libella.desktop"
if command -v convert >/dev/null 2>&1; then
  convert "$ROOT/assets/fiftyone3_logo.png" -resize 256x256 -background none -gravity center -extent 256x256 "$D/usr/share/icons/hicolor/256x256/apps/libella.png"
else
  cp "$ROOT/assets/fiftyone3_logo.png" "$D/usr/share/icons/hicolor/256x256/apps/libella.png"
fi
SIZE_KB=$(du -sk "$D/usr" | cut -f1)
cat > "$D/DEBIAN/control" <<CTRL
Package: libella
Version: $VERSION
Section: sound
Priority: optional
Architecture: $ARCH_DEB
Maintainer: fiftyONE3
Installed-Size: $SIZE_KB
Depends: libasound2 | libasound2t64, libfreetype6, libfontconfig1, libx11-6, libxext6, libxinerama1, libxrandr2, libxcursor1
Recommends: jackd2 | pipewire-jack
Description: Libella polyphonic synthesizer (VST3, LV2, standalone)
 Five-voice analog-style polysynth with master effects
 (saturation, tape echo, digital delay, three reverbs).
CTRL
find "$D" -type d -exec chmod 755 {} +
dpkg-deb --root-owner-group --build "$D" "$OUT/libella_${VERSION}_${ARCH_DEB}.deb"
rm -rf "$D" "$T"
ls -la "$OUT"
