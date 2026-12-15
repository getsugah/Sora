#!/bin/bash
# Only used on the private bus of the probe.
set -eu
cd "$HOME"
cleanup() {
    if [[ -n ${child:-} ]]; then
        kill "$child" 2>/dev/null || true
        wait "$child" || true
    fi
    if [[ -n ${loaded:-} ]]; then
        qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript sora-panel
        unset loaded
    fi
}
trap cleanup EXIT
trap 'exit 0' TERM INT
for attempt in 1 2 3; do
    QT_QPA_PLATFORM=wayland ./sora-probe "$HOME/Panel.qml" 2>"supervised-$attempt.log" &
    child=$!
    for i in {1..50}; do
        if qdbus6 org.sora.Probe /Panel >/dev/null 2>&1; then break; fi
        sleep .05
    done
    qdbus6 org.sora.Probe /Panel >/dev/null
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/windows.js" sora-panel)
    loaded=1
    qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
    echo "$child" > "ready-$attempt"
    status=0
    wait "$child" || status=$?
    unset child
    cleanup
    echo "EXIT $attempt $status"
    if (( status == 0 )); then exit 0; fi
    sleep "$attempt"
done
exit 1
