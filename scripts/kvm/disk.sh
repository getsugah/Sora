#!/bin/bash
set -euo pipefail
export LIBGUESTFS_BACKEND=direct
w=$(realpath "${1:?répertoire de travail}")
disk="$w/debian.raw"
test ! -e "$disk"
truncate -s 32G "$disk"
/usr/sbin/sgdisk -n 1:2048:+2M -t 1:ef02 -n 2:0:+256M -t 2:ef00 -n 3:0:0 -t 3:8300 "$disk"
guestfish --format=raw -a "$disk" <<END
run
mkfs vfat /dev/sda2 label:SORAEFI
mkfs ext4 /dev/sda3 label:SORA
mount /dev/sda3 /
tar-in $w/base.tar /
mkdir-p /boot/efi
mount /dev/sda2 /boot/efi
write /etc/fstab "LABEL=SORA / ext4 defaults 0 1\nLABEL=SORAEFI /boot/efi vfat umask=0077 0 2\n"
sh "ls -l /dev/sda*; ls /boot; test -d /sys/firmware && echo sysfs || true"
END
