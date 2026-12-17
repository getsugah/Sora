# sora-plasma — essai : Sora sur Plasma

Essai de comparaison demandé par Getsugah : obtenir le bureau Sora en configurant Plasma 6
plutôt qu'en remplaçant plasmashell. **Abandonné le 17 décembre 2026** (voir docs/DECISIONS.md).

Contenu du paquet (`bash plasma/build-deb.sh <sortie>`) :
- thème global `org.sora.desktop` : disposition (îlot en haut à droite : date, heure, zone de
  notification, session ; dock flottant centré, masquage « dodgewindows » : menu Sora, Hako,
  Kotoba, Firefox, Musubi), réglages par défaut, écran de verrouillage Sora ;
- schémas de couleurs SoraSombre et SoraClair (KDE), fond Sora (paysage rendu en PNG par
  `tools/render-landscape.cpp`), logo `sora-logo` ;
- `/etc/xdg/kdeglobals` : thème global, couleurs complètes, police Inter, Kiosk (bureau et
  panneaux verrouillés, pas de « Configurer… ») ; menu sans Paramètres système ni Info-centre ;
- décoration, Hako, Kotoba et Musubi : fournis par sora-session (dépendance), les deux
  sessions coexistent.

Limites constatées (Plasma 6.3) :
- deux îlots en haut ne restent pas alignés : le protocole Layer Shell empile les panneaux
  d'un même bord ; le menu Sora passe donc dans le dock ;
- l'effacement du dock et les indicateurs de fenêtres n'ont pas pu être vérifiés dans
  l'environnement d'essai (KWin y refuse PlasmaWindowManagement à plasmashell) ;
- les réglages de Musubi propres à Sora (Bureau et dock, Écrans via l'API de session) ne
  s'appliquent pas à Plasma.

Essai : chroot mmdebstrap trixie (/var/tmp/plasma-chroot) avec plasma-desktop sans
Recommends, sora-session, musubi et sora-plasma ; cage sans écran → kwin_wayland imbriqué →
plasmashell ; captures par grim.
