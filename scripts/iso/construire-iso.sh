#!/bin/bash
# ISO d'installation Sora : ISO officielle Debian 13 (netinst) + réponses preseed.cfg
# + installer-sora.sh lancé à la fin de l'installation.
#
#   construire-iso.sh DEBIAN.iso PAQUETS SORTIE.iso [--essai]
#
# PAQUETS : dossier avec musubi_*.deb et sora-session.deb.
# --essai : ajoute preseed-essai.cfg (installation entièrement automatique, efface /dev/vda) :
#           réservé aux machines virtuelles.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
scripts=$(dirname "$here")
iso=${1:?ISO Debian} packages=${2:?dossier des paquets} out=${3:?ISO de sortie}
test=false
[[ ${4:-} == --essai ]] && test=true
musubi=$(ls "$packages"/musubi_*_amd64.deb | sort -V | tail -1)
session=$packages/sora-session.deb
test -f "$musubi" && test -f "$session"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/sora" "$work/gtk"
cp "$musubi" "$session" "$scripts/installer-sora.sh" "$scripts/sora-instantanes" "$here/fin-installation.sh" "$work/sora/"
# Réponses dans les deux initrd (installation texte et graphique).
cp "$here/preseed.cfg" "$work/preseed.cfg"
if $test; then cat "$here/preseed-essai.cfg" >> "$work/preseed.cfg"; fi
xorriso -osirrox on -indev "$iso" -extract /install.amd/initrd.gz "$work/initrd.gz" \
    -extract /install.amd/gtk/initrd.gz "$work/gtk/initrd.gz" -extract /md5sum.txt "$work/md5sum.txt" 2>/dev/null
chmod u+w "$work"/initrd.gz "$work"/gtk/initrd.gz "$work"/md5sum.txt
for initrd in "$work/initrd.gz" "$work/gtk/initrd.gz"; do
    gunzip "$initrd"
    (cd "$work" && echo preseed.cfg | cpio -H newc -o -A -F "${initrd%.gz}" 2>/dev/null)
    gzip -9 "${initrd%.gz}"
done
# Sommes de contrôle de l'ISO (vérification proposée par l'installeur).
sum() { md5sum "$1" | cut -d' ' -f1; }
sed -i -e "s|^[0-9a-f]*  ./install.amd/initrd.gz$|$(sum "$work/initrd.gz")  ./install.amd/initrd.gz|" \
       -e "s|^[0-9a-f]*  ./install.amd/gtk/initrd.gz$|$(sum "$work/gtk/initrd.gz")  ./install.amd/gtk/initrd.gz|" "$work/md5sum.txt"
for f in "$work"/sora/*; do echo "$(sum "$f")  ./sora/$(basename "$f")"; done >> "$work/md5sum.txt"
# L'ISO Debian est modifiée sans être dépaquetée : démarrage BIOS et UEFI inchangés.
rm -f "$out"
xorriso -indev "$iso" -outdev "$out" -volid 'Sora Debian 13' \
    -map "$work/sora" /sora -map "$work/initrd.gz" /install.amd/initrd.gz \
    -map "$work/gtk/initrd.gz" /install.amd/gtk/initrd.gz -map "$work/md5sum.txt" /md5sum.txt \
    -boot_image any replay 2>&1 | grep -E "FAILURE|SORRY|completed" || true
test -s "$out"
(cd "$(dirname "$out")" && sha256sum "$(basename "$out")" > "$(basename "$out").sha256")
echo "ISO : $out"
