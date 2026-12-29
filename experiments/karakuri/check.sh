#!/bin/bash
# Karakuri (dossiers automatisés) : essais réels avec ffmpeg, 7z, tar et Qt, sur un bus D-Bus privé.
# bash experiments/karakuri/check.sh <répertoire de compilation>
set -euo pipefail
if [[ ${1:-} != --inside ]]; then
    build=${1:?Indiquer le répertoire de compilation}
    root=$(mktemp -d)
    echo "Diagnostics $root"
    cp "$0" "$build/karakuri-host" "$root/"
    env -i HOME="$root" XDG_RUNTIME_DIR="$root" XDG_CONFIG_HOME="$root/.config" XDG_DATA_HOME="$root/.local/share" \
        PATH=/usr/bin:/bin LANG=C.UTF-8 timeout -k 3 120 dbus-run-session -- bash "$root/check.sh" --inside >"$root/log" 2>&1 || true
    tail -3 "$root/log"
    test -f "$root/success"
    exit
fi
cd "$HOME"
host() { ./karakuri-host >>host.log 2>&1 & hostpid=$!; for i in {1..50}; do qdbus6 org.sora.Probe /Karakuri >/dev/null 2>&1 && return; sleep .1; done; return 1; }
k() { qdbus6 org.sora.Probe /Karakuri org.sora.Karakuri."$@"; }
rule() { local out; out=$(k SetRule "$1"); [[ -z $out ]] || { echo "règle refusée : $out" >&2; return 1; }; }
wait_for() { for i in {1..100}; do [[ -e $1 ]] && return 0; sleep .2; done; echo "absent : $1 ($(k Describe))" >&2; return 1; }
trap 'kill $hostpid 2>/dev/null || true' EXIT
mkdir -p Vidéos Images Réduire Dépôt Archives NAS src
ffmpeg -hide_banner -loglevel error -f lavfi -i testsrc=duration=2:size=320x240:rate=25 -f lavfi -i sine=duration=2 \
    -c:v libx264 -c:a aac -shortest src/clip.mkv
cp src/clip.mkv Vidéos/déjà-là.mkv   # présent avant la règle : jamais traité
host

# 1. Vidéo : remux en MP4 dans « Convertis », copie lente attendue jusqu'au bout.
rule '{"folder":"'"$HOME"'/Vidéos","action":"video-mp4"}'
size=$(stat -c %s src/clip.mkv)
head -c $((size / 2)) src/clip.mkv > "Vidéos/film « été ».mkv"
sleep 2
[[ $(k Describe) == *'"done":[]'* ]] || { echo "copie partielle traitée" >&2; exit 1; }
tail -c +$((size / 2 + 1)) src/clip.mkv >> "Vidéos/film « été ».mkv"
wait_for "Vidéos/Convertis/film « été ».mp4"
ffprobe -v error -show_entries stream=codec_name -of csv=p=0 "Vidéos/Convertis/film « été ».mp4" | grep -qx h264
test -e "Vidéos/film « été ».mkv" && ! test -e Vidéos/Convertis/déjà-là.mp4
touch Vidéos/encore.mkv.part
sleep 4
! ls Vidéos/Convertis | grep -q encore
echo "KARAKURI_VIDEO_OK" >&2

# 2. Images en JPEG dans le même dossier ; le résultat n'est pas repris.
rule '{"folder":"'"$HOME"'/Images","action":"image-jpeg","same":true}'
ffmpeg -hide_banner -loglevel error -f lavfi -i color=c=red:size=64x48 -frames:v 1 src/rouge.png
cp src/rouge.png Images/
wait_for Images/rouge.jpg
sleep 4
[[ $(ls Images | wc -l) == 2 ]] || { echo "images : $(ls Images)" >&2; exit 1; }
echo "KARAKURI_IMAGE_OK" >&2

# 3. Réduire, originaux à la corbeille.
rule '{"folder":"'"$HOME"'/Réduire","action":"image-reduce","same":true,"keep":false}'
ffmpeg -hide_banner -loglevel error -f lavfi -i testsrc=size=3000x2000 -frames:v 1 src/grande.jpg
cp src/grande.jpg Réduire/
wait_for "Réduire/grande (réduite).jpg"
sleep .5
[[ $(ffprobe -v error -show_entries stream=width,height -of csv=p=0 "Réduire/grande (réduite).jpg") == 1920,1280 ]]
! test -e Réduire/grande.jpg && test -e .local/share/Trash/files/grande.jpg
echo "KARAKURI_REDUIRE_OK" >&2

# 4. Archives : une racine unique sortie telle quelle, sinon dossier au nom de l'archive ; tar aussi.
rule '{"folder":"'"$HOME"'/Archives","action":"archive-extract"}'
(mkdir -p src/un/Projet && echo a > src/un/Projet/a.txt && cd src/un && 7z a -bd ../un.zip Projet >/dev/null)
(mkdir -p src/deux && echo b > src/deux/b.txt && echo c > src/deux/c.txt && cd src/deux && 7z a -bd ../deux.zip b.txt c.txt >/dev/null)
(cd src/un && tar -czf ../trois.tar.gz Projet)
cp src/un.zip src/deux.zip src/trois.tar.gz Archives/
wait_for Archives/Extraits/Projet/a.txt
wait_for Archives/Extraits/deux/c.txt
wait_for "Archives/Extraits/Projet (2)/a.txt"
echo "KARAKURI_ARCHIVE_OK" >&2

# 5. Déplacer ; destination dans le dossier lui-même refusée.
[[ $(k SetRule '{"folder":"'"$HOME"'/Dépôt","action":"move","destination":"'"$HOME"'/Dépôt/x"}') == *"en dehors"* ]]
rule '{"folder":"'"$HOME"'/Dépôt","action":"move","destination":"'"$HOME"'/NAS"}'
echo note > Dépôt/note.txt
wait_for NAS/note.txt
! test -e Dépôt/note.txt
echo "KARAKURI_DEPLACER_OK" >&2

# 6. Redémarrage : règles conservées, surveillance reprise ; retrait d'une règle.
kill $hostpid; sleep .3
host
[[ $(k Rules | grep -o '"action"' | wc -l) == 5 ]]
echo deux > Dépôt/deux.txt
wait_for NAS/deux.txt
k RemoveRule "$HOME/Dépôt"
echo trois > Dépôt/trois.txt
sleep 4
test -e Dépôt/trois.txt && ! test -e NAS/trois.txt
python3 -I -c 'import json,sys; d=json.load(open(sys.argv[1])); assert d["version"]==1 and len(d["rules"])==4' .config/Sora/Karakuri.json
echo "KARAKURI_FICHIER_OK" >&2
touch success
