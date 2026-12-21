#!/usr/bin/env bash
# Builds Libella-<version>-macOS-<arch>.pkg from a Release build.
#   packaging/macos/build_pkg.sh <version> [build-dir]
# Optional signing (set as environment variables / CI secrets):
#   MACOS_SIGN_APP        "Developer ID Application: Name (TEAMID)"
#   MACOS_SIGN_INSTALLER  "Developer ID Installer: Name (TEAMID)"
#   MACOS_NOTARY_APPLE_ID, MACOS_NOTARY_TEAM_ID, MACOS_NOTARY_PASSWORD (app-specific password)
# Without them the bundles are ad-hoc signed: the installer works, but macOS will ask the user
# to allow it (right-click > Open, or System Settings > Privacy & Security > Open Anyway).
set -euo pipefail

VERSION="${1:?version}"
BUILD="${2:-build}"
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
ART="$BUILD/Libella_artefacts/Release"
[ -d "$ART" ] || ART="$BUILD/Libella_artefacts"
ARCH="$(lipo -archs "$ART/Standalone/Libella.app/Contents/MacOS/Libella" 2>/dev/null | tr ' ' '+' || echo arm64)"
if [ "$ARCH" = "arm64+x86_64" ] || [ "$ARCH" = "x86_64+arm64" ]; then ARCH="universal"; fi
OUT="$BUILD/installer"
STAGE="$OUT/stage"
rm -rf "$OUT"; mkdir -p "$STAGE"/{au,vst3,app}

mkdir -p "$STAGE/au/Library/Audio/Plug-Ins/Components" "$STAGE/vst3/Library/Audio/Plug-Ins/VST3" "$STAGE/app/Applications"
cp -R "$ART/AU/Libella.component" "$STAGE/au/Library/Audio/Plug-Ins/Components/"
cp -R "$ART/VST3/Libella.vst3"     "$STAGE/vst3/Library/Audio/Plug-Ins/VST3/"
cp -R "$ART/Standalone/Libella.app" "$STAGE/app/Applications/"

# ---- code signing
SIGN_ID="${MACOS_SIGN_APP:--}"
SIGN_OPTS=(--force --deep --timestamp --options runtime --sign "$SIGN_ID")
[ "$SIGN_ID" = "-" ] && SIGN_OPTS=(--force --deep --sign -)
for b in "$STAGE/au/Library/Audio/Plug-Ins/Components/Libella.component" \
         "$STAGE/vst3/Library/Audio/Plug-Ins/VST3/Libella.vst3" \
         "$STAGE/app/Applications/Libella.app"; do
  codesign "${SIGN_OPTS[@]}" "$b"
done

# ---- component packages (bundles must NOT be relocatable, or macOS may "update" a copy elsewhere)
build_component () {   # name identifier
  local name="$1" id="$2" plist="$OUT/$1.plist"
  pkgbuild --analyze --root "$STAGE/$name" "$plist" >/dev/null
  /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$plist" || true
  # (empty-array expansion written so it also works with macOS's built-in bash 3.2 under "set -u")
  local scripts=()
  if [ "$name" = "au" ]; then scripts=(--scripts "$HERE/scripts"); fi
  pkgbuild --root "$STAGE/$name" --component-plist "$plist" --identifier "$id" --version "$VERSION" \
           --install-location / ${scripts[@]+"${scripts[@]}"} "$OUT/$name.pkg"
}
build_component au   com.fiftyone3.libella.au
build_component vst3 com.fiftyone3.libella.vst3
build_component app  com.fiftyone3.libella.app

# ---- product archive with a choice per format
sed "s/@VERSION@/$VERSION/g" "$HERE/distribution.xml" > "$OUT/distribution.xml"
PKG="$OUT/Libella-$VERSION-macOS-$ARCH.pkg"
productbuild --distribution "$OUT/distribution.xml" --resources "$HERE/resources" --package-path "$OUT" "$OUT/unsigned.pkg"
if [ -n "${MACOS_SIGN_INSTALLER:-}" ]; then
  productsign --sign "$MACOS_SIGN_INSTALLER" "$OUT/unsigned.pkg" "$PKG"
else
  mv "$OUT/unsigned.pkg" "$PKG"
fi

# ---- notarisation (only with full credentials)
if [ -n "${MACOS_NOTARY_APPLE_ID:-}" ] && [ -n "${MACOS_SIGN_INSTALLER:-}" ]; then
  xcrun notarytool submit "$PKG" --apple-id "$MACOS_NOTARY_APPLE_ID" --team-id "$MACOS_NOTARY_TEAM_ID" \
        --password "$MACOS_NOTARY_PASSWORD" --wait
  xcrun stapler staple "$PKG"
fi

echo "Created $PKG"
