#!/bin/bash
# sora-plasma : Sora sur Plasma (thème global, couleurs, fond, Kiosk). La décoration, Hako,
# Kotoba et Musubi viennent de sora-session : les deux sessions coexistent pour comparer.
#   plasma/build-deb.sh <dossier de sortie>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
out=${1:?dossier de sortie}
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
share=$root/usr/share
mkdir -p "$share/plasma/look-and-feel" "$share/color-schemes" "$share/wallpapers" \
    "$root/etc/xdg/menus/applications-merged" "$share/applications" "$root/DEBIAN"
cp -r "$here/look-and-feel/org.sora.desktop" "$share/plasma/look-and-feel/"
cp "$here"/../scripts/kvm/share/color-schemes/*.colors "$share/color-schemes/"
cp -r "$here/wallpaper/Sora" "$share/wallpapers/"
# plasma-applications.menu (XDG_MENU_PREFIX=plasma-) lit plasma-applications-merged.
install -m644 "$here/kiosk/applications-merged/sora-plasma.menu" "$root/etc/xdg/menus/applications-merged/"
install -D -m644 "$here/kiosk/applications-merged/sora-plasma.menu" "$root/etc/xdg/menus/plasma-applications-merged/sora-plasma.menu"
# Réglages par défaut de tous les comptes : thème global Sora, couleurs, décoration, Kiosk.
# Couleurs complètes (KF6 lit les groupes [Colors:*] de kdeglobals, pas seulement le nom).
{ cat "$here/kiosk/kdeglobals"; echo; sed '/^\[General\]/,/^$/d' "$here/../scripts/kvm/share/color-schemes/SoraSombre.colors"; } > "$root/etc/xdg/kdeglobals.tmp"
cat "$root/etc/xdg/kdeglobals.tmp" - > "$root/etc/xdg/kdeglobals" <<'EOT'

[KDE]
LookAndFeelPackage=org.sora.desktop

[General]
ColorScheme=SoraSombre
font=Inter,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1
fixed=JetBrains Mono,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1

[Icons]
Theme=breeze-dark
EOT
rm "$root/etc/xdg/kdeglobals.tmp"
install -D -m644 "$here/sora-logo.svg" "$share/icons/hicolor/scalable/apps/sora-logo.svg"
install -D -m644 /dev/stdin "$root/etc/xdg/kwinrc" <<'EOT'
[org.kde.kdecoration2]
library=org.sora.decoration
theme=
EOT
install -D -m644 /dev/stdin "$root/etc/xdg/kscreenlockerrc" <<'EOT'
[Greeter]
Theme=org.sora.desktop
WallpaperPlugin=org.kde.image

[Greeter][Wallpaper][org.kde.image][General]
Image=file:///usr/share/wallpapers/Sora/contents/images/2560x1440.png
EOT
# Hako et Kotoba (sora-session) visibles aussi dans la session Plasma.
for app in org.sora.Hako org.sora.Kotoba; do ln -s "/usr/lib/sora/share/applications/$app.desktop" "$share/applications/$app.desktop"; done
cat > "$root/DEBIAN/control" <<'EOT'
Package: sora-plasma
Version: 0.1~essai1
Architecture: amd64
Maintainer: Getsugah <145899987+getsugah@users.noreply.github.com>
Depends: sora-session, plasma-workspace, plasma-desktop, kwin-wayland, breeze, breeze-icon-theme, breeze-cursor-theme
Description: Sora sur Plasma
 Thème global Sora pour Plasma 6 : îlots en haut, dock en bas qui s'efface sous les
 fenêtres, couleurs, fond et décoration Sora, bureau verrouillé (Kiosk), Musubi à la
 place des Paramètres système.
EOT
mkdir -p "$out"
dpkg-deb --root-owner-group -b "$root" "$out/sora-plasma.deb" >/dev/null
echo "$out/sora-plasma.deb"
