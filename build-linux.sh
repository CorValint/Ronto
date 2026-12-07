#!/usr/bin/env bash
# Builds the .deb and .rpm packages into ./dist (Debian/Ubuntu based host).
set -e
cd "$(dirname "$0")"
if ! command -v cmake >/dev/null || ! command -v rpmbuild >/dev/null; then
  sudo apt-get install -y cmake g++ qt6-base-dev dpkg-dev rpm
fi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
(cd build && cpack -B ../dist)
echo; echo "Done:"; ls -1 dist
