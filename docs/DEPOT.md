# Dépôt APT de Sora

Hébergé sur le serveur ZimaOS de Getsugah, accessible sur le réseau local seulement : `http://192.168.1.78:8080/veyra/sora`, distribution `trixie`, composant `main`, amd64. Il contient `sora-session` (bureau et applications), `musubi` (réglages et Hashi), `grub-btrfs` (version Sora, instantanés dans le menu de démarrage), `kura`, `g933ctl`, `gameshift` (alpha), `coolerdisplay`, `rkclock`, Shinka (`shinka`, `shinka-cli`, `shinka-server`, `shinka-engine`) `tomo` (assistant, dépôt ../Tomo) et `takumi` (imprimante 3D, dépôt ../Takumi, construit par `outils/paquet-deb.sh`) avec sa dépendance `takumi-orca` (moteur de découpage OrcaSlicer sans interface et profils Adventurer 5M, construit par `outils/paquet-orca.sh` ; pas une application, donc sans fiche dans Tana). Tout autre nom de paquet est refusé par `publier.sh` : l'ajouter à sa liste si besoin.

Il réutilise le conteneur aptly et le serveur web de Veyra sans modifier leur configuration. Dépôt aptly (`sora`), préfixe de publication et trousseau de signature (`/root/.gnupg/sora` dans le conteneur) sont distincts de ceux de Veyra.

Empreinte de la clé : `A83266C1914F6A7499D6F9CA3D303B17185F090A`, valable jusqu'en décembre 2031. La clé privée ne quitte pas le serveur ; si elle est perdue, en créer une autre et relancer `configurer.sh` sur les machines.

| Script | Rôle |
|---|---|
| `scripts/depot/creer.sh` | crée le dépôt et la clé ; sans effet s'ils existent |
| `scripts/depot/publier.sh PAQUET.deb…` | publie, puis relit signature et sommes par HTTP ; refuse une version déjà présente ou plus ancienne |
| `scripts/depot/configurer.sh` | à lancer en root sur une machine Sora ; refuse une clé d'une autre empreinte |

Accord permanent de Getsugah (19 décembre 2026) : chaque correctif de Sora testé est publié sans redemander. Ne rien toucher d'autre sur le serveur : le même disque porte Immich.

## Présence dans Tana

Tana n'affiche que les logiciels qui ont une fiche AppStream, et aptly n'en produit pas. Les fiches du dépôt sont donc livrées par `sora-session` : `experiments/tana/catalogue/` (`sora.xml`, icônes de 128 px, captures), installées dans `/usr/share/swcatalog`. Elles ne s'affichent que si `/etc/apt/sources.list.d/sora.sources` existe. La version affichée vient d'APT.

Pour un nouveau logiciel : paquet, liste de `publier.sh`, fiche dans `sora.xml` avec icône et capture, puis nouvelle version de `sora-session` : règle complète dans `../AGENTS.md` (« Dépôt APT Sora : toute nouvelle application »). Sans fenêtre (service), ne pas mettre de `launchable` : Tana masque alors « Ouvrir ».
