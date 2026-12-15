# Architecture

## Pile retenue
- Debian 13 stable, sécurité et trixie-backports ciblés (noyau, Mesa, firmware, dépendances compatibles). Pas de mélange systématique avec Sid.
- KWin Wayland autonome, XWayland pour les applications historiques. KWin reste responsable de la composition, des fenêtres, des espaces de travail, des entrées et des effets. LXQt Wayland constitue un précédent utile à examiner.
- Qt6/QML pour le shell et les interfaces ; Rust pour les services et traitements adaptés, C++ lorsque les API Qt/KWin le rendent plus simple. Ne pas imposer Rust à chaque composant.
- OpenGL/EGL et Qt Quick RHI initialement. Pas de moteur graphique maison. Vulkan reste disponible aux applications tierces ; migration du shell à envisager quand le support KWin est mature.
- Layer Shell Qt pour panneaux et dock, sous réserve de tests. Étudier les protocoles Wayland disponibles et les API KWin pour fenêtres, activation, espaces et miniatures. Ne pas supposer qu’une API de scripting expose tout à un processus externe.

## Session et services
Session déclarée dans les fichiers de session Wayland standards ; PAM, logind, bus utilisateur, environnement XDG et cycle de vie systemd utilisateur cohérents. SDDM/Tobira pour la connexion (Qt6 et Wayland à vérifier). Verrouillage sécurisé via KScreenLocker ou mécanisme compatible éprouvé ; jamais une simple fenêtre plein écran. Polkit avec agent graphique fonctionnel, notamment pour Musubi.

NetworkManager, BlueZ, PipeWire/WirePlumber, UDisks2, CUPS, notifications Freedesktop, MPRIS, XDG MIME/autostart/portals. Vérifier les portails capture/partage d’écran, sélection de fichiers et raccourcis ; réutiliser les backends compatibles plutôt que tout réécrire. Prévoir accessibilité, clavier, HiDPI, multi-écrans, presse-papiers et veille.

## Organisation logique
Sora Shell (Kaze) : bureau, barre, dock Minato, lanceur Hoshi, notifications, centre de contrôle. Les noms internes sont indicatifs. Sora UI : composants QML, thèmes, icônes et tokens partagés. Sora Core : bibliothèques et contrats D-Bus, pas nécessairement un démon. Musubi reste indépendant et intégré par interfaces standards. Les applications sont indépendantes, activables à la demande ; gérer proprement leur absence.

## Vérifications initiales
Inspecter dépendances directes et transitives de kwin-wayland, versions Qt/KDE Frameworks, API et effets réellement présents. Tester sans plasmashell ; les bibliothèques KDE sont acceptables. Vérifier Overview, raccourcis, layer-shell, KDecoration, verrouillage, portail, Polkit et arrêt de session. Documenter les limites et solutions avant d’envisager un fork.
