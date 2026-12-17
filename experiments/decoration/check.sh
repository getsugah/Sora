#!/bin/bash
# Décorations Sora dans un KWin imbriqué (cage sans écran) : une fenêtre X11
# (xmessage) et une fenêtre Qt Wayland (qdbusviewer), active et inactive.
# Usage : bash experiments/decoration/check.sh <répertoire de compilation> [clair]
set -euo pipefail
if [[ ${1:-} != --client ]]; then
    build=$(realpath "${1:?répertoire de compilation du module}")
    test -f "$build/plugins/org.kde.kdecoration3/org.sora.decoration.so"
    root=$(mktemp -d)
    echo "Diagnostics $root"
    mkdir -p "$root/.config/sora"
    cp "$0" "$root/check.sh"
    cat > "$root/.config/kwinrc" <<EOF
[org.kde.kdecoration2]
library=org.sora.decoration
EOF
    if [[ ${2:-} == clair ]]; then printf '[Theme]\ndark=false\n' > "$root/.config/sora/theme.conf"; fi
    # Facultatif : palette Sora des applications Qt par qt6ct (SORA_QT_THEME=1).
    qtenv=()
    if [[ -n ${SORA_QT_THEME:-} ]]; then
        HOME="$root" bash "$(dirname "$0")/../../scripts/kvm/sora-qt-theme" "$(realpath "$(dirname "$0")/../../scripts/kvm/share/qt6ct/colors")"
        qtenv=(QT_QPA_PLATFORMTHEME=qt6ct)
    fi
    # Facultatif : Kotoba à la place de qdbusviewer (SORA_KOTOBA=<compilation experiments/panel>).
    if [[ -n ${SORA_KOTOBA:-} ]]; then
        mkdir -p "$root/kotoba-bin"
        cp "$SORA_KOTOBA/kotoba/kotoba" "$root/kotoba-bin/"
        cp -r "$(dirname "$0")/../kotoba/color-schemes" "$root/kotoba-bin/"
    fi
    # Facultatif : survol du bouton agrandir par pointeur simulé (SORA_POINTER=<sora-pointer>).
    if [[ -n ${SORA_POINTER:-} ]]; then cp "$SORA_POINTER" "$root/sora-pointer"; fi
    env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 "${qtenv[@]}" \
        QT_PLUGIN_PATH="$build/plugins:/usr/lib/x86_64-linux-gnu/qt6/plugins" \
        WLR_BACKENDS=headless WLR_RENDERER=gles2 WLR_RENDER_DRM_DEVICE=/dev/dri/renderD128 WLR_LIBINPUT_NO_DEVICES=1 \
        timeout -k 3 60 dbus-run-session -- cage -- bash -c '
            cd "$HOME"
            echo "$WAYLAND_DISPLAY" >parent
            exec kwin_wayland --xwayland --wayland-display "$WAYLAND_DISPLAY" --socket child --width 1100 --height 640 --exit-with-session "/bin/bash $HOME/check.sh --client"
        ' 2>"$root/log" || true
    grep -iE "kdecoration|sora.decoration|plugin" "$root/log" | head -5 || true
    test -f "$root/success"
    cat "$root/bascule.txt"
    if [[ -n ${SORA_POINTER:-} ]]; then cat "$root/survol.txt"; fi
    echo "Captures : $root/active.png $root/bascule.png $root/inactive.png $root/maximise.png"
    exit
fi
cd "$HOME"
capture() { sleep .6; WAYLAND_DISPLAY=$(cat parent) grim "$1.png"; }
export QT_QPA_PLATFORM=wayland
xmessage -geometry 420x140+60+330 -name sora-x11 "Fenetre X11 decoree par Sora" &
sleep 1.5
if [[ -x kotoba-bin/kotoba ]]; then
    SHELL=/bin/bash kotoba-bin/kotoba --working-directory "$HOME" 2>kotoba.log &
    sleep 1.5
else
    /usr/lib/qt6/bin/qdbusviewer 2>qdbusviewer.log &
fi
viewer=$!
sleep 3
# Bureau : la fenêtre Qt est active, xmessage inactive.
capture active
# Bascule à chaud : theme.conf inversé pendant que KWin tourne, sans reconfigure.
mkdir -p .config/sora
if grep -qx 'dark=false' .config/sora/theme.conf 2>/dev/null; then flip=true; else flip=false; fi
printf '[Theme]\ndark=%s\n' "$flip" > .config/sora/theme.conf.tmp && mv .config/sora/theme.conf.tmp .config/sora/theme.conf
# Comme le shell : qt6ct suit si sa palette est une palette Sora.
if [[ -f .config/qt6ct/qt6ct.conf ]]; then
    if [[ $flip == true ]]; then sed -i 's/Sora-clair.conf$/Sora-sombre.conf/' .config/qt6ct/qt6ct.conf
    else sed -i 's/Sora-sombre.conf$/Sora-clair.conf/' .config/qt6ct/qt6ct.conf; fi
fi
sleep 2.5
capture bascule
/usr/bin/python3 -I -c "
from PIL import Image, ImageChops, ImageStat
a, b = (Image.open(f + '.png').convert('L') for f in ('active', 'bascule'))
d = ImageStat.Stat(ImageChops.difference(a, b)).mean[0]
print('bascule', round(d, 1)); assert d > 2
" >> bascule.txt
printf '[Theme]\ndark=%s\n' "$([[ $flip == true ]] && echo false || echo true)" > .config/sora/theme.conf
sleep .5
# Pointeur posé sur agrandir : la décoration appelle org.sora.Snap.offer (dispositions du
# shell), puis withdraw quand il repart. Appels relevés par dbus-monitor (pas de shell ici).
if [[ -x sora-pointer ]]; then
    dbus-monitor --session "interface='org.sora.Snap'" > snap-calls.txt 2>/dev/null &
    monitor=$!
    printf 'const g = workspace.activeWindow.frameGeometry; print("SORA_ACTIVE", Math.round(g.x), Math.round(g.y), Math.round(g.width))\n' > active.js
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/active.js" sora-active)
    qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
    sleep .5
    read -r x y w < <(grep SORA_ACTIVE log | tail -1 | awk '{print $3, $4, $5}')
    # Boutons : 22 px, écart 6, 12 px du bord droit ; agrandir est le deuxième des trois.
    bx=$((x + w - 12 - 22 - 6 - 11)); by=$((y + 20))
    printf 'move %s %s\nwait 300\nmove %s %s\nwait 900\nmove %s %s\nwait 600\n' $((bx - 40)) $((by + 60)) $bx $by $((bx - 40)) $((by + 60)) | ./sora-pointer
    kill "$monitor"
    offers=$(grep -c 'member=offer' snap-calls.txt || true); withdraws=$(grep -c 'member=withdraw' snap-calls.txt || true)
    echo "survol d'agrandir ($bx, $by) : offer $offers, withdraw $withdraws" > survol.txt
    [[ $offers == 1 && $withdraws == 1 ]] || exit 1
fi
# Activer xmessage via le script KWin le plus simple : clic impossible sans entrée,
# donc on agrandit la fenêtre active puis on capture l'état maximisé.
qdbus6 org.kde.KWin /KWin org.kde.KWin.reconfigure >/dev/null 2>&1 || true
qdbus6 org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component.invokeShortcut "Window Maximize" >/dev/null 2>&1 || true
capture maximise
qdbus6 org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component.invokeShortcut "Window Maximize" >/dev/null 2>&1 || true
qdbus6 org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component.invokeShortcut "Walk Through Windows" >/dev/null 2>&1 || true
capture inactive
kill "$viewer" 2>/dev/null || true
touch success
