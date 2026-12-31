#!/bin/bash
# ISO d'installation Sora : ISO officielle Debian 13 (netinst) + réponses preseed.cfg
# + sous-volumes Btrfs (sora-sous-volumes) + habillage + installer-sora.sh à la fin.
#
#   construire-iso.sh DEBIAN.iso PAQUETS SORTIE.iso [--essai]
#
# PAQUETS : dossier avec musubi_*.deb, grub-btrfs_*.deb, sora-upscale_*.deb, mako-notifier_*sora*.deb et sora-session.deb.
# --essai : ajoute preseed-essai.cfg (installation entièrement automatique, efface /dev/vda) :
#           réservé aux machines virtuelles.
# Outils : xorriso, cpio, gzip, iconv, police Inter (fonts-inter).
set -euo pipefail
here=$(dirname "$(realpath "$0")")
scripts=$(dirname "$here")
theme=$(dirname "$scripts")/experiments/boot/grub/sora
iso=${1:?ISO Debian} packages=${2:?dossier des paquets} out=${3:?ISO de sortie}
test=false
[[ ${4:-} == --essai ]] && test=true
musubi=$(ls "$packages"/musubi_*_amd64.deb | sort -V | tail -1)
grubbtrfs=$(ls "$packages"/grub-btrfs_*_all.deb | sort -V | tail -1)
upscale=$(ls "$packages"/sora-upscale_*_amd64.deb | sort -V | tail -1)
mako=$(ls "$packages"/mako-notifier_*sora*_amd64.deb | sort -V | tail -1)
session=$packages/sora-session.deb
test -f "$musubi" && test -f "$grubbtrfs" && test -f "$upscale" && test -f "$mako" && test -f "$session"
work=$(mktemp -d -p "${TMPDIR:-/var/tmp}")
trap 'rm -rf "$work"' EXIT
new=$work/iso
mkdir -p "$new"/{sora,isolinux,install.amd/gtk,boot/grub/sora} "$work/orig"
cp "$musubi" "$grubbtrfs" "$upscale" "$mako" "$session" "$scripts/installer-sora.sh" "$scripts/sora-instantanes" "$scripts/depot/configurer.sh" "$scripts/depot/sora-archive-key.asc" "$here/fin-installation.sh" "$new/sora/"

# --- ajouts aux initrd : réponses, sous-volumes, et apparence de l'installeur graphique
# Chemins en usr/ : /lib et /bin sont des liens dans l'initrd, un vrai dossier les écraserait.
add=$work/add gtk=$work/add-gtk
mkdir -p "$add/usr/lib/partman/finish.d" "$gtk"/usr/share/{graphics,themes/Sora/gtk-2.0,fonts/truetype/inter} "$gtk"/{usr/bin,etc/gtk-2.0}
cp "$here/preseed.cfg" "$add/preseed.cfg"
if $test; then cat "$here/preseed-essai.cfg" >> "$add/preseed.cfg"; fi
install -Dm755 "$here/sora-disques" "$add/usr/lib/sora/sora-disques"
install -m755 "$here/sora-sous-volumes" "$add/usr/lib/partman/finish.d/45sora-sous-volumes"
xorriso -osirrox on -indev "$iso" -extract /install.amd "$work/orig/install.amd" \
    -extract /md5sum.txt "$work/md5sum.txt" 2>/dev/null
chmod -R u+w "$work/orig" "$work/md5sum.txt"
# Matériel détecté : l'installeur demande ses paquets avec les recommandés, on retire l'option.
mkdir -p "$add/usr/lib/finish-install.d"
(cd "$work/orig" && zcat install.amd/initrd.gz | cpio -idm --quiet --no-absolute-filenames usr/lib/finish-install.d/08hw-detect)
sed 's/apt-install --with-recommends /apt-install /' "$work/orig/usr/lib/finish-install.d/08hw-detect" > "$add/usr/lib/finish-install.d/08hw-detect"
chmod 755 "$add/usr/lib/finish-install.d/08hw-detect"
(cd "$work/orig" && zcat install.amd/gtk/initrd.gz | cpio -idm --quiet --no-absolute-filenames \
    usr/bin/gtk-set-font usr/share/themes/Clearlooks/gtk-2.0/gtkrc)
# Thème Clearlooks de Debian, avec les couleurs de Sora (sombre).
awk -v sora="$here/habillage/gtkrc" '
    { print }
    /^}/ && !done { while ((getline l < sora) > 0 && l != "# --- fin") print l; done = 1 }
    END { while ((getline l < sora) > 0) print l }
' "$work/orig/usr/share/themes/Clearlooks/gtk-2.0/gtkrc" > "$gtk/usr/share/themes/Sora/gtk-2.0/gtkrc"
printf 'gtk-theme-name = "Sora"\ngtk-font-name = "Inter 10"\n' > "$gtk/etc/gtk-2.0/gtkrc"
sed -e 's/^DEFAULT_FONT="DejaVu Sans"$/DEFAULT_FONT="Inter"/' -e 's/^FONT_SIZE=9$/FONT_SIZE=10/' \
    "$work/orig/usr/bin/gtk-set-font" > "$gtk/usr/bin/gtk-set-font"
grep -q 'DEFAULT_FONT="Inter"' "$gtk/usr/bin/gtk-set-font"
chmod 755 "$gtk/usr/bin/gtk-set-font"
cp "$here/habillage/bandeau.png" "$gtk/usr/share/graphics/logo_debian.png"
cp /usr/share/fonts/opentype/inter/Inter-{Regular,Bold}.otf "$gtk/usr/share/fonts/truetype/inter/"
# Le noyau lit les archives à la suite : celle de Sora, ajoutée à la fin, l'emporte.
archive() { (cd "$1" && find . -mindepth 1 | sort | cpio -o -H newc -R 0:0 --quiet | gzip -9n); }
archive "$add" > "$work/add.gz"
archive "$gtk" > "$work/add-gtk.gz"
cat "$work/orig/install.amd/initrd.gz" "$work/add.gz" > "$new/install.amd/initrd.gz"
cat "$work/orig/install.amd/gtk/initrd.gz" "$work/add.gz" "$work/add-gtk.gz" > "$new/install.amd/gtk/initrd.gz"

# --- menus de démarrage : GRUB (UEFI) et ISOLINUX (BIOS)
cp "$here/habillage/grub.cfg" "$new/boot/grub/grub.cfg"
cp "$theme"/*.png "$theme"/*.pf2 "$new/boot/grub/sora/"
# Thème du système installé, sans le compte à rebours : l'ISO attend un choix.
awk 'BEGIN{RS="\n\\+ "; ORS=""} NR==1{print; next} !/__timeout__/{print "\n+ " $0}' "$theme/theme.txt" > "$new/boot/grub/sora/theme.txt"
cp "$here/habillage/menu-bios.png" "$new/isolinux/splash.png"
iconv -f UTF-8 -t CP437 "$here/habillage/menu-bios.cfg" > "$new/isolinux/menu.cfg"

# --- sommes de contrôle de l'ISO (vérification proposée par l'installeur)
(cd "$new" && find . -type f | sort) > "$work/files"
awk 'NR==FNR{skip[$0]=1; next} !($2 in skip)' "$work/files" "$work/md5sum.txt" > "$new/md5sum.txt"
(cd "$new" && while read -r f; do md5sum "$f"; done < "$work/files") >> "$new/md5sum.txt"

# L'ISO Debian est modifiée sans être dépaquetée : amorçages BIOS et UEFI (signé) inchangés.
rm -f "$out"
xorriso -indev "$iso" -outdev "$out" -volid 'Sora Debian 13' -map "$new" / \
    -boot_image any replay > "$work/xorriso.log" 2>&1 || { cat "$work/xorriso.log" >&2; exit 1; }
test -s "$out"
(cd "$(dirname "$out")" && sha256sum "$(basename "$out")" > "$(basename "$out").sha256")
echo "ISO : $out"
