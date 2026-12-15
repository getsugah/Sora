#!/bin/bash
# Compile la galerie, la rend en sombre et en clair, échoue sur une erreur QML.
set -euo pipefail
ui=$(cd "$(dirname "$0")/.." && pwd)
out=${1:-$(mktemp -d)}
build=$(mktemp -d)
c++ -std=c++17 -fPIC "$ui/gallery/render.cpp" -o "$build/render" $(pkg-config --cflags --libs Qt6Quick Qt6Qml)
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_SCALE_FACTOR=2 \
    "$build/render" "$ui" "$out/galerie-sombre.png" "$out/galerie-claire.png"
rm -rf "$build"
echo "Galerie rendue dans $out"
