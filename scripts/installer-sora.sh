#!/bin/bash
# Installe le bureau Sora sur un Debian 13 (trixie) minimal fraîchement installé, sur un
# vrai ordinateur. Préparation conseillée dans l'installeur Debian : aucun environnement de
# bureau coché, seulement « serveur SSH » et « utilitaires usuels du système ».
#
# Usage (en root) :
#   installer-sora.sh [--utilisateur NOM] [--nvidia] [--verifier] DOSSIER
#   DOSSIER contient musubi_*.deb et sora-session.deb (copiés par scp par exemple).
#   --utilisateur : compte qui ouvrira Sora (par défaut : le compte créé à l'installation).
#   --nvidia      : pilote propriétaire NVIDIA (sinon nouveau, libre, est utilisé).
#   --verifier    : contrôles seulement, aucune modification.
# Le script peut être relancé : il ne refait que ce qui manque. Journal :
# /var/log/sora-installation.log. Une connexion SSH en cours n'est pas coupée : le réseau
# passe à NetworkManager au redémarrage.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive LC_ALL=C.UTF-8 PATH=/usr/sbin:/usr/bin:/sbin:/bin

user="" nvidia=false check=false dir=""
while [[ $# -gt 0 ]]; do
    case $1 in
        --utilisateur) user=${2:?nom manquant}; shift 2 ;;
        --nvidia) nvidia=true; shift ;;
        --verifier) check=true; shift ;;
        -h|--help) sed -n '2,15p' "$0"; exit 0 ;;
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
if [[ -f /etc/apt/sources.list.d/debian.sources ]]; then
    sed -i -E 's/^Components:.*/Components: main contrib non-free non-free-firmware/' /etc/apt/sources.list.d/debian.sources
else
    sed -i -E '/^deb(-src)? /{s/ main.*$/ main contrib non-free non-free-firmware/}' /etc/apt/sources.list
fi
apt-get update

# ---------------------------------------------------------------- système
say "Système de base, micrologiciels et matériel"
packages=(
    # session et services
    systemd-timesyncd dbus-user-session libpam-systemd sudo locales console-setup kbd
    greetd polkitd lxqt-policykit at-spi2-core udisks2 upower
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
    xdg-utils xdg-user-dirs mako-notifier libnotify-bin
    # applications de départ
    firefox-esr firefox-esr-l10n-fr mousepad imv
)
case $cpu in
    GenuineIntel) packages+=(intel-microcode) ;;
    AuthenticAMD) packages+=(amd64-microcode) ;;
esac
if $nvidia; then
    packages+=(linux-headers-amd64 nvidia-driver firmware-misc-nonfree)
fi
apt-get install -y "${packages[@]}"

say "Bureau Sora et Musubi (avec leurs dépendances)"
apt-get install -y "$musubi" "$session"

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

say "Ouverture de session (greetd)"
cat >/etc/greetd/config.toml <<'EOT'
# Sora : connexion en mode texte (agreety), puis session Sora.
[terminal]
vt = 7
[default_session]
command = "/usr/sbin/agreety --cmd /usr/bin/sora-session"
user = "_greetd"
EOT
systemctl enable greetd
systemctl set-default graphical.target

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
