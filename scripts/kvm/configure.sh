#!/bin/bash
set -euo pipefail
export LIBGUESTFS_BACKEND=direct
cd "$(dirname "$0")/../.."
w=$(realpath "${1:?répertoire de travail}")
deb=$(realpath "${2:?paquet Musubi}")
dest=${3:-configured}
img="$w/$dest.qcow2"
test ! -e "$img"
qemu-img create -f qcow2 -F raw -b "$w/debian.raw" "$img"
guestfish --format=qcow2 -a "$img" <<END
run
mount /dev/sda3 /
mount /dev/sda2 /boot/efi
upload $deb /var/tmp/musubi.deb
upload $w/sora-session.deb /var/tmp/sora-session.deb
mkdir-p /usr/lib/sora
upload scripts/kvm/first-login /usr/lib/sora/first-login
upload scripts/kvm/inside-guest /sora-image-build
sh "/bin/bash /sora-image-build 2>&1"
rm /sora-image-build
rm /var/tmp/musubi.deb
rm /var/tmp/sora-session.deb
END
