#!/bin/bash
# Installe le bureau Sora sur un Debian 13 (trixie) minimal fraîchement installé, sur un
# vrai ordinateur. Préparation conseillée dans l'installeur Debian : aucun environnement de
# bureau coché, seulement « serveur SSH » et « utilitaires usuels du système ».
#
# Usage (en root) :
#   installer-sora.sh [--utilisateur NOM] [--nvidia] [--verifier] DOSSIER
#   DOSSIER contient musubi_*.deb, grub-btrfs_*.deb, sora-upscale_*.deb, mako-notifier_*sora*.deb et sora-session.deb (copiés par scp par exemple).
#   --utilisateur : compte qui ouvrira Sora (par défaut : le compte créé à l'installation).
#   --nvidia      : pilote propriétaire NVIDIA (sinon nouveau, libre, est utilisé).
#   --verifier    : contrôles seulement, aucune modification.
#   Racine en Btrfs (installeur Debian : sous-volume @rootfs) : dossiers personnels dans
#   @home (déjà fait par l'ISO Sora, avec ses autres sous-volumes) et instantanés Snapper (voir scripts/sora-instantanes) ; --sans-instantanes l'évite.
# Le script peut être relancé : il ne refait que ce qui manque. Journal :
# /var/log/sora-installation.log. Une connexion SSH en cours n'est pas coupée : le réseau
# passe à NetworkManager au redémarrage.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive LC_ALL=C.UTF-8 PATH=/usr/sbin:/usr/bin:/sbin:/bin

user="" nvidia=false check=false snapshots=true dir=""
here=$(dirname "$(realpath "$0")")
while [[ $# -gt 0 ]]; do
    case $1 in
        --utilisateur) user=${2:?nom manquant}; shift 2 ;;
        --nvidia) nvidia=true; shift ;;
        --verifier) check=true; shift ;;
        --sans-instantanes) snapshots=false; shift ;;
        -h|--help) sed -n '2,17p' "$0"; exit 0 ;;
        *) dir=$1; shift ;;
    esac
done
say() { printf '\n== %s\n' "$*"; }
fail() { printf '\nErreur : %s\n' "$*" >&2; exit 1; }

# ---------------------------------------------------------------- contrôles
[[ $EUID == 0 ]] || fail "lancer en root (sudo bash $0 …)."
. /etc/os-release
[[ ${VERSION_CODENAME:-} == trixie ]] || fail "Debian 13 (trixie) attendu, trouvé : ${PRETTY_NAME:-inconnu}."
[[ $(dpkg --print-architecture) == amd64 ]] || fail "architecture amd64 attendue."
[[ -n $dir && -d $dir ]] || fail "dossier des paquets Sora manquant (voir --help)."
dir=$(realpath "$dir")
musubi=$(ls "$dir"/musubi_*.deb 2>/dev/null | sort -V | tail -n1 || true)
session=$dir/sora-session.deb
[[ -f $musubi ]] || fail "musubi_*.deb absent de $dir."
[[ -f $session ]] || fail "sora-session.deb absent de $dir."
# Dépendance de sora-session depuis la preview94 (instantanés dans le menu de démarrage).
grubbtrfs=$(ls "$dir"/grub-btrfs_*.deb 2>/dev/null | sort -V | tail -n1 || true)
[[ -f $grubbtrfs ]] || fail "grub-btrfs_*.deb absent de $dir (scripts/grub-btrfs/construire.sh)."
# Dépendance de sora-session depuis la preview117 (agrandissement haute qualité de Karakuri).
upscale=$(ls "$dir"/sora-upscale_*.deb 2>/dev/null | sort -V | tail -n1 || true)
[[ -f $upscale ]] || fail "sora-upscale_*.deb absent de $dir (scripts/upscale/paquet.sh)."
# mako corrigé (bulle figée), exigé par sora-session depuis la preview118.
mako=$(ls "$dir"/mako-notifier_*sora*.deb 2>/dev/null | sort -V | tail -n1 || true)
[[ -f $mako ]] || fail "mako-notifier_*sora*.deb absent de $dir (scripts/mako/paquet.sh)."
if [[ -z $user ]]; then
    user=$(getent passwd | awk -F: '$3 >= 1000 && $3 < 60000 && $7 !~ /nologin|false/ {print $1; exit}')
fi
[[ -n $user ]] && id "$user" >/dev/null 2>&1 || fail "compte utilisateur introuvable (option --utilisateur)."
home=$(getent passwd "$user" | cut -d: -f6)
for dm in gdm3 sddm lightdm lxdm; do
    if systemctl is-enabled "$dm" >/dev/null 2>&1; then
        fail "$dm est actif : ce script vise un Debian minimal, sans autre bureau."
    fi
done
gpu=$(lspci -nn 2>/dev/null | grep -Ei 'vga|3d|display' || true)
cpu=$(grep -m1 vendor_id /proc/cpuinfo | awk '{print $3}')
say "Machine"
echo "Utilisateur Sora : $user ($home)"
echo "Processeur : $cpu"
echo "Graphique : ${gpu:-non détecté}"
if grep -qi nvidia <<<"$gpu" && ! $nvidia; then
    echo "Carte NVIDIA détectée : pilote libre (nouveau) par défaut ; --nvidia pour le pilote propriétaire."
fi
echo "Paquets : $(basename "$musubi"), $(basename "$session")"
rootfs=$(findmnt -no FSTYPE /)
if [[ $rootfs == btrfs ]] && $snapshots; then
    [[ -f $here/sora-instantanes ]] || fail "sora-instantanes absent à côté du script."
    [[ $(findmnt -no FSROOT /) == /@rootfs ]] ||
        fail "racine Btrfs hors de @rootfs : instantanés non pris en charge (--sans-instantanes pour continuer)."
    echo "Racine : Btrfs (@rootfs) → instantanés Snapper et @home"
else
    echo "Racine : $rootfs, sans instantanés"
fi
if $check; then
    getent hosts deb.debian.org >/dev/null && echo "Réseau : OK" || echo "Réseau : deb.debian.org injoignable"
    echo "Vérification terminée, rien n'a été modifié."
    exit 0
fi
getent hosts deb.debian.org >/dev/null || fail "deb.debian.org injoignable : vérifier le réseau."
exec > >(tee -a /var/log/sora-installation.log) 2>&1
echo "--- $(date -Is) installation Sora"

# ---------------------------------------------------------------- dépôts Debian
say "Dépôts Debian (main, contrib, non-free-firmware, non-free)"
# Installation depuis une clé ou un DVD : l'installeur Debian ne retire la source « cdrom »
# qu'à la toute fin, après ce script ; apt-get update échouerait dessus.
if [[ -f /etc/apt/sources.list ]]; then sed -i -E 's/^deb cdrom:/# deb cdrom:/' /etc/apt/sources.list; fi
if [[ -f /etc/apt/sources.list.d/debian.sources ]]; then
    sed -i -E 's/^Components:.*/Components: main contrib non-free non-free-firmware/' /etc/apt/sources.list.d/debian.sources
else
    sed -i -E '/^deb(-src)? /{s/ main.*$/ main contrib non-free non-free-firmware/}' /etc/apt/sources.list
fi
apt-get update

# ---------------------------------------------------------------- système
say "Système, micrologiciels, bureau Sora et Musubi"
packages=(
    # session et services
    systemd-timesyncd dbus-user-session libpam-systemd sudo locales console-setup kbd
    # protections que Debian n'apporte qu'en « recommandés » du noyau et de systemd
    apparmor libnss-systemd ca-certificates
    greetd cage plymouth plymouth-label polkitd at-spi2-core udisks2 upower
    network-manager wpasupplicant bluez power-profiles-daemon
    pipewire-audio pipewire-pulse wireplumber rtkit pulseaudio-utils
    # graphique
    xwayland libgl1-mesa-dri libegl-mesa0 mesa-vulkan-drivers mesa-utils
    # micrologiciels (Wi-Fi, Bluetooth, cartes graphiques, son)
    firmware-linux firmware-misc-nonfree firmware-iwlwifi firmware-realtek firmware-atheros
    firmware-brcm80211 firmware-sof-signed firmware-amd-graphics
    # fichiers et disques
    gvfs-backends ntfs-3g exfatprogs dosfstools unzip
    # polices, icônes, outils de bureau
    fonts-inter fonts-dejavu-core fonts-noto-color-emoji adwaita-icon-theme hicolor-icon-theme
    xdg-utils xdg-user-dirs libnotify-bin
    # applications de départ
    firefox-esr firefox-esr-l10n-fr mousepad imv
    # Installation sans les paquets « recommandés » : ceux de KWin entraînaient tout Plasma
    # (bureau, Discover, KDE Connect, Paramètres système…), ceux de lxqt-policykit (ancien agent polkit) une partie
    # de LXQt, soit environ 900 paquets inutiles. Les recommandés utiles sont repris ici.
    # son des portables, Wi-Fi (réglementation, micrologiciels), disques chiffrés, partage de connexion
    alsa-ucm-conf alsa-topology-conf wireless-regdb firmware-intel-misc firmware-mediatek
    firmware-ath9k-htc firmware-carl9170 systemd-cryptsetup dnsmasq-base usb-modeswitch
    # vidéo accélérée et lecture dans Firefox, icônes SVG et images (WebP…) des applications Qt
    mesa-va-drivers mesa-vdpau-drivers libavcodec61 qt6-svg-plugins qt6-image-formats-plugins
    # portail des applications (dialogues de fichiers, thème sombre à chaud, Flatpak)
    xdg-desktop-portal xdg-desktop-portal-gtk
    # éditeurs proposés par le centre de contrôle, clés USB et téléphones, Bluetooth (fichiers)
    nm-connection-editor blueman gvfs-fuse bluez-obexd usbmuxd pkexec
    # polices pour les pages en d'autres écritures (dont le japonais), correcteur français
    fonts-noto-core fonts-noto-cjk hunspell-fr
    # outils courants
    git rsync less fdisk e2fsprogs pciutils usbutils zstd fwupd smartmontools
    # applications AppImage, lecture audio et vidéo des applications GTK
    libfuse2t64 gstreamer1.0-plugins-good
)
case $cpu in
    # i965 : vidéo matérielle jusqu'à la 4ᵉ génération (Haswell) ; intel-media : 5ᵉ génération et après.
    GenuineIntel) packages+=(intel-microcode intel-media-va-driver i965-va-driver firmware-intel-graphics) ;;
    AuthenticAMD) packages+=(amd64-microcode) ;;
esac
if $nvidia; then
    packages+=(linux-headers-amd64 nvidia-driver firmware-misc-nonfree firmware-nvidia-graphics nvidia-vulkan-icd)
fi
# Sora et Musubi dans la même opération : sora-session fournit l'agent polkit que réclame
# nm-connection-editor ; séparément, apt en choisissait un autre (ukui-polkit, avec Qt 5 et OpenCV).
apt-get install -y --no-install-recommends --no-install-suggests "${packages[@]}" "$musubi" "$grubbtrfs" "$upscale" "$mako" "$session"

# Mises à jour de Sora : dépôt APT Sora (réseau local de Getsugah, docs/DEPOT.md). Clé fournie à côté
# du script, vérifiée par son empreinte ; hors du réseau local, apt le signalera sans bloquer le reste.
say "Dépôt Sora (mises à jour)"
if [[ -f $here/configurer.sh ]]; then
    sh "$here/configurer.sh" || echo "Dépôt Sora non configuré : relancer plus tard configurer.sh en root." >&2
else
    echo "configurer.sh absent à côté du script : dépôt Sora non configuré." >&2
fi

# ---------------------------------------------------------------- configuration
say "Compte $user"
usermod -aG sudo,video,render,audio,plugdev,netdev,bluetooth "$user" 2>/dev/null ||
    usermod -aG video,render,audio,plugdev,netdev "$user"
install -d -o "$user" -g "$user" "$home/.config"
if [[ ! -f $home/.config/kxkbrc ]]; then
    layout=$(sed -n 's/^XKBLAYOUT="\([^",]*\).*/\1/p' /etc/default/keyboard)
    printf '[Layout]\nUse=true\nLayoutList=%s\n' "${layout:-fr}" >"$home/.config/kxkbrc"
    chown "$user:" "$home/.config/kxkbrc"
fi

if [[ $rootfs == btrfs ]] && $snapshots; then
    say "Instantanés Btrfs (Snapper)"
    apt-get install -y --no-install-recommends --no-install-suggests btrfs-progs snapper
    # Fourni par sora-session depuis la preview93 ; copie à côté du script pour les paquets plus anciens.
    [[ -x /usr/sbin/sora-instantanes ]] || install -m755 "$here/sora-instantanes" /usr/sbin/sora-instantanes
    cat >/etc/systemd/system/sora-instantanes.service <<'EOT'
[Unit]
Description=Sora : fin du passage des dossiers personnels dans @home
After=local-fs.target home.mount
RequiresMountsFor=/home
[Service]
Type=oneshot
ExecStart=/usr/sbin/sora-instantanes premier-demarrage
[Install]
WantedBy=multi-user.target
EOT
    systemctl daemon-reload 2>/dev/null || true
    sora-instantanes preparer
fi

say "Ouverture de session (greetd)"
cat >/etc/greetd/config.toml <<'EOT'
# Sora : écran de connexion graphique (cage + sora-greeter), puis session Sora.
# sora-greeter-session repasse à l'écran texte agreety si l'écran graphique échoue.
[terminal]
vt = 7
[default_session]
command = "/usr/lib/sora/sora-greeter-session"
user = "_greetd"
EOT
# Écran de connexion graphique : accès au processeur graphique pour le compte de greetd.
usermod -aG video,render _greetd
systemctl enable greetd
systemctl set-default graphical.target

say "Démarrage graphique (GRUB et Plymouth)"
/usr/lib/sora/sora-boot-theme

say "Réseau par NetworkManager (au prochain démarrage)"
# Les interfaces déclarées par l'installeur Debian dans /etc/network/interfaces restent
# utilisées jusqu'au redémarrage (SSH non coupé) ; NetworkManager les gère ensuite.
mkdir -p /etc/NetworkManager/conf.d
printf '[ifupdown]\nmanaged=true\n' >/etc/NetworkManager/conf.d/sora.conf
if grep -qE '^(auto|allow-hotplug) +[^l]' /etc/network/interfaces 2>/dev/null; then
    cp -n /etc/network/interfaces /etc/network/interfaces.avant-sora
    printf 'source /etc/network/interfaces.d/*\nauto lo\niface lo inet loopback\n' >/etc/network/interfaces.sora
    echo "Après redémarrage, /etc/network/interfaces ne gardera que lo (copie : interfaces.avant-sora)."
    cat >/etc/systemd/system/sora-reseau.service <<'EOT'
[Unit]
Description=Sora : réseau confié à NetworkManager (une seule fois)
DefaultDependencies=no
After=local-fs.target systemd-remount-fs.service
Before=networking.service NetworkManager.service
ConditionPathExists=/etc/network/interfaces.sora
[Service]
Type=oneshot
ExecStart=/usr/bin/mv /etc/network/interfaces.sora /etc/network/interfaces
[Install]
WantedBy=sysinit.target
EOT
    systemctl enable sora-reseau.service
fi
systemctl enable NetworkManager bluetooth

say "Terminé"
echo "Redémarrer : sudo reboot. Connexion par l'identifiant et le mot de passe de $user ; Sora démarre ensuite."
echo "Journal : /var/log/sora-installation.log"
