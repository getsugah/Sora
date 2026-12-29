#!/bin/bash
set -euo pipefail
# Le verrou de KWin marque la session logind de l'appelant (LockedHint) ; un KWin de test
# lancé ensuite démarrerait verrouillé. Marque remise à zéro avant et après le test.
unlock_hint() {
    busctl call org.freedesktop.login1 /org/freedesktop/login1/session/auto \
        org.freedesktop.login1.Session SetLockedHint b false 2>/dev/null || true
    # Même chose pour la marque d'inactivité que le shell de test pose (SORA_IDLE hint).
    busctl call org.freedesktop.login1 /org/freedesktop/login1/session/auto \
        org.freedesktop.login1.Session SetIdleHint b false 2>/dev/null || true
}
if [[ ${1:-} != --client ]]; then
    unlock_hint
    trap unlock_hint EXIT
    root=$(mktemp -d)
    echo "Diagnostics $root"
    here=$(dirname "$0")
    dest="$root/.local/share/kwin/effects/soraoverview"
    mkdir -p "$dest"
    mkdir -p "$root/home"/{Bureau,Documents/"Notes de voyage",Images,Musique,Projets,Public,Téléchargements,Vidéos}
    touch "$root/home/Documents/Lire ici.txt"
    cp -r "$here"/symbols "$root/"
    cp -r "$here"/../overview/{metadata.json,contents} "$dest/"
    cp "$dest/contents/ui/DockLayout.js" "$root/"
    cp "$here"/*.qml "$here"/launcher.js "$here"/check.sh "$here"/../panel/windows.js "$here"/../../design/maquettes/Landscape.qml \
       "${1:?Indiquer le répertoire de compilation}"/{sora-probe,sora-sample} "$root/"
    cp -r "$here"/dock "$root/"
    # Accès du shell à la gestion des fenêtres : déclaration X-KDE-Wayland-Interfaces
    # et menu XDG pour que KService indexe la fiche (docs/KWIN.md).
    mkdir -p "$root/.local/share/applications" "$root/.config/menus"
    cp "$here/../wm-probe/sora-applications.menu" "$root/.config/menus/applications.menu"
    cat > "$root/.local/share/applications/org.sora.Shell.desktop" <<DESK
[Desktop Entry]
Type=Application
Name=Shell Sora
Exec=$root/sora-probe
NoDisplay=true
X-KDE-Wayland-Interfaces=org_kde_plasma_window_management
DESK
    env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
    cp "$here/../../scripts/kvm/share/applications/org.sora.Hako.desktop" "$root/hako.desktop"
    # Kotoba et son enveloppe xdg-terminal-exec (terminal des applications Terminal=true).
    mkdir -p "$root/term-bin"
    cp "${1}/kotoba/kotoba" "$root/term-bin/kotoba"
    if [[ -x "${1}/sora-pointer" ]]; then cp "${1}/sora-pointer" "$root/"; fi
    cp -r "$here/../kotoba/color-schemes" "$root/term-bin/"
    printf '#!/bin/sh\nexec "%s/term-bin/kotoba" "$@"\n' "$root" > "$root/term-bin/xdg-terminal-exec"
    chmod +x "$root/term-bin/xdg-terminal-exec"
    cp "$here/fake-pactl" "$root/term-bin/pactl"
    cp "$here/fake-mpris" "$root/"
    cp "$here/fake-tomo" "$root/"
    cp "$here/fake-nmcli" "$root/"
    cp "$here/fake-wpctl" "$root/term-bin/wpctl"
    # Faux rétroéclairage pour la luminosité du centre de contrôle.
    mkdir -p "$root/backlight/essai"
    echo 255 > "$root/backlight/essai/max_brightness"
    echo 128 > "$root/backlight/essai/brightness"
    mkdir -p "$root/.local/share/plasma/shells"
    # Fichiers personnels pour Hoshi (relus à l'ouverture, au plus une fois par minute).
    mkdir -p "$root/Documents/Projets"
    echo essai > "$root/Documents/Rapport annuel 2026.odt"
    echo essai > "$root/Documents/Projets/feuille de route.md"
    cp -r "$here/../../scripts/kvm/share/plasma/shells/org.kde.plasma.desktop" "$root/.local/share/plasma/shells/"
    # Facultatif : vrai réseau Wi-Fi de test (SORA_WIFI_SSID, SORA_WIFI_PASSWORD).
    if [[ -n ${SORA_WIFI_SSID:-} ]]; then printf '%s\n%s\n' "$SORA_WIFI_SSID" "$SORA_WIFI_PASSWORD" > "$root/wifi-test"; fi
    if [[ -n ${SORA_CLOCK_TEST:-} ]]; then touch "$root/clock-test"; fi
    # Facultatif : appareil Bluetooth de test visible (SORA_BT_ADDRESS, par exemple btvirt).
    if [[ -n ${SORA_BT_ADDRESS:-} ]]; then printf '%s\n' "$SORA_BT_ADDRESS" > "$root/bt-test"; fi
    cp "$here/../../scripts/kvm/sora-mimeapps.list" "$root/"
    mkdir -p "$root/.local/share/color-schemes"
    cp "$here/../../scripts/kvm/share/color-schemes/"*.colors "$root/.local/share/color-schemes/"
    mkdir -p "$root/.local/share/sora/wallpapers"
    cp "$here/../../scripts/kvm/share/sora/wallpapers/"*.png "$root/.local/share/sora/wallpapers/"
    mkdir -p "$root/.config"
    if [[ -n ${SORA_APPIMAGE:-} ]]; then cp "$SORA_APPIMAGE" "$root/appimage-under-test"; fi
    local_musubi="$here/../../../musubi-sora/target/debug/musubi"
    if [[ -z ${SORA_MUSUBI_BIN+x} && -x "$local_musubi" ]]; then
        SORA_MUSUBI_BIN="$local_musubi"
    fi
    if [[ -n ${SORA_MUSUBI_BIN:-} ]]; then
        test -x "$SORA_MUSUBI_BIN"
        mkdir -p "$root/bin" "$root/.local/share/applications"
        ln -s "$(realpath "$SORA_MUSUBI_BIN")" "$root/bin/musubi"
        sed "s|^Exec=.*|Exec=$root/bin/musubi %U|" /usr/share/applications/org.musubi.Musubi.desktop > "$root/.local/share/applications/org.musubi.Musubi.desktop"
    fi
    if [[ -n ${SORA_MUSUBI_TEST:-} ]]; then
        test -x "$SORA_MUSUBI_TEST"
        ln -s "$(realpath "$SORA_MUSUBI_TEST")" "$root/musubi-test"
    fi
    if [[ ${2:-} == --screens-test ]]; then
        test -x "$root/bin/musubi"
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
            timeout -k 3 60 dbus-run-session -- kwin_wayland --virtual --output-count 2 \
            --width 1440 --height 1000 --exit-with-session "/bin/bash $root/check.sh --client screens" 2>"$root/log" ||
            test -f "$root/success"  # KWin peut ne pas se fermer après un essai réussi
    elif [[ ${2:-} == --interactive ]]; then
        host=${WAYLAND_DISPLAY:?Lancer depuis une session Wayland}
        [[ $host = /* ]] || host="$XDG_RUNTIME_DIR/$host"
        test -S "$host"
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
            dbus-run-session -- kwin_wayland --wayland-display "$host" --socket child \
            --width 1280 --height 720 --exit-with-session "/bin/bash $root/check.sh --client manual" 2>"$root/log"
    else
        if [[ ${2:-} == --menus-test ]]; then
            # Static fixture in the isolated copy. No keyboard or mouse events.
            touch "$root/menu-fixture"
            sed -i '/^    id: root$/a\    Timer { running: true; interval: 380; onTriggered: { if (root.entries.length) root.selected = [root.entries[0].target]; menu.popup(310, 32) } }' "$root/Hako.qml"
        fi
        sed -i "/TEST_DRIVER/r $here/driver.qml.in" "$dest/contents/ui/main.qml"
        env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
            WLR_BACKENDS=headless WLR_RENDERER=gles2 WLR_RENDER_DRM_DEVICE=/dev/dri/renderD128 WLR_LIBINPUT_NO_DEVICES=1 \
            timeout -k 3 "$([[ -f $root/wifi-test || -f $root/bt-test ]] && echo 250 || echo 170)" dbus-run-session -- cage -- bash -c '
                cd "$HOME"
                echo "$WAYLAND_DISPLAY" >parent
                exec kwin_wayland --wayland-display "$WAYLAND_DISPLAY" --socket child --width 1280 --height 720 --exit-with-session "/bin/bash $HOME/check.sh --client"
            ' 2>"$root/log"
    fi
    # Nommer l'étape fautive, sans avoir à relire tout le journal.
    [[ -f $root/success ]] || grep -h "check.sh : échec ligne" "$root/log" >&2 || true
    test -f "$root/success"
    exit
fi
cd "$HOME"
# set -e arrête le script sans dire où : la ligne et la commande vont dans le journal.
trap 'echo "check.sh : échec ligne $LINENO : $BASH_COMMAND" >&2' ERR
export SORA_SAMPLE_HOME="$HOME/home"
export QT_QPA_PLATFORM=wayland
export XDG_CURRENT_DESKTOP=Sora
export PATH="$HOME/term-bin:$PATH"  # Kotoba et xdg-terminal-exec
if [[ -x "$HOME/bin/musubi" ]]; then
    export PATH="$HOME/bin:$PATH"
    export MUSUBI_DATA_DIR=/usr/share/musubi MUSUBI_LIBEXEC_DIR=/usr/libexec/musubi
fi
args=(--desktop)
if [[ ${2:-} != manual ]]; then
    args+=(--selftest)
    mkdir -p .local/share/applications
    cat >.local/share/applications/sora-test.desktop <<EOF
[Desktop Entry]
Type=Application
Name=Zéphyr Sora
Exec=/usr/bin/touch "$HOME/Lancement réussi"
Icon=folder
Terminal=false
EOF
    sed 's/Name=Zéphyr Sora/Name=Zéphyr masqué\nNoDisplay=true/' .local/share/applications/sora-test.desktop >.local/share/applications/sora-hidden.desktop
    if [[ ${2:-} == screens ]]; then  # application comptant ses lancements, connue du dock dès le départ
        printf '#!/bin/sh\necho x >>"%s/starts"\n' "$HOME" >count-start
        chmod +x count-start
        : >starts
        printf '[Desktop Entry]\nType=Application\nName=Compteur\nExec="%s/count-start"\nIcon=folder\n' "$HOME" >.local/share/applications/sora-count.desktop
    fi
    # Énergie : écran jamais éteint pendant les captures ; une minute vaut une seconde.
    mkdir -p .config/Sora
    printf '[Power]\nscreenOff=0\nsuspend=0\n' >> .config/Sora/Desktop.conf
    export SORA_IDLE_UNIT_MS=1000
fi
if [[ -x "$HOME/bin/musubi" && ${2:-} != manual ]]; then
    cat > "$HOME/capture-musubi" <<'EOF'
#!/bin/bash
set -eu
if [[ $# == 0 ]]; then
    export MUSUBI_CAPTURE="$HOME/musubi-centre.png" MUSUBI_CAPTURE_ROUTE=profils
elif [[ $# == 2 && $1 == --sora && $2 =~ ^(desktop|connections|screens|input|sound|power|datetime|notifications|apps|autostart)$ ]]; then
    export MUSUBI_CAPTURE="$HOME/musubi-$2.png"
else
    exit 1
fi
export DBUS_SYSTEM_BUS_ADDRESS="unix:path=$HOME/missing-system-bus"
export MUSUBI_CAPTURE_THEME=dark MUSUBI_CAPTURE_DELAY=${MUSUBI_CAPTURE_DELAY:-1500}
exec "$HOME/bin/musubi" "$@"
EOF
    mkdir -p test-bin
    chmod +x capture-musubi
    ln -s "$HOME/capture-musubi" test-bin/musubi
    export PATH="$HOME/test-bin:$PATH"
fi
LANGUAGE=fr SORA_BACKLIGHT_DIR="$HOME/backlight/essai" SORA_VOLUME_TEST=1 ./sora-probe "${args[@]}" &
panel=$!
# Notifications : mako démarre après le shell, comme dans start-desktop.
if [[ ${2:-} != manual ]] && command -v mako >/dev/null; then
    (sleep 1; exec mako >mako.log 2>&1) &
    mako_pid=$!
fi
# Garde le statut du script : sinon celui de la dernière commande du nettoyage le remplace.
cleanup() {
    local status=$?
    if [[ -n ${mako_pid:-} ]]; then
        pkill -P "$mako_pid" 2>/dev/null || true
        kill "$mako_pid" 2>/dev/null || true
    fi
    if kill -0 "$panel" 2>/dev/null; then
        qdbus6 org.sora.Probe /Panel org.sora.Probe.shutdown 2>/dev/null || kill "$panel" || true
        wait "$panel" || true
    fi
    exit "$status"
}
trap cleanup EXIT
script() {
    local id
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/$1.js" "$1-$RANDOM")
    qdbus6 org.kde.KWin "/Scripting/Script$id" org.kde.kwin.Script.run
    # Numéro déjà pris après un déchargement (scripts du shell) : start() lance les autres.
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.start
}
for i in {1..50}; do
    if qdbus6 org.sora.Probe /Panel >/dev/null 2>&1; then break; fi
    sleep .1
done
# Le dock doit suivre les fenêtres par le protocole natif, pas par le script KWin.
for i in {1..30}; do
    native=$(qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe native 2>/dev/null || true)
    [[ $native == true ]] && break
    sleep .1
done
echo "SORA_NATIVE_WINDOWS $native" >&2
[[ $native == true || -n ${SORA_ALLOW_SCRIPT_BRIDGE:-} ]]
if [[ ${2:-} == screens ]]; then
    # Deux écrans : fond sur chacun, îlots sur le principal, dock selon le réglage secondScreen.
    outs() { qdbus6 org.sora.Probe /OutputTest org.sora.OutputTest.describe; }
    req() { qdbus6 org.sora.Settings1 /org/sora/Settings org.sora.Settings1.Request "$1" >/dev/null; }
    expect() {  # mode, puis attendu « fonds îlots docks »
        req "{\"key\":\"secondScreen\",\"value\":\"$1\"}"
        sleep 1
        got=$(/usr/bin/python3 -I -c 'import json,sys; v=json.loads(sys.argv[1]).values(); print(sum(o["background"] for o in v), sum(o["top"] for o in v), sum(o["dock"] for o in v))' "$(outs)")
        echo "SORA_OUTPUTS $1 $got $(outs)" >&2
        [[ $got == "$2" ]]
    }
    surfaces() {
        sed "s/PHASE/$1/" >"surfaces-$1.js" <<'JS'
for (const w of workspace.stackingOrder)
    if (w.resourceClass === "sora-probe") print("SORA_OUT PHASE", w.output.name, w.x, w.y, w.width, w.height)
JS
        script "surfaces-$1"
        sleep .5
    }
    expect dock "2 1 2"
    surfaces dock
    [[ $(grep -c "SORA_OUT dock .* 84$" log) == 2 && $(grep -c "SORA_OUT dock .* 88$" log) == 1 ]]
    [[ $(grep "SORA_OUT dock .* 84$" log | awk '{print $4}' | sort -u | wc -l) == 2 ]]
    # Clic venu de la vue des fenêtres : seul le dock de l'écran cliqué lance l'application.
    for i in {1..50}; do
        qdbus6 org.sora.Probe /AppTest org.sora.Applications.pin sora-count.desktop >/dev/null 2>&1 || true
        grep -q sora-count .config/Sora/Minato.conf 2>/dev/null && break
        sleep .1
    done
    slot=$(/usr/bin/python3 -I -c 'import re,sys; print(re.search(r"^pinned=(.*)$", open(sys.argv[1]).read(), re.M)[1].replace(" ", "").split(",").index("sora-count.desktop"))' .config/Sora/Minato.conf)
    for side in 0 1; do
        # Largeur par défaut (DockLayout.js) : 400 + 63 par icône au-delà de six.
        place=$(/usr/bin/python3 -I -c 'import json,sys; n=max(o["icons"] for o in json.loads(sys.argv[1]).values()); w=400+63*(n-6); print(round(10+(w-20)/n*(4.5+int(sys.argv[2]))), 720+1440*int(sys.argv[3]), 500)' "$(outs)" "$slot" "$side")
        qdbus6 org.sora.Probe /Overview org.sora.Overview.dock "$place"
        for i in {1..30}; do [[ -s starts ]] && break; sleep .1; done
        sleep .5  # laisse le temps à un second lancement, fautif
        echo "SORA_DOCK_CLICK écran $side ($place) : $(wc -l <starts) lancement" >&2
        wc -l <starts >>clicks
        : >starts
    done
    [[ $(tr '\n' ' ' <clicks) == "1 1 " ]]
    qdbus6 org.sora.Probe /AppTest org.sora.Applications.pin sora-count.desktop >/dev/null

    # Docks indépendants : une fenêtre sur le second écran n'apparaît que dans son dock.
    qdbus6 org.sora.Probe /Test org.sora.DesktopTest.launch 0
    sleep 1.5
    cat >second.js <<'JS'
const right = workspace.screens[1].geometry
for (const w of workspace.stackingOrder)
    if (w.caption === "Hako") w.frameGeometry = {x: right.x + 100, y: right.y + 100, width: 600, height: 400}
JS
    script second
    sleep 1
    per=$(/usr/bin/python3 -I -c 'import json,sys; print(" ".join(str(o["windows"]) for o in sorted(json.loads(sys.argv[1]).values(), key=lambda o: not o["main"])))' "$(outs)")
    echo "SORA_DOCK_WINDOWS $per" >&2
    [[ $per == "0 1" ]]
    # Application non épinglée (Kotoba) sur le second écran : une icône dans ce dock seulement.
    icons() { /usr/bin/python3 -I -c 'import json,sys; print(" ".join(str(o["icons"]) for o in sorted(json.loads(sys.argv[1]).values(), key=lambda o: not o["main"])))' "$(outs)"; }
    before=$(icons)
    kotoba >/dev/null 2>&1 &
    term=$!
    for i in {1..40}; do qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot | grep -q Kotoba && break; sleep .25; done
    cat >kotoba-right.js <<'JS'
const right = workspace.screens[1].geometry
for (const w of workspace.stackingOrder)
    if (w.caption.includes("Kotoba")) w.frameGeometry = {x: right.x + 200, y: right.y + 200, width: 700, height: 450}
JS
    script kotoba-right
    sleep 1
    after=$(icons)
    echo "SORA_DOCK_ICONS avant $before après $after" >&2
    read -r b1 b2 <<<"$before"
    [[ $after == "$b1 $((b2 + 1))" ]]
    # Masquage intelligent : Kotoba descendu sur la zone du dock du second écran → ce dock
    # seul se cache (bande d'entrée de 2 px) ; remonté → il revient.
    hidden() { /usr/bin/python3 -I -c 'import json,sys; print(" ".join(str(o["hidden"])+"/"+str(o["mask"]) for o in sorted(json.loads(sys.argv[1]).values(), key=lambda o: not o["main"])))' "$(outs)"; }
    cat >kotoba-down.js <<'JS'
const right = workspace.screens[1].geometry
for (const w of workspace.stackingOrder)
    if (w.caption.includes("Kotoba")) w.frameGeometry = {x: right.x + 200, y: right.y + right.height - 400, width: 900, height: 400}
JS
    script kotoba-down
    sleep 1
    down=$(hidden)
    script kotoba-right
    sleep 1
    up=$(hidden)
    echo "SORA_DOCK_HIDE bas $down haut $up" >&2
    [[ $down == "False/False True/True" && $up == "False/False False/False" ]]
    # Sans place réservée, une fenêtre agrandie sur le second écran descend jusqu'au bord bas.
    cat >kotoba-max.js <<'JS'
for (const w of workspace.stackingOrder)
    if (w.caption.includes("Kotoba")) w.setMaximize(true, true)
JS
    script kotoba-max
    sleep 1
    bottom=$(qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot |
        /usr/bin/python3 -I -c 'import json,sys; print(max(w["rect"][1]+w["rect"][3] for w in json.load(sys.stdin) if "Kotoba" in w["title"]))')
    echo "SORA_DOCK_MAXIMIZED bas $bottom" >&2
    [[ $bottom == 1000 ]]
    kill "$term" 2>/dev/null || true
    sleep .5
    expect all "2 2 2"
    surfaces all
    [[ $(grep -c "SORA_OUT all .* 88$" log) == 2 ]]
    expect none "2 1 1"
    per=$(/usr/bin/python3 -I -c 'import json,sys; print([o["windows"] for o in json.loads(sys.argv[1]).values() if o["dock"]][0])' "$(outs)")
    [[ $per == 1 ]]  # dock unique : toutes les fenêtres
    expect dock "2 1 2"
    # Fenêtres surgissantes : sur l'écran touché en dernier, puis de retour sur le principal.
    popup() {
        qdbus6 org.sora.Probe /OutputTest org.sora.OutputTest.touch "$1" >/dev/null
        qdbus6 org.sora.Probe /Applications org.sora.Applications.toggle >/dev/null
        sleep 1
        sed "s/PHASE/$2/" >"popup-$2.js" <<'JS'
for (const w of workspace.stackingOrder)
    if (w.resourceClass === "sora-probe" && ![1000, 144, 84].includes(w.height)) print("SORA_POPUP PHASE", w.output.name, w.x, w.y, w.width, w.height)
JS
        script "popup-$2"
        sleep .5
        qdbus6 org.sora.Probe /Applications org.sora.Applications.toggle >/dev/null
        sleep .5
        local where
        where=$(grep "SORA_POPUP $2 " log | awk '{print $4}' | sort -u | tr '\n' ' ')
        echo "SORA_POPUP_SCREEN $2 $where" >&2
        [[ $where == "$1 " ]]
    }
    popup Virtual-1 second
    popup Virtual-0 principal
    echo SORA_SCREENS_OK >&2
    musubi --sora screens
    test -s musubi-screens.png
    DBUS_SYSTEM_BUS_ADDRESS="unix:path=$HOME/missing-system-bus" MUSUBI_CAPTURE="$HOME/accueil.png" \
        MUSUBI_CAPTURE_THEME=dark MUSUBI_CAPTURE_ROUTE=accueil "$HOME/bin/musubi"
    test -s accueil.png
    touch success
    exit
fi
[[ $native == true ]] || script windows
script launcher
if [[ ${2:-} == manual ]]; then
    wait "$panel"
    touch success
    exit
fi
capture() {
    sleep .65
    kill -0 "$panel"
    WAYLAND_DISPLAY=$(cat parent) grim "$1.png"
}
control() { qdbus6 org.sora.Probe /Test "org.sora.DesktopTest.$@"; }
capture desktop
# Zen par le même chemin que Super+Z : paysage seul, puis retour à l'identique.
qdbus6 org.sora.Probe /Zen org.sora.Zen.toggle
sleep 1.2
capture zen
qdbus6 org.sora.Probe /Zen org.sora.Zen.toggle
sleep 1
capture zen-sortie
/usr/bin/python3 -I - <<'PY'
from PIL import Image, ImageChops
d, z, o = (Image.open(f + ".png").convert("RGB") for f in ("desktop", "zen", "zen-sortie"))
box = lambda im, b: ImageChops.difference(d.crop(b), im.crop(b)).getbbox()
dock, island = (440, 640, 840, 712), (16, 10, 112, 46)
assert box(z, dock) and box(z, island), "Zen : dock ou îlot encore visibles"
diff = ImageChops.difference(d, o).convert("L").point(lambda v: 255 if v > 40 else 0)
diff.paste(0, (900, 0, 1280, 56))  # l'horloge peut changer de minute entre les deux captures
diff.paste(0, (440, 0, 840, 56))  # et les mesures de Mado (processeur, mémoire) de valeur
assert sum(diff.histogram()[255:]) < 400, "Zen : le bureau n'est pas revenu à l'identique"
PY
echo "SORA_ZEN_OK" >&2
control toggleSession
capture session-rapide
control toggleSession
if [[ -f menu-fixture ]]; then
    control launch 0
    sleep .8
    capture hako-menu
    if grep -E 'TypeError|ReferenceError|\.qml:[0-9]+:' log; then exit 1; fi
    touch success
    exit
fi
settings() { qdbus6 org.sora.Settings1 /SettingsTest "org.sora.Settings1.$@"; }
setting_value() {
    qdbus6 org.sora.Settings1 /SettingsTest org.freedesktop.DBus.Properties.Get org.sora.Settings1 "$1"
}
if [[ -x ./musubi-test ]]; then
    ./musubi-test --ignored --exact sora::tests::settings_in_private_session
fi
setting_value numbered | grep -qx false
settings setNumbered true
setting_value numbered | grep -qx true
settings setNumbered false
wallpaper() { qdbus6 org.sora.Settings1 /org/sora/Settings org.sora.Settings1.SetWallpaper "$1"; }
settings clockFormat true true
setting_value twelveHour | grep -qx true
setting_value seconds | grep -qx true
wallpaper dawn | grep -qx true
capture aube
wallpaper "$HOME/check.sh" | grep -qx false
setting_value wallpaper | grep -qx dawn
wallpaper "$HOME/desktop.png" | grep -qx true
setting_value wallpaper | grep -Fxq "$HOME/desktop.png"
wallpaper slate | grep -qx true
# Dossier Fonds d'écran (Musubi) : ajout par copie, sans doublon, liste, choix, image illisible refusée.
wreq() { qdbus6 org.sora.Settings1 /org/sora/Settings org.sora.Settings1.Request "$1"; }
wget() { /usr/bin/python3 -I -c 'import json,sys; v=json.loads(sys.argv[1])[sys.argv[2]]; print("\n".join(v) if isinstance(v,list) else v)' "$(wreq '{"key":"read"}')" "$1"; }
wdir=$(wget wallpaperDir)
[[ -d $wdir && $wdir == */"Fonds d'écran" ]]
wreq "{\"key\":\"addWallpaper\",\"value\":\"$HOME/desktop.png\"}" >/dev/null
[[ -f "$wdir/desktop.png" && $(wget wallpaper) == "$wdir/desktop.png" ]]
wreq "{\"key\":\"addWallpaper\",\"value\":\"$HOME/desktop.png\"}" >/dev/null
[[ ! -e "$wdir/desktop (2).png" ]]
cp "$HOME/aube.png" "$wdir/aube.png"
[[ $(wget wallpapers | tr '\n' '|') == "$wdir/aube.png|$wdir/desktop.png|" ]]
[[ $(wget scenes | grep -c . ) -ge 1 ]]
wreq "{\"key\":\"wallpaper\",\"value\":\"$wdir/aube.png\"}" >/dev/null
[[ $(wget wallpaper) == "$wdir/aube.png" ]]
wreq "{\"key\":\"addWallpaper\",\"value\":\"$HOME/check.sh\"}" >/dev/null
[[ $(wget wallpaper) == "$wdir/aube.png" && -n $(wget error) ]]
if [[ -x "$HOME/capture-musubi" ]]; then
    # Image en portrait (hors liste vérifiée ci-dessus) : vignette recadrée en 16:9.
    /usr/bin/python3 -I -c 'import sys; from PIL import Image; Image.open(sys.argv[1]).crop((500,0,900,720)).save(sys.argv[2])' \
        "$HOME/aube.png" "$wdir/portrait.png" 2>/dev/null || true
    MUSUBI_CAPTURE_FULL=1 "$HOME/capture-musubi" --sora desktop && mv musubi-desktop.png musubi-fonds.png
fi
echo "SORA_WALLPAPER_OK" >&2
settings defaults
setting_value wallpaper | grep -qx night
setting_value seconds | grep -qx false
setting_value twelveHour | grep -qx false
settings openMusubi inconnu | grep -qx false
if [[ -x "$HOME/bin/musubi" ]]; then
    for page in desktop connections screens input sound ""; do
        settings openMusubi "$page" | grep -qx true
        if [[ $page == desktop ]]; then sleep .45; capture musubi-bureau; fi
        file="musubi-${page:-centre}.png"
        for i in {1..100}; do test -s "$file" && break; sleep .1; done
        test -s "$file"
        sleep .2
    done
fi
apps() { qdbus6 org.sora.Probe /AppTest "org.sora.Applications.$@"; }
# Nom d'application pour l'îlot : identifiant Wayland -> nom de la fiche.
[[ $(apps nameFor firefox-esr) == "$(grep -m1 '^Name=' /usr/share/applications/firefox-esr.desktop | cut -d= -f2)" ]]
[[ -z $(apps nameFor sora-sample-0) ]]
echo "SORA_APP_NAME_OK" >&2
# Mado : progression publiée comme le font Firefox ou Chromium (LauncherEntry), sans adaptation.
mdesc() { qdbus6 org.sora.Probe /Mado org.sora.Mado1.Describe; }
# Émetteur vivant, comme une vraie application : Mado retire la progression d'un émetteur disparu.
mkfifo launcher-in
python3 -c '
import sys
from gi.repository import Gio, GLib
bus = Gio.bus_get_sync(Gio.BusType.SESSION)
for line in sys.stdin:
    bus.emit_signal(None, "/com/canonical/unity/launcherentry/1", "com.canonical.Unity.LauncherEntry", "Update",
                    GLib.Variant.parse(None, line.strip()))
    bus.flush_sync()
' <launcher-in &
launcher_pid=$!
exec 7>launcher-in
launcher() { echo "(\"application://sora-test.desktop\", $1)" >&7; }
launcher "{'progress': <0.4>, 'progress-visible': <true>}"
for i in {1..40}; do mdesc | grep -q '"title":"Zéphyr Sora"' && break; sleep .1; done
mdesc | grep -q '"progress":0.4' || { echo "Mado : $(mdesc)" >&2; false; }
capture mado-activite
launcher "{'progress-visible': <false>}"
for i in {1..40}; do [[ $(mdesc) == "{}" ]] && break; sleep .1; done
[[ $(mdesc) == "{}" ]]
# Application fermée en pleine progression : l'activité disparaît avec elle.
launcher "{'progress': <0.7>, 'progress-visible': <true>}"
for i in {1..40}; do mdesc | grep -q '"progress":0.7' && break; sleep .1; done
mdesc | grep -q '"progress":0.7'
exec 7>&-
wait "$launcher_pid"
for i in {1..40}; do [[ $(mdesc) == "{}" ]] && break; sleep .1; done
[[ $(mdesc) == "{}" ]]
echo "SORA_MADO_OK" >&2
toggle() { qdbus6 org.sora.Probe /Applications org.sora.Applications.toggle; }
toggle
apps search zePhYr
apps matchCount | grep -qx 1
apps start sora-hidden.desktop | grep -qx false
test ! -e "Lancement réussi"
apps start sora-test.desktop | grep -qx true
for i in {1..30}; do test -e "Lancement réussi" && break; sleep .1; done
test -e "Lancement réussi"
mv .local/share/applications/sora-test.desktop sora-test.fixture
toggle
apps search motintrouvablexyz
apps matchCount | grep -qx 0
toggle
toggle
for item in firefox-esr org.inkscape.Inkscape; do
    if test -f "/usr/share/applications/$item.desktop"; then apps pin "$item.desktop"; fi
done
capture applications
# Thème clair par l'API de session utilisée par Musubi : shell à chaud, theme.conf,
# qt6ct (palette Sora seulement) et GTK (gsettings), puis retour au sombre.
mkdir -p .config/qt6ct
printf '[Appearance]\ncolor_scheme_path=/usr/lib/sora/share/qt6ct/colors/Sora-sombre.conf\n' > .config/qt6ct/qt6ct.conf
theme() { qdbus6 org.sora.Settings1 /org/sora/Settings org.sora.Settings1.Request "{\"key\":\"dark\",\"value\":$1}"; }
printf '[KDE]\nSingleClick=false\n' > .config/kdeglobals
theme false | grep -q '"dark":false'
grep -qx 'ColorScheme=SoraClair' .config/kdeglobals && grep -qx '\[Colors:Window\]' .config/kdeglobals
grep -qx 'SingleClick=false' .config/kdeglobals
grep -qx 'dark=false' .config/sora/theme.conf
sleep .4
capture applications-clair
grep -q 'Sora-clair.conf' .config/qt6ct/qt6ct.conf
if [[ -x "$HOME/bin/musubi" ]]; then
    # Musubi sans thème forcé : il suit theme.conf (clair) et montre le choix « Clair ».
    DBUS_SYSTEM_BUS_ADDRESS="unix:path=$HOME/missing-system-bus" MUSUBI_CAPTURE="$HOME/musubi-clair.png" \
        MUSUBI_CAPTURE_DELAY=1500 timeout 30 "$HOME/bin/musubi" --sora desktop
    test -s musubi-clair.png
    /usr/bin/python3 -I -c "
from PIL import Image, ImageStat
m = ImageStat.Stat(Image.open('musubi-clair.png').convert('L')).mean[0]
print('musubi clair', round(m)); assert m > 170" >&2
fi
if command -v gsettings >/dev/null; then echo "gtk : $(gsettings get org.gnome.desktop.interface color-scheme)" >&2; fi
/usr/bin/python3 -I - <<'EOF'
from PIL import Image, ImageStat
for name, light in (("applications", False), ("applications-clair", True)):
    im = Image.open(name + ".png").convert("L")
    top = ImageStat.Stat(im.crop((30, 14, 100, 42))).mean[0]
    launcher = ImageStat.Stat(im.crop((420, 120, 860, 140))).mean[0]
    print(name, round(top), round(launcher))
    assert (top > 170 and launcher > 200) if light else (top < 90 and launcher < 90)
EOF
theme true | grep -q '"dark":true'
if grep -q 'Colors:\|ColorScheme' .config/kdeglobals; then echo "kdeglobals : couleurs claires restées" >&2; exit 1; fi
grep -qx 'SingleClick=false' .config/kdeglobals
grep -q 'Sora-sombre.conf' .config/qt6ct/qt6ct.conf
if command -v gsettings >/dev/null; then
    # Boutons des applications GTK posés par le shell au démarrage (défaut GNOME : fermer seul).
    buttons=$(gsettings get org.gnome.desktop.wm.preferences button-layout)
    echo "boutons gtk : $buttons" >&2
    [[ $buttons == "'appmenu:minimize,maximize,close'" ]]
fi
echo "SORA_THEME_OK" >&2
# Centre de contrôle (îlot de droite). Page Son (faux pactl) : choix de la sortie et du micro.
cc() { qdbus6 org.sora.Probe /ControlCenter org.sora.ControlCenter."$@"; }
ccget() { /usr/bin/python3 -I -c 'import json,sys; print(json.loads(sys.argv[1])[sys.argv[2]])' "$(cc describe)" "$1"; }
sound() { qdbus6 org.sora.Probe /AudioTest "$@"; }
toggle  # ferme la grille d'applications
cc show son
sleep .4
[[ $(ccget open) == True && $(ccget page) == son ]]
sound choose true alsa_output.hdmi | grep -qx true
grep -qx alsa_output.hdmi pactl-sink
sound choose false alsa_input.usb | grep -qx true
grep -qx alsa_input.usb pactl-source
sound choose false alsa_input.analog | grep -qx false   # rien de branché : absent de la liste
sound choose true alsa_output.inconnu | grep -qx false
capture son
qdbus6 org.sora.Probe /Applications org.sora.Applications.toggle
[[ $(ccget open) == False ]]   # la grille d'applications (rouverte) ferme le panneau
qdbus6 org.sora.Probe /Applications org.sora.Applications.toggle
echo "SORA_SOUND_OK" >&2
# Page principale : lecture en cours (faux lecteur MPRIS), luminosité (faux rétroéclairage),
# ne pas déranger (mako), puis ouverture et fermeture par de vrais clics sur l'îlot.
./fake-mpris "$HOME/mpris.log" &
mpris=$!
sleep .6
cc show ""
sleep .5
ccget media | grep -q "Nuages d'hiver"
ccget media | grep -q "'playing': True"
ccget media | grep -q "Orchestre de test, Sora"
[[ $(ccget brightness) == 50 ]]
capture centre-controle
cc mediaCommand PlayPause
sleep .5
grep -qx PlayPause mpris.log
ccget media | grep -q "'playing': False"
cc mediaCommand Next
sleep .5
ccget media | grep -q "Ciel clair"
cc mediaCommand Rien; [[ $(wc -l < mpris.log) == 2 ]]
kill $mpris; wait $mpris 2>/dev/null || true
sleep .5
[[ $(ccget media) == "{}" ]]
cc setBrightness 40
grep -qx 102 backlight/essai/brightness
[[ $(ccget brightness) == 40 ]]
if [[ -n ${mako_pid:-} ]]; then
    cc request '{"key":"doNotDisturb","value":true}'
    makoctl mode | grep -qx do-not-disturb
    [[ $(ccget doNotDisturb) == True ]]
    capture centre-controle-silence
    cc request '{"key":"doNotDisturb","value":false}'
    ! makoctl mode | grep -qx do-not-disturb
    [[ $(ccget doNotDisturb) == False ]]
fi
# Tomo (faux service) : tuile à côté de Zen, page des suggestions, réponse et pause.
# L'application active n'est transmise qu'à un abonné (capteur facultatif de Tomo).
tomotest() { qdbus6 org.sora.Probe /TomoTest "$@"; }
tomoget() { /usr/bin/python3 -I -c 'import json,sys; print(json.loads(sys.argv[1])[sys.argv[2]])' "$(tomotest describe)" "$1"; }
watchers() { qdbus6 org.sora.Probe /ActiveApplication org.sora.ActiveApplication1.Watchers; }
[[ $(tomoget present) == False ]]
[[ $(watchers) == 0 ]]
: > tomo.log
./fake-tomo "$HOME/tomo.log" watch &
tomo_pid=$!
for i in {1..40}; do [[ $(tomoget present) == True ]] && break; sleep .2; done
[[ $(tomoget present) == True ]] || { echo "Tomo : service d'essai non vu par le shell" >&2; exit 1; }
[[ $(watchers) == 1 ]]
grep -q '^app ' tomo.log
echo "Tomo : application active à l'abonnement « $(grep '^app ' tomo.log | head -1 | cut -c5-) »" >&2
cc show ""; sleep .6
capture centre-controle-tomo
cc setPage tomo; sleep .5
capture centre-controle-tomo-page
tomotest respond 8 non
for i in {1..20}; do grep -qx 'Respond 8 non' tomo.log && break; sleep .2; done
grep -qx 'Respond 8 non' tomo.log
for i in {1..20}; do [[ $(tomoget suggestions) == 1 ]] && break; sleep .2; done
[[ $(tomoget suggestions) == 1 ]] || { echo "Tomo : suggestion répondue encore affichée" >&2; exit 1; }
capture centre-controle-tomo-reponse
cc setPage ""; sleep .4
if [[ -x "$HOME/sora-pointer" ]]; then
    # Clic sur la partie gauche de la tuile Tomo (deuxième colonne, sous Ne pas déranger).
    printf 'move 1130 166\nwait 250\ndown\nwait 50\nup\nwait 700\n' | "$HOME/sora-pointer"
    grep -qx 'Pause 60' tomo.log || { echo "Tomo : la tuile n'a pas mis en pause" >&2; exit 1; }
    for i in {1..20}; do [[ $(tomoget mode) == pause ]] && break; sleep .2; done
    [[ $(tomoget mode) == pause ]]
    capture centre-controle-tomo-pause
    printf 'move 1130 166\nwait 250\ndown\nwait 50\nup\nwait 700\n' | "$HOME/sora-pointer"
    grep -qx 'Resume' tomo.log || { echo "Tomo : la tuile n'a pas repris" >&2; exit 1; }
fi
kill $tomo_pid; wait $tomo_pid 2>/dev/null || true
for i in {1..20}; do [[ $(tomoget present) == False ]] && break; sleep .2; done
[[ $(tomoget present) == False ]] || { echo "Tomo : tuile encore là après l'arrêt du service" >&2; exit 1; }
for i in {1..20}; do [[ $(watchers) == 0 ]] && break; sleep .2; done
[[ $(watchers) == 0 ]] || { echo "Tomo : abonnement à l'application active resté après l'arrêt" >&2; exit 1; }
echo "SORA_TOMO_OK" >&2
cc close
[[ $(ccget open) == False ]]
# Surfaces surgissantes du shell : type « utilitaire » pour KWin, donc sans l'effet Échelle
# (agrandissement depuis le centre de l'écran, qui faisait arriver les menus en biais).
sleep .5
cc show ""
sleep .1
for i in 1 2 3 4 5 6; do WAYLAND_DISPLAY=$(cat parent) grim "ouverture-$i.png"; done
sleep .5
printf 'for (const w of workspace.stackingOrder) if (w.resourceClass === "sora-probe" && w.width === 1280 && w.height === 720 && w.layer !== undefined) print("SORA_POPUP_TYPE", w.normalWindow, w.dialog, w.utility, w.popupWindow, w.skipTaskbar)\n' > popuptype.js
script popuptype
sleep .5
grep "SORA_POPUP_TYPE" log | tail -4 >&2
# Le centre de contrôle ouvert est utilitaire ; seul le fond plein écran reste « normal ».
grep -q "SORA_POPUP_TYPE false false true false true" log
[[ $(grep "SORA_POPUP_TYPE true" log | sort -u | wc -l) -le 1 ]]
cc close
if [[ -x "$HOME/sora-pointer" ]]; then
    # Infobulle d'un bouton de l'îlot (Zen, 3e depuis la droite) : capture à vérifier à l'œil.
    printf 'move %s 28\nwait 1200\n' $((1280 - 26 - 17 - 68)) | "$HOME/sora-pointer"
    capture infobulle-ilot
    # Icône réseau de l'îlot : 5e bouton depuis la droite (34 px chacun, marge 26 px).
    printf 'move %s 28\nwait 250\ndown\nwait 50\nup\nwait 600\n' $((1280 - 26 - 153)) | "$HOME/sora-pointer"
    [[ $(ccget open) == True ]] || { echo "centre de contrôle : clic sur l'îlot sans effet" >&2; exit 1; }
    printf 'move 300 500\nwait 250\ndown\nwait 50\nup\nwait 400\n' | "$HOME/sora-pointer"
    [[ $(ccget open) == False ]] || { echo "centre de contrôle : clic à côté sans effet" >&2; exit 1; }
    # Volume (faux wpctl) : clic aux trois quarts du curseur, puis l'icône coupe le son.
    cc show ""; sleep .5
    printf 'move %s 233\nwait 250\ndown\nwait 50\nup\nwait 900\n' $((954 + 192)) | "$HOME/sora-pointer"
    v=$(cat wpctl-volume)
    (( v >= 70 && v <= 80 )) || { echo "centre de contrôle : volume $v après le clic" >&2; exit 1; }
    capture centre-controle-volume
    printf 'move 931 233\nwait 250\ndown\nwait 50\nup\nwait 900\n' | "$HOME/sora-pointer"
    [[ $(cat wpctl-muted) == 1 ]] || { echo "centre de contrôle : son non coupé" >&2; exit 1; }
    echo "centre de contrôle : volume $v %, puis coupé" >&2
    cc close
    # Page Wi-Fi (faux nmcli, dans le PATH le temps de cet essai) : réseaux enregistrés et
    # proches, connexion à « Maison », puis Wi-Fi coupé par un clic sur la tuile.
    cp fake-nmcli term-bin/nmcli
    hw() { /usr/bin/python3 -I -c 'import json,sys; d=json.loads(sys.argv[1]); h=d["hardware"]; print(eval(sys.argv[2]))' "$(cc describe)" "$1"; }
    idle() { for i in {1..50}; do [[ $(hw "d['busy']") == False ]] && return 0; sleep .2; done; return 1; }
    cc show wifi
    for i in {1..60}; do [[ $(hw "len(h.get('available', []))") == 2 ]] && break; sleep .2; done
    [[ $(hw "[n['ssid'] for n in h['available']]") == "['Café de la gare', 'Voisins']" ]]
    [[ $(hw "[n['name'] for n in h['networks']]") == "['Maison']" ]]
    for i in {1..30}; do
        idle; cc request '{"key":"connect","wifi":true,"index":0,"value":true}'
        test -s nmcli-active && break; sleep .3
    done
    idle
    [[ $(hw "h['networks'][0]['connected']") == True ]]
    capture centre-controle-wifi
    cc setPage ""; sleep .3
    capture centre-controle-wifi-tuile
    idle
    printf 'move 960 98\nwait 250\ndown\nwait 50\nup\nwait 300\n' | "$HOME/sora-pointer"
    for i in {1..30}; do [[ $(cat nmcli-radio 2>/dev/null) == disabled ]] && break; sleep .2; done
    [[ $(cat nmcli-radio) == disabled ]] || { echo "centre de contrôle : Wi-Fi non coupé par la tuile" >&2; exit 1; }
    idle
    [[ $(hw "h['wifiOn']") == False ]]
    echo "centre de contrôle : Wi-Fi connecté à Maison, coupé par la tuile" >&2
    cc close
    rm -f term-bin/nmcli nmcli-radio nmcli-active
    # Clavier : Échap revient de la page Son à la page principale, puis ferme.
    cc show son; sleep .4
    printf 'press escape\nwait 40\nrelease escape\nwait 300\n' | "$HOME/sora-pointer"
    [[ $(ccget open) == True && $(ccget page) == "" ]]
    printf 'press escape\nwait 40\nrelease escape\nwait 300\n' | "$HOME/sora-pointer"
    [[ $(ccget open) == False ]]
    echo "centre de contrôle : clic sur l'îlot, clic à côté, Échap" >&2
fi
echo "SORA_CONTROL_OK" >&2
if [[ -f wifi-test ]]; then
    # Nouveau réseau par l'API de Musubi : oublier, rechercher, mauvais puis bon mot de passe.
    { read -r ssid; read -r password; } < wifi-test
    req() { qdbus6 org.sora.Settings1 /org/sora/Settings org.sora.Settings1.Request "$1"; }
    idle() {
        local s
        for i in {1..240}; do s=$(req '{"key":"read"}'); [[ $s == *'"busy":false'* ]] && break; sleep .25; done
        printf '%s' "$s" > state.json
    }
    pick() { /usr/bin/python3 -I -c "
import json, sys
h = json.load(open('state.json'))['hardware']
print(next((i for i, n in enumerate(h.get(sys.argv[1]) or []) if n.get(sys.argv[2]) == sys.argv[3]), -1))" "$@"; }
    message() { /usr/bin/python3 -I -c "import json; print(json.load(open('state.json'))['message'])"; }
    req '{"key":"refresh"}' >/dev/null; idle
    n=$(pick networks name "$ssid")
    if (( n >= 0 )); then req "{\"key\":\"forget\",\"wifi\":true,\"index\":$n}" >/dev/null; idle; fi
    [[ $(pick networks name "$ssid") == -1 ]]
    req '{"key":"scan","wifi":true}' >/dev/null; idle
    n=$(pick available ssid "$ssid"); (( n >= 0 ))
    MUSUBI_CAPTURE_FULL=1 "$HOME/capture-musubi" --sora connections && mv musubi-connections.png musubi-proximite.png
    MUSUBI_CAPTURE_CLICK="rejoindre-$n" "$HOME/capture-musubi" --sora connections && mv musubi-connections.png musubi-motdepasse.png
    req "{\"key\":\"join\",\"index\":$n,\"value\":\"mauvais-mot-de-passe\"}" >/dev/null; idle
    echo "wifi mauvais : $(message)" >&2
    [[ $(message) == *"mot de passe refusé"* && $(pick networks name "$ssid") == -1 ]]
    n=$(pick available ssid "$ssid")
    req "{\"key\":\"join\",\"index\":$n,\"value\":\"$password\"}" >/dev/null; idle
    echo "wifi bon : $(message)" >&2
    [[ $(message) == "Connecté à « $ssid »." ]]
    /usr/bin/python3 -I -c "
import json
h = json.load(open('state.json'))['hardware']
assert any(n['name'] == '$ssid' and n['connected'] for n in h['networks'])"
    rm -f musubi-connections.png
    MUSUBI_CAPTURE_FULL=1 "$HOME/capture-musubi" --sora connections
    test -s musubi-connections.png
    echo "SORA_WIFI_OK" >&2
fi
if [[ -f bt-test ]]; then
    # Nouvel appareil Bluetooth par l'API de Musubi : oublier, rechercher, associer.
    read -r address < bt-test
    req() { qdbus6 org.sora.Settings1 /org/sora/Settings org.sora.Settings1.Request "$1"; }
    idle() {
        local s
        for i in {1..240}; do s=$(req '{"key":"read"}'); [[ $s == *'"busy":false'* ]] && break; sleep .25; done
        printf '%s' "$s" > state.json
    }
    pick() { /usr/bin/python3 -I -c "
import json, sys
h = json.load(open('state.json'))['hardware']
print(next((i for i, n in enumerate(h.get(sys.argv[1]) or []) if n.get(sys.argv[2]) == sys.argv[3]), -1))" "$@"; }
    message() { /usr/bin/python3 -I -c "import json; print(json.load(open('state.json'))['message'])"; }
    req '{"key":"refresh"}' >/dev/null; idle
    n=$(pick paired id "$address")
    if (( n >= 0 )); then req "{\"key\":\"forget\",\"wifi\":false,\"index\":$n}" >/dev/null; idle; fi
    [[ $(pick paired id "$address") == -1 ]]
    req '{"key":"scan","wifi":false}' >/dev/null; idle
    n=$(pick nearby id "$address"); (( n >= 0 ))
    MUSUBI_CAPTURE_FULL=1 "$HOME/capture-musubi" --sora connections && mv musubi-connections.png musubi-bluetooth.png
    start=$(date +%s)
    req "{\"key\":\"pair\",\"index\":$n}" >/dev/null; idle
    echo "bluetooth : $(message) en $(( $(date +%s) - start )) s" >&2
    [[ $(message) == "Appareil associé." && $(pick paired id "$address") != -1 ]]
    echo "SORA_BT_OK" >&2
fi
if test -f /usr/share/applications/firefox-esr.desktop; then
    grep -q 'pinned=.*firefox-esr.desktop' .config/Sora/Minato.conf
    apps search firefox
    capture recherche
fi
apps close
for item in firefox-esr org.inkscape.Inkscape; do
    if test -f "/usr/share/applications/$item.desktop"; then apps pin "$item.desktop"; fi
done
if grep -q '^pinned=.*firefox-esr.desktop' .config/Sora/Minato.conf; then exit 1; fi
control showHint "Musubi · Bureau et dock"
capture dock-hint
control customize 0 false false
grep -qx 'indicators=false' .config/Sora/Minato.conf
capture compact
control customize 2 true true
grep -qx 'size=2' .config/Sora/Minato.conf
grep -qx 'solid=true' .config/Sora/Minato.conf
control resetDock
grep -qx 'size=1' .config/Sora/Minato.conf
grep -qx 'solid=false' .config/Sora/Minato.conf
grep -qx 'indicators=true' .config/Sora/Minato.conf
control launch 0
capture hako
control launch 1
sleep .5
cat >place.js <<'JS'
for (const w of workspace.stackingOrder) {
    print("SORA_SURFACE", w.resourceClass, w.caption, w.skipTaskbar, w.x, w.y, w.width,w.height)
    if (w.caption === "Hako") w.frameGeometry = {x: 118,y: 102,width: 632,height: 410}
    if (w.caption === "Kagami") w.frameGeometry = {x: 628,y: 247,width: 548,height: 350}
}
JS
script place
capture windows
grep -F "SORA_SURFACE sora-probe  true 0 0 1280 144" log
grep -F "SORA_SURFACE sora-probe  true 408 636 463 84" log
dockWidth=463
if test -f /usr/share/applications/firefox-esr.desktop; then
    apps pin firefox-esr.desktop
    dockWidth=526
    sleep .25
fi
control overview
capture overview
grep -F "SORA_VIEW 1280 720 2 $dockWidth 84" log
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.activeEffects | grep -qx soraoverview
sleep .55
capture preview
for i in {1..70}; do grep -q SORA_APPLIED log && break; sleep .1; done
capture applied
grep -F "SORA_APPLIED 0,56,853,580 853,56,427,580" log
if [[ $dockWidth != 400 ]]; then apps pin firefox-esr.desktop; fi
control launch 2
sleep .55
qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
for name in Hako Kagami Fude; do grep -q "$name" snapshot.json; done
grep -q '"name":"sora-sample-0"' snapshot.json
# Activation native : Hako doit devenir la fenêtre active.
hako=$(grep -o '"id":"[^"]*","name":"sora-sample-0"' snapshot.json | cut -d'"' -f4)
qdbus6 org.sora.Probe /Panel org.sora.Probe.activateWindow "$hako"
for i in {1..30}; do
    qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
    grep -q '"active":true,"id":"'"$hako"'"' snapshot.json && break
    sleep .1
done
grep -q '"active":true,"id":"'"$hako"'"' snapshot.json
echo "SORA_NATIVE_ACTIVATE_OK" >&2
# Clic sur l'application active : réduction, Hako n'est plus active.
qdbus6 org.sora.Probe /Panel org.sora.Probe.minimizeWindow "$hako"
for i in {1..30}; do
    qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
    grep -q '"active":true,"id":"'"$hako"'"' snapshot.json || break
    sleep .1
done
! grep -q '"active":true,"id":"'"$hako"'"' snapshot.json
echo "SORA_NATIVE_MINIMIZE_OK" >&2
# Zen avec les fenêtres ouvertes : il ne doit rester que le paysage.
qdbus6 org.sora.Probe /Zen org.sora.Zen.toggle
sleep 1.2
capture zen-fenetres
qdbus6 org.sora.Probe /Zen org.sora.Zen.toggle
sleep .6
/usr/bin/python3 -I - <<'PY'
from PIL import Image, ImageChops
a, b = (Image.open(f + ".png").convert("L") for f in ("zen", "zen-fenetres"))
diff = ImageChops.difference(a, b).point(lambda v: 255 if v > 40 else 0)
assert sum(diff.histogram()[255:]) < 2000, "Zen : des fenêtres restent visibles"
PY
echo "SORA_ZEN_WINDOWS_OK" >&2
# AppImage réel facultatif (SORA_APPIMAGE) : ajout aux applications puis lancement.
if [[ -f appimage-under-test ]]; then
    name=$(env -u SORA_SAMPLE_HOME ./sora-sample --integrate "$HOME/appimage-under-test")
    id=$(basename "$(grep -l '^X-AppImage-Path=' .local/share/applications/*.desktop | head -1)")
    appq() { qdbus6 org.sora.Probe /AppTest "org.sora.Applications.$@"; }
    qdbus6 org.sora.Probe /Applications org.sora.Applications.toggle  # recharge le catalogue
    appq search "$name"
    [[ $(appq matchCount) -ge 1 ]]
    appq start "$id"
    appq close
    for i in {1..80}; do
        qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
        [[ $(grep -o '"id"' snapshot.json | wc -l) -ge 4 ]] && break
        sleep .25
    done
    cat snapshot.json >&2
    [[ $(grep -o '"id"' snapshot.json | wc -l) -ge 4 ]]
    sleep 2
    capture appimage
    wm=$(grep -o '"name":"[^"]*","title":"'"$name"'"' snapshot.json | cut -d'"' -f4)
    [[ $(appq nameFor "$wm") == "$name" ]]
    echo "SORA_APPIMAGE_LAUNCH_OK $name $id $wm" >&2
    gid=$(grep -o '"id":"[^"]*","name":"'"$wm"'"' snapshot.json | cut -d'"' -f4)
    qdbus6 org.sora.Probe /Panel org.sora.Probe.closeWindow "$gid"
    for i in {1..40}; do
        qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot | grep -q "$wm" || break
        sleep .25
    done
    ! qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot | grep -q "$wm"
    echo "SORA_APPIMAGE_CLOSED" >&2
fi
# Hako gestionnaire par défaut des dossiers : gio open d'un dossier ouvre une nouvelle fenêtre Hako.
sed -e "s|^Exec=.*|Exec=$HOME/sora-sample 0 %U|" -e "/^StartupWMClass/d" hako.desktop > .local/share/applications/org.sora.Hako.desktop
cp sora-mimeapps.list .config/sora-mimeapps.list
[[ $(XDG_CURRENT_DESKTOP=Sora gio mime inode/directory | head -1) == *org.sora.Hako.desktop* ]]
hakos() { grep -o '"id":"[^"]*","name":"sora-sample-0"' "$1" | cut -d'"' -f4 | sort; }
qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
known=$(hakos snapshot.json)
before=$(grep -o '"name":"sora-sample-0"' snapshot.json | wc -l)
env -u QT_WAYLAND_SHELL_INTEGRATION gio open "$HOME/home/Documents"
for i in {1..40}; do
    qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
    [[ $(grep -o '"name":"sora-sample-0"' snapshot.json | wc -l) -gt $before ]] && break
    sleep .25
done
[[ $(grep -o '"name":"sora-sample-0"' snapshot.json | wc -l) -gt $before ]]
sleep 1.5
capture hako-dossier
# Fermer la fenêtre ouverte par gio, qu'elle soit déjà active ou non (activation asynchrone).
# Une demande de fermeture envoyée avant que KWin ait placé la fenêtre (rect nul) est perdue :
# attendre sa géométrie, puis vérifier qu'elle a bien disparu.
hid=$(comm -13 <(echo "$known") <(hakos snapshot.json) | head -1)
[[ -n $hid ]]
placed() { grep -q '"id":"'"$hid"'","name":"sora-sample-0","rect":\[[0-9]*,[0-9]*,[1-9]' snapshot.json; }
for i in {1..40}; do
    qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
    placed && break
    sleep .1
done
placed || { echo "Hako par défaut : fenêtre $hid jamais placée" >&2; exit 1; }
qdbus6 org.sora.Probe /Panel org.sora.Probe.closeWindow "$hid"
for i in {1..40}; do
    qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
    grep -q "$hid" snapshot.json || break
    sleep .1
done
if grep -q "$hid" snapshot.json; then echo "Hako par défaut : fenêtre $hid toujours ouverte" >&2; exit 1; fi
sleep .5
echo "SORA_HAKO_DEFAULT_OK" >&2
# Application Terminal=true : GLib passe par xdg-terminal-exec, donc par Kotoba.
printf '%s\n' '[Desktop Entry]' 'Type=Application' 'Name=Essai terminal' 'Terminal=true' \
    "Exec=sh -c 'echo \"\$TERM_PROGRAM \$EDITOR\" > $HOME/terminal-ok; sleep 2'" \
    > .local/share/applications/sora-terminal-test.desktop
qdbus6 org.sora.Probe /Applications org.sora.Applications.toggle
qdbus6 org.sora.Probe /AppTest org.sora.Applications.start sora-terminal-test.desktop
qdbus6 org.sora.Probe /AppTest org.sora.Applications.close || true
for i in {1..40}; do [[ -s terminal-ok ]] && break; sleep .25; done
echo "terminal : $(cat terminal-ok)" >&2
[[ $(cat terminal-ok) == "Kotoba nano" ]]
sleep 2.5
echo "SORA_TERMINAL_OK" >&2
# Touche Super seule (clavier simulé par EIS) : vue des fenêtres à la GNOME. Super l'ouvre,
# Super la referme (l'effet anime le retour) ; une frappe ouvre la grille avec le texte ;
# Tab puis Entrée active une fenêtre ; Super+A ouvre la grille sans la vue.
if [[ -x "$HOME/sora-pointer" ]]; then
    overview_on() { qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.activeEffects | grep -qx soraoverview; }
    keys() { printf '%s\n' "$@" | "$HOME/sora-pointer"; }
    super() { keys 'press meta' 'wait 80' 'release meta' 'wait 700'; }
    appprop() { qdbus6 org.sora.Probe /AppTest org.freedesktop.DBus.Properties.Get org.sora.Applications "$1"; }
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect soraoverview
    sleep .3
    super; overview_on || { echo "super : vue non ouverte" >&2; exit 1; }
    [[ $(qdbus6 org.sora.Probe /Test org.freedesktop.DBus.Properties.Get org.sora.DesktopTest overview) == true ]] ||
        { echo "super : le bureau ignore la vue" >&2; exit 1; }
    capture super
    super; if overview_on; then echo "super : vue non refermée" >&2; exit 1; fi
    [[ $(qdbus6 org.sora.Probe /Test org.freedesktop.DBus.Properties.Get org.sora.DesktopTest overview) == false ]]
    echo "super : ouvre et referme" >&2
    super; overview_on
    keys 'press a' 'wait 40' 'release a' 'wait 700'
    if overview_on; then echo "super : la frappe ne ferme pas la vue" >&2; exit 1; fi
    hstate() { qdbus6 org.sora.Probe /Hoshi org.sora.Hoshi.describe; }
    hstate | grep -q '"open":true' && hstate | grep -q '"text":"a"' || { echo "super : Hoshi $(hstate)" >&2; exit 1; }
    [[ $(appprop opened) == false ]]
    capture super-recherche
    keys 'press escape' 'wait 40' 'release escape' 'wait 400'
    hstate | grep -q '"open":false'
    super; overview_on
    keys 'press tab' 'wait 40' 'release tab' 'wait 100' 'press enter' 'wait 40' 'release enter' 'wait 700'
    if overview_on; then echo "super : Entrée n'active pas" >&2; exit 1; fi
    keys 'press meta' 'wait 60' 'press a' 'wait 60' 'release a' 'wait 60' 'release meta' 'wait 900'
    capture super-a
    if overview_on; then echo "super+a : vue ouverte à tort" >&2; exit 1; fi
    [[ $(appprop opened) == true ]]
    keys 'press escape' 'wait 60' 'release escape' 'wait 500'
    echo "SORA_SUPER_OK" >&2
fi
# Clic droit sur une icône du dock (pointeur simulé) : menu avec les actions rapides de la
# fiche .desktop, Entrée lance la première, un clic hors du menu le ferme, « Retirer du dock ».
if [[ -x "$HOME/sora-pointer" ]]; then
    cat > .local/share/applications/sora-actions.desktop <<EOF
[Desktop Entry]
Type=Application
Name=Essai menu
Exec=/usr/bin/true
Icon=folder
Actions=ecrire;autre;

[Desktop Action ecrire]
Name=Écrire un fichier
Exec=/usr/bin/touch $HOME/action-ok

[Desktop Action autre]
Name=Autre action
Exec=/usr/bin/true
EOF
    toggle; toggle  # relit les fiches
    apps pin sora-actions.desktop
    grep -q '^pinned=.*sora-actions.desktop' .config/Sora/Minato.conf
    sleep .5
    printf 'for (const w of workspace.stackingOrder) if (w.height === 84) print("SORA_DOCKGEO", w.x, w.y, w.width, w.height)\n' > dockgeo.js
    menu() { qdbus6 org.sora.Probe /DockMenuTest org.sora.DockMenu.describe; }
    # Centre de l'icône n° $1 du dock de l'écran principal ; sans argument, l'application d'essai.
    # Mesure répétée jusqu'à deux relevés identiques (le dock s'anime quand il change de taille).
    # Mesure du dock jusqu'à deux lectures égales ; avec $from (géométrie d'avant un
    # changement), attend aussi qu'elle ait changé.
    dockgeo() { grep SORA_DOCKGEO log | tail -1 | awk '{print $(NF-3), $(NF-2), $(NF-1), $NF}'; }
    center() {
        local before="" now
        for i in {1..20}; do
            script dockgeo; sleep .3
            now=$(dockgeo)
            [[ $now == "$before" && $now != "${from:-}" ]] && break
            before=$now
        done
        /usr/bin/python3 -I - "$(grep SORA_DOCKGEO log | tail -1)" "$(grep '^pinned=' .config/Sora/Minato.conf)" \
        "$(qdbus6 org.sora.Probe /OutputTest org.sora.OutputTest.describe)" "${1:-}" <<'PY2'
import json, sys
x, y, w, h = map(float, sys.argv[1].split()[-4:])
pins = [p.strip() for p in sys.argv[2].split("=", 1)[1].split(",")]
icons = next(o["icons"] for o in json.loads(sys.argv[3]).values() if o["main"])
slot = int(sys.argv[4]) if sys.argv[4] else 4 + pins.index("sora-actions.desktop")
if slot < 0: slot += icons  # depuis la fin : -1 Session, -2 Activités
print(round(x + 10 + (w - 20) / icons * (slot + .5)), round(y + h / 2))
PY2
    }
    read -r cx cy < <(center)
    rclick() { "$HOME/sora-pointer" <<EOF
move $cx $cy
wait 200
rdown
wait 60
rup
wait 500
EOF
    }
    keys() { printf '%s\n' "$@" | "$HOME/sora-pointer"; }
    rm -f action-ok
    rclick
    echo "menu du dock : $(menu)" >&2
    menu | grep -q '"open":true' || { echo "menu du dock : non ouvert" >&2; exit 1; }
    menu | grep -q '"name":"Écrire un fichier"'
    menu | grep -q '"pinnable":true' && menu | grep -q '"pinned":true'
    capture menu-dock
    keys 'press enter' 'wait 40' 'release enter' 'wait 600'
    menu | grep -q '"open":false'
    for i in {1..30}; do test -e action-ok && break; sleep .1; done
    test -e action-ok || { echo "menu du dock : action non lancée" >&2; exit 1; }
    rclick
    menu | grep -q '"open":true'
    printf 'move 200 300\nwait 100\ndown\nwait 40\nup\nwait 400\n' | "$HOME/sora-pointer"
    menu | grep -q '"open":false' || { echo "menu du dock : clic extérieur sans effet" >&2; exit 1; }
    rclick
    from=$(dockgeo)
    keys 'press down' 'wait 40' 'release down' 'wait 60' 'press down' 'wait 40' 'release down' 'wait 60' \
         'press enter' 'wait 40' 'release enter' 'wait 600'
    if grep -q '^pinned=.*sora-actions.desktop' .config/Sora/Minato.conf; then echo "menu du dock : toujours épinglé" >&2; exit 1; fi
    menu | grep -q '"open":false'
    rm .local/share/applications/sora-actions.desktop
    # Hako (icône fixe n° 1, fenêtre ouverte) : pas d'épinglage, « Fermer la fenêtre » proposé.
    read -r cx cy < <(center 1)  # après le rétrécissement du dock
    from=""
    rclick
    echo "menu de Hako : $(menu)" >&2
    if ! menu | grep -q '"open":true'; then
        capture echec-menu-hako
        echo "menu de Hako : non ouvert, épinglés « $(grep '^pinned=' .config/Sora/Minato.conf) »" >&2
        # État du dock côté shell (QML) face à la géométrie vue par KWin.
        echo "menu de Hako : dock du shell $(qdbus6 org.sora.Probe /OutputTest org.sora.OutputTest.describe), KWin $(dockgeo)" >&2
    fi
    menu | grep -q '"open":true' && menu | grep -q '"pinnable":false'
    menu | grep -q '"windows":\[{"active"'
    menu | grep -q '"name":"Téléchargements"'
    capture menu-dock-hako
    keys 'press escape' 'wait 40' 'release escape' 'wait 400'
    menu | grep -q '"open":false'
    # Activités (Kioku) : bouton avant Session ; mémoriser au clavier, rappeler par Entrée, annuler.
    kio() { qdbus6 org.sora.Probe /Kioku org.sora.Kioku.Describe; }
    read -r cx cy < <(center -2)
    lclick() { printf 'move %s %s\nwait 200\ndown\nwait 50\nup\nwait 500\n' "$cx" "$cy" | "$HOME/sora-pointer"; }
    lclick
    menu | grep -q '"kioku":true' || { echo "activités : menu non ouvert ($(menu))" >&2; exit 1; }
    capture menu-activites
    keys 'press enter' 'wait 40' 'release enter' 'wait 300'
    menu | grep -q '"open":true'
    capture activites-nom
    keys 'press t' 'release t' 'press e' 'release e' 'press s' 'release s' 'press t' 'release t' 'wait 100' \
         'press enter' 'wait 40' 'release enter' 'wait 800'
    menu | grep -q '"open":false'
    kio | grep -q '"name":"test"' || { echo "activités : non mémorisée ($(kio))" >&2; exit 1; }
    grep -q '"name": *"test"' .config/Sora/Kioku.json
    lclick
    capture menu-activites-liste
    keys 'press enter' 'wait 40' 'release enter' 'wait 800'
    kio | grep -q '"canUndo":true' || { echo "activités : rappel sans effet ($(kio))" >&2; exit 1; }
    lclick
    keys 'press down' 'wait 40' 'release down' 'wait 60' 'press down' 'wait 40' 'release down' 'wait 60' \
         'press enter' 'wait 40' 'release enter' 'wait 800'
    kio | grep -q '"canUndo":false' || { echo "activités : annulation sans effet ($(kio))" >&2; exit 1; }
    echo "SORA_KIOKU_DOCK_OK" >&2
    echo "SORA_DOCK_MENU_OK" >&2
fi
# Dispositions depuis la fenêtre : offer() (appelé par la décoration au survol d'agrandir)
# ouvre le menu sous le pointeur ; clic sur « Moitié gauche », puis Super+→ et Super+↑
# (tuilage rapide de KWin), puis « Agrandir » par le menu ; fermeture différée par withdraw().
if [[ -x "$HOME/sora-pointer" ]]; then
    cat > snapgeo.js <<'JS'
for (const w of workspace.stackingOrder) if (w.caption === "Kagami") {
    const g = w.frameGeometry
    print("SORA_SNAPGEO", Math.round(g.x), Math.round(g.y), Math.round(g.width), Math.round(g.height))
}
JS
    kagami() { script snapgeo; sleep .3; grep SORA_SNAPGEO log | tail -1 | awk '{print $3, $4, $5, $6}'; }
    snapstate() { qdbus6 org.sora.Probe /Snap org.sora.Snap.describe; }
    snapopen() {
        for i in {1..30}; do snapstate | grep -q '"open":true' && return 0; sleep .1; done
        echo "dispositions : menu non ouvert ($(snapstate))" >&2; return 1
    }
    point() { printf 'move %s %s\nwait 250\n' "$1" "$2" | "$HOME/sora-pointer"; }
    tap() { printf 'move %s %s\nwait 250\ndown\nwait 50\nup\nwait 300\n' "$1" "$2" | "$HOME/sora-pointer"; }
    qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot > snapshot.json
    kid=$(grep -o '"id":"[^"]*","name":"sora-sample-1"' snapshot.json | cut -d'"' -f4)
    qdbus6 org.sora.Probe /Panel org.sora.Probe.activateWindow "$kid"
    sleep .4
    read -r kx ky kw kh < <(kagami)
    echo "dispositions : Kagami avant $kx $ky $kw $kh" >&2
    point $((kx + kw / 2)) $((ky + kh / 2))
    qdbus6 org.sora.Probe /Snap org.sora.Snap.offer
    snapopen
    snapstate | grep -q "\"target\":\"$kid\"" || { echo "dispositions : mauvaise fenêtre $(snapstate)" >&2; exit 1; }
    read -r mx my < <(snapstate | /usr/bin/python3 -I -c 'import json,sys; d=json.load(sys.stdin); print(d["x"], d["y"])')
    point $((mx + 12 + 22)) $((my + 12 + 28))
    capture dispositions
    tap $((mx + 12 + 22)) $((my + 12 + 28))
    sleep .6
    snapstate | grep -q '"open":false'
    read -r kx ky kw kh < <(kagami)
    echo "dispositions : moitié gauche $kx $ky $kw $kh" >&2
    [[ $kx == 0 && $kw == 640 ]] || { echo "dispositions : moitié gauche non appliquée" >&2; exit 1; }
    printf '%s\n' 'press meta' 'wait 40' 'press right' 'wait 40' 'release right' 'wait 40' 'release meta' 'wait 600' | "$HOME/sora-pointer"
    read -r kx ky kw kh < <(kagami)
    echo "dispositions : Super+→ $kx $ky $kw $kh" >&2
    [[ $kx == 640 && $kw == 640 ]] || { echo "dispositions : Super+→ sans effet" >&2; exit 1; }
    half=$kh
    printf '%s\n' 'press meta' 'wait 40' 'press up' 'wait 40' 'release up' 'wait 40' 'release meta' 'wait 600' | "$HOME/sora-pointer"
    read -r kx ky kw kh < <(kagami)
    echo "dispositions : Super+↑ $kx $ky $kw $kh" >&2
    [[ $kx == 640 && $kw == 640 && $kh -lt $half ]] || { echo "dispositions : quart non appliqué" >&2; exit 1; }
    point $((kx + kw / 2)) $((ky + kh / 2))
    qdbus6 org.sora.Probe /Snap org.sora.Snap.offer
    snapopen
    read -r mx my < <(snapstate | /usr/bin/python3 -I -c 'import json,sys; d=json.load(sys.stdin); print(d["x"], d["y"])')
    tap $((mx + 12 + 88 * 2 + 10 * 2 + 44)) $((my + 12 + 28))
    sleep .6
    read -r kx ky kw kh < <(kagami)
    echo "dispositions : agrandie $kx $ky $kw $kh" >&2
    [[ $kx == 0 && $kw == 1280 ]] || { echo "dispositions : agrandissement non appliqué" >&2; exit 1; }
    qdbus6 org.sora.Probe /Snap org.sora.Snap.offer
    snapopen
    qdbus6 org.sora.Probe /Snap org.sora.Snap.withdraw
    sleep .7
    snapstate | grep -q '"open":false' || { echo "dispositions : withdraw sans effet" >&2; exit 1; }
    printf 'for (const w of workspace.stackingOrder) if (w.caption === "Kagami") { w.setMaximize(false, false); w.tile = null }\n' > snapreset.js
    script snapreset
    sleep .5
    echo "SORA_SNAP_OK" >&2
fi
# Presse-papiers (Super+V) : copies réelles par wl-copy (texte, image, fichiers), panneau
# ouvert au clavier, élément remis dans le presse-papiers, reprise quand la source se ferme,
# épinglage enregistré, pause, effacement.
if [[ -x "$HOME/sora-pointer" ]] && command -v wl-copy >/dev/null; then
    clip() { qdbus6 org.sora.Probe /Clipboard org.sora.Clipboard.describe; }
    clipid() { clip | /usr/bin/python3 -I -c 'import json,sys; print(next(e["id"] for e in json.load(sys.stdin)["entries"] if e["text"] == sys.argv[1]))' "$1"; }
    has() { for i in {1..30}; do clip | grep -qF "$1" && return 0; sleep .1; done; echo "presse-papiers : « $1 » absent : $(clip)" >&2; return 1; }
    clip | grep -q '"available":true' || { echo "presse-papiers : protocole indisponible $(clip)" >&2; exit 1; }
    wl-copy "Premier texte"; has '"text":"Premier texte"'
    wl-copy "Second texte"; has '"text":"Second texte"'
    /usr/bin/python3 -I -c 'from PIL import Image; Image.new("RGB", (40, 20), (96, 155, 197)).save("clip.png")'
    wl-copy --type image/png < clip.png; has '"text":"Image 40 × 20"'
    printf 'file://%s/home/Documents/Lire%%20ici.txt\r\n' "$HOME" | wl-copy --type text/uri-list
    has '"kind":"files"'
    clip | grep -qF "home/Documents/Lire ici.txt"
    printf '%s\n' 'press meta' 'wait 40' 'press v' 'wait 40' 'release v' 'wait 40' 'release meta' 'wait 600' | "$HOME/sora-pointer"
    clip | grep -q '"open":true' || { echo "presse-papiers : Super+V sans effet" >&2; exit 1; }
    capture presse-papiers
    # Deuxième ligne (l'image) puis Entrée : l'image revient dans le presse-papiers.
    printf '%s\n' 'press down' 'wait 40' 'release down' 'wait 100' 'press enter' 'wait 40' 'release enter' 'wait 600' | "$HOME/sora-pointer"
    clip | grep -q '"open":false'
    wl-paste --list-types | grep -qx image/png || { echo "presse-papiers : image non remise ($(wl-paste --list-types | tr '\n' ' '))" >&2; exit 1; }
    qdbus6 org.sora.Probe /Clipboard org.sora.Clipboard.copy "$(clipid 'Premier texte')"
    sleep .4
    [[ $(wl-paste --no-newline) == "Premier texte" ]] || { echo "presse-papiers : collage « $(wl-paste) »" >&2; exit 1; }
    clip | /usr/bin/python3 -I -c 'import json,sys; assert json.load(sys.stdin)["entries"][0]["text"] == "Premier texte"'
    # Application source fermée : le shell reprend le dernier élément.
    wl-copy "Texte éphémère"; has '"text":"Texte éphémère"'
    pkill -x wl-copy; sleep .6
    [[ $(wl-paste --no-newline 2>/dev/null) == "Texte éphémère" ]] || { echo "presse-papiers : pas de reprise après fermeture" >&2; exit 1; }
    qdbus6 org.sora.Probe /Clipboard org.sora.Clipboard.pin "$(clipid 'Second texte')"
    [[ $(stat -c %a .local/share/sora/presse-papiers.json) == 600 ]] && grep -q 'Second texte' .local/share/sora/presse-papiers.json
    # Marque des gestionnaires de mots de passe (KeePassXC…) : jamais retenu.
    printf secret | wl-copy --type x-kde-passwordManagerHint; sleep .6
    if clip | grep -q '"text":"secret"'; then echo "presse-papiers : secret enregistré" >&2; exit 1; fi
    pkill -x wl-copy; sleep .4
    if wl-paste --list-types >/dev/null 2>&1; then
        echo "presse-papiers : une ancienne copie a remplacé la sélection protégée" >&2
        exit 1
    fi
    qdbus6 org.sora.Probe /Clipboard org.sora.Clipboard.setPaused true
    wl-copy "Pendant la pause"; sleep .6
    if clip | grep -q "Pendant la pause"; then echo "presse-papiers : enregistré pendant la pause" >&2; exit 1; fi
    qdbus6 org.sora.Probe /Clipboard org.sora.Clipboard.setPaused false
    qdbus6 org.sora.Probe /Clipboard org.sora.Clipboard.clear
    clip | /usr/bin/python3 -I -c 'import json,sys; e=json.load(sys.stdin)["entries"]; assert [x["text"] for x in e] == ["Second texte"] and e[0]["pinned"], e'
    pkill -x wl-copy || true
    echo "SORA_CLIPBOARD_OK" >&2
fi
# Hoshi : Super+Espace au clavier simulé, frappe réelle « fire », puis requêtes par D-Bus :
# calcul copié, conversion, fichiers, réglages, actions avec confirmation.
if [[ -x "$HOME/sora-pointer" ]]; then
    hq() { qdbus6 org.sora.Probe /Hoshi org.sora.Hoshi."$@"; }
    hfirst() { /usr/bin/python3 -I -c '
import json, sys
d = json.loads(sys.argv[1]); want = sys.argv[2]
rows = [r for r in d["results"] if r["section"] == want] if want else d["results"]
print(rows[0]["title"] + " | " + rows[0]["detail"] if rows else "-")' "$(hq describe)" "${1:-}"; }
    keys 'press meta' 'wait 60' 'press space' 'wait 60' 'release space' 'wait 60' 'release meta' 'wait 600'
    hq describe | grep -q '"open":true' || { echo "hoshi : Super+Espace sans effet" >&2; exit 1; }
    keys 'press f' 'wait 30' 'release f' 'press i' 'wait 30' 'release i' 'press r' 'wait 30' 'release r' 'press e' 'wait 30' 'release e' 'wait 500'
    hq describe | grep -q '"text":"fire"' || { echo "hoshi : frappe non reçue $(hq describe)" >&2; exit 1; }
    [[ $(hfirst Applications) == Firefox* ]] || { echo "hoshi : applications « $(hfirst Applications) »" >&2; exit 1; }
    capture hoshi-application
    hq query "2+3*4"; [[ $(hfirst) == "= 14 | "* ]]
    capture hoshi-calcul
    hq activate 0
    sleep .4
    [[ $(wl-paste -n) == 14 ]] || { echo "hoshi : presse-papiers « $(wl-paste -n) »" >&2; exit 1; }
    hq describe | grep -q '"open":false'
    hq show "10 km en mi"; [[ $(hfirst Conversion) == "10 km = 6,21371192237 mi | "* ]]
    for i in {1..30}; do hq describe | grep -q '"files":0' || break; sleep .2; done
    hq query rapport; [[ $(hfirst Fichiers) == "Rapport annuel 2026.odt | ~/Documents" ]] || { echo "hoshi : fichiers « $(hfirst Fichiers) »" >&2; exit 1; }
    hq query "feuille"; [[ $(hfirst Fichiers) == "feuille de route.md | ~/Documents/Projets" ]]
    hq query "wifi"; [[ $(hfirst Réglages) == "Connexions | Musubi" ]]
    hq query "sombre"; [[ $(hfirst Actions) == "Passer au thème clair | " ]]
    hq query "éteindre"; [[ $(hfirst Actions) == "Éteindre | Demande une confirmation" ]]
    n=$(/usr/bin/python3 -I -c 'import json,sys; print([r["title"] for r in json.loads(sys.argv[1])["results"]].index("Éteindre"))' "$(hq describe)")
    hq activate "$n"
    [[ $(hfirst Actions) == "Éteindre | Entrée de nouveau pour confirmer" ]]
    hq describe | grep -q '"open":true' && ! hq describe | grep -q '"last":"action:poweroff"'
    capture hoshi-confirmation
    hq activate "$n"
    hq describe | grep -q '"last":"action:poweroff"' && hq describe | grep -q '"open":false'
    hq show "zzzqqq"; [[ $(hfirst) == - ]]
    keys 'press escape' 'wait 40' 'release escape' 'wait 300'
    hq describe | grep -q '"open":false'
    echo "hoshi : Super+Espace, frappe, calcul copié, conversion, fichiers, réglages, confirmation" >&2
    echo "SORA_HOSHI_OK" >&2
fi
# Glisser un fichier de Hako vers Kotoba (pointeur simulé par EIS) : le glisser sort de Hako
# et devient un glisser du système ; Kotoba reçoit le chemin du fichier.
if [[ -x "$HOME/sora-pointer" ]]; then
    mkdir -p home/Glisser && printf x > home/Glisser/note.txt
    ids() { qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot | grep -o '"id":"[^"]*","name":"sora-sample-0"' | cut -d'"' -f4 | sort; }
    old=$(ids)
    env -u QT_WAYLAND_SHELL_INTEGRATION gio open "$HOME/home/Glisser"
    kotoba -e sh -c "stty raw -echo; exec cat > $HOME/dropped" >/dev/null 2>&1 &
    dropterm=$!
    sleep 2
    cat >drag-place.js <<'JS'
for (const w of workspace.stackingOrder) {
    if (w.caption === "Hako") w.frameGeometry = {x: 20, y: 70, width: 600, height: 420}
    if (w.caption.includes("Kotoba")) w.frameGeometry = {x: 660, y: 70, width: 600, height: 420}
}
JS
    script drag-place
    sleep 1
    capture glisser-avant
    "$HOME/sora-pointer" <<EOF
move 296 167
wait 300
down
wait 100
move $(( 296 + 20 )) 167
wait 100
move 400 260
wait 100
move 560 270
wait 100
move 700 280
wait 150
move 900 300
wait 300
move 920 300
wait 300
up
wait 500
EOF
    sleep 1
    capture glisser-apres
    echo "glisser : $(cat dropped 2>/dev/null)" >&2
    grep -q "Glisser/note.txt" dropped
    # Fenêtres de l'essai fermées : la suite compte les fenêtres ouvertes.
    for id in $(comm -13 <(echo "$old") <(ids)); do qdbus6 org.sora.Probe /Panel org.sora.Probe.closeWindow "$id"; done
    kill "$dropterm" 2>/dev/null || true
    sleep 1
    echo "SORA_DRAG_OUT_OK" >&2
fi
qdbus6 org.sora.Probe /Panel org.sora.Probe.activateWindow "$hako"
sleep .3
control overview
capture three
grep -F 'SORA_VIEW 1280 720 3 463 84' log
# Énergie : profils lus, réglages refusés hors liste, verrou de KWin aligné, écran éteint
# après inactivité (2 « minutes » = 2 s grâce à SORA_IDLE_UNIT_MS).
preq() { qdbus6 org.sora.Settings1 /org/sora/Settings org.sora.Settings1.Request "$1"; }
power() { /usr/bin/python3 -I -c "import json,sys; print(json.loads(sys.argv[1])['power'][sys.argv[2]])" "$(preq '{"key":"read"}')" "$1"; }
echo "énergie : profils $(power profiles), actif $(power profile), veille possible $(power canSuspend)" >&2
preq '{"key":"profile","value":"turbo"}' | grep -q 'profil d’énergie n’est pas disponible'
preq '{"key":"screenOff","value":7}' >/dev/null; [[ $(power screenOff) == 0 ]]
preq '{"key":"lockOnResume","value":false}' >/dev/null; [[ $(power lockOnResume) == False ]]
grep -qx 'LockOnResume=false' .config/kscreenlockerrc
preq '{"key":"lockOnResume","value":true}' >/dev/null
# Verrouillage automatique coupé ici : la session de test est inactive depuis son début,
# KWin verrouillerait aussitôt (vérifié à la fin, SORA_LOCK_OK).
preq '{"key":"autolock","value":false}' >/dev/null
preq '{"key":"screenOff","value":2}' >/dev/null; [[ $(power screenOff) == 2 ]]
grep -qx 'Timeout=2' .config/kscreenlockerrc && grep -qx 'Autolock=false' .config/kscreenlockerrc
for i in {1..30}; do grep -q 'SORA_IDLE screen-off' log && break; sleep .2; done
grep -q 'SORA_IDLE screen-off' log
# Demande « écran allumé » (ce que KWin relaie pour Firefox qui lit une vidéo) : pas d'extinction
# tant qu'elle tient, extinction de nouveau après le départ de l'application qui l'a posée.
/usr/bin/python3 -I -c 'import sys,time
from gi.repository import Gio, GLib
b = Gio.bus_get_sync(Gio.BusType.SESSION)
b.call_sync("org.kde.Solid.PowerManagement.PolicyAgent", "/org/kde/Solid/PowerManagement/PolicyAgent",
            "org.kde.Solid.PowerManagement.PolicyAgent", "AddInhibition",
            GLib.Variant("(uss)", (4, "essai-video", "Lecture vidéo")), None, 0, 3000, None)
time.sleep(float(sys.argv[1]))' 4 &
holder=$!
for i in {1..30}; do grep -q 'SORA_IDLE inhibit .* essai-video' log && break; sleep .2; done
grep -q 'SORA_IDLE inhibit .* essai-video' log
offs=$(grep -c 'SORA_IDLE screen-off' log)
preq '{"key":"screenOff","value":2}' >/dev/null  # décompte repris de zéro
for i in {1..30}; do grep -q 'SORA_IDLE held' log && break; sleep .2; done
grep -q 'SORA_IDLE held' log
[[ $(power inhibitedBy) == *essai-video* ]]
(( $(grep -c 'SORA_IDLE screen-off' log) == offs )) || { echo "écran éteint malgré la demande" >&2; exit 1; }
wait "$holder"
for i in {1..30}; do grep -q 'SORA_IDLE released' log && break; sleep .2; done
grep -q 'SORA_IDLE released' log
for i in {1..30}; do (( $(grep -c 'SORA_IDLE screen-off' log) > offs )) && break; sleep .2; done
(( $(grep -c 'SORA_IDLE screen-off' log) > offs )) || { echo "écran jamais éteint après la levée de la demande" >&2; exit 1; }
echo "inactivité : demande « écran allumé » respectée puis levée" >&2
# Inactivité signalée à logind (IdleHint), au plus tard à l'extinction de l'écran, puis levée
# par une activité.
idlehint() { busctl get-property org.freedesktop.login1 /org/freedesktop/login1/session/auto org.freedesktop.login1.Session IdleHint; }
# logind n'accepte la marque que d'une session graphique : depuis une session texte (essais
# lancés par SSH), seul le journal du shell est vérifié.
grep -q 'SORA_IDLE hint true' log
graphical=false
[[ $(busctl get-property org.freedesktop.login1 /org/freedesktop/login1/session/auto org.freedesktop.login1.Session Type 2>/dev/null) =~ (wayland|x11) ]] && graphical=true
if $graphical; then
    for i in {1..20}; do [[ $(idlehint) == "b true" ]] && break; sleep .2; done
    [[ $(idlehint) == "b true" ]] || { echo "inactivité : IdleHint de logind non posé ($(idlehint))" >&2; exit 1; }
else
    echo "inactivité : session texte, IdleHint de logind non vérifié" >&2
fi
if [[ -x "$HOME/sora-pointer" ]]; then
    before=$(grep -c 'SORA_IDLE hint false' log)
    printf 'move 640 300\nwait 100\nmove 650 310\nwait 400\n' | "$HOME/sora-pointer"
    for i in {1..20}; do (( $(grep -c 'SORA_IDLE hint false' log) > before )) && break; sleep .2; done
    (( $(grep -c 'SORA_IDLE hint false' log) > before )) || { echo "inactivité : pas levée par le pointeur" >&2; exit 1; }
    if $graphical; then
        for i in {1..20}; do [[ $(idlehint) == "b false" ]] && break; sleep .2; done
        [[ $(idlehint) == "b false" ]] || { echo "inactivité : IdleHint de logind resté posé" >&2; exit 1; }
    fi
    echo "inactivité : marque posée puis levée" >&2
fi
preq '{"key":"screenOff","value":0}' >/dev/null
grep -qx 'Autolock=false' .config/kscreenlockerrc
kscreen-doctor --dpms on >/dev/null 2>&1 || true
if [[ -x "$HOME/capture-musubi" ]]; then
    preq '{"key":"screenOff","value":10}' >/dev/null  # valeur affichée ; 10 s ici, capture plus courte
    MUSUBI_CAPTURE_FULL=1 "$HOME/capture-musubi" --sora power
    preq '{"key":"screenOff","value":0}' >/dev/null
    grep -q 'SORA_IDLE resume' log  # l'écran éteint pendant la capture est rallumé
fi
echo "SORA_POWER_OK" >&2
# Étape 6 : clavier (kxkbrc et kcminputrc relus par KWin), date et heure, notifications.
field() { /usr/bin/python3 -I -c "import json,sys; v=json.loads(sys.argv[1]); [v:=v[k] for k in sys.argv[2:]]; print(v)" "$(preq '{"key":"read"}')" "$@"; }
kwin_layouts() { qdbus6 --literal org.kde.keyboard /Layouts org.kde.KeyboardLayouts.getLayoutsList | grep -o '\[Argument: (sss)' | wc -l; }
[[ $(field keyboard primary) == fr ]]
preq '{"key":"keyboardLayouts","value":"fr","second":"klingon"}' | grep -q 'Disposition non reconnue'
preq '{"key":"keyboardLayouts","value":"fr(bepo)","second":"us(intl)"}' >/dev/null
grep -qx 'LayoutList=fr,us' .config/kxkbrc && grep -qx 'VariantList=bepo,intl' .config/kxkbrc
[[ $(field keyboard primary) == "fr(bepo)" && $(field keyboard secondary) == "us(intl)" ]]
for i in {1..20}; do [[ $(kwin_layouts) == 2 ]] && break; sleep .2; done
echo "clavier : KWin annonce $(kwin_layouts) dispositions, $(qdbus6 org.kde.keyboard /Layouts org.kde.KeyboardLayouts.getLayout) active" >&2
[[ $(kwin_layouts) == 2 ]]
preq '{"key":"keyRepeat","value":250,"rate":40}' >/dev/null
grep -qx 'RepeatDelay=250' .config/kcminputrc && grep -qx 'RepeatRate=40' .config/kcminputrc
repeat() { wayland-info 2>/dev/null | grep -i 'keyboard repeat' | tr -s ' \t' ' ' | tr '\n' ' '; }
for i in {1..20}; do [[ $(repeat) == *"rate: 40"*"delay: 250"* ]] && break; sleep .2; done
echo "clavier : répétition annoncée aux applications : $(repeat)" >&2
[[ $(repeat) == *"rate: 40"*"delay: 250"* ]]
preq '{"key":"keyRepeat","value":600,"rate":25}' >/dev/null
preq '{"key":"keyboardLayouts","value":"fr"}' >/dev/null
for i in {1..20}; do [[ $(kwin_layouts) == 1 ]] && break; sleep .2; done
[[ $(kwin_layouts) == 1 ]]
echo "SORA_KEYBOARD_OK" >&2
echo "heure : fuseau $(field clock timezone), automatique $(field clock ntp), $(field clock zones | tr ',' '\n' | wc -l) fuseaux" >&2
[[ -n $(field clock timezone) ]]
preq '{"key":"timezone","value":"Mars/Olympus"}' | grep -q 'Fuseau horaire inconnu'
if [[ -f clock-test ]]; then
    # Vrai changement (règle polkit de test nécessaire), puis retour au fuseau d'origine.
    before=$(field clock timezone)
    preq '{"key":"timezone","value":"America/Montreal"}' >/dev/null
    for i in {1..50}; do [[ $(field clock timezone) == America/Montreal ]] && break; sleep .2; done
    echo "heure : fuseau changé en $(field clock timezone) ; message « $(field message) »" >&2
    [[ $(field clock timezone) == America/Montreal ]]
    preq "{\"key\":\"timezone\",\"value\":\"$before\"}" >/dev/null
    for i in {1..50}; do [[ $(field clock timezone) == "$before" ]] && break; sleep .2; done
    [[ $(field clock timezone) == "$before" ]]
else
    preq '{"key":"timezone","value":"America/Montreal"}' >/dev/null
    for i in {1..50}; do [[ $(field busy) == False ]] && break; sleep .2; done
    echo "heure : sans autorisation, message « $(field message) »" >&2
    [[ $(field message) == *"mot de passe administrateur"* ]]
fi
echo "SORA_CLOCK_OK" >&2
# Captures Musubi avant les notifications : après une notification, dans cette séquence de
# test seulement, la fenêtre de Musubi ne s'affiche plus (non reproduit isolément).
if [[ -x "$HOME/capture-musubi" ]]; then
    for page in input datetime notifications apps autostart; do MUSUBI_CAPTURE_FULL=1 "$HOME/capture-musubi" --sora $page; done
fi
# Problème ouvert (REPRISE.md, 16 décembre) : dans le KWin imbriqué, après un passage par la
# vue des fenêtres, la première notification fige l'affichage. Effet déchargé ici pour que
# la suite reste vérifiable ; à contrôler en VM.
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect soraoverview
if [[ -n ${mako_pid:-} ]]; then
    head -1 .config/mako/config | grep -q 'géré par Sora'
    preq '{"key":"noticeTimeout","value":7}' | grep -q 'Durée non reconnue'
    preq '{"key":"noticeTimeout","value":30}' >/dev/null
    grep -qx 'default-timeout=30000' .config/mako/config
    notify-send -a Sora "Sauvegarde terminée" "Les photos de décembre sont à l’abri."
    sleep 1
    capture notification
    makoctl dismiss --all
    preq '{"key":"doNotDisturb","value":true}' >/dev/null
    makoctl mode | grep -qx do-not-disturb
    notify-send -a Sora "Ne doit pas s'afficher" "Mode ne pas déranger"
    sleep 1
    capture ne-pas-deranger
    preq '{"key":"doNotDisturb","value":false}' >/dev/null
    ! makoctl mode | grep -qx do-not-disturb
    # Historique (icône « ne pas déranger » de l'îlot) : notifications passées, même cachées.
    cc show notifications
    cc describe | grep -qF '"quiet":false'
    cc describe | grep -qF 'Sauvegarde terminée'
    cc describe | grep -qF "Ne doit pas s'afficher"
    cc clearNotifications
    cc describe | grep -qF '"notifications":[]'
    cc close
    echo "notifications : historique lu puis vidé" >&2
    makoctl dismiss --all
    preq '{"key":"noticeTimeout","value":10}' >/dev/null
    echo "SORA_NOTIFICATIONS_OK" >&2
fi
# Verrouillage : réglage écrit pour KWin, puis verrou de KWin demandé comme avant une veille
# (en dernier : le verrou de test ne peut plus être levé, faute de mot de passe).
locked() { qdbus6 org.freedesktop.ScreenSaver /ScreenSaver org.freedesktop.ScreenSaver.GetActive 2>/dev/null; }
[[ $(locked) == false ]]
preq '{"key":"autolock","value":true}' >/dev/null
preq '{"key":"screenOff","value":30}' >/dev/null
grep -qx 'Autolock=true' .config/kscreenlockerrc && grep -qx 'Timeout=30' .config/kscreenlockerrc
qdbus6 org.freedesktop.ScreenSaver /ScreenSaver org.freedesktop.ScreenSaver.Lock
for i in {1..50}; do [[ $(locked) == true ]] && break; sleep .2; done
echo "verrouillage : écran verrouillé par KWin : $(locked)" >&2
[[ $(locked) == true ]]
sleep 2
capture verrouillage
! grep -q 'falling back to built-in locker\|Lockscreen QML outdated' log
echo "SORA_LOCK_OK" >&2
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect soraoverview
qdbus6 org.sora.Probe /Panel org.sora.Probe.finish
sleep .1
control leave
wait "$panel"
trap - EXIT
if grep -E 'TypeError|ReferenceError|\.qml:[0-9]+:' log; then exit 1; fi
touch success
