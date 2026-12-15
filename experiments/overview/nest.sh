#!/bin/bash
set -eu
cd "$HOME"
echo "$WAYLAND_DISPLAY" >parent
if [[ -f dynamic.sh ]]; then
    exec kwin_wayland --wayland-display "$WAYLAND_DISPLAY" --socket child --xwayland --width 1280 --height 720 --exit-with-session "/bin/bash $HOME/dynamic.sh"
fi
exec kwin_wayland --wayland-display "$WAYLAND_DISPLAY" --socket child --width 1280 --height 720 --exit-with-session "/bin/bash $HOME/check.sh --client"
