#!/usr/bin/env bash
# mako-notifier 1.10.0 de Debian 13, recompilé avec tampon-occupe.patch : quand ses deux tampons
# sont encore tenus par KWin, mako abandonnait l'image (« no buffer available ») sans réessayer ;
# la bulle restait figée et toute mise à jour suivante de cette surface était ignorée.
# Le correctif réessaie 16 ms plus tard. Même licence que mako (MIT).
#   scripts/mako/paquet.sh SORTIE
set -euo pipefail
out=$(realpath -m "${1:?dossier de sortie}")
here=$(cd "$(dirname "$0")" && pwd)
base=https://deb.debian.org/debian/pool/main/m/mako-notifier
declare -A sums=(
    [mako-notifier_1.10.0-1.dsc]=d958002aea90eba71a6f0e704343de9a9604a74654c60ba653f9f3d87cb41030
    [mako-notifier_1.10.0-1.debian.tar.xz]=9822f98644453ac8f6261306abcb0097b4256caa6fa3ccac66267491d66b2e07
    [mako-notifier_1.10.0.orig.tar.gz]=363fd5966c556dbafb58e5cadf2b62591bbb27466b1922df9e7929195db3cdde)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
for f in "${!sums[@]}"; do
    curl -fsSL -o "$t/$f" "$base/$f"
    echo "${sums[$f]}  $t/$f" | sha256sum -c --quiet
done
dpkg-source -x "$t/mako-notifier_1.10.0-1.dsc" "$t/src" >/dev/null
cp "$here/tampon-occupe.patch" "$t/src/debian/patches/sora-tampon-occupe.patch"
echo sora-tampon-occupe.patch >> "$t/src/debian/patches/series"
(cd "$t/src" &&
    DEBFULLNAME=Sora DEBEMAIL=sora@localhost dch -v 1.10.0-1sora1 -D trixie --force-distribution \
        "Réessayer l'image quand aucun tampon n'est libre (bulle figée après une capture)." &&
    dpkg-buildpackage -b -us -uc -j"$(nproc)" >"$t/build.log" 2>&1) || { tail -30 "$t/build.log"; exit 1; }
mkdir -p "$out"
cp "$t"/mako-notifier_1.10.0-1sora1_amd64.deb "$out/"
echo "$out/mako-notifier_1.10.0-1sora1_amd64.deb"
