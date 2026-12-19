# Kotoba 言葉 — terminal de Sora

Kotoba n'implémente pas l'émulation du terminal : il utilise QTermWidget 6 (paquet Debian libqtermwidget6-2), le moteur de QTerminal issu de Konsole. Couleurs 256 et vraies couleurs, Unicode, nano, htop, sélection, recherche et liens sont donc ceux d'un terminal éprouvé. Kotoba apporte :

- **Fenêtre et apparence** : onglets toujours visibles sous le titre, bouton « + » pour ouvrir un onglet dans le dossier actif, division en deux panneaux, palettes Sora sombre et claire (`color-schemes/`, thème lu dans `~/.config/sora/theme.conf`), police JetBrains Mono. Les menus, onglets et la barre de défilement sont au style Sora UI. Les décorations Sora s'appliquent si le module KWin est installé.
- **Menu du clic droit** : Copier (actif s'il y a une sélection), Coller, actions sur le lien sous le pointeur, Rechercher…, Effacer l'écran, Nouvel onglet, Diviser ou Fermer ce panneau, Nouvelle fenêtre, Ouvrir le dossier dans Hako. Dans les programmes qui captent la souris (htop, mc), Maj+clic droit ouvre le menu de Kotoba.
- **Raccourcis** : Ctrl+Maj+C et V, T (onglet), W (fermer), N (fenêtre), D (diviser), F (rechercher), K (effacer) ; Ctrl+PgPréc et PgSuiv pour changer d'onglet ; Ctrl++, Ctrl+- et Ctrl+0 pour le zoom.
- **Éditeur** : EDITOR et VISUAL valent nano s'ils ne sont pas définis. La session Sora les fixe aussi à nano.
- **Intégration** : `kotoba [--working-directory D] [-e CMD…|-- CMD…|CMD…]`, compatible x-terminal-emulator et xdg-terminal-exec. Dans la session Sora, /usr/lib/sora/xdg-terminal-exec et x-terminal-emulator pointent vers Kotoba : les applications Terminal=true l'ouvrent. Hako propose « Ouvrir un terminal ici ».

Contrôles : `bash experiments/kotoba/check.sh <compilation experiments/panel> [captures]`, hors écran (environnement, dossier de départ, formes -e et xdg-terminal-exec, captures des couleurs, de nano, de htop et du menu). `SORA_KOTOBA=<compilation> bash experiments/decoration/check.sh <compilation décoration>` montre Kotoba décoré dans KWin.
