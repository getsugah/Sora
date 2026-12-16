#!/bin/bash
# Contrôles de Kotoba hors écran (QT_QPA_PLATFORM=offscreen).
# Usage : bash experiments/kotoba/check.sh <compilation experiments/panel> [dossier de captures]
set -euo pipefail
kotoba=$(realpath "${1:?répertoire de compilation}")/kotoba/kotoba
out=${2:-$(mktemp -d)}
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/home" "$work/dossier avec espace"
run() { env -i HOME="$work/home" PATH=/usr/bin:/bin LANG=fr_FR.UTF-8 LANGUAGE=fr SHELL=/bin/bash \
        QT_QPA_PLATFORM=offscreen "$@"; }
ok() { echo "OK   $*"; }

# 1. Commande -e : environnement (nano, TERM), dossier de départ, fermeture à la fin.
cd "$work"
run timeout 15 "$kotoba" --working-directory "$work/dossier avec espace" -e sh -c 'echo "$EDITOR $VISUAL $TERM $COLORTERM" > "$HOME/env"; pwd > "$HOME/pwd"' 2>/dev/null
[[ $(cat home/env) == "nano nano xterm-256color truecolor" ]] && ok "EDITOR et VISUAL = nano, TERM xterm-256color"
[[ $(cat home/pwd) == "$work/dossier avec espace" ]] && ok "dossier de départ avec espace"
ok "fenêtre fermée à la fin de la commande (-e)"

# 2. Forme xdg-terminal-exec (commande nue) et forme « -e "chaîne" » de x-terminal-emulator.
run timeout 15 "$kotoba" sh -c 'echo nue > "$HOME/nue"' 2>/dev/null
[[ $(cat home/nue) == nue ]] && ok "commande nue (xdg-terminal-exec)"
run timeout 15 "$kotoba" -e 'echo chaine > "$HOME/chaine"' 2>/dev/null
[[ $(cat home/chaine) == chaine ]] && ok "-e avec une chaîne (x-terminal-emulator)"

# 3. Captures : couleurs et Unicode, nano, htop, menu contextuel.
capture() { local name=$1; shift; run "$@" KOTOBA_SIZE=900x520 KOTOBA_CAPTURE="$out/$name.png" "$kotoba" 2>/dev/null; test -s "$out/$name.png"; ok "capture $name"; }
capture couleurs KOTOBA_SEND='clear; echo "Accents : éàçüœ — japonais : 言葉"; for c in 31 32 33 34 35 36; do printf "\033[${c}mcouleur$c \033[1;${c}mvive\033[0m  "; done; echo; ls --color=always /usr/share | head -5\n'
capture nano KOTOBA_SEND='nano essai.txt\n'
capture htop KOTOBA_DELAY=4000 KOTOBA_SEND='htop\n'
capture menu KOTOBA_DELAY=3000 KOTOBA_MENU=1800 KOTOBA_SEND='echo "clic droit"\n'
# 4. Bascule à chaud : theme.conf passe en clair pendant l'exécution.
rm -f home/.config/sora/theme.conf
(sleep 1.5; mkdir -p home/.config/sora; printf '[Theme]\ndark=false\n' > home/.config/sora/theme.conf) &
run KOTOBA_SIZE=900x520 KOTOBA_DELAY=3500 KOTOBA_CAPTURE="$out/bascule.png" KOTOBA_SEND='echo "bascule en clair"\n' "$kotoba" 2>/dev/null
wait
/usr/bin/python3 -I -c "
from PIL import Image, ImageStat
m = ImageStat.Stat(Image.open('$out/bascule.png').convert('L')).mean[0]
assert m > 200, m" && ok "bascule en clair pendant l'exécution"
rm -f home/.config/sora/theme.conf
echo "Captures : $out"
