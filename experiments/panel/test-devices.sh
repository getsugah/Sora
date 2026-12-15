#!/bin/bash
set -euo pipefail
root=$(mktemp -d)
echo "Diagnostics $root"
cp "${1:?Indiquer le répertoire de compilation}/devices-test" "$root/"
env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
    SORA_VIRTUAL_TEST=1 QT_QPA_PLATFORM=wayland timeout -k 3 39 dbus-run-session -- \
    kwin_wayland --virtual --output-count 2 --width 1280 --height 720 --exit-with-session "$root/devices-test" 2>"$root/log"
grep -F 'Retour à 100 %' "$root/log"
