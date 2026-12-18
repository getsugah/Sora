#!/bin/bash
# Planche de validation : icônes à 128 et 48 px sur fond sombre et clair.
set -euo pipefail
cd "$(dirname "$0")"
out=${1:-planche.png}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
names=(org.musubi.Musubi org.sora.Hako org.sora.Kotoba org.sora.Capture nm-connection-editor blueman org.xfce.mousepad qt6ct)
labels=(Musubi Hako Kotoba "Capture d'écran" Réseau Bluetooth "Éditeur de texte" "Apparence Qt")
cp /home/kaji/Dev/musubi-sora/data/icons/org.musubi.Musubi.svg "$tmp/" 2>/dev/null || true
for bg in "#151D28:#E9EDF2" "#E9EDF2:#151D28"; do
  b=${bg%%:*}; fg=${bg##*:}; row=()
  for i in "${!names[@]}"; do
    n=${names[$i]}; s=scalable/$n.svg; [[ -f $s ]] || s=$tmp/$n.svg
    rsvg-convert -w 128 -h 128 "$s" -o "$tmp/$n-128.png"
    rsvg-convert -w 48 -h 48 "$s" -o "$tmp/$n-48.png"
    magick -size 200x250 "xc:$b" \
      "$tmp/$n-128.png" -geometry +36+20 -composite \
      "$tmp/$n-48.png" -geometry +76+160 -composite \
      -font "${FONT:-/usr/share/fonts/opentype/inter/Inter-Regular.otf}" -pointsize 15 -fill "$fg" -gravity south -annotate +0+14 "${labels[$i]}" \
      "$tmp/c-$i.png"
    row+=("$tmp/c-$i.png")
  done
  magick "${row[@]}" +append "$tmp/r-${b#\#}.png"
done
magick "$tmp/r-151D28.png" "$tmp/r-E9EDF2.png" -append "$out"
echo "$out"
