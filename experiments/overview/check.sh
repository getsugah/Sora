#!/bin/bash
set -euo pipefail
if [[ ${1:-} != --client ]]; then
    case ${2:-} in
        --interactive) [[ ${3:-2} =~ ^[234]$ ]] || { echo "Choisir 2, 3 ou 4 fenêtres." >&2; exit 2; } ;;
        ""|--visual|--dynamic|--dynamic-visual) ;;
        *) echo "Mode inconnu" >&2; exit 2 ;;
    esac
    root=$(mktemp -d)
    echo "Diagnostics $root"
    here=$(dirname "$0")
    dest="$root/.local/share/kwin/effects/soraoverview"
    mkdir -p "$dest"
    cp -r "$here"/{metadata.json,contents} "$dest/"
    if [[ ${2:-} == --dynamic || ${2:-} == --dynamic-visual ]]; then
        sed -i "/TEST_DRIVER/r $here/dynamic.qml.in" "$dest/contents/ui/main.qml"
        cp "$here/dynamic.sh" "$root/"
    elif [[ ${2:-} != --interactive ]]; then
        sed -i "/TEST_DRIVER/r $here/driver.qml.in" "$dest/contents/ui/main.qml"
    fi
    cp "$here"/{check.sh,nest.sh,../panel/Panel.qml,../panel/windows.js} "${1:?build}"/{sora-probe,sora-client} "$root/"
    if [[ ${2:-} == --dynamic ]]; then
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
            timeout -k 3 35 dbus-run-session -- kwin_wayland --virtual --xwayland --width 1280 --height 720 \
            --exit-with-session "/bin/bash $root/dynamic.sh" 2>"$root/log"
        test -f "$root/success"
        exit
    elif [[ ${2:-} == --interactive ]]; then
        host=${WAYLAND_DISPLAY:?Lancer depuis une session Wayland}
        [[ $host = /* ]] || host="$XDG_RUNTIME_DIR/$host"
        test -S "$host"
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
            dbus-run-session -- kwin_wayland --wayland-display "$host" --socket child \
            --width 1280 --height 720 --exit-with-session "/bin/bash $root/check.sh --client manual ${3:-2}" 2>"$root/log"
        test -f "$root/success"
        exit
    elif [[ ${2:-} == --visual || ${2:-} == --dynamic-visual ]]; then
        sed -i 's/interval: 450/interval: 1200/' "$dest/contents/ui/main.qml"
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
            WLR_BACKENDS=headless WLR_RENDERER=gles2 WLR_RENDER_DRM_DEVICE=/dev/dri/renderD128 WLR_LIBINPUT_NO_DEVICES=1 \
            timeout -k 3 45 dbus-run-session -- cage -- bash "$root/nest.sh" 2>"$root/log"
    else
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
            timeout -k 3 25 dbus-run-session -- kwin_wayland --virtual --width 1280 --height 720 \
            --exit-with-session "/bin/bash $root/check.sh --client" 2>"$root/log"
    fi
    grep -iE 'sora|qml:' "$root/log" |cut -c1-300
    test -f "$root/success"
    exit
fi
cd "$HOME"
export QT_QPA_PLATFORM=wayland
./sora-probe "$HOME/Panel.qml" &
panel=$!
labels=(A B C D)
count=${3:-2}
pids=("$panel")
trap 'kill "${pids[@]}" 2>/dev/null || true; wait || true' EXIT
for label in "${labels[@]:0:count}"; do
    ./sora-client "$label" &
    pids+=("$!")
done
sleep 1
effects() { qdbus6 org.kde.KWin /Effects "org.kde.kwin.Effects.$@"; }
toggle() {
    qdbus6 org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component.invokeShortcut Overview
    sleep .6
}
toggle
effects activeEffects | grep -qx overview
toggle
id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/windows.js" sora-panel)
qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
sleep .2
qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot >model
test "$(grep -o sora-client model | wc -l)" -eq "$count"
effects loadEffect soraoverview | grep -qx true
sleep .25
effects activeEffects | grep -qx soraoverview
if [[ ${2:-} == manual ]]; then
    while effects activeEffects | grep -qx soraoverview; do sleep .3; done
    sleep 2
    touch success
    exit
elif [[ -f parent ]]; then
    capture() { WAYLAND_DISPLAY=$(cat parent) grim "$1.png"; }
    capture floating
    sleep .45
    capture live
    for step in 0 1 2; do
        for i in {1..100}; do
            if grep -q "SORA_STEP $step " log; then break; fi
            sleep .025
        done
        if [[ $step == 1 ]]; then capture transition; fi
        sleep .4
        capture "layout-$step"
    done
    sleep 1.2
else
    sleep 2
fi
effects activeEffects > final
if grep -qx soraoverview final; then exit 1; fi
effects unloadEffect soraoverview
qdbus6 org.sora.Probe /Panel org.sora.Probe.finish
sleep .1
qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript sora-panel |grep -qx true
test "$(grep -c SORA_PREVIEW_OK log)" -eq 3
grep -q 'SORA_VIEW 1280 720 2 440 56' log
grep -q 'SORA_STEP 1 0,0,640,656 640,0,640,656' log
grep -q 'SORA_STEP 2 0,0,853,656 853,0,427,656' log
grep -Eq "SORA_INTERMEDIATE [1-9]" log
for width in 640 853 427; do grep -qx "FRAME $width 656" log; done
awk '/SORA_STEP 0/ {initial=$4 FS $5}
     /SORA_STEP 3/ && initial == ($4 FS $5) {ok=1}
     END {exit !ok}' log
toggle
effects activeEffects |grep -qx overview
toggle
touch success
