#!/bin/bash
set -eu
cd "$(dirname "$0")"
build=$(mktemp -d)
c++ -std=c++17 render.cpp -o "$build/render" $(pkg-config --cflags --libs Qt6Quick)
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_SCALE_FACTOR=1 "$build/render"
