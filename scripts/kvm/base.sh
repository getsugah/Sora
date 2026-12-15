#!/bin/bash
set -euo pipefail
out=${1:?répertoire de travail}
mkdir -p "$out"
packages=(
linux-image-amd64 initramfs-tools grub-pc-bin grub-efi-amd64-bin grub-common grub2-common
systemd-sysv systemd-timesyncd dbus-user-session dbus-x11 libpam-systemd sudo locales tzdata
keyboard-configuration console-setup kbd ca-certificates network-manager iproute2 iputils-ping
greetd at-spi2-core polkitd lxqt-policykit qemu-guest-agent spice-vdagent pciutils bash-completion
kwin-wayland kwin-common kwin-data xwayland libkscreen-bin qdbus-qt6 qt6-wayland layer-shell-qt liblayershellqtinterface6
qml6-module-org-kde-layershell qml6-module-org-kde-kcmutils qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtqml-workerscript qml6-module-qtquick
libqt6svg6 libgtk-4-1 libadwaita-1-0 libgl1-mesa-dri mesa-utils mesa-vulkan-drivers libegl-mesa0
fonts-inter fonts-dejavu-core fonts-noto-color-emoji adwaita-icon-theme hicolor-icon-theme
mako-notifier libnotify-bin foot mousepad imv xdg-utils xdg-user-dirs gvfs-backends
bluez blueman network-manager-gnome pipewire-audio pulseaudio-utils wireplumber rtkit
)
mmdebstrap --mode=unshare --variant=minbase --architectures=amd64 \
    --aptopt='APT::Install-Recommends "false"' --aptopt='Acquire::Retries "2"' \
    --include="$(IFS=,; echo "${packages[*]}")" trixie "$out/base.tar" \
    'deb https://deb.debian.org/debian trixie main' \
    'deb https://deb.debian.org/debian trixie-updates main' \
    'deb https://deb.debian.org/debian-security trixie-security main'
