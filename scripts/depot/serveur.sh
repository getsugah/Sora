# Serveur du dépôt, commun à creer.sh et publier.sh. Remplaçable par l'environnement.
DEPOT_HOTE=${DEPOT_HOTE:-getsugah@192.168.1.78}
DEPOT_CLE=${DEPOT_CLE:-$HOME/.ssh/kaji_to_zimaos}
DEPOT_URL=${DEPOT_URL:-http://192.168.1.78:8080/veyra/sora}
distant() { ssh -i "$DEPOT_CLE" -o IdentitiesOnly=yes -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=10 "$DEPOT_HOTE" "$@"; }
