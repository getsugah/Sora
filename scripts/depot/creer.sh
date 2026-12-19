#!/usr/bin/env bash
# Crée le dépôt APT « sora » sur le serveur (une seule fois, sans effet s'il existe).
# Séparé de Veyra : dépôt aptly, préfixe et trousseau de signature distincts. La clé privée reste sur le serveur.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); . "$here/serveur.sh"
distant 'sh -s' <<'FIN'
set -eu
export DOCKER_CONFIG=/tmp
docker exec -i -e GNUPGHOME=/root/.gnupg/sora veyra-aptly sh -s <<'DANS'
set -eu
umask 077; mkdir -p "$GNUPGHOME"; umask 022
gpg --batch --list-secret-keys --with-colons 2>/dev/null | grep -q '^sec:' ||
	gpg --batch --quiet --pinentry-mode loopback --passphrase '' --quick-generate-key 'Sora Repository <repo@sora.invalid>' ed25519 sign 5y
aptly repo show sora >/dev/null 2>&1 || aptly repo create -distribution=trixie -component=main -comment='Sora' sora
mkdir -p /var/lib/aptly/public/sora
gpg --batch --armor --export > /var/lib/aptly/public/sora/sora-archive-key.asc
chmod 644 /var/lib/aptly/public/sora/sora-archive-key.asc
gpg --batch --list-secret-keys --with-colons | grep -E '^fpr' | cut -d: -f10
DANS
FIN
