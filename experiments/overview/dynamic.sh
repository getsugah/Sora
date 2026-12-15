#!/bin/bash
set -euo pipefail
cd "$HOME"
export QT_QPA_PLATFORM=wayland
./sora-probe "$HOME/Panel.qml" &
panel=$!
pids=()
trap 'kill "$panel" ${hidden:-} "${pids[@]}" 2>/dev/null || true; wait || true' EXIT
sleep .5
id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/windows.js" sora-panel)
qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect soraoverview | grep -qx true
line=0
verify() {
    local expected=$1 row
    for i in {1..90}; do
        if [[ -f parent && $expected =~ ^[234]$ && ! -f "swap-$expected.png" ]] &&
           grep -q "SORA_REORDER $expected " log; then
            WAYLAND_DISPLAY=$(cat parent) grim "swap-$expected.png"
        fi
        row=$(grep -n 'qml: SORA_DYNAMIC ' log | tail -1 || true)
        if [[ -n $row && ${row%%:*} -gt $line && $row == *"SORA_DYNAMIC $expected "* ]]; then
            line=${row%%:*}
            echo "$row"
            if [[ -f parent && ! -f "grid-$expected.png" ]]; then
                WAYLAND_DISPLAY=$(cat parent) grim "grid-$expected.png"
            fi
            qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
            node -e 'if(require("./snapshot.json").length !== Number(process.argv[1]))process.exit(1)' "$expected"
            qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.activeEffects | grep -qx soraoverview
            if [[ $expected == 3 ]]; then
                [[ $row == *"0,0,640,656 640,0,640,328 640,328,640,328" ]]
            elif [[ $expected == 4 ]]; then
                [[ $row == *"0,0,640,328 640,0,640,328 0,328,640,328 640,328,640,328" ]]
            fi
            return
        fi
        sleep .05
    done
    echo "Nombre de fenêtres attendu : $expected" >&2
    return 1
}
desktop_probe() {
    local id
    cat > desktop.js
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/desktop.js" sora-space)
    qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
    sleep .2
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript sora-space |grep -qx true
}
verify 0
./sora-client Z &
hidden=$!
verify 1
desktop_probe <<'JS'
workspace.createDesktop(1, "Second")
const w = workspace.windowList().find(w => w.caption === "Sora Z")
w.frameGeometry = {x: 90, y: 80, width: 400, height: 300}
w.desktops = [workspace.desktops[1]]
JS
verify 0
for n in A B C D; do
    ./sora-client "$n" &
    pids+=("$!")
    verify "${#pids[@]}"
done
xmessage "Sora X11" &
pids+=("$!")
verify 5
grep -q Xmessage snapshot.json
for n in 4 3 2 1 0; do
    kill "${pids[n]}"
    wait "${pids[n]}" || true
    unset 'pids[n]'
    verify "${#pids[@]}"
done
desktop_probe <<'JS'
const w = workspace.windowList().find(w => w.caption === "Sora Z")
const r = w.frameGeometry
print("SORA_ISOLATED", r.x, r.y, r.width, r.height)
w.desktops = [workspace.desktops[0]]
JS
grep -F "SORA_ISOLATED 90 80 400 300" log
verify 1
kill "$hidden"
wait "$hidden" || true
unset hidden
verify 0
for pattern in \
    "2 853,0,427,656 0,0,853,656" \
    "3 853,328,427,328 853,0,427,328 0,0,853,656" \
    "4 640,328,640,328 640,0,640,328 0,328,640,328 0,0,640,328"
do
    test "$(grep -Fc "SORA_REORDER $pattern" log)" -eq 2
    test "$(grep -Fc "SORA_CANCEL_OK ${pattern:0:1}" log)" -eq 2
done
echo SORA_REORDER_OK
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect soraoverview
qdbus6 org.sora.Probe /Panel org.sora.Probe.finish
sleep .1
qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript sora-panel |grep -qx true
touch success
