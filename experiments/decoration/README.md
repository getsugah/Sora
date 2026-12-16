# Décorations de fenêtres Sora

Module KDecoration3 pour KWin 6.3 (`org.sora.decoration`). Il dessine les barres de titre des applications Qt (décorations côté serveur) et X11, au style Sora V3 :
- barre graphite de 40 px, titre centré en Inter 13 demi-gras ;
- boutons ronds de 22 px à droite (réduire, agrandir ou restaurer, fermer), avec le rouge au survol de la fermeture ;
- coins supérieurs arrondis à 10 px, barre plate quand la fenêtre est agrandie ;
- ombre douce dessinée en couches.

L'ordre des boutons est fixe et ne suit pas les réglages Plasma. Le thème clair s'active dans `~/.config/sora/theme.conf` (partagé avec Kotoba) (`[Theme] dark=false`). Les applications GTK et libadwaita gardent leurs propres décorations (côté client).

    cmake -S experiments/decoration -B <build> -G Ninja && cmake --build <build>
    bash experiments/decoration/check.sh <build> [clair]

Le test lance cage sans écran, puis un KWin imbriqué configuré avec `[org.kde.kdecoration2] library=org.sora.decoration` dans kwinrc, et `QT_PLUGIN_PATH` qui pointe vers la compilation. Il ouvre xmessage (X11) et qdbusviewer (Qt Wayland), puis fait trois captures : fenêtre active, fenêtre agrandie (raccourci KWin) et fenêtre inactive (changement de fenêtre).

Paquet : `SORA_DECORATION_BUILD=<build> bash scripts/kvm/package.sh …` installe le module et `/usr/lib/sora/xdg/kwinrc`. sora-session ajoute `/usr/lib/sora/xdg` en tête de XDG_CONFIG_DIRS : le réglage ne vaut que pour la session Sora.
