#!/bin/bash
# Test isolé, sans entrée simulée ni modification de la session courante.
set -euo pipefail
if [[ ${1:-} != --client ]]; then
    root=$(mktemp -d)
    cp "$(dirname "$0")/check-windows.js" "$root/"
    echo "Résultats dans $root"
    env -i PATH=/usr/bin:/bin HOME="$root" XDG_RUNTIME_DIR="$root" LANG=C.UTF-8 \
        timeout -k 3 20 dbus-run-session -- kwin_wayland --virtual --xwayland \
        --exit-with-session "/bin/bash $(realpath "$0") --client" 2>"$root/kwin.log"
    test -f "$root/success"
    grep SORA_ "$root/kwin.log"
    grep -q "SORA_FOCUS_OK" "$root/kwin.log"
    exit 0
fi
cd "$HOME"
wayland-info > protocols
grep -E 'zwlr_layer_shell_v1|org_kde_plasma_virtual_desktop_management|xdg_activation_v1' protocols
xdpyinfo > x11
grep 'name of display' x11
weston-simple-shm &
client=$!
xmessage Sora &
xclient=$!
trap 'kill "$client" "$xclient" 2>/dev/null || true; wait "$client" "$xclient" || true' EXIT
sleep 1
qdbus6 org.kde.KWin /KWin org.kde.KWin.supportInformation > info
grep -E 'Compositing Type|OpenGL renderer string' info
id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/check-windows.js" sora-check)
qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
sleep 1
grep -q SORA_FOCUS_OK kwin.log
for state in before open closed; do
    if [[ $state != before ]]; then
        qdbus6 org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component.invokeShortcut Overview
        sleep 1
    fi
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.activeEffects > "$state"
    if grep -qx overview "$state"; then
        echo "$state overview actif"
        [[ $state == open ]]
    else
        echo "$state overview inactif"
        [[ $state != open ]]
    fi
    kill -0 "$client"
done
echo "Cycle Overview validé"
touch success
