#!/bin/bash
set -euo pipefail
if [[ ${1:-} != --client ]]; then
    root=$(mktemp -d)
    echo "Diagnostics $root"
    cp "$(dirname "$0")"/{check.sh,memory.js} "${1:?Indiquer le répertoire de compilation}/sora-client" "$root/"
    env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
        timeout -k 3 20 dbus-run-session -- kwin_wayland --virtual --width 1280 --height 720 \
        --exit-with-session "/bin/bash $root/check.sh --client" 2>"$root/log"
    test -f "$root/success"
    exit
fi
cd "$HOME"
export QT_QPA_PLATFORM=wayland
./sora-client A &
a=$!
./sora-client B &
b=$!
trap 'kill "$a" ${b:-} 2>/dev/null || true; wait || true' EXIT
run_probe() {
    local id
    cat memory.js >probe.js
    echo "$1" >>probe.js
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/probe.js" kioku)
    qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
    sleep .25
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript kioku |grep -qx true
    sleep .1
}
read_frames() {
    run_probe "print('KIOKU_$1', JSON.stringify(remember()));"
    sed -n "s/^js: KIOKU_$1 //p" log > "$1.json"
    test -s "$1.json"
}
sleep 1
read_frames original
run_probe 'split();'
read_frames tiles
node -e 'const r=require("./tiles.json"); if(r.length!==2 || !r.every((w,i)=>w.x===16+i*632 && w.width===616 && w.y===48 && w.height===624))process.exit(1)'
run_probe "restore($(cat original.json));"
read_frames restored
cmp original.json restored.json
echo KIOKU_RESTORED
run_probe "revealDesk();"
read_frames aside
node -e 'const r=require("./aside.json");if(r.length!==2 || r[0].x+r[0].width>100 || r[1].x<1180)process.exit(1)'
run_probe "restore($(cat original.json));"
read_frames returned
cmp original.json returned.json
echo SHOJI_GEOMETRY_OK
kill "$b"
wait "$b" || true
unset b
run_probe "restore($(cat tiles.json));"
read_frames survivor
node -e 'const r=require("./survivor.json"),t=require("./tiles.json");if(r.length!==1 || !t.some(w=>JSON.stringify(w)===JSON.stringify(r[0])))process.exit(1)'
echo KIOKU_MISSING_CLIENT_OK
touch success
