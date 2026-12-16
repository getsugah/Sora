# Sora sur Fedora avec GNOME Machines

L’image contient Debian 13 amd64, le noyau Debian standard, KWin Wayland autonome, Sora, Musubi et les pilotes Mesa pour VirtIO. Le disque QCOW2 est autonome et sa capacité virtuelle est de 32 Gio. Prévoir 4 Gio de mémoire et 4 processeurs virtuels. Le prototype démarre en BIOS ou en UEFI avec Secure Boot désactivé.

## Récupération sur Fedora

Si ton accès SSH à la machine de développement est disponible sur le réseau local, exécute ces commandes dans un terminal Fedora. Adapte l’adresse si elle a changé.

```bash
mkdir -p ~/VM
scp -r kaji@192.168.1.32:/home/kaji/Dev/Sora/dist/kvm ~/VM/Sora
cd ~/VM/Sora
sha256sum -c SHA256SUMS
```

Utilise un répertoire neuf pour cette copie. La somme vérifie l’intégrité du transfert initial. Conserve une copie de l’image d’origine avant de la démarrer.

## Premier démarrage

1. Dans GNOME Machines, clique sur **+**, choisis une image locale ou l’import d’un disque existant selon la version, puis sélectionne `Sora-Debian13-amd64.qcow2`. Si l’assistant propose un choix entre installation et disque existant, utilise le disque existant.
2. Choisis Debian 13, 4 Gio de RAM et une carte vidéo VirtIO si le choix est proposé. La VM contient déjà son système.
3. À la première ouverture, crée le mot de passe du compte **sora** puis confirme-le. Le clavier est en **AZERTY français**. Aucun caractère ne s’affiche pendant la saisie. Ce compte dispose de sudo dans la VM. Aux démarrages suivants, saisis `sora` puis ton mot de passe.
4. Depuis la version preview2, le haut à droite regroupe le réseau, le son, le compte et l’alimentation. Le réseau ouvre Connexions dans Musubi. Les autres boutons ouvrent un panneau rapide avec Musubi et les commandes de session. L’icône aux curseurs du dock ouvre « Bureau et dock » et la flèche ouvre Session et alimentation. Le raccourci **Super + A** ouvre les applications. Enregistre ton travail avant de quitter. La première image, `dist/kvm`, affiche encore l’ancien bouton **Réglages**.

## Passer à preview2

Deux possibilités, dans `dist/preview2` :

- garder ta VM actuelle : copie `sora-session.deb` dans la VM, puis exécute `sudo apt install ./sora-session.deb`, ferme la session et rouvre-la ;
- ou importer l’image neuve `dist/preview2/kvm/Sora-Debian13-amd64.qcow2`, à vérifier avec son `SHA256SUMS`.

## Accélération graphique

VM arrêtée, ouvre **Préférences → Ressources → Accélération 3D** si l’option est disponible. L’aide [3D de GNOME Machines](https://help.gnome.org/gnome-boxes/3d-acceleration.html) explique les conditions de disponibilité et le redémarrage. VirGL partage le rendu graphique avec Fedora. La VM voit un adaptateur VirtIO. Les capacités réelles de ton écran, dont le VRR et le HDR, ne sont généralement pas exposées.

Dans la VM, ouvre le terminal Foot et vérifie le moteur avec cette commande.

```bash
glxinfo -B | grep -Ei 'Accelerated|renderer string'
```

`virgl` avec `Accelerated: yes` indique le rendu accéléré. `llvmpipe` indique le rendu logiciel. Si la session reste noire, arrête la VM puis désactive la 3D.

## Lancement de secours

Si Machines ne propose pas l’import du disque, utilise QEMU avec KVM et les modules GTK et OpenGL de Fedora. Depuis le répertoire de la copie intacte, exécute `bash lancer-sora` ou `bash lancer-sora --sans-3d`. Ce lanceur crée un disque différentiel persistant `Sora-personnel.qcow2`. Garde l’image de base à son emplacement. Les deux méthodes de lancement ont des données distinctes.

## État de cette version

Image de développement. Les fenêtres Kagami et Fude sont des démonstrateurs. Les essais réseau, Wi-Fi, Bluetooth, veille et écrans physiques restent à faire. La session active utilise le client GTK spécifique sous /usr/lib/sora et le moteur du paquet Musubi 0.5.3. Les commandes de session passent par KWin et logind. Cette image sert aux essais et ne contient aucun compte personnel du développeur.

## Preview3 (16 décembre 2026)

Construction : `bash scripts/kvm/package.sh <build> <w>`, puis `bash scripts/kvm/update-image.sh dist/preview2/kvm/Sora-Debian13-amd64.qcow2 <w>/sora-session.deb <w>/image`. update-image.sh utilise maintenant `guestfish --network` et `apt-get install` pour résoudre les nouvelles dépendances. Contrôle : `SORA_TEST_SHOTS=9 bash scripts/kvm/check-session.sh <w> <w>/image/Sora-Debian13-amd64.qcow2`. Les résultats sont dans /var/tmp/sora-checks.txt du disque boot.*/test.qcow2 (et non session.qcow2). Livrable : dist/preview3/ (image, lancer-sora, SHA256SUMS, sora-session.deb, LIRE-MOI.md). Pour mettre à jour une VM existante, utiliser apt install ./sora-session.deb et non dpkg -i.
