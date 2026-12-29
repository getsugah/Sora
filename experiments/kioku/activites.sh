#!/bin/bash
# Kioku, lot 1 (docs/KIOKU.md §11) : KWin virtuel à deux sorties, objet /Kioku seul (kioku-host).
# bash experiments/kioku/activites.sh <répertoire de compilation>
set -euo pipefail
if [[ ${1:-} != --client ]]; then
    root=$(mktemp -d)
    echo "Diagnostics $root"
    build=${1:?Indiquer le répertoire de compilation}
    cp "$(dirname "$0")/activites.sh" "$build/sora-client" "$build/kioku-host" "$root/"
    env -i HOME="$root" XDG_RUNTIME_DIR="$root" PATH=/usr/bin:/bin LANG=C.UTF-8 \
        timeout -k 3 90 dbus-run-session -- kwin_wayland --virtual --output-count 2 --width 1280 --height 720 \
        --exit-with-session "/bin/bash $root/activites.sh --client" 2>"$root/log" || true
    test -f "$root/success"
    exit
fi
cd "$HOME"
export QT_QPA_PLATFORM=wayland
pids=()
trap 'kill "${pids[@]}" 2>/dev/null || true' EXIT
client() { ./sora-client "$1" "$2" >/dev/null 2>&1 & pids+=($!); }
host() { ./kioku-host >>host.log 2>&1 & hostpid=$!; pids+=($hostpid); for i in {1..30}; do qdbus6 org.sora.Probe /Kioku >/dev/null 2>&1 && return; sleep .1; done; return 1; }
k() { qdbus6 org.sora.Probe /Kioku org.sora.Kioku."$@"; }
js() {  # script KWin éphémère ; nom neuf même depuis un sous-shell $(…)
    local n
    n=$(date +%s%N)
    printf '%s\n' "$1" > "js$n.js"
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$HOME/js$n.js" "essai-$n" >/dev/null
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.start >/dev/null
    sleep .3
    rm -f "js$n.js"
}
# Fenêtres d'essai : « id app x y w h min fs » par ligne, triées par app puis id.
frames() {
    local tag="ESSAI_F$(date +%s%N)"
    js "for (const w of workspace.stackingOrder) if (String(w.desktopFileName).startsWith(\"essai.\")) { const g = w.frameGeometry; print(\"$tag\", w.internalId.toString(), w.desktopFileName, g.x, g.y, g.width, g.height, w.minimized, w.fullScreen); }"
    sed -n "s/^js: $tag //p" log | sort -k2,2 -k1,1
}
idof() { frames | awk -v a="$1" '$2==a{print $1; exit}'; }
place() { js "const w = workspace.windowList().find(c => c.internalId.toString() === \"$1\"); if (w) { w.fullScreen = false; w.minimized = false; w.frameGeometry = {x: $2, y: $3, width: $4, height: $5}; }"; }
waitlog() { for i in {1..40}; do (( $(grep -c "$1" "${3:-log}") >= $2 )) && return 0; sleep .1; done; echo "attendu : $1 ×$2" >&2; return 1; }
geom() { frames | awk -v i="$1" '$1==i{print $3, $4, $5, $6, $7, $8}'; }

host
client A essai.term; client B essai.term; client C essai.web; client D essai.files
for i in {1..40}; do (( $(frames | wc -l) == 4 )) && break; sleep .2; done
mapfile -t terms < <(frames | awk '$2=="essai.term"{print $1}')
web=$(idof essai.web); files=$(idof essai.files)
place "${terms[0]}" 0 0 640 720; place "${terms[1]}" 640 0 640 720
place "$web" 1280 0 640 720; place "$files" 1920 0 640 720
frames > avant
cat avant >&2

# 1. Mémoriser, déranger, rappeler : géométries identiques.
k Save "Bidouille « essai » \\ été"
waitlog "SORA_KIOKU saved" 1 host.log
id=$(k Describe | python3 -I -c 'import json,sys; print(json.load(sys.stdin)["memories"][0]["id"])')
k Describe | grep -qF 'Bidouille « essai » \\ été'
place "${terms[0]}" 1400 100 500 400; place "$web" 100 100 500 400
js "workspace.windowList().find(c => c.internalId.toString() === \"$files\").minimized = true"
k Recall "$id" ""
waitlog "SORA_KIOKU applied recall" 1
sleep .3
frames > apres
diff avant apres
echo "KIOKU_RAPPEL_OK" >&2

# 2. Un seul écran : l'autre ne change pas.
place "$web" 1500 200 500 400; place "${terms[0]}" 300 300 500 400
k Recall "$id" Virtual-1
waitlog "SORA_KIOKU applied recall" 2
sleep .3
[[ $(geom "$web") == "1280 0 640 720 false false" ]]
[[ $(geom "${terms[0]}") == "300 300 500 400 false false" ]]
echo "KIOKU_ECRAN_OK" >&2

# 3. Plein écran sur la première sortie : intouché, garde le focus ; l'autre écran est rappelé.
client G essai.game
for i in {1..40}; do game=$(idof essai.game); [[ -n $game ]] && break; sleep .2; done
js "const w = workspace.windowList().find(c => c.internalId.toString() === \"$game\"); w.frameGeometry = {x: 0, y: 0, width: 640, height: 480}; w.fullScreen = true; workspace.activeWindow = w;"
before_game=$(geom "$game")
place "$web" 1500 200 500 400
k Recall "$id" ""
waitlog "SORA_KIOKU applied recall" 3
sleep .3
[[ $(geom "$game") == "$before_game" ]]
[[ $(geom "$web") == "1280 0 640 720 false false" ]]
js 'print("ESSAI_ACTIVE", workspace.activeWindow ? workspace.activeWindow.desktopFileName : "")'
[[ $(sed -n 's/^js: ESSAI_ACTIVE //p' log | tail -1) == essai.game ]]
echo "KIOKU_PLEIN_ECRAN_OK" >&2

# 4. Annuler : état d'avant le rappel.
k Undo
waitlog "SORA_KIOKU applied undo" 1
sleep .3
[[ $(geom "$web") == "1500 200 500 400 false false" ]]
[[ $(geom "$game") == "$before_game" ]]
echo "KIOKU_ANNULER_OK" >&2

# 5. Fenêtre fermée : rouverte (application d'essai) et placée ; le jeu fermé n'est pas rouvert.
kill "$(pgrep -f 'sora-client G essai.game')" "$(pgrep -f 'sora-client D essai.files')"
sleep .5
k Recall "$id" ""
for i in {1..60}; do [[ -n $(idof essai.files) ]] && [[ $(geom "$(idof essai.files)") == "1920 0 640 720 false false" ]] && break; sleep .2; done
[[ $(geom "$(idof essai.files)") == "1920 0 640 720 false false" ]]
[[ -z $(idof essai.game) ]]
echo "KIOKU_REOUVERTURE_OK" >&2

# 6. Redémarrage : les activités sont conservées.
kill "$hostpid"; sleep .3
host
k Describe | grep -qF '"name":"Bidouille « essai » \\ été"'
python3 -I -c 'import json,sys; d=json.load(open(sys.argv[1])); assert d["version"]==1 and len(d["memories"][0]["windows"])==4' .config/Sora/Kioku.json
echo "KIOKU_FICHIER_OK" >&2
touch success
