#!/bin/bash
# Régénère les PNG de la maquette V3 (Qt Quick, compilateur C++, pkg-config, Inter).
set -eu
cd "$(dirname "$0")"
build=$(mktemp -d)
c++ -std=c++17 -fPIC render.cpp -o "$build/render" $(pkg-config --cflags --libs Qt6Quick)
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_SCALE_FACTOR=1 "$build/render"
rm -rf "$build"
