#!/bin/bash
# Upgrade only a fresh copy. Do not mount or modify a running VM.
set -euo pipefail
export LIBGUESTFS_BACKEND=direct
src=$(realpath "${1:?image initiale}")
deb=$(realpath "${2:?paquet de session}")
out=${3:?nouveau répertoire}
mkdir "$out"
cd "$out"
cp --reflink=auto "$src" Sora-Debian13-amd64.qcow2
# Réseau temporaire : apt résout les nouvelles dépendances du paquet (preview3 et suivantes).
guestfish --network --format=qcow2 -a Sora-Debian13-amd64.qcow2 -m /dev/sda3 <<END
upload $deb /var/tmp/update-sora.deb
sh "apt-get update -qq 2>&1 | tail -3"
sh "DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends /var/tmp/update-sora.deb libfuse2t64 2>&1 | tail -5"
sh "apt-get clean"
rm /var/tmp/update-sora.deb
sh "dpkg --audit; dpkg-query -W sora-session libkwaylandclient6 squashfs-tools; test -f /usr/share/applications/org.sora.Shell.desktop; test -f /etc/xdg/sora-mimeapps.list; passwd -S sora |cut -d' ' -f1,2; command -v wpctl; test -s /usr/lib/sora/symbols/system-shutdown-symbolic.png"
END
qemu-img check Sora-Debian13-amd64.qcow2
sha256sum Sora-Debian13-amd64.qcow2 >SHA256SUMS
sha256sum -c SHA256SUMS
