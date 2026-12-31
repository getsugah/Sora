#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
build=${1:?répertoire de compilation}
out=${2:?répertoire de sortie}
mkdir -p "$out"
root=$(mktemp -d "$out/pkg.XXXXXX")
lib="$root/usr/lib/sora"
effect="$root/usr/share/kwin/effects/soraoverview"
mkdir -p "$root"/{DEBIAN,usr/bin,usr/share/wayland-sessions,usr/share/applications,etc/xdg/menus} "$lib" "$effect"
cp -r experiments/desktop/symbols "$lib/"
# Sora UI : module QML compilé (un greffon, QML précompilé), trouvé via SORA_UI_PATH (sora-session).
mkdir -p "$lib/ui/Sora/UI"
install -m644 "$build/qml/Sora/UI/qmldir" "$build/qml/Sora/UI/soraui.qmltypes" "$lib/ui/Sora/UI/"
install -m755 -s "$build/qml/Sora/UI/libsoraui.so" "$lib/ui/Sora/UI/"
# Style Qt Quick Controls de Sora (QQuickStyle « Sora.Controls ») et Gallery (banc d'essai : /usr/lib/sora/sora-gallery).
mkdir -p "$lib/ui/Sora/Controls"
install -m644 "$build/qml/Sora/Controls/qmldir" "$build/qml/Sora/Controls/sorastyle.qmltypes" "$lib/ui/Sora/Controls/"
install -m755 -s "$build/qml/Sora/Controls/libsorastyle.so" "$lib/ui/Sora/Controls/"
install -m755 -s "$build/gallery/sora-gallery" "$lib/"
# Style Qt Widgets « Sora » pour toutes les applications Qt (qt6ct : style=Sora).
qtstyles="$root$(qtpaths6 --query QT_INSTALL_PLUGINS)/styles"
mkdir -p "$qtstyles"
install -m644 -s "$build/qtplugins/styles/libsorastyle.so" "$qtstyles/"
# Accès du shell à org_kde_plasma_window_management (docs/KWIN.md) : fiche
# déclarant l'interface et menu XDG pour que KService l'indexe.
cp experiments/wm-probe/sora-applications.menu "$root/etc/xdg/menus/"
cat > "$root/usr/share/applications/org.sora.Shell.desktop" <<'EOT'
[Desktop Entry]
Type=Application
Name=Shell Sora
Exec=/usr/lib/sora/sora-probe
NoDisplay=true
X-KDE-Wayland-Interfaces=org_kde_plasma_window_management,org_kde_kwin_keystate
EOT
cp -r experiments/overview/{metadata.json,contents} "$effect/"
cp experiments/desktop/*.qml experiments/desktop/launcher.js experiments/panel/windows.js design/maquettes/Landscape.qml \
   experiments/overview/contents/ui/DockLayout.js "$lib/"
cp -r experiments/desktop/dock "$lib/"
install -m755 "$build"/{sora-probe,sora-sample,sora-karakuri-task} scripts/kvm/start-desktop "$lib/"
# Interface Qt de Sora. Repli GTK pour les pages en cours de portage et les commandes Hashi.
install -m755 "$build/musubi/musubi-qt" "$lib/musubi"
install -m644 experiments/musubi/Navigation.js experiments/musubi/PageTabs.qml "$lib/"
install -m644 experiments/musubi/{Musubi,ToolSettings,Radios,Sound,Screens,HakoClicks,InputSettings,DateSettings,GameShiftSettings,GamingSettings,BackupSettings,MaintenanceSettings,DriverSettings,HashiSettings,SharingSettings,PeripheralSettings,BootSettings,ServiceSettings,PrintSettings,DiskSettings,ApplicationSettings}.qml "$lib/"
install -m755 ../musubi-sora/target/debug/musubi "$lib/musubi-gtk"
install -m755 scripts/kvm/sora-session "$root/usr/bin/"
# Thèmes de démarrage (GRUB, Plymouth), activés par sora-boot-theme (installateur).
mkdir -p "$root/usr/share/sora/boot"
cp -r experiments/boot/grub/sora "$root/usr/share/sora/boot/grub"
cp -r experiments/boot/plymouth/sora "$root/usr/share/sora/boot/plymouth"
install -m755 experiments/boot/sora-boot-theme "$lib/"
# Écran de connexion graphique (greetd + cage), avec retour à agreety en cas d'échec.
install -m755 "$build"/sora-greeter experiments/greeter/sora-greeter-session "$lib/"
# Capture d'écran et vidéo : touche Impr. écran (launcher.js) → org.sora.Capture (activation D-Bus).
install -m755 "$build"/sora-capture "$lib/"
cp experiments/capture/{Capture,Recording}.qml "$lib/"
cp experiments/capture/org.sora.Capture.desktop "$root/usr/share/applications/"
mkdir -p "$root/usr/share/dbus-1/services"
printf '[D-BUS Service]\nName=org.sora.Capture\nExec=/usr/lib/sora/sora-capture\n' >"$root/usr/share/dbus-1/services/org.sora.Capture.service"
install -m644 experiments/greeter/Greeter.qml "$lib/"
# Hako : application à part entière et gestionnaire par défaut des dossiers (session Sora).
install -m755 scripts/kvm/hako scripts/kvm/sora-qt-theme "$lib/"
mkdir -p "$lib/share/qt6ct"
cp -r scripts/kvm/share/qt6ct/colors "$lib/share/qt6ct/"
# Couleurs Sora des applications GTK4/libadwaita (importées par ~/.config/gtk-4.0/gtk.css, voir toolkits.cpp).
mkdir -p "$lib/share/gtk-4.0"
install -m644 scripts/kvm/share/gtk-4.0/Sora-sombre.css scripts/kvm/share/gtk-4.0/Sora-clair.css "$lib/share/gtk-4.0/"
# Applications KDE : couleurs Sora (KF6 lit les groupes [Colors:*] de kdeglobals). Sombre par
# défaut pour la session (XDG_CONFIG_DIRS) ; en clair, le bureau écrit ~/.config/kdeglobals.
# Thèmes GTK3 de Sora (clair et sombre), choisis par le shell (toolkits.cpp).
mkdir -p "$root/usr/share/themes"
cp -r scripts/kvm/share/themes/Sora scripts/kvm/share/themes/Sora-sombre "$root/usr/share/themes/"
chmod -R go-w "$root/usr/share/themes"
install -D -m644 -t "$root/usr/share/color-schemes" scripts/kvm/share/color-schemes/SoraSombre.colors \
    scripts/kvm/share/color-schemes/SoraClair.colors
install -D -m644 scripts/kvm/share/color-schemes/SoraSombre.colors "$lib/xdg/kdeglobals"
# Vignettes des paysages Sora pour le choix du fond dans Musubi.
install -D -m644 -t "$root/usr/share/sora/wallpapers" scripts/kvm/share/sora/wallpapers/*.png
# Kotoba : terminal de Sora, palettes à côté de l'exécutable, terminal par défaut
# de la session (xdg-terminal-exec et x-terminal-emulator dans /usr/lib/sora, en tête du PATH).
install -m755 "$build/kotoba/kotoba" scripts/kvm/xdg-terminal-exec "$lib/"
cp -r experiments/kotoba/color-schemes "$lib/"
ln -sf kotoba "$lib/x-terminal-emulator"
# Fude : éditeur de texte, application par défaut des fichiers texte (sora-mimeapps.list).
install -m755 "$build/fude/fude" "$lib/"
# Kagami : visionneuse de photos, application par défaut des images (sora-mimeapps.list).
install -m755 "$build/kagami/kagami" "$lib/"
cp experiments/kagami/Kagami.qml "$lib/"
# Eiga : vidéos (libmpv pour la lecture, ffmpeg pour les modifications), application par défaut des vidéos.
install -m755 "$build/eiga/eiga" "$lib/"
cp experiments/eiga/Eiga.qml "$lib/"
# Tsutsumi : archives (libarchive, 7-Zip pour le 7z), application par défaut des archives.
install -m755 "$build/tsutsumi/tsutsumi" "$lib/"
cp experiments/tsutsumi/Tsutsumi.qml "$lib/"
# Tana : logithèque (PackageKit, Flatpak système, extrepo), paquets .deb ouverts depuis Hako.
install -m755 "$build/tana/tana" experiments/tana/tana-helper "$lib/"
cp experiments/tana/Tana.qml "$lib/"
# Fiches des logiciels du dépôt Sora (docs/DEPOT.md), affichées seulement si le dépôt est configuré.
install -D -m644 experiments/tana/catalogue/sora.xml "$root/usr/share/swcatalog/xml/sora.xml"
install -D -m644 -t "$root/usr/share/swcatalog/icons/sora/128x128" experiments/tana/catalogue/icons/*.png
install -D -m644 -t "$root/usr/share/sora/catalogue" experiments/tana/catalogue/captures/*.jpg
install -m755 experiments/panel/sora-charge-limit "$lib/"
# Applet Blueman (et son icône de zone de notification, absente de Sora) : environ 100 Mo de mémoire
# en permanence. Pas lancé dans une session Sora ; Musubi gère le Bluetooth et ouvre Blueman au besoin,
# l'applet démarrant alors par D-Bus.
install -D -m644 /dev/stdin "$root/usr/lib/systemd/user/app-blueman@autostart.service.d/sora.conf" <<'EOT'
[Unit]
ConditionEnvironment=!XDG_CURRENT_DESKTOP=Sora
EOT
install -D -m644 experiments/panel/org.sora.battery.policy "$root/usr/share/polkit-1/actions/org.sora.battery.policy"
install -D -m644 experiments/tana/org.sora.tana.policy "$root/usr/share/polkit-1/actions/org.sora.tana.policy"
# Icônes AppStream de Debian téléchargées avec les listes (les adresses distantes sont souvent périmées).
install -D -m644 /dev/stdin "$root/etc/apt/apt.conf.d/60sora-appstream-icons" <<'EOT'
Acquire::IndexTargets::deb::DEP-11-icons-small::DefaultEnabled "true";
Acquire::IndexTargets::deb::DEP-11-icons::DefaultEnabled "true";
Acquire::IndexTargets::deb::DEP-11-icons-hidpi::DefaultEnabled "true";
EOT
# Vérification des mises à jour : 10 min après l'ouverture de session puis toutes les 6 h
# (notification une fois par jour au plus, réglable dans Tana).
install -D -m644 /dev/stdin "$root/usr/lib/systemd/user/sora-tana-check.service" <<'EOT'
[Unit]
Description=Tana : recherche des mises à jour
PartOf=sora-session.target

[Service]
Type=simple
ExecStart=/usr/lib/sora/tana --check
Nice=10
IOSchedulingClass=idle
EOT
install -D -m644 /dev/stdin "$root/usr/lib/systemd/user/sora-tana-check.timer" <<'EOT'
[Unit]
Description=Tana : recherche régulière des mises à jour
PartOf=sora-session.target

[Timer]
OnActiveSec=10min
OnUnitActiveSec=6h
RandomizedDelaySec=5min
EOT
# Myaku : moniteur système (Ctrl+Maj+Échap, script KWin), fenêtre unique par D-Bus.
install -m755 "$build/myaku/myaku" "$lib/"
cp experiments/myaku/Myaku.qml "$lib/"
printf '[D-BUS Service]\nName=org.sora.Myaku\nExec=/usr/lib/sora/myaku\n' >"$root/usr/share/dbus-1/services/org.sora.Myaku.service"
# Relevé matériel réservé à root (mémoire, santé des disques) dans /run/sora/hardware,
# au démarrage puis toutes les heures ; capteur de température des disques SATA (drivetemp).
install -m755 experiments/myaku/myaku-hwinfo "$lib/"
install -D -m644 /dev/stdin "$root/usr/lib/systemd/system/sora-hardware-info.service" <<'EOT'
[Unit]
Description=Sora : relevé des informations matérielles pour Myaku

[Service]
Type=oneshot
ExecStart=/usr/lib/sora/myaku-hwinfo
Nice=10
IOSchedulingClass=idle
EOT
install -D -m644 /dev/stdin "$root/usr/lib/systemd/system/sora-hardware-info.timer" <<'EOT'
[Unit]
Description=Sora : relevé matériel régulier pour Myaku

[Timer]
OnBootSec=30s
OnUnitActiveSec=1h

[Install]
WantedBy=timers.target
EOT
mkdir -p "$root/usr/lib/systemd/system/timers.target.wants"
ln -sf ../sora-hardware-info.timer "$root/usr/lib/systemd/system/timers.target.wants/sora-hardware-info.timer"
install -D -m644 /dev/stdin "$root/usr/lib/modules-load.d/sora-drivetemp.conf" <<'EOT'
# Température des disques SATA (Myaku)
drivetemp
EOT
# Consommation du processeur (Mado) : le compteur RAPL n'est lisible que par root depuis
# Linux 5.10 (attaque Platypus). Choix assumé pour un poste personnel : lecture pour tous.
# Instantanés Btrfs : outil de restauration utilisé par Musubi (page Sauvegarde, onglet Instantanés).
install -D -m755 scripts/sora-instantanes "$root/usr/sbin/sora-instantanes"
install -D -m644 /dev/stdin "$root/usr/lib/udev/rules.d/70-sora-rapl.rules" <<'EOT'
SUBSYSTEM=="powercap", KERNEL=="intel-rapl:[0-9]*", ACTION=="add", RUN+="/bin/chmod 0444 /sys%p/energy_uj"
EOT
# Touches spéciales que KWin ne reçoit pas (codes au-delà de 255, specialkeys.h) : le shell lit
# ce petit périphérique, qui ne porte que des touches de fonction du constructeur.
install -D -m644 /dev/stdin "$root/usr/lib/udev/rules.d/70-sora-special-keys.rules" <<'EOT'
SUBSYSTEM=="input", KERNEL=="event*", ATTRS{name}=="Ideapad extra buttons", TAG+="uaccess"
EOT
install -D -m755 /dev/stdin "$root/DEBIAN/postinst" <<'EOT'
#!/bin/sh
set -e
if [ "$1" = configure ] && [ -d /run/systemd/system ]; then
    modprobe drivetemp 2>/dev/null || true
    udevadm trigger --subsystem-match=powercap --action=add 2>/dev/null || true
    for e in /sys/class/input/event*; do
        [ "$(cat "$e/device/name" 2>/dev/null)" = "Ideapad extra buttons" ] && udevadm trigger --action=change "$e" 2>/dev/null || true
    done
    systemctl daemon-reload || true
    systemctl start sora-hardware-info.timer sora-hardware-info.service || true
fi
# Thèmes de démarrage déjà activés (sora-boot-theme) : recopiés si le paquet les a changés
# (Plymouth vit dans l'initramfs, GRUB dans /boot).
if [ "$1" = configure ] && [ -f /etc/default/grub.d/sora.cfg ]; then
    sum=$(cd /usr/share/sora/boot && find . -type f -print0 | sort -z | xargs -0 sha256sum | sha256sum)
    if [ "$sum" != "$(cat /var/lib/sora/boot-theme.sum 2>/dev/null)" ]; then
        /usr/lib/sora/sora-boot-theme || true
    fi
fi
# Anciennes versions : dossiers de Sora créés en 775 (écriture du groupe) ; dpkg ne corrige pas un dossier existant.
if [ "$1" = configure ]; then
    for d in /usr/lib/sora /usr/share/sora /usr/share/kwin/effects/soraoverview; do
        [ -d "$d" ] && find "$d" -type d -perm -g+w -exec chmod g-w,o-w {} + || true
    done
fi
exit 0
EOT
install -m644 scripts/kvm/sora-mimeapps.list "$root/etc/xdg/"
# Décorations Sora : SORA_DECORATION_BUILD=<compilation de experiments/decoration>, obligatoire
# (sans elles KWin prend Breeze clair) ; SORA_DECORATION_BUILD=aucune pour un paquet d'essai.
# La configuration KWin propre à la session vit dans /usr/lib/sora/xdg (XDG_CONFIG_DIRS de sora-session).
if [[ -z ${SORA_DECORATION_BUILD:-} ]]; then
    echo "SORA_DECORATION_BUILD manquant : compiler experiments/decoration (ou SORA_DECORATION_BUILD=aucune)" >&2
    exit 1
fi
if [[ $SORA_DECORATION_BUILD != aucune ]]; then
    install -D -m644 "$SORA_DECORATION_BUILD/plugins/org.kde.kdecoration3/org.sora.decoration.so" \
        "$root/usr/lib/x86_64-linux-gnu/qt6/plugins/org.kde.kdecoration3/org.sora.decoration.so"
    strip --strip-debug "$root/usr/lib/x86_64-linux-gnu/qt6/plugins/org.kde.kdecoration3/org.sora.decoration.so"
    install -D -m644 /dev/stdin "$lib/xdg/kwinrc" <<'EOT'
[org.kde.kdecoration2]
library=org.sora.decoration
EOT
fi
# Pas de barrière aux bords des écrans : avec la valeur de KWin (100 px), le curseur bute
# à la jonction de deux écrans (« un trottoir », Getsugah). ~/.config/kwinrc reste prioritaire.
mkdir -p "$lib/xdg"
cat >>"$lib/xdg/kwinrc" <<'EOT'

[EdgeBarrier]
EdgeBarrier=0
CornerBarrier=false

# Animations d'ouverture, de fermeture et de réduction : avec les 200 ms de KWin, l'ouverture
# paraît « sèche » (Getsugah). Un peu plus longues et un zoom un peu plus marqué.
[Effect-scale]
Duration=280
InScale=0.85
OutScale=0.85

[Effect-squash]
Duration=300
EOT
# Pavé numérique actif à l'ouverture de la session (KWin : 0 = allumé). ~/.config/kcminputrc reste prioritaire.
install -D -m644 /dev/stdin "$lib/xdg/kcminputrc" <<'EOT'
[Keyboard]
NumLock=0

[Mouse]
cursorTheme=Adwaita
cursorSize=24
EOT
# Portails : choix explicite pour XDG_CURRENT_DESKTOP=Sora (sinon xdg-desktop-portal choisit
# au hasard des fichiers installés, LXQt compris). Fichiers, choix d'application, réglages : GTK
# en attendant les portails de Sora ; secrets : trousseau GNOME.
install -D -m644 /dev/stdin "$root/usr/share/xdg-desktop-portal/sora-portals.conf" <<'EOT'
[preferred]
default=gtk
org.freedesktop.impl.portal.Secret=gnome-keyring
EOT
install -D -m644 scripts/kvm/sora-session.target "$root/usr/lib/systemd/user/sora-session.target"
# Thème d'icônes Sora (hérite d'Adwaita) ; icônes des apps Sora aussi dans hicolor
python3 experiments/icons/make-icons.py "$root/usr/share/icons/Sora/scalable/apps" --theme >/dev/null
chmod -R u=rwX,go=rX "$root/usr/share/icons/Sora"
install -D -m644 -t "$root/usr/share/icons/hicolor/scalable/apps" \
    "$root"/usr/share/icons/Sora/scalable/apps/org.sora.{Hako,Kotoba,Capture,Fude,Kagami,Eiga,Tsutsumi,Tana,Myaku}.svg
mkdir -p "$lib/share/applications"
install -m644 scripts/kvm/share/applications/org.sora.{Hako,Kotoba,Fude,Kagami,Eiga,Tsutsumi,Tana,Myaku}.desktop "$lib/share/applications/"
# Écran de verrouillage de Sora pour le verrou de KWin (paquet « Plasma/Shell » limité à
# l'écran de verrouillage, trouvé grâce à XDG_DATA_DIRS de la session Sora seulement).
mkdir -p "$lib/share/plasma/shells"
cp -r scripts/kvm/share/plasma/shells/org.kde.plasma.desktop "$lib/share/plasma/shells/"
sed 's|^Exec=/usr/bin/musubi|Exec=/usr/lib/sora/musubi|' /usr/share/applications/org.musubi.Musubi.desktop > "$lib/share/applications/org.musubi.Musubi.desktop"
strip --strip-debug "$lib"/{sora-karakuri-task,musubi,musubi-gtk,sora-sample,sora-probe,kotoba,fude,kagami,eiga,tsutsumi,tana,myaku,sora-greeter,sora-capture}
for file in "$lib"/{sora-karakuri-task,musubi,musubi-gtk,sora-sample,sora-probe,kotoba,fude,kagami,eiga,tsutsumi,tana,myaku,sora-greeter,sora-capture}; do
    LC_ALL=C readelf -n "$file" | grep 'x86 ISA needed: x86-64-baseline'
done
cat > "$root/usr/share/wayland-sessions/sora.desktop" <<'EOT'
[Desktop Entry]
Type=Application
Name=Sora (prototype)
Exec=/usr/bin/sora-session
DesktopNames=Sora
EOT
cat > "$root/DEBIAN/control" <<'EOT'
Package: sora-session
Version: 0.1~preview123
Section: x11
Priority: optional
Architecture: amd64
Maintainer: Sora <sora@localhost>
Depends: musubi (>= 0.5.7), grub-btrfs (>= 4.14-0sora1), cage, kwin-wayland, kwin-common, kwin-data, xwayland, qdbus-qt6, libkscreen-bin, layer-shell-qt, liblayershellqtinterface6, qt6-wayland, libqt6waylandclient6, libqt6svg6, qt6-svg-plugins, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qtqml-workerscript, libgdk-pixbuf-2.0-0, libkwaylandclient6, libkf6service-bin, libkdecorations3-6, libkf6idletime6, libqtermwidget6-2, libkf6syntaxhighlighting6, libexiv2-28, kimageformat6-plugins, qt6-image-formats-plugins, libheif-plugin-libde265, libmpv2, ffmpeg, mesa-va-drivers, libarchive13t64, 7zip, qml6-module-qtquick-dialogs, qt6ct, qt6-xdgdesktopportal-platformtheme, fonts-jetbrains-mono, qt6-translations-l10n, nano, squashfs-tools, dbus-user-session, xdg-user-dirs, wl-clipboard, libkpipewirerecord6, packagekit, libpackagekitqt6-1, libappstreamqt3, appstream, flatpak, libflatpak0, extrepo, curl, gpg, pkexec, libqt6opengl6, libdrm-amdgpu1, libpolkit-qt6-1-1, polkitd, libvips-tools, libheif-plugin-aomenc, libheif-plugin-x265, libimage-exiftool-perl, tesseract-ocr, tesseract-ocr-fra, tesseract-ocr-eng, tesseract-ocr-osd, ocrmypdf, poppler-utils, libreoffice-writer-nogui | libreoffice-writer, libreoffice-calc-nogui | libreoffice-calc, libreoffice-impress-nogui | libreoffice-impress, b3sum, sora-upscale, mako-notifier (>= 1.10.0-1sora1)
Provides: polkit-1-auth-agent
Recommends: plymouth-label, unattended-upgrades, smartmontools, dmidecode, libfuse2t64, wireplumber, pipewire-pulse, sound-theme-freedesktop, pulseaudio-utils, fonts-inter, bluez, network-manager, wpasupplicant, power-profiles-daemon, nm-connection-editor, blueman, gvfs-backends
Description: Experimental Sora Wayland session with Musubi on Debian 13
EOT
# Dossiers en 755 quel que soit le masque de la machine de construction (sinon écriture pour le groupe).
find "$root" -type d -exec chmod 755 {} +
dpkg-deb --root-owner-group --build "$root" "$out/sora-session.deb"
