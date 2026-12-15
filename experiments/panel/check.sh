#!/bin/bash
set -euo pipefail
if [[ ${1:-} != --client ]]; then
    root=$(mktemp -d)
    echo "Diagnostics $root"
    cp "$(dirname "$0")"/{Panel.qml,geometry.js,supervise.sh,windows.js,check.sh} "$root/"
    cp "${1:?Indiquer le répertoire de compilation}"/{sora-probe,sora-client} "$root/"
    env -i PATH=/usr/bin:/bin HOME="$root" XDG_RUNTIME_DIR="$root" LANG=C.UTF-8 \
        timeout -k 3 50 dbus-run-session -- kwin_wayland --virtual --width 1280 --height 720 --xwayland \
        --exit-with-session "/bin/bash $root/check.sh --client" 2>"$root/kwin.log"
    grep 'qml:' "$root/panel.log"
    grep -E 'get_layer_surface.*sora-probe|set_exclusive_zone\(64\)|zwlr_layer_surface_v1.*ack_configure' "$root/panel.log"
    test -f "$root/success"
    exit
fi
cd "$HOME"
wait_for() {
    for i in {1..60}; do
        if grep -q "$1" panel.log; then return; fi
        sleep .1
    done
    return 1
}
start_panel() {
    QT_QPA_PLATFORM=wayland WAYLAND_DEBUG=client QSG_INFO=1 ./sora-probe "$HOME/Panel.qml" --test 2>panel.log &
    panel=$!
    wait_for 'zwlr_layer_surface_v1.*ack_configure'
    wait_for 'set_exclusive_zone(64)'
    wait_for "set_keyboard_interactivity(0)"
    wait_for "set_anchor(2)"
    wait_for "OpenGL VENDOR"
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/windows.js" sora-panel)
    qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
}
probe() {
    local label=$1 action=$2 id
    echo "const targetClass = '${targetClass:-Xmessage}'; const label = '$label', action = '$action';" > "$label.js"
    cat geometry.js >> "$label.js"
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/$label.js" "probe-$label")
    qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
    sleep .25
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript "probe-$label" | grep -qx true
    sleep .05
}
measure() {
    probe "$1" measure
    grep -F "SORA_RECT $1 0 0 1280 $2" kwin.log
}
stop_panel() {
    local count
    count=$(grep -c SORA_STOP kwin.log || true)
    qdbus6 org.sora.Probe /Panel org.sora.Probe.finish
    for i in {1..20}; do
        if (( $(grep -c SORA_STOP kwin.log || true) > count )); then break; fi
        sleep .05
    done
    (( $(grep -c SORA_STOP kwin.log || true) > count ))
    unload_bridge
    qdbus6 org.sora.Probe /Panel org.sora.Probe.shutdown
    wait "$panel"
    unset panel
}
unload_bridge() {
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript sora-panel | grep -qx true
}
window_ids() {
    grep 'qml: WINDOWS' panel.log | grep -oE '\{[a-f0-9-]{36}\}' | sort -u
}
trap 'kill ${supervisor:-} ${panel:-} ${wl:-} ${x11:-} 2>/dev/null || true; wait || true' EXIT
start_panel
weston-simple-shm &
wl=$!
wait_for 'WINDOWS.*simple-shm'
xmessage Sora &
x11=$!
wait_for ROUNDTRIP_OK
probe max maximize
reserved="656 false true false"
measure maximized "$reserved"
probe full enter
measure fullscreen "720 true true true"
probe back leave
measure restored "$reserved"
window_ids > original
test "$(wc -l < original)" -eq 2
for mode in normal crash; do
    if [[ $mode == normal ]]; then
        stop_panel
    else
        kill -KILL "$panel"
        status=0
        wait "$panel" || status=$?
        test "$status" -eq 137
        unset panel
        unload_bridge
    fi
    mv panel.log "$mode.log"
    sleep .3
    measure "absent-$mode" "720 false false false"
    start_panel
    wait_for ROUNDTRIP_OK
    kill -0 "$x11" "$wl"
    window_ids > current
    cmp original current
    measure "restart-$mode" "$reserved"
    echo "RESTART_OK $mode"
done
kill "$wl"
wait "$wl" || true
unset wl
wait_for REMOVED_OK
stop_panel
effect_info() {
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.supportInformation overview
}
effect_info > baseline
mkdir -p .config
cat >> .config/kwinrc <<'CONFIG'
[Effect-overview]
IgnoreMinimized=true
OrganizedGrid=false
FilterWindows=false
CONFIG
qdbus6 org.kde.KWin /KWin org.kde.KWin.reconfigure
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect overview
sleep .5
effect_info > configured
for setting in "ignoreMinimized false true" "filterWindows true false" "organizedGrid true false"; do
    read -r key before after <<< "$setting"
    grep -qx "$key: $before" baseline
    grep -x "$key: $after" configured
done
for state in open closed; do
    qdbus6 org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component.invokeShortcut Overview
    sleep .6
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.activeEffects > "overview-$state"
done
grep -qx overview overview-open
if grep -qx overview overview-closed; then exit 1; fi
echo OVERVIEW_CONFIG_OK
targetClass=sora-client
QT_QPA_PLATFORM=wayland ./sora-client 2>frames &
wl=$!
bash supervise.sh >supervision 2>&1 &
supervisor=$!
await_panel() {
    for i in {1..60}; do
        if [[ -s ready-$1 ]] && qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot >"model-$1" &&
            grep -q sora-client "model-$1" && grep -q Xmessage "model-$1"; then return; fi
        sleep .1
    done
    return 1
}
await_panel 1
probe native-max maximize
measure native-maximized "$reserved"
probe native-enter enter
measure native-full "720 true true true"
probe native-leave leave
measure native-back "$reserved"
probe move move
probe moved state
probe switch switch
probe switched state
probe return return
probe returned state
grep -F "SORA_SPACE moved 2 0 1 0" kwin.log
grep -F "SORA_SPACE switched 2 1 1 0" kwin.log
grep -F "SORA_SPACE returned 1 0 0 0" kwin.log
awk '/FRAME 1280 656/ && n==0 {n=1}
     /FRAME 1280 720/ && n==1 {n=2}
     /FRAME 1280 656/ && n==2 {n=3}
     END {exit n!=3}' frames
kill -KILL "$(cat ready-1)"
await_panel 2
measure supervised "$reserved"
for i in 1 2; do
    grep -oE '\{[a-f0-9-]{36}\}' "model-$i" | sort -u > "ids-$i"
done
test "$(wc -l < ids-1)" -eq 2
cmp ids-1 ids-2
test "$(cat ready-1)" != "$(cat ready-2)"
kill -0 "$x11" "$wl" "$supervisor"
qdbus6 org.sora.Probe /Panel org.sora.Probe.shutdown
wait "$supervisor"
grep -x "EXIT 1 137" supervision
grep -x "EXIT 2 0" supervision
echo SUPERVISION_OK
unset supervisor
touch success
