#!/usr/bin/env bash
# Publie des paquets dans le dépôt APT « sora » : publier.sh PAQUET.deb…
# Accord permanent de Getsugah pour les correctifs testés (docs/DEPOT.md).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); . "$here/serveur.sh"
[ $# -gt 0 ] || { echo "usage : $0 PAQUET.deb…" >&2; exit 2; }
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT; mkdir "$t/lot"
curl -fsS "$DEPOT_URL/dists/trixie/main/binary-amd64/Packages" -o "$t/avant" 2>/dev/null || : > "$t/avant"
for deb; do
	n=$(dpkg-deb -f "$deb" Package) v=$(dpkg-deb -f "$deb" Version) a=$(dpkg-deb -f "$deb" Architecture)
	case $n in sora-*|shinka|shinka-cli|shinka-engine|shinka-server|musubi|grub-btrfs|mako-notifier|kura|g933ctl|gameshift|coolerdisplay|rkclock|tomo|takumi|takumi-orca) ;; *) echo "$n : paquet non prévu dans ce dépôt" >&2; exit 1 ;; esac
	while read -r old; do
		dpkg --compare-versions "$v" gt "$old" || { echo "$n $v : le dépôt contient déjà $old" >&2; exit 1; }
	done < <(awk -v n="$n" '/^Package:/{p=$2} /^Version:/&&p==n{print $2}' "$t/avant")
	cp "$deb" "$t/lot/${n}_${v}_$a.deb"; echo "$n $v"
done
(cd "$t/lot" && sha256sum -- *.deb > SHA256SUMS)
tar -C "$t/lot" -c . | distant 'DOCKER_CONFIG=/tmp docker exec -i -e GNUPGHOME=/root/.gnupg/sora veyra-aptly sh -c '"'"'
set -eu
d=$(mktemp -d); trap "rm -rf $d" EXIT; cd "$d"; tar -x; sha256sum -c --quiet SHA256SUMS
aptly repo add sora *.deb
k=$(gpg --batch --list-secret-keys --with-colons | grep ^fpr | head -1 | cut -d: -f10)
if aptly publish show trixie sora >/dev/null 2>&1; then
	aptly publish update -batch -gpg-key="$k" trixie sora
else
	aptly publish repo -batch -gpg-key="$k" -origin=Sora -label=Sora sora sora
fi'"'"
# Relecture par HTTP : signature, puis somme de chaque paquet servi.
curl -fsS "$DEPOT_URL/sora-archive-key.asc" -o "$t/cle.asc"; curl -fsS "$DEPOT_URL/dists/trixie/InRelease" -o "$t/InRelease"
mkdir -m700 "$t/g"; gpg --homedir "$t/g" --batch -q --import "$t/cle.asc"
gpg --homedir "$t/g" --batch --output "$t/Release" --decrypt "$t/InRelease" 2>/dev/null || { echo "signature incorrecte" >&2; exit 1; }
curl -fsS "$DEPOT_URL/dists/trixie/main/binary-amd64/Packages" -o "$t/Packages"
grep -q "$(sha256sum < "$t/Packages" | cut -d' ' -f1)" "$t/Release" || { echo "index différent de l'index signé" >&2; exit 1; }
while read -r sum f; do
	p=$(awk -v s="$sum" '/^Filename:/{f=$2} /^SHA256:/{h=$2} /^$/{if(h==s)print f; f=h=""} END{if(h==s)print f}' "$t/Packages" | head -1)
	[ -n "$p" ] && [ "$(curl -fsS "$DEPOT_URL/$p" | sha256sum | cut -d' ' -f1)" = "$sum" ] || { echo "$f : absent ou différent sur le dépôt" >&2; exit 1; }
done < "$t/lot/SHA256SUMS"
echo "publié et relu : $DEPOT_URL"
