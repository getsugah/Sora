#!/bin/bash
# Essai de sora-capture dans un KWin imbriqué (cage sans écran, rendu GPU) : photo d'une
# sélection (avec le presse-papiers) et de l'écran entier, une session KWin par capture.
# Limites de cet emboîtement (constatées le 18/12/2026) : KWin cesse parfois de répondre aux
# captures suivantes, la vidéo ne reçoit presque aucune image et le mode Fenêtre ne voit pas
# les fenêtres. Fenêtre et vidéo s'essaient dans une vraie session (VM, REPRISE.md).
#   check.sh RÉPERTOIRE_DE_COMPILATION
set -euo pipefail
if [[ ${1:-} != --client ]]; then
    build=$(realpath "${1:?Indiquer le répertoire de compilation}")
    here=$(dirname "$(realpath "$0")")
    root=$(mktemp -d)
    echo "Diagnostics $root"
    cp "$build/sora-capture" "$here"/*.qml "$0" "$root/"
    cp "$build/kotoba/kotoba" "$root/"
    cp -r "$here/../kotoba/color-schemes" "$root/"
    mkdir -p "$root/.local/share/applications" "$root/.config/menus"
    cp "$here/../wm-probe/sora-applications.menu" "$root/.config/menus/applications.menu"
    # Fiche déclarant les accès réservés (chemin exact du programme).
    sed "s|^Exec=.*|Exec=$root/sora-capture|" "$here/org.sora.Capture.desktop" > "$root/.local/share/applications/org.sora.Capture.desktop"
    env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
    for test in area-photo screen-photo; do
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=fr_FR.UTF-8 TEST="$test" \
            WLR_BACKENDS=headless WLR_RENDERER=gles2 WLR_RENDER_DRM_DEVICE=/dev/dri/renderD128 WLR_LIBINPUT_NO_DEVICES=1 \
            timeout -k 3 60 dbus-run-session -- cage -- bash -c '
                cd "$HOME"
                echo "$WAYLAND_DISPLAY" >parent
                exec kwin_wayland --wayland-display "$WAYLAND_DISPLAY" --socket child --width 1280 --height 720 --exit-with-session "/bin/bash $HOME/check.sh --client"
            ' 2>"$root/log-$test" || echo "$test : session interrompue" >>"$root/steps"
    done
    cat "$root/steps"
    cd "$root"
    grep -q "area-photo rc=0 SORA_CAPTURE_SAVED .*Captures d'écran/Capture d'écran du .*\.png 640x360" steps
    grep -q "screen-photo rc=0 SORA_CAPTURE_SAVED .* 1280x720" steps
    grep -q "^presse-papiers image/png" steps
    echo SORA_CAPTURE_OK
    exit
fi
cd "$HOME"
export QT_QPA_PLATFORM=wayland
log() { echo "$*" >>steps; }
# Fenêtre à capturer ; horloge pour que l'écran imbriqué change.
./kotoba -e sh -c "while :; do date +%T; sleep .5; done" >/dev/null 2>&1 &
echo $! >pids
sleep 2
env SORA_CAPTURE_TEST="$TEST" ./sora-capture >"out-$TEST" 2>&1 &
pid=$!
wait "$pid"
log "$TEST rc=$? $(grep -h SORA_CAPTURE out-$TEST | head -1)"
if [[ $TEST == area-photo ]]; then log "presse-papiers $(wl-paste --list-types 2>&1 | head -1)"; fi
# Fin de la session : processus lancés pour cet essai seulement (par leur numéro).
kill $(cat pids) 2>/dev/null || true
pkill -P $$ 2>/dev/null || true
