#!/bin/bash
# Karakuri (dossiers automatisés) : essais réels (ffmpeg, libvips, exiftool, ocrmypdf, LibreOffice,
# libarchive, b3sum) sur un bus D-Bus privé, avec de petits fichiers fabriqués sur place.
# bash experiments/karakuri/check.sh <répertoire de compilation>
set -euo pipefail
if [[ ${1:-} != --inside ]]; then
    build=${1:?Indiquer le répertoire de compilation}
    root=$(mktemp -d)
    echo "Diagnostics $root"
    cp "$0" "$build/karakuri-host" "$build/sora-karakuri-task" "$root/"
    env -i HOME="$root" XDG_RUNTIME_DIR="$root" XDG_CONFIG_HOME="$root/.config" XDG_DATA_HOME="$root/.local/share" \
        XDG_CACHE_HOME="$root/.cache" XDG_STATE_HOME="$root/.local/state" SORA_KARAKURI_TASK="$root/sora-karakuri-task" \
        ${SORA_UPSCALE_DIR:+SORA_UPSCALE_DIR="$SORA_UPSCALE_DIR"} \
        PATH=/usr/bin:/bin LANG=C.UTF-8 timeout -k 3 600 dbus-run-session -- bash "$root/check.sh" --inside >"$root/log" 2>&1 || true
    tail -3 "$root/log"
    test -f "$root/success"
    exit
fi
cd "$HOME"
host() { ./karakuri-host >>host.log 2>&1 & hostpid=$!; for i in {1..50}; do qdbus6 org.sora.Probe /Karakuri >/dev/null 2>&1 && return; sleep .1; done; return 1; }
k() { qdbus6 org.sora.Probe /Karakuri org.sora.Karakuri."$@"; }
rule() { local out; out=$(k SetRule "$1"); [[ -z $out ]] || { echo "règle refusée : $out" >&2; return 1; }; }
wait_for() { for i in {1..300}; do [[ -e $1 ]] && return 0; sleep .2; done; echo "absent : $1 ($(k Describe))" >&2; return 1; }
idle() { sleep 1.6; for i in {1..300}; do [[ $(k Status) == "{}" && $(k Describe) == *'"queue":0,'* && $(k Describe) == *'"pending":0,'* ]] && return 0; sleep .2; done; echo "toujours occupé" >&2; return 1; }
in_list() { python3 -I -c 'import json,sys; d=json.loads(sys.argv[1]); sys.exit(0 if sys.argv[3] in d[sys.argv[2]] else 1)' "$(k Describe)" "$1" "$2"; }
until_in() { for i in {1..300}; do in_list "$1" "$2" && return 0; sleep .2; done; return 1; }
probe() { ffprobe -v error -show_entries stream=codec_name -of csv=p=0 "$1" | tr '\n' ' '; }
leftovers() { ! find . -name '.karakuri-*' -not -path './.cache/*' | grep -q .; }
fail() { echo "échec ligne $1 ($(k Describe 2>/dev/null))" >&2; exit 1; }
trap 'kill $hostpid 2>/dev/null || true' EXIT
mkdir -p Vidéos Images Réduire Dépôt Archives NAS src
ffmpeg -hide_banner -loglevel error -f lavfi -i testsrc=duration=2:size=320x240:rate=25 -f lavfi -i sine=duration=2 \
    -c:v libx264 -c:a aac -shortest src/clip.mkv
cp src/clip.mkv Vidéos/déjà-là.mkv   # présent avant la règle : jamais traité
host

# 1. Vidéo (règle de la première version, « video-mp4 ») : remux en MP4, copie lente attendue.
rule '{"folder":"'"$HOME"'/Vidéos","action":"video-mp4"}'
size=$(stat -c %s src/clip.mkv)
head -c $((size / 2)) src/clip.mkv > "Vidéos/film « été ».mkv"
sleep 2
[[ $(k Describe) == *'"done":[]'* ]] || { echo "copie partielle traitée" >&2; exit 1; }
tail -c +$((size / 2 + 1)) src/clip.mkv >> "Vidéos/film « été ».mkv"
wait_for "Vidéos/Convertis/film « été ».mp4"
[[ $(probe "Vidéos/Convertis/film « été ».mp4") == "h264 aac " ]]
{ test -e "Vidéos/film « été ».mkv" && ! test -e Vidéos/Convertis/déjà-là.mp4; } || fail $LINENO
touch Vidéos/encore.mkv.part
sleep 4
{ ! ls Vidéos/Convertis | grep -q encore; } || fail $LINENO
echo "KARAKURI_VIDEO_OK" >&2

# 2. Vidéo : MKV sans réencodage ; WebM VP9 réencodé (H.264 ne va pas dans un WebM).
mkdir -p Mkv Webm
rule '{"folder":"'"$HOME"'/Mkv","action":"video","params":{"format":"mkv"}}'
rule '{"folder":"'"$HOME"'/Webm","action":"video","params":{"format":"webm","codec":"vp9"}}'
ffmpeg -hide_banner -loglevel error -i src/clip.mkv -c copy src/clip.mp4
cp src/clip.mp4 Mkv/ && cp src/clip.mp4 Webm/
wait_for Mkv/Convertis/clip.mkv
wait_for Webm/Convertis/clip.webm
[[ $(probe Mkv/Convertis/clip.mkv) == "h264 aac " ]]
[[ $(probe Webm/Convertis/clip.webm) == "vp9 opus " ]]
echo "KARAKURI_VIDEO_FORMATS_OK" >&2

# 3. Son : Opus (réencodé) et FLAC depuis une vidéo ; WAV depuis un FLAC.
mkdir -p Son Flac
rule '{"folder":"'"$HOME"'/Son","action":"audio","params":{"format":"opus"}}'
rule '{"folder":"'"$HOME"'/Flac","action":"audio","params":{"format":"wav"},"same":true}'
cp src/clip.mkv Son/
ffmpeg -hide_banner -loglevel error -f lavfi -i sine=duration=1 -c:a flac src/la.flac
cp src/la.flac Flac/
wait_for Son/Son/clip.opus
wait_for Flac/la.wav
[[ $(probe Son/Son/clip.opus) == "opus " && $(probe Flac/la.wav) == "pcm_s16le " ]]
echo "KARAKURI_AUDIO_OK" >&2

# 4. Images : PNG en JPEG (première version), PNG transparent en WebP et AVIF (transparence gardée),
#    arrivée simultanée de plusieurs fichiers, conflit de nom.
rule '{"folder":"'"$HOME"'/Images","action":"image-jpeg","same":true}'
ffmpeg -hide_banner -loglevel error -f lavfi -i color=c=red:size=64x48 -frames:v 1 src/rouge.png
cp src/rouge.png Images/
wait_for Images/rouge.jpg
sleep 4
[[ $(ls Images | wc -l) == 2 ]] || { echo "images : $(ls Images)" >&2; exit 1; }
mkdir -p Webp Avif
rule '{"folder":"'"$HOME"'/Webp","action":"image-convert","params":{"format":"webp"}}'
rule '{"folder":"'"$HOME"'/Avif","action":"image-convert","params":{"format":"avif"}}'
vips black src/transparent.png 40 30 --bands 4
for n in 1 2 3 4 5; do cp src/transparent.png "Webp/t$n.png"; done
cp src/transparent.png Avif/
for n in 1 2 3 4 5; do wait_for "Webp/Convertis/t$n.webp"; done
wait_for Avif/Convertis/transparent.avif
vipsheader Webp/Convertis/t3.webp | grep -q "4 bands"
vipsheader Avif/Convertis/transparent.avif | grep -q "4 bands"
idle
rm Webp/t1.png; cp src/transparent.png Webp/t1.png
wait_for "Webp/Convertis/t1 (2).webp"
echo "KARAKURI_IMAGE_OK" >&2

# 5. Redimensionner : 1920 au plus (première version, originaux à la corbeille), puis échelle 200 %.
rule '{"folder":"'"$HOME"'/Réduire","action":"image-reduce","same":true,"keep":false}'
ffmpeg -hide_banner -loglevel error -f lavfi -i testsrc=size=3000x2000 -frames:v 1 src/grande.jpg
cp src/grande.jpg Réduire/
wait_for "Réduire/grande (redimensionnée).jpg"
sleep .5
[[ $(vipsheader "Réduire/grande (redimensionnée).jpg") == *"1920x1280"* ]]
{ ! test -e Réduire/grande.jpg && test -e .local/share/Trash/files/grande.jpg; } || fail $LINENO
mkdir -p Agrandir
rule '{"folder":"'"$HOME"'/Agrandir","action":"image-resize","params":{"mode":"scale","scale":200}}'
cp src/rouge.png Agrandir/
wait_for Agrandir/Redimensionnées/rouge.png
[[ $(vipsheader Agrandir/Redimensionnées/rouge.png) == *"128x96"* ]]
echo "KARAKURI_REDIMENSIONNER_OK" >&2

# 6. Haute qualité : refusée clairement sans moteur ; essayée avec SORA_UPSCALE_DIR.
mkdir -p HQ
if [[ -z ${SORA_UPSCALE_DIR:-} ]]; then
    [[ $(k SetRule '{"folder":"'"$HOME"'/HQ","action":"image-resize","params":{"method":"hq","factor":2}}') == *"sora-upscale"* ]]
    echo "KARAKURI_HQ_ABSENT_OK" >&2
else
    for i in {1..50}; do [[ $(k Actions) == *'"hq":{"available":true'* || $(k Actions) == *'"available":true,"device"'* ]] && break; sleep .2; done
    rule '{"folder":"'"$HOME"'/HQ","action":"image-resize","params":{"method":"hq","factor":2,"format":"png"}}'
    ffmpeg -hide_banner -loglevel error -f lavfi -i testsrc=size=96x64 -frames:v 1 src/petite.png
    cp src/petite.png HQ/
    wait_for HQ/Redimensionnées/petite.png
    [[ $(vipsheader HQ/Redimensionnées/petite.png) == *"192x128"* ]]
    echo "KARAKURI_HQ_OK" >&2
fi

# 7. Métadonnées : lieu et numéro de série retirés, orientation gardée ; puis tout retiré.
mkdir -p Perso Tout
rule '{"folder":"'"$HOME"'/Perso","action":"image-strip","params":{"scope":"personal"}}'
rule '{"folder":"'"$HOME"'/Tout","action":"image-strip","params":{"scope":"all"}}'
cp src/grande.jpg src/meta.jpg
exiftool -q -overwrite_original -GPSLatitude=48.85 -GPSLatitudeRef=N -GPSLongitude=2.35 -GPSLongitudeRef=E \
    -SerialNumber=ABC123 -Orientation#=6 -Make=Sora -Artist="Une personne" src/meta.jpg
cp src/meta.jpg Perso/ && cp src/meta.jpg Tout/
wait_for "Perso/Sans métadonnées/meta.jpg"
wait_for "Tout/Sans métadonnées/meta.jpg"
p=$(exiftool -s -GPSLatitude -SerialNumber -Artist -Orientation# -Make "Perso/Sans métadonnées/meta.jpg")
[[ $p != *GPSLatitude* && $p != *ABC123* && $p != *personne* && $p == *"Orientation"*": 6"* && $p == *Sora* ]] || { echo "perso : $p" >&2; exit 1; }
t=$(exiftool -s -Make -Orientation# "Tout/Sans métadonnées/meta.jpg")
[[ $t != *Sora* && $t == *": 6"* ]] || { echo "tout : $t" >&2; exit 1; }
echo "KARAKURI_METADONNEES_OK" >&2

# 8. OCR : image en TXT, PDF numérisé en PDF avec texte ; PDF qui a déjà du texte : rien à faire.
mkdir -p Ocr OcrPdf
rule '{"folder":"'"$HOME"'/Ocr","action":"ocr","params":{"output":"txt","lang":"both"}}'
rule '{"folder":"'"$HOME"'/OcrPdf","action":"ocr","params":{"output":"pdf"}}'
magick -size 1400x300 xc:white -font DejaVu-Sans -pointsize 80 -fill black -annotate +40+190 'Bonjour Sora 2026' -density 300 -units PixelsPerInch src/texte.png
python3 -I -c 'import img2pdf,sys; open(sys.argv[2],"wb").write(img2pdf.convert(sys.argv[1]))' src/texte.png src/scan.pdf
cp src/texte.png Ocr/ && cp src/scan.pdf OcrPdf/
wait_for "Ocr/Texte reconnu/texte.txt"
grep -qi "bonjour sora" "Ocr/Texte reconnu/texte.txt"
wait_for "OcrPdf/Texte reconnu/scan.pdf"
pdftotext "OcrPdf/Texte reconnu/scan.pdf" - | grep -qi "bonjour"
idle
cp "OcrPdf/Texte reconnu/scan.pdf" src/avec-texte.pdf && cp src/avec-texte.pdf OcrPdf/
idle
{ until_in skipped avec-texte.pdf && ! test -e "OcrPdf/Texte reconnu/avec-texte.pdf"; } || fail $LINENO
echo "KARAKURI_OCR_OK" >&2

# 9. Bureautique (LibreOffice sans fenêtre) : RTF en PDF, CSV en XLSX.
mkdir -p Bureau
rule '{"folder":"'"$HOME"'/Bureau","action":"office","params":{"text":"pdf","sheet":"xlsx"}}'
printf '{\\rtf1\\ansi Lettre de Sora.}' > src/lettre.rtf
printf 'nom,valeur\nSora,1\n' > src/table.csv
cp src/lettre.rtf src/table.csv Bureau/
wait_for Bureau/Convertis/lettre.pdf
wait_for Bureau/Convertis/table.xlsx
pdftotext Bureau/Convertis/lettre.pdf - | grep -q "Lettre de Sora"
python3 -I -c 'import zipfile,sys; zipfile.ZipFile(sys.argv[1]).getinfo("xl/workbook.xml")' Bureau/Convertis/table.xlsx
echo "KARAKURI_BUREAUTIQUE_OK" >&2

# 10. Archives : une racine unique sortie telle quelle, sinon dossier au nom de l'archive ; tar aussi.
rule '{"folder":"'"$HOME"'/Archives","action":"archive-extract"}'
(mkdir -p src/un/Projet && echo a > src/un/Projet/a.txt && cd src/un && 7z a -bd ../un.zip Projet >/dev/null)
(mkdir -p src/deux && echo b > src/deux/b.txt && echo c > src/deux/c.txt && cd src/deux && 7z a -bd ../deux.zip b.txt c.txt >/dev/null)
(cd src/un && tar -czf ../trois.tar.gz Projet)
cp src/un.zip src/deux.zip src/trois.tar.gz Archives/
wait_for Archives/Extraits/Projet/a.txt
wait_for Archives/Extraits/deux/c.txt
wait_for "Archives/Extraits/Projet (2)/a.txt"
# Archives piégées : chemin « ../ », lien vers /etc, mot de passe, archive démesurée.
python3 -I - <<'EOF'
import io, tarfile, zipfile
with zipfile.ZipFile("src/piege.zip", "w") as z:
    z.writestr("../../evade.txt", "non"); z.writestr("ok.txt", "oui")
with tarfile.open("src/lien.tar", "w") as t:
    i = tarfile.TarInfo("passwd"); i.type = tarfile.SYMTYPE; i.linkname = "/etc/passwd"; t.addfile(i)
    d = b"oui"; i = tarfile.TarInfo("vrai.txt"); i.size = len(d); t.addfile(i, io.BytesIO(d))
with zipfile.ZipFile("src/bombe.zip", "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("zeros.bin", b"\0" * (40 << 20))
EOF
(cd src/un && 7z a -bd -psecret ../secret.7z Projet >/dev/null)
idle
cp src/piege.zip src/lien.tar Archives/
wait_for Archives/Extraits/ok.txt
wait_for Archives/Extraits/vrai.txt
{ ! test -e evade.txt && ! test -e Archives/evade.txt && ! test -L Archives/Extraits/passwd; } || fail $LINENO
idle
kill $hostpid; sleep .3; SORA_KARAKURI_LIMIT=$((10 << 20)) host
cp src/bombe.zip src/secret.7z Archives/
idle
{ until_in failed bombe.zip && until_in failed secret.7z && ! test -e Archives/Extraits/zeros.bin; } || fail $LINENO
grep -q "secret.7z : archive protégée par mot de passe" host.log
kill $hostpid; sleep .3; host
echo "KARAKURI_ARCHIVE_OK" >&2

# 11. Compresser : un dossier ajouté → Projet.tar.zst, un fichier → zip.
mkdir -p Zst Zip
rule '{"folder":"'"$HOME"'/Zst","action":"archive-compress","params":{"format":"tar.zst"}}'
rule '{"folder":"'"$HOME"'/Zip","action":"archive-compress","params":{"format":"zip"}}'
cp -r src/un/Projet Zst/
cp src/table.csv Zip/
wait_for Zst/Archives/Projet.tar.zst
wait_for Zip/Archives/table.zip
zstd -dc Zst/Archives/Projet.tar.zst | tar -t | grep -qx Projet/a.txt
python3 -I -c 'import zipfile,sys; assert zipfile.ZipFile(sys.argv[1]).namelist()==["table.csv"]' Zip/Archives/table.zip
echo "KARAKURI_COMPRESSER_OK" >&2

# 12. Déplacer ; destination dans le dossier lui-même refusée ; conditions (taille, ET / OU).
[[ $(k SetRule '{"folder":"'"$HOME"'/Dépôt","action":"move","destination":"'"$HOME"'/Dépôt/x"}') == *"en dehors"* ]]
rule '{"folder":"'"$HOME"'/Dépôt","action":"move","destination":"'"$HOME"'/NAS","conditions":[{"field":"size","op":"more","number":1,"unit":"Kio"},{"field":"extension","op":"is","text":"txt"}]}'
echo note > Dépôt/petite.txt
head -c 4096 /dev/urandom > Dépôt/grande.txt
head -c 4096 /dev/urandom > Dépôt/grande.bin
wait_for NAS/grande.txt
idle
{ test -e Dépôt/petite.txt && test -e Dépôt/grande.bin && ! test -e Dépôt/grande.txt; } || fail $LINENO
rule '{"folder":"'"$HOME"'/Dépôt","action":"move","destination":"'"$HOME"'/NAS","any":true,"conditions":[{"field":"size","op":"more","number":1,"unit":"Kio"},{"field":"name","op":"starts","text":"note"}]}'
echo note > Dépôt/note.txt
wait_for NAS/note.txt
echo "KARAKURI_DEPLACER_OK" >&2

# 13. Renommer (préfixe, numéro) ; classer par type ; doublons déplacés, jamais supprimés.
mkdir -p Renommer Classer Doubles
rule '{"folder":"'"$HOME"'/Renommer","action":"rename","params":{"prefix":"Vacances ","number":true}}'
[[ $(k Example '{"action":"rename","params":{"prefix":"Vacances ","number":true,"next":4}}') == "Vacances IMG_0042 004.jpg" ]]
cp src/rouge.png Renommer/a.png
wait_for "Renommer/Vacances a 001.png"
cp src/rouge.png Renommer/b.png
wait_for "Renommer/Vacances b 002.png"
idle
[[ $(ls Renommer | wc -l) == 2 ]]
rule '{"folder":"'"$HOME"'/Classer","action":"sort","params":{"by":"type"}}'
cp src/rouge.png src/table.csv Classer/
wait_for Classer/Images/rouge.png
wait_for Classer/Documents/table.csv
rule '{"folder":"'"$HOME"'/Doubles","action":"duplicates","params":{"mode":"move"}}'
head -c 5000 /dev/urandom > src/x.bin; head -c 5000 /dev/urandom > src/z.bin
cp src/x.bin Doubles/x.bin; idle
cp src/x.bin Doubles/copie.bin; cp src/z.bin Doubles/autre.bin
wait_for Doubles/Doublons/copie.bin
idle
{ test -e Doubles/x.bin && test -e Doubles/autre.bin && ! test -e Doubles/Doublons/autre.bin; } || fail $LINENO
echo "KARAKURI_ORGANISATION_OK" >&2

# 14. Script : confirmation exigée, chemin transmis tel quel (espaces, guillemets), journal.
mkdir -p Script
printf '#!/bin/sh\nprintf "%%s\\n" "$1" >> "$HOME/script.out"\necho "vu $1"\n' > src/script.sh
[[ $(k SetRule '{"folder":"'"$HOME"'/Script","action":"script","params":{"script":"'"$HOME"'/src/script.sh","confirmed":true}}') == *"exécutable"* ]]
chmod +x src/script.sh
[[ $(k SetRule '{"folder":"'"$HOME"'/Script","action":"script","params":{"script":"'"$HOME"'/src/script.sh"}}') == *"Confirmez"* ]]
rule '{"folder":"'"$HOME"'/Script","action":"script","params":{"script":"'"$HOME"'/src/script.sh","confirmed":true}}'
cp src/table.csv 'Script/a b « c » $(x).csv'
for i in {1..100}; do [[ -s script.out ]] && break; sleep .2; done
[[ $(cat script.out) == "$HOME/Script/a b « c » \$(x).csv" ]]
idle
grep -q 'vu ' .local/state/sora/karakuri.log
echo "KARAKURI_SCRIPT_OK" >&2

# 15. Annulation (AV1 logiciel, assez long pour être interrompu) et échec (fichier abîmé) : aucun
#     fichier temporaire laissé.
mkdir -p Long
rule '{"folder":"'"$HOME"'/Long","action":"video","params":{"format":"webm","codec":"av1"}}'
ffmpeg -hide_banner -loglevel error -f lavfi -i testsrc=duration=60:size=1280x720:rate=30 -c:v libx264 -preset ultrafast src/long.mp4
cp src/long.mp4 Long/
for i in {1..150}; do [[ $(k Status) == *long.mp4* ]] && break; sleep .2; done
sleep 1
k Cancel
idle
{ until_in failed long.mp4 && ! test -e Long/Convertis/long.webm; } || fail $LINENO
head -c 20000 /dev/urandom > Vidéos/cassé.mkv
idle
{ until_in failed cassé.mkv && ! test -e Vidéos/Convertis/cassé.mp4; } || fail $LINENO
leftovers || { echo "temporaires : $(find . -name '.karakuri-*')" >&2; exit 1; }
echo "KARAKURI_ANNULER_OK" >&2

# 16. Redémarrage : règles conservées, surveillance reprise ; retrait d'une règle.
count=$(k Rules | grep -o '"action"' | wc -l)
kill $hostpid; sleep .3
host
[[ $(k Rules | grep -o '"action"' | wc -l) == "$count" ]]
echo deux > Dépôt/note2.txt
wait_for NAS/note2.txt
k RemoveRule "$HOME/Dépôt"
echo trois > Dépôt/note3.txt
sleep 4
{ test -e Dépôt/note3.txt && ! test -e NAS/note3.txt; } || fail $LINENO
python3 -I -c 'import json,sys; d=json.load(open(sys.argv[1])); assert d["version"]==2 and len(d["rules"])==int(sys.argv[2])-1' .config/Sora/Karakuri.json "$count"
echo "KARAKURI_FICHIER_OK" >&2
touch success
