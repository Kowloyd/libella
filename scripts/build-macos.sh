#!/usr/bin/env bash
# Build + test + installer on a Mac (Apple Silicon). Needs Xcode and CMake (brew install cmake).
#   ./scripts/build-macos.sh            -> build/installer/Libella-<ver>-macOS-arm64.pkg
#   ./scripts/build-macos.sh universal  -> also runs on Intel Macs
set -euo pipefail
cd "$(dirname "$0")/.."
UNIVERSAL=OFF; [ "${1:-}" = "universal" ] && UNIVERSAL=ON
VERSION=$(sed -n 's/^project(LIBELLA VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
cmake -S . -B build -G Xcode -DLIBELLA_UNIVERSAL=$UNIVERSAL
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
packaging/macos/build_pkg.sh "$VERSION" build
open build/installer
