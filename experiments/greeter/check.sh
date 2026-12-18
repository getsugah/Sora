#!/bin/bash
# Essai de l'écran de connexion : cage sans écran, faux greetd, saisie au clavier virtuel (wtype).
# Usage : check.sh <build>  — affiche le dossier de diagnostic, finit par SORA_GREETER_OK.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
build=$(realpath "${1:?dossier de compilation}")
d=$(mktemp -d); echo "Diagnostics $d"
cp "$here/Greeter.qml" "$here/../../design/maquettes/Landscape.qml" "$d/"
printf 'root:x:0:0:root:/root:/bin/bash\nessai:x:1000:1000:Essai Sora,,,:/home/essai:/bin/bash\nautre:x:1001:1001::/home/autre:/bin/bash\nservice:x:1002:1002::/:/usr/sbin/nologin\n' >"$d/passwd"
mkdir -m700 "$d/run"
export XDG_RUNTIME_DIR="$d/run" GREETD_SOCK="$d/greetd.sock" SORA_GREETER_DIR="$d" SORA_GREETER_PASSWD="$d/passwd"
export SORA_GREETER_CMD=/usr/bin/sora-session WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 WLR_RENDERER=pixman
export QT_QPA_PLATFORM=wayland QT_WAYLAND_DISABLE_WINDOWDECORATION=1 XKB_DEFAULT_LAYOUT=fr
"$here/fake-greetd" "$GREETD_SOCK" "$d/greetd.log" & fake=$!
cage -- /bin/sh -c "'$build/sora-greeter'; echo \$? >'$d/status'" >"$d/cage.log" 2>&1 & cage=$!
trap 'kill $fake $cage 2>/dev/null || true' EXIT
export WAYLAND_DISPLAY=wayland-0
for i in {1..50}; do [[ -S $d/run/wayland-0 ]] && break; sleep .1; done
sleep 2.5
grim "$d/accueil.png"
wtype -k Escape; sleep .3
wtype "mauvais"; wtype -k Return; sleep 1
grim "$d/erreur.png"
grep -q '"type": "create_session", "username": "essai"' "$d/greetd.log"
grep -q '"response": "<7>ko"' "$d/greetd.log"
grep -q '"type": "cancel_session"' "$d/greetd.log"
! grep -q start_session "$d/greetd.log"
# Pavé numérique, Verr. Num éteint : chiffres attendus quand même.
for k in KP_Insert KP_End KP_Down KP_Next KP_Left KP_Begin KP_Right KP_Home KP_Up KP_Prior KP_Delete; do wtype -k $k; done
wtype -k Return; sleep 3.5
grep -q '"response": "<11>pave"' "$d/greetd.log"
wtype "bon"; wtype -k Return
for i in {1..40}; do [[ -s $d/status ]] && break; sleep .1; done
[[ $(cat "$d/status") == 0 ]]
grep start_session "$d/greetd.log" | grep -qF '"cmd": ["/usr/bin/sora-session"]'
! grep -q "autre\|service" "$d/greetd.log"
cat "$d/greetd.log"
echo SORA_GREETER_OK
