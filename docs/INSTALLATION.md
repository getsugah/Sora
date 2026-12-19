# Installer Sora sur un PC

ISO d'installation : l'installeur officiel de Debian 13 avec Sora ajouté. Construction :

    scripts/iso/construire-iso.sh debian-13.x-amd64-netinst.iso DOSSIER_PAQUETS sora.iso

DOSSIER_PAQUETS contient musubi_*.deb et sora-session.deb. L'option --essai ne sert qu'aux machines virtuelles : elle répond à tout et efface /dev/vda.

## Règle de sélection des paquets de l’ISO

Pour toutes les ISO Sora, la construction de l’image et l’installation depuis celle-ci doivent inclure uniquement les paquets explicitement sélectionnés pour Sora et leurs dépendances obligatoires. Aucun paquet ne doit être ajouté au titre de `Recommends` ou de `Suggests`. Chaque étape utilisant APT doit désactiver les deux options avec `--no-install-recommends --no-install-suggests`.

## Avant de commencer

- Une connexion Internet, de préférence par câble : les paquets sont téléchargés pendant l'installation.
- Un disque libre. Tout ce qu'il contient sera effacé.
- Une clé USB d'au moins 1 Go. Copier l'ISO avec Impression (GNOME Disks), balenaEtcher ou `sudo dd if=sora.iso of=/dev/sdX bs=4M status=progress oflag=sync`, en vérifiant bien sdX.
- Ou une clé Ventoy : copier simplement le fichier ISO dessus, puis choisir l'ISO et « Boot in normal mode ».
- Démarrer le PC sur la clé (menu de démarrage du BIOS, souvent F8, F11 ou F12), en mode UEFI.

## Pendant l'installation

Au menu, choisir « Installer Sora ». L'installeur passe directement en français et ne pose que ces questions :

1. **Clavier** : français (AZERTY) en général.
2. **Nom de la machine** : `sora` est proposé.
3. **Compte** : ton nom, ton identifiant et ton mot de passe. Il n'y a pas de compte root : ton compte administre la machine (sudo).
4. **Disques** : choisir « Assisté - utiliser un disque entier », puis **le disque libre**. Les disques sont listés avec leur modèle et leur taille : vérifier deux fois. La clé d'installation n'y figure pas. Ensuite « Tout dans une seule partition ». Le système de fichiers proposé est Btrfs, nécessaire pour les instantanés. Choisir enfin « Terminer le partitionnement ».
5. Confirmer l'écriture sur le disque : cocher **Oui** (« Non » est coché par défaut).

Le reste est automatique. La dernière étape (« Exécution d'une commande preseed ») installe Sora et prend de 10 à 30 minutes selon la connexion. Le détail défile sur la console Alt+F4 ; Alt+F1 pour revenir.

Au redémarrage : écran de connexion graphique de Sora (mot de passe), puis le bureau Sora s'ouvre. Si l'écran graphique ne peut pas démarrer, une connexion en mode texte (identifiant, mot de passe) le remplace.

## Organisation du disque

Un seul volume Btrfs, découpé au formatage. Restaurer un instantané ramène seulement `@rootfs` en arrière.

| Sous-volume | Emplacement | Contenu |
|---|---|---|
| `@rootfs` | `/` | le système |
| `@home` | `/home` | les dossiers personnels |
| `@log` | `/var/log` | les journaux |
| `@cache` | `/var/cache` | les caches, dont les paquets téléchargés |
| `@tmp` | `/var/tmp` | les fichiers temporaires |
| `@flatpak` | `/var/lib/flatpak` | les applications Flatpak |
| `@snapshots` | `/.snapshots` | les instantanés du système |

Si une partition séparée est choisie pour l'un de ces emplacements (par exemple `/home`), elle est utilisée à la place du sous-volume.

## En cas de problème

- Journaux : `/var/log/sora-installation.log` (script Sora) et `/var/log/installer/syslog` (installeur Debian, lignes « in-target »).
- Si l'installeur affiche « Échec de l'exécution de la commande preseed » : continuer, Debian s'installe quand même ; au redémarrage, se connecter en mode texte et relancer le script Sora (ligne suivante).
- Relancer l'installation de Sora sur le système installé : `sudo bash /root/sora/installer-sora.sh /root/sora`.
- Revenir en arrière après une mise à jour : `sudo sora-instantanes liste`, puis `sudo sora-instantanes restaurer N` et redémarrer.
- Accès à distance : le serveur SSH est installé (`ssh identifiant@adresse-du-pc`).
