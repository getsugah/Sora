#!/bin/bash
# Paquet grub-btrfs pour Sora (absent de Debian 13) : menu « Instantanés du système » dans
# GRUB, régénéré à chaque instantané par grub-btrfsd, et démarrage sur un instantané avec
# une couche en mémoire (initramfs-tools, sora-instantane).
#   bash scripts/grub-btrfs/construire.sh [dossier de sortie]   (défaut : dist)
# Sources : https://github.com/Antynea/grub-btrfs, version figée et vérifiée par SHA-256,
# plus sora.patch (filtre des instantanés).
set -euo pipefail
umask 022
here=$(cd "$(dirname "$0")" && pwd)
out=$(realpath -m "${1:-$here/../../dist}")
upstream=4.14
version=$upstream-0sora1
sha=4fe2f8a49b39e3e561fc51bbc5a0f81a7222c1e9ef8672e014e0ba3bedad20c6
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

curl -fsSL -o "$work/src.tar.gz" "https://github.com/Antynea/grub-btrfs/archive/refs/tags/v$upstream.tar.gz"
echo "$sha  $work/src.tar.gz" | sha256sum -c --quiet
tar -xzf "$work/src.tar.gz" -C "$work"
src=$work/grub-btrfs-$upstream
patch -s -d "$src" -p1 < "$here/sora.patch"

root=$work/root
install -Dm755 "$src/41_snapshots-btrfs" "$root/etc/grub.d/41_snapshots-btrfs"
install -Dm644 "$here/config" "$root/etc/default/grub-btrfs/config"
install -Dm755 "$src/grub-btrfsd" "$root/usr/bin/grub-btrfsd"
install -Dm644 "$src/grub-btrfsd.service" "$root/usr/lib/systemd/system/grub-btrfsd.service"
install -Dm644 /dev/stdin "$root/usr/lib/systemd/system/grub-btrfsd.service.d/sora.conf" <<'UNIT'
[Service]
# Menu à jour dès le démarrage : après une restauration, celui de l'instantané restauré date.
ExecStartPre=-/bin/sh -c 'grep -q snapshots-btrfs /boot/grub/grub.cfg && exec /etc/grub.d/41_snapshots-btrfs >/dev/null'
UNIT
install -Dm755 "$here/sora-instantane.hook" "$root/usr/share/initramfs-tools/hooks/sora-instantane"
install -Dm755 "$here/sora-instantane.local-bottom" "$root/usr/share/initramfs-tools/scripts/local-bottom/sora-instantane"
install -Dm644 "$src/manpages/grub-btrfs.8.man" "$root/usr/share/man/man8/grub-btrfs.8"
install -Dm644 "$src/manpages/grub-btrfsd.8.man" "$root/usr/share/man/man8/grub-btrfsd.8"
gzip -9n "$root"/usr/share/man/man8/*.8
install -Dm644 "$src/README.md" "$root/usr/share/doc/grub-btrfs/README.md"
install -Dm644 "$here/sora.patch" "$root/usr/share/doc/grub-btrfs/sora.patch"
{
    printf 'Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/\n'
    printf 'Upstream-Name: grub-btrfs\nSource: https://github.com/Antynea/grub-btrfs\n\n'
    printf 'Files: *\nCopyright: Antynea et contributeurs\nLicense: GPL-3.0-or-later\n\n'
    printf 'Files: usr/share/initramfs-tools/* etc/default/grub-btrfs/config\nCopyright: Sora\nLicense: GPL-3.0-or-later\n\n'
    printf 'License: GPL-3.0-or-later\n On Debian systems, see /usr/share/common-licenses/GPL-3.\n'
} > "$root/usr/share/doc/grub-btrfs/copyright"

mkdir -p "$root/DEBIAN"
cat > "$root/DEBIAN/control" <<CONTROL
Package: grub-btrfs
Version: $version
Architecture: all
Maintainer: Sora <sora@localhost>
Depends: bash, btrfs-progs, grub-common, inotify-tools, initramfs-tools
Section: admin
Priority: optional
Homepage: https://github.com/Antynea/grub-btrfs
Description: instantanés Btrfs dans le menu de GRUB (Sora)
 Ajoute au menu de démarrage les instantanés Snapper du système, démarrés avec
 une couche en mémoire : l'instantané n'est jamais modifié. Version Sora de
 grub-btrfs $upstream.
CONTROL
printf '/etc/grub.d/41_snapshots-btrfs\n/etc/default/grub-btrfs/config\n' > "$root/DEBIAN/conffiles"
cat > "$root/DEBIAN/postinst" <<'SCRIPT'
#!/bin/sh
set -e
if [ "$1" = configure ]; then
    update-initramfs -u -k all || echo "grub-btrfs : update-initramfs a échoué" >&2
    if [ -d /run/systemd/system ]; then
        systemctl daemon-reload
        systemctl enable grub-btrfsd.service >/dev/null 2>&1 || true
        systemctl restart grub-btrfsd.service || true
    fi
    if command -v update-grub >/dev/null && [ -e /boot/grub/grub.cfg ]; then
        update-grub || echo "grub-btrfs : update-grub a échoué, menu précédent conservé" >&2
    fi
fi
exit 0
SCRIPT
cat > "$root/DEBIAN/prerm" <<'SCRIPT'
#!/bin/sh
set -e
if [ "$1" = remove ] && [ -d /run/systemd/system ]; then
    systemctl disable --now grub-btrfsd.service >/dev/null 2>&1 || true
fi
exit 0
SCRIPT
cat > "$root/DEBIAN/postrm" <<'SCRIPT'
#!/bin/sh
set -e
if [ "$1" = remove ] || [ "$1" = purge ]; then
    rm -f /boot/grub/grub-btrfs.cfg /boot/grub/grub-btrfs.cfg.bkp /boot/grub/grub-btrfs.new
    if command -v update-grub >/dev/null && [ -e /boot/grub/grub.cfg ]; then update-grub || true; fi
    if command -v update-initramfs >/dev/null; then update-initramfs -u -k all || true; fi
fi
exit 0
SCRIPT
chmod 755 "$root/DEBIAN/postinst" "$root/DEBIAN/prerm" "$root/DEBIAN/postrm"
mkdir -p "$out"
dpkg-deb --root-owner-group -Zxz --build "$root" "$out/grub-btrfs_${version}_all.deb" >/dev/null
echo "$out/grub-btrfs_${version}_all.deb"
