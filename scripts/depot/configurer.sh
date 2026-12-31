#!/bin/sh
# Ajoute le dépôt APT Sora à cette machine (root). La clé n'est acceptée que si son empreinte est la bonne.
# Clé prise à côté du script si elle s'y trouve (ISO, installation hors du réseau local), sinon sur le dépôt.
set -eu
url=${1:-http://192.168.1.78:8080/veyra/sora}
empreinte=A83266C1914F6A7499D6F9CA3D303B17185F090A
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT; chmod 700 "$t"
here=$(dirname "$0")
if [ -f "$here/sora-archive-key.asc" ]; then cp "$here/sora-archive-key.asc" "$t/cle.asc"
elif command -v curl >/dev/null; then curl -fsS "$url/sora-archive-key.asc" -o "$t/cle.asc"; else wget -qO "$t/cle.asc" "$url/sora-archive-key.asc"; fi
lues=$(gpg --homedir "$t" --batch --with-colons --show-keys "$t/cle.asc" 2>/dev/null | awk -F: '/^fpr/{print $10}')
[ "$lues" = "$empreinte" ] || { echo "clé du dépôt inattendue, rien n'est modifié" >&2; exit 1; }
install -d -m755 /etc/apt/keyrings
install -m644 "$t/cle.asc" /etc/apt/keyrings/sora.asc
cat > "$t/sora.sources" <<FIN
Types: deb
URIs: $url
Suites: trixie
Components: main
Architectures: amd64
Signed-By: /etc/apt/keyrings/sora.asc
FIN
install -m644 "$t/sora.sources" /etc/apt/sources.list.d/sora.sources
echo "dépôt Sora configuré"
