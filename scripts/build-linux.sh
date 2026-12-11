#!/usr/bin/env bash
# Build + test + packages on Linux (Debian/Ubuntu). Installs build dependencies with apt first.
#   ./scripts/build-linux.sh   -> build/installer/libella_<ver>_amd64.deb and Libella-<ver>-Linux-x86_64.tar.gz
set -euo pipefail
cd "$(dirname "$0")/.."
if command -v apt-get >/dev/null; then
  sudo apt-get install -y cmake ninja-build g++ pkg-config libasound2-dev libjack-jackd2-dev libfreetype-dev \
    libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
    libxrender-dev libglu1-mesa-dev mesa-common-dev
fi
VERSION=$(sed -n 's/^project(LIBELLA VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLIBELLA_COPY_AFTER_BUILD=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
packaging/linux/build_packages.sh "$VERSION" build
echo "Install with:  sudo apt install ./build/installer/libella_${VERSION}_amd64.deb"
