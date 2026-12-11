#!/usr/bin/env bash
# Installs Libella for the current user (no root needed).
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p ~/.vst3 ~/.lv2 ~/.local/bin ~/.local/share/applications ~/.local/share/icons/hicolor/256x256/apps
rm -rf ~/.vst3/Libella.vst3 ~/.lv2/Libella.lv2
cp -R Libella.vst3 ~/.vst3/
[ -d Libella.lv2 ] && cp -R Libella.lv2 ~/.lv2/
install -m 755 libella ~/.local/bin/libella
install -m 644 libella.png ~/.local/share/icons/hicolor/256x256/apps/libella.png
install -m 644 libella.desktop ~/.local/share/applications/libella.desktop
command -v update-desktop-database >/dev/null && update-desktop-database ~/.local/share/applications || true
echo "Libella installed:"
echo "  VST3        ~/.vst3/Libella.vst3"
[ -d Libella.lv2 ] && echo "  LV2         ~/.lv2/Libella.lv2"
echo "  Standalone  ~/.local/bin/libella  (also in the applications menu)"
