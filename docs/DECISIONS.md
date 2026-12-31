# Décisions et points ouverts

## Retenu
Sora (空) ; shell avant applications ; Debian 13 + Backports ; KWin autonome sans fork initial ; Wayland ; Qt6/QML ; Rust lorsque pertinent ; OpenGL initial ; compilation x86-64 générique (profil Zen 4 abandonné le 15 décembre 2026) ; session Linux standard ; dock inférieur centré ; Super = fenêtres ouvertes ; cohésion native et communication entre applications ; agents alternés sur Kaji avec droits complets.

## Direction proposée
Mode flottant par défaut et tiling à la demande ; dispositions accessibles depuis Overview ; thème SDDM Tobira ; Sora UI et Core ; noms d’applications ; palette bleu ardoise ; Inter ou Manrope ; Calamares et Btrfs/Snapper pour la distribution. Les détails d’ergonomie restent ajustables.

## À vérifier
KWin autonome en conditions réelles, dépendances transitives, Overview et miniatures, protocoles de fenêtres, verrouillage, portails, SDDM Qt6/Wayland, intégration Polkit, performances, compatibilité des flags. Licence du projet à arrêter en tenant compte des dépendances.

## Reporté
Applications natives, ISO, Vulkan pour le shell, recompilation générale de Debian, édition matériel ancien.

Ajouter les décisions au fil du développement avec date, raison, alternatives et conséquences. Distinguer une hypothèse d’un résultat mesuré.

## 14 décembre 2026 — options du bureau

Getsugah retient Shoji, la transparence légère lors du déplacement, l'ambiance météo locale et Zen comme écran de veille japonais. Kioku reste à évaluer en pratique. Prévoir un interrupteur indépendant pour chaque fonction. Menu circulaire écarté. La maquette V2 reste la base des premiers essais. Les choix précis de raccourcis et les valeurs d'essai ne sont pas figés. Voir design/OPTIONS.md.

## 15 décembre 2026 — évolutions transmises par Getsugah

Détail dans docs/EVOLUTIONS.md, complément de la feuille de route. Retenu : direction artistique claire « blanc nacré » de la première des trois nouvelles maquettes claires, déclinée en graphite sombre ; Musubi devient à terme le panneau de configuration officiel de Sora, sans être recréé et en restant autonome sur d'autres distributions ; intégration réelle de Hashi ; migration future des interfaces GTK maison vers Qt6/QML après le bureau. Propositions à explorer, non figées : évolution vidéo du mode Zen, dossiers automatisés de Hako, ergonomie du shell (§8). La palette indicative remplace à terme celle de design/DESIGN_SYSTEM.md une fois les contrastes vérifiés.

Arbitrages de Getsugah, 15 décembre 2026 :
- **Thèmes** : le thème sombre reste le thème par défaut, car Getsugah l'utilise au quotidien. Il reprend le langage graphique validé en version graphite. Le thème clair « blanc nacré » est une option complète pour qui le souhaite. Les deux variantes sont maintenues au même niveau de finition.
- **Musubi sans modes Simple/Avancé** : un vrai centre de configuration présente une seule interface, comme les autres bureaux. La consigne de docs/EVOLUTIONS.md §3 sur ce point est annulée. Le retrait déjà effectué dans ../musubi-sora est confirmé. Les réglages techniques restent regroupés dans leur rubrique, conformément aux principes de prise en main de design/DESIGN_SYSTEM.md.

Les maquettes claires de référence ne sont pas encore présentes dans le dépôt.

## 15 décembre 2026 — vocation et priorités

Sora est un bureau personnel conçu pour Getsugah et son matériel. Aucune distribution large n'est visée ; le code pourra être public pour qui le souhaite. Le périmètre complet se construit dans la durée, chaque brique devant être solide avant la suivante. Priorités : shell, centre de configuration (Musubi), gestionnaire de fichiers (Hako). Musubi garde un habillage GTK aux couleurs de Sora ; son portage Qt6/QML vient plus tard.

Dock à corriger : Minato est aujourd'hui un client Layer Shell externe qui pilote KWin par un script injecté et des appels D-Bus, faute d'accès à org_kde_plasma_window_management. Piste prioritaire : déclarer les interfaces privilégiées via X-KDE-Wayland-Interfaces dans le fichier .desktop du shell, comme plasmashell, puis gérer les fenêtres directement. À vérifier sur KWin 6.3.6 avant de remplacer le pont.

## 15 décembre 2026 — Musubi reste en GTK pour le moment

Musubi garde son interface Rust/GTK avec l'habillage Sora. Dans une session Sora, il pourra gérer lui-même les fonctions qu'il délègue aujourd'hui à gnome-control-center ou systemsettings (modules/sobi, pages/rich.rs). Sous GNOME et KDE, il conserve son comportement actuel. L'interface QML viendra après la stabilisation de Sora UI avec le shell : ce sera une nouvelle interface branchée sur musubid, sans réécrire la logique Rust.

## 15 décembre 2026 — gestion des fenêtres par le dock

Essai réussi (docs/KWIN.md) : le shell déclare `X-KDE-Wayland-Interfaces=org_kde_plasma_window_management` dans son fichier `.desktop` et utilise le protocole directement, comme plasmashell. Le pont par script KWin et D-Bus privé sera remplacé lors du travail sur le dock. Sora installe son propre menu XDG (sora-applications.menu, XDG_MENU_PREFIX=sora-), indispensable à cette autorisation.

## 15 décembre 2026 — abandon du profil de compilation Zen 4

Sora se compile en x86-64 générique. Un profil `-march=znver4` n'apporterait qu'un gain négligeable : le shell attend des événements et délègue le rendu à la carte graphique, et Mesa et KWin restent les paquets Debian. Il empêcherait aussi d'exécuter les binaires sur Kaji (Zen 2, sans AVX-512) et ajouterait un profil à maintenir. Le PC cible Zen 4 reste la référence des mesures : 120 Hz, VRR, HDR, frametimes. x86-64-v3 reste possible seulement après mesure d'un gain.

## 15 décembre 2026 — dock natif

Le dock utilise org_kde_plasma_window_management via KWayland. Le pont par script KWin reste en secours tant que l'image installable n'est pas validée.

## 15 décembre 2026 — Zen simple

Le Zen, dans sa première version, affiche le paysage seul : fenêtres, dock et îlots disparaissent. Il se lance avec le bouton lune de l'îlot de droite ou avec Super+Z, et l'on en sort à la souris, au clic ou au clavier. C'est une couche au-dessus de tout : les fenêtres ne sont pas modifiées. Ce n'est pas un verrouillage. La version vidéo (EVOLUTIONS §2) pourra remplacer la scène plus tard. Pétales, heure et déclenchement après inactivité sont des options pour plus tard. Shoji reste la fonction distincte qui écarte les fenêtres.

## 15 décembre 2026 — AppImage dans Hako

Au double-clic, Hako lance un AppImage. S'il n'est pas encore exécutable, Hako demande d'abord une confirmation explicite. Le clic droit propose « Ajouter aux applications » : une copie est rangée dans ~/Applications (l'original n'est pas touché), puis la fiche et l'icône embarquées sont installées pour l'utilisateur, après lecture de l'archive SquashFS par unsquashfs, sans exécuter le programme. Une nouvelle version de la même application (même identifiant de fiche) remplace l'ancienne copie. Dépendances : squashfs-tools ; libfuse2t64 recommandé.

## 15 décembre 2026 — Envoyer avec Hashi depuis Hako

Hako ne réimplémente pas Hashi. Il lit le menu de service que Hashi publie pour Dolphin (~/.local/share/kio/servicemenus/hashi-envoyer.desktop, écrit par « hashi menus on » et mis à jour par Hashi) et propose une entrée « Envoyer à <ordinateur> » par machine de confiance. Ces entrées s'appliquent aux fichiers, aux dossiers et aux archives, y compris en sélection multiple. Seules les commandes publiées par Hashi sont exécutées. L'envoi lui-même et ses notifications restent à Hashi (hashi envoyer).

## 16 décembre 2026 — Décorations de fenêtres natives

Sora fournit son propre module KDecoration3 en C++ (experiments/decoration), au lieu d'Aurorae ou d'un thème Breeze modifié. Il s'applique aux applications Qt et X11 de la session Sora, avec le même langage visuel que Sora UI et les boutons à droite. La configuration est limitée à la session Sora par XDG_CONFIG_DIRS. Les applications GTK et libadwaita gardent leurs décorations côté client. Le module est obligatoire dans le paquet sora-session depuis 0.1~preview7 (package.sh refuse de construire sans SORA_DECORATION_BUILD, sauf « aucune » pour un essai) : preview4 à preview6 en étaient privés et KWin prenait Breeze clair.

## 16 décembre 2026 — Terminal Kotoba et éditeur nano

Kotoba repose sur QTermWidget 6 (Debian) pour l'émulation. Aucun émulateur maison : la compatibilité (nano, htop, couleurs, Unicode) vient d'un moteur éprouvé. QMLTermWidget n'existe qu'en Qt5 dans Debian 13 ; Kotoba est donc une application Qt Widgets habillée aux couleurs de Sora. Le menu du clic droit fait partie du minimum exigé. nano est l'éditeur par défaut : EDITOR et VISUAL valent nano dans la session Sora et dans Kotoba ; Debian le choisit déjà comme alternative editor. Kotoba est le terminal par défaut de la session Sora via xdg-terminal-exec et x-terminal-emulator, placés dans /usr/lib/sora, en tête du PATH de la session.

## 16 décembre 2026 — Palette Sora des applications Qt

Dans la session Sora, les applications Qt utilisent qt6ct (QT_QPA_PLATFORMTHEME=qt6ct) avec les palettes Sora-sombre et Sora-clair (/usr/lib/sora/share/qt6ct/colors), le style Fusion, Inter et JetBrains Mono. sora-qt-theme crée ~/.config/qt6ct/qt6ct.conf à la première session, d'après ~/.config/sora/theme.conf, et ne l'écrase jamais ensuite. Fusion est un style fonctionnel ; un style Qt propre à Sora reste un chantier séparé, non engagé.

## 16 décembre 2026 — Thème partagé et palette du shell

Un seul réglage de thème pour toute la session : ~/.config/sora/theme.conf ([Theme] dark=true|false), écrit par le shell (clé « dark » de org.sora.Settings1, choix « Thème » de Musubi). Le shell, Hako, la décoration, Kotoba et Musubi le surveillent et basculent à chaud. Les applications Qt suivent via qt6ct (palette Sora seulement, un choix personnel est conservé), les applications GTK via gsettings color-scheme. Le shell et les pages Sora de Musubi abandonnent l'ancien bleu nuit (#162538) pour les jetons de Sora UI : graphite en sombre, blanc nacré en clair, conformément à la direction artistique validée (docs/EVOLUTIONS.md §1).

## 16 décembre 2026 — Connexion Wi-Fi par D-Bus, Bluetooth par bluetoothctl

Un nouveau réseau Wi-Fi passe par AddAndActivateConnection de NetworkManager (D-Bus système), appelé par le shell : le mot de passe n'apparaît jamais en ligne de commande. En cas d'échec, le profil créé est supprimé. nmcli --ask a été écarté : sur un mauvais mot de passe, il redemande en boucle et laisse un profil erroné. Le Bluetooth reste sur bluetoothctl, avec un agent NoInputNoOutput : casques, manettes et souris s'associent ; un clavier qui exige un code n'est pas encore pris en charge. Les réseaux d'entreprise (802.1X) et WEP sont signalés comme non pris en charge ; nm-connection-editor reste accessible pour les réglages avancés (VPN, adresse IP).

## 16 décembre 2026 — Énergie : power-profiles-daemon, KIdleTime, verrou de KWin

Profil d'énergie manuel (Économie, Équilibré, Performance) par power-profiles-daemon, le service standard de GNOME et KDE ; polkit l'autorise sans mot de passe dans la session locale active. Rien d'automatique : le choix reste celui de l'utilisateur. L'inactivité est mesurée par KIdleTime (protocole d'inactivité de KWin, qui tient compte des applications qui empêchent la mise en veille) ; le shell éteint l'écran (kscreen-doctor --dpms) puis met en veille par logind. Le verrouillage reste celui de KWin (kscreenlocker) : le shell écrit kscreenlockerrc avec le même délai que l'extinction, et LockOnResume. Pas de PowerDevil, qui dépend de Plasma.

## 16 décembre 2026 — Écran de verrouillage de Sora

Le verrou de KWin (kscreenlocker) charge son écran depuis un paquet « Plasma/Shell ». Sans Plasma, ni ce paquet ni l'écran de secours intégré (qui importe des modules de plasma-workspace) ne fonctionnent : le verrou plantait et la session restait bloquée. Sora fournit un paquet minimal nommé org.kde.plasma.desktop, réduit à contents/lockscreen/LockScreen.qml (QtQuick seul, style Sora), installé dans /usr/lib/sora/share/plasma/shells : seule la session Sora le voit (XDG_DATA_DIRS), une installation de Plasma n'est pas touchée. Le dialogue suit l'écran de secours de kscreenlocker 6.3 (startAuthenticating, respond, Qt.quit).

## 16 décembre 2026 — Réglages XDG appliqués par Musubi

Applications par défaut (mimeapps.list par GIO), terminal (xdg-terminals.list, lu par le lanceur xdg-terminal-exec de Sora) et démarrage automatique (~/.config/autostart, Hidden=true pour désactiver une entrée système) sont des fichiers XDG de l'utilisateur : Musubi les écrit lui-même. Clavier (kxkbrc, kcminputrc), fuseau (timedated) et notifications (mako) passent par le shell, comme les autres réglages de session. Les fichiers KConfig sont modifiés clé par clé, sans réécrire les groupes de KWin.

## 16 décembre 2026 — Instantanés Btrfs sans grub-btrfs

L'installeur Debian 13 met la racine Btrfs dans le seul sous-volume @rootfs. installer-sora.sh (outil scripts/sora-instantanes) déplace ensuite /home dans @home, configure Snapper (Debian : instantanés avant/après chaque apt, plus chronologie 6 heures, 7 jours, 4 semaines ; dossiers personnels : 7 jours, 4 semaines) et sort /var/tmp des instantanés. grub-btrfs n'est pas dans Debian 13 : pas de démarrage direct sur un instantané depuis GRUB. La restauration (« sora-instantanes restaurer N ») remplace @rootfs par une copie de l'instantané, garde l'ancien système (@rootfs-avant-…) et s'applique au redémarrage ; elle se lance depuis Sora, une console texte ou SSH. snapper rollback n'est pas utilisé : GRUB de Debian monte la racine par son nom (rootflags=subvol=@rootfs), ce qui ignore le sous-volume par défaut. Depuis le 24 décembre 2026, la liste, la création, la suppression et la restauration se font aussi dans Musubi (Sauvegarde, onglet Instantanés) ; sora-instantanes est fourni par sora-session.

## 16 décembre 2026 — Shell sur plusieurs écrans

Demande de Getsugah (deux écrans : 1440p 185 Hz FreeSync et 1080p 165 Hz). Fond sur chaque écran, îlots sur l'écran principal, dock indépendant sur les autres par défaut ; réglage « Autres écrans » (dock, dock et îlots, fond seul) dans la page Écrans de Musubi, clé secondScreen dans ~/.config/Sora/Minato.conf. Écran principal lu dans KScreen (priorité 1). Implémentation experiments/panel/outputs.h.

## 16 décembre 2026 — ISO d'installation : Debian officielle + preseed

L'ISO Sora est l'ISO netinst officielle de Debian 13 (signature vérifiée), modifiée sans être dépaquetée (xorriso -boot_image any replay) : ajout du dossier /sora (paquets et scripts) et d'un preseed dans les deux initrd. Le preseed ne fixe que la langue, le dépôt, l'absence de compte root, Btrfs par défaut, les tâches (standard, SSH) et la commande finale qui lance installer-sora.sh. Clavier, compte et disques restent demandés : le PC cible a plusieurs disques. Pas d'installeur maison (Calamares) à ce stade.

## 17 décembre 2026 — Sora reste un shell propre, pas un Plasma habillé

L'essai sora-plasma (thème global, couleurs, Kiosk sur Plasma 6, dossier plasma/) a été jugé par Getsugah sur captures : « un mauvais dessin de monsieur patate ». Plasma habillé reste un assemblage de pièces Plasma (Kickoff, tâches, zone de notification) aux proportions et comportements propres, sans les deux îlots, sans notre grille ni nos pages Musubi. La direction KWin autonome + shell Sora est confirmée. Le dossier plasma/ est conservé comme trace de l'essai, sans suite.

## 17 décembre 2026 — Vue des fenêtres à la GNOME, placement de KWin

Super seul ouvre une vue à la GNOME : les fenêtres de l'écran glissent de leur place vers une mosaïque, fond assombri, dock visible, saisie pour chercher une application (la grille s'ouvre avec le texte). Le placement réutilise ExpoLayout/ExpoCell du module QML privé org.kde.kwin.private.effects de KWin 6.3 (seuls les types C++, pas les QML Plasma) : API privée, à revérifier à chaque mise à jour de KWin. Les dispositions en mosaïque restent dans la vue, derrière « Disposer les fenêtres ». Espaces de travail dans la vue : plus tard (un seul bureau par défaut).

## 17 décembre 2026 — Dispositions depuis la fenêtre : tuilage rapide de KWin

Le menu au survol du bouton agrandir et Super+flèches s'appuient sur le tuilage rapide natif de KWin (moitiés, quarts, restauration de la taille d'origine), sans moteur de tuilage propre. Super+flèches garde les raccourcis par défaut de KWin (Super+↑ = moitié haute, combinable en quart), et non le Super+↑ = agrandir de GNOME/Windows : les quarts au clavier restent ainsi possibles ; à revoir si Getsugah préfère l'usage GNOME. La décoration prévient le shell par D-Bus (org.sora.Snap) ; le shell interroge KWin par un script éphémère (position du pointeur, fenêtre dessous) et applique le choix par un second script. Les dispositions multi-fenêtres (1+2, principale + secondaire) restent dans la vue Super.

## 17 décembre 2026 — Presse-papiers : protocole wlr-data-control dans le shell

L'historique (Super+V) est suivi par le shell lui-même via wlr-data-control (KWin 6.3 l'accorde sans autorisation), sans Klipper ni outil externe. Historique en mémoire seulement ; seuls les épinglés sont écrits sur disque (~/.local/share/sora/presse-papiers.json, mode 600). Choisir un élément le remet dans le presse-papiers sans simuler Ctrl+V (les terminaux collent avec Ctrl+Maj+V) ; collage automatique à reconsidérer si Getsugah le souhaite. Le shell reprend la sélection quand son propriétaire se ferme.

## 17 décembre 2026 — Centre de contrôle dans l'îlot de droite

Un clic sur l'icône réseau ou son de l'îlot ouvre un seul panneau, le centre de contrôle, qui remplace le panneau Son et l'ouverture directe de Musubi Connexions. Il contient : tuiles Wi-Fi, Bluetooth, Ne pas déranger et Zen (flèche vers une page détaillée pour Wi-Fi et Bluetooth), volume (flèche vers la page Son, sortie et micro), luminosité si l'écran a un rétroéclairage, profils d'énergie proposés par power-profiles-daemon, lecture en cours (MPRIS), puis Réglages (Musubi). Réseau, Bluetooth, ne pas déranger et énergie passent par la même API que Musubi (org.sora.Settings1, Request) : aucune seconde logique. L'association Bluetooth et les réseaux d'entreprise restent dans Musubi. La luminosité suit /sys/class/backlight et logind (SetBrightness, sans droits root) : les écrans externes (DDC/CI) ne sont pas réglés, à reprendre avec ddcutil si besoin. Surface plein écran transparente : un clic à côté ferme le panneau, comme le menu du dock.

## 17 décembre 2026 — Hoshi : recherche dans le shell, sans index

Hoshi vit dans le shell (org.sora.Hoshi), sans démon ni index : applications par le catalogue GIO déjà chargé, fichiers par un parcours borné en arrière-plan à l'ouverture (dossiers personnels usuels, au plus une fois par minute), calculs et conversions par un analyseur dédié (aucun moteur JavaScript, la saisie n'est jamais exécutée), réglages par la liste des pages de Musubi, actions par les mêmes appels que le menu de session (éteindre, redémarrer et se déconnecter demandent une seconde validation). La frappe dans la vue Super ouvre désormais Hoshi plutôt que la grille (comme la recherche de GNOME) ; Super+A garde la grille. Recherche dans le contenu des fichiers (Baloo, tracker) écartée pour l'instant : indexation facultative, à proposer plus tard. Connexions Kura en attente d'une interface de Kura (coffre chiffré).

## 17 décembre 2026 — Surface des îlots plus haute que sa zone réservée

La surface Layer Shell des îlots fait 88 px pour 56 px de zone exclusive : la bande inférieure, transparente et hors du masque d'entrée, accueille les infobulles. LayerShellQt ne sait pas rattacher une fenêtre popup Qt à une surface Layer Shell. Tout ce qui mesure la barre pour placer des fenêtres doit utiliser 56 px (zone exclusive), pas la hauteur de la surface.

## 17 décembre 2026 — Fonds d'écran personnels dans un dossier visible

Les images de fond vivent dans Images/Fonds d'écran (dossier XDG des images), visible et rempli à la main ou par « Ajouter une image… » de Musubi, qui copie l'image pour qu'un fichier déplacé ou supprimé ne fasse pas disparaître le fond. Pas de dossier caché (difficile à remplir) ni de choix du dossier (réglage de plus pour peu d'usage). L'image remplit l'écran en rognant, la même sur tous les écrans. Le shell liste le dossier et valide les chemins ; Musubi n'affiche que la galerie.

## 17 décembre 2026 — Écran de connexion graphique : greetd + cage + sora-greeter

L'écran texte agreety est remplacé par sora-greeter, client greetd en Qt Quick affiché dans cage (compositeur kiosque wlroots, paquet Debian). greetd et PAM restent seuls juges du mot de passe ; le greeter ne stocke rien. Choisi plutôt que SDDM ou LightDM (gestionnaires complets, thèmes et services en plus) ou que gtkgreet (hors du langage visuel de Sora). L'écran graphique lit le clavier par libinput : l'état des modificateurs de la console texte (cause de l'incident du 17 décembre) ne le touche plus. Sécurité de repli : sora-greeter-session relance agreety dès que l'écran graphique ne finit pas sur une ouverture de session.

## 18 décembre 2026 — Démarrage graphique : thème GRUB et Plymouth « script »

GRUB garde le menu (5 s) avec un thème Sora (paysage de nuit, carte, Inter) ; Plymouth utilise le module script (logo et trois points), sans dépendre de plymouth-themes. Activation par /usr/lib/sora/sora-boot-theme (installateur), réglages dans /etc/default/grub.d/sora.cfg : /etc/default/grub reste celui de Debian et la suppression du fichier ramène le menu texte. Le nom des entrées reste celui de Debian (GRUB_DISTRIBUTOR non modifié : il sert aussi d'identifiant EFI à grub-install). Pas de « plymouth quit --retain-splash » : greetd ne prenait plus l'écran.

## 18 décembre 2026 — Installation sans paquets « recommandés »

installer-sora.sh installe avec --no-install-recommends et une liste explicite des recommandés utiles. Raison : les recommandés de KWin et de LXQt entraînaient Plasma et ses applications (≈750 paquets de plus sur un système vierge). KDE se limite aux dépendances obligatoires de KWin (kded6, kio6, kwallet6, plasma-desktoptheme). Les installations faites ensuite par l'utilisateur (apt, Musubi) gardent le comportement normal de Debian.

## 18 décembre 2026 — Capture d'écran et vidéo : sora-capture

Outil propre à Sora, sur le modèle de GNOME (calque sur l'écran, Sélection/Écran/Fenêtre, photo ou vidéo), plutôt que Spectacle (application KDE complète, interface étrangère au shell). Briques de KWin et de Debian : ScreenShot2 pour les photos, zkde_screencast + PipeWire + KPipeWire pour la vidéo (sans xdg-desktop-portal-kde), wl-copy pour le presse-papiers. Programme séparé du shell, lancé par activation D-Bus à la touche Impr. écran : un plantage de la capture n'atteint pas le bureau.

## Thème d'icônes Sora (18 décembre 2026)
Thème « Sora » dans /usr/share/icons/Sora, qui hérite d'Adwaita puis hicolor : il ne contient que les icônes d'applications redessinées (carré arrondi, dégradé propre à chaque app, symbole blanc, gabarit de l'icône Musubi) et des alias pour les noms génériques des fiches .desktop. Les icônes de marque (Firefox, etc.) ne sont pas redessinées. Activé pour Qt par qt6ct (icon_theme=Sora) ; une configuration existante encore sur l'ancien défaut Adwaita est basculée une seule fois. GTK reste sur Adwaita.

## Zone de notification (18 décembre 2026)
Le shell fournit lui-même org.kde.StatusNotifierWatcher (s'il est libre) et l'hôte StatusNotifierItem, sans plasma-workspace ni bibliothèque dbusmenu : protocole lu directement en Qt D-Bus (tray.h). Les icônes vont dans l'îlot de droite, avant la date ; les menus des applications réutilisent la surface et le style du menu du dock. Sous-menus aplatis (en-tête + trait) plutôt qu'imbriqués. nm-applet et blueman sont masqués par défaut, l'îlot et le centre de contrôle couvrant déjà réseau et Bluetooth. Pas de XEmbed (applications X11 anciennes sans SNI).

## Fude, éditeur de texte (18 décembre 2026)
Qt Widgets (QPlainTextEdit) plutôt que QML : édition de gros fichiers, sélection, annulation et méthodes de saisie éprouvées, comme Kotoba. Coloration par KSyntaxHighlighting (moteur de Kate, paquet Debian, environ 300 langages, thèmes clair/sombre) plutôt qu'un surligneur maison. Encodage : UTF-8 strict sinon Windows-1252 (anciens fichiers français), sans bibliothèque de détection ; l'utilisateur peut « Rouvrir en » un autre encodage. Fins de ligne et BOM conservés. Une seule fenêtre par session (D-Bus org.sora.Fude) : Hako, xdg-open et le dock ajoutent des onglets. Session restaurée (fichiers et positions), écrite au fil de l'eau ; pas d'enregistrement automatique du contenu. Associations des types texte vers Fude dans la session Sora uniquement (sora-mimeapps.list) ; Mousepad reste installé.

## Kagami, visionneuse de photos (18 décembre 2026)
Visionneuse d'abord, photothèque ensuite (choix de Getsugah). Qt Quick + Sora UI comme Hako, socle C++ séparé de l'interface pour la photothèque : liste de photos alimentée par n'importe quelle source (dossier aujourd'hui, index plus tard), miniatures au format freedesktop partagées avec les autres applications, EXIF par Exiv2 (Debian). Formats par les greffons Qt et KDE de Debian (kimageformats : HEIC, AVIF, JPEG XL, RAW…), pas de décodeur maison. Rotation sans perte uniquement (balise EXIF pour JPEG/TIFF, réécriture pour les formats sans perte) ; aucune réécriture avec perte. Suppression vers la corbeille, annulable. Lancé sans fichier, Kagami montre la grille du dossier Images : amorce de la future photothèque.

## Disques et clés USB (18 décembre 2026)
UDisks2 et polkit, comme GNOME et Plasma : pas de montage maison ni de règle fstab. Le shell monte automatiquement les supports amovibles au branchement (sans mot de passe, règle polkit par défaut de Debian) ; les disques internes restent démontés et se montent au clic dans Hako (mot de passe administrateur). Code commun experiments/common/volumes.* partagé par Hako et le shell. Éjecter démonte toutes les partitions du support puis le met hors tension.

## Tsutsumi, archives (18 décembre 2026)
Deux moteurs Debian plutôt qu'un format maison : libarchive pour presque tout, 7-Zip pour le 7z (seul moyen de lire et créer des 7z chiffrés). Le travail principal passe par Hako (clic droit : Extraire ici, Extraire dans un dossier, Compresser…), Tsutsumi ne montre une fenêtre que si l'opération dure, demande un mot de passe ou échoue. Extraction jamais destructrice : rien d'écrasé, rien de laissé après une annulation, aucune écriture hors de la destination. Pas de modification d'archive existante dans cette version.
## Transferts de Hako (18 décembre 2026)
Progression intégrée en bas de la fenêtre, pas de fenêtre séparée (choix de Getsugah). Une seule file par processus : une opération à la fois, les autres attendent, plutôt que des copies simultanées qui ralentissent le disque. Copies jamais partielles sous le vrai nom (fichier caché renommé à la fin) ; vers un support amovible, l'écriture est cadencée pour que la barre et l'annulation reflètent ce qui est réellement écrit, et la fin n'est annoncée qu'après l'écriture effective. « Couper » est marqué dans le presse-papiers au format KDE/GNOME.
## Tana, logithèque (18 décembre 2026)
Deux origines seulement : Debian par PackageKit (le service standard, polkit pour les droits, transactions « interactives » pour que le mot de passe soit demandé) et Flathub par libflatpak en installation système (partagée entre comptes ; la règle polkit de Debian permet au groupe sudo d'installer sans mot de passe). Pas de Snap. Catalogue AppStream (DEP-11 de Debian, appstream de Flathub) fusionné par identifiant : une seule fiche par application, la source conseillée en premier (Flathub pour les applications grand public, Debian pour les outils système ou celle déjà installée), l'origine toujours visible. Icônes Debian téléchargées avec les listes APT (réglage 60sora-appstream-icons) car les adresses distantes publiées pour Trixie sont périmées. Dépôts d'éditeurs uniquement par extrepo (liste tenue par Debian, clés vérifiées) et quelques lignes manuelles ; toute modification système passe par un seul programme d'aide, /usr/lib/sora/tana-helper, lancé par pkexec (action org.sora.tana.sources). Mises à jour : une page unique (Debian groupé en « Système Debian », une ligne par application), notification au plus une fois par jour par un minuteur systemd de l'utilisateur, correctifs de sécurité automatiques par unattended-upgrades en option, jamais de redémarrage imposé. Autorisations Flatpak modifiables par compte (flatpak override --user) ; rétablir une autorisation efface l'exception au lieu d'en écrire une plus large. Catégories : variante A (pastilles dans la barre latérale, page à bandeau), choix de Getsugah.

## Myaku, moniteur système (18 décembre 2026)
C++/Qt plutôt que Rust (prévu dans APPLICATIONS.md) : tout passe par procfs/sysfs, déjà lus en C++ par le shell, et le pont QML aurait été l'essentiel du code ; le relevé tourne dans son propre fil chaque seconde (coût mesuré ≈ 1,4 % d'un cœur), les lectures lentes (températures NVMe, connexions, disques montés) toutes les 5 s. Carte graphique : moteurs par processus depuis /proc/PID/fdinfo (clés drm-engine-* standard du noyau, dédoublonnées par drm-client-id), capteurs amdgpu par hwmon, nom commercial et maximum de fréquence par libdrm_amdgpu ; « Utilisation » = moteur le plus chargé, comme Windows. Données réservées à root (dmidecode, smartctl) lues par un service système, sora-hardware-info, qui les dépose sans numéros de série dans /run/sora/hardware (lisibles par tous) au démarrage puis toutes les heures : pas de programme setuid ni de mot de passe à l'ouverture. Applications : le shell place chaque application qu'il lance dans un scope systemd app-sora-ID-PID.scope (convention de GNOME et KDE), Myaku regroupe d'abord par scope, puis par exécutable de la fiche, puis par parent ; tout le reste, et les composants du bureau, dans « Système ». Fermeture forcée : SIGTERM puis SIGKILL au bout de 2 s, jamais sur un autre compte, sur le bureau lui-même ni sur Myaku. Ctrl+Maj+Échap ouvre Myaku (instance unique par D-Bus).


## Agent polkit dans le shell (19 décembre 2026)
lxqt-policykit remplacé par un agent intégré à sora-probe (comme GNOME Shell) : PolkitQt6-1 Agent::Listener enregistré pour la session de connexion (XDG_SESSION_ID), fenêtre PolkitDialog.qml en couche Overlay plein écran avec voile, clavier exclusif. Le shell ne vérifie jamais le mot de passe : il le passe à polkit-agent-helper-1 (PAM) par Agent::Session. Demande de Getsugah : pas de « pseudo-liste » de comptes ; le choix n'apparaît que s'il y a plusieurs administrateurs, sinon le champ dit « Mot de passe de <nom> ». Une demande à la fois (les suivantes sont refusées). Debian ne traduit pas les messages de polkit lui-même : pour org.freedesktop.policykit.exec (pkexec), Sora écrit la phrase en français ; les autres actions gardent le message traduit de leur fichier .policy. Détails : commande de pkexec, programme demandeur, action.

## Sora UI, fondation graphique (19 décembre 2026)
Validé par Getsugah après l'audit (docs/AUDIT-UI.md) : Qt6/QML conservé ; Sora UI devient la fondation graphique de tout le bureau. Source unique : ui/tokens/sora.json (couleurs sombre/clair, références entre jetons, rôles QPalette, décoration, rayons, tailles, polices, durées). ui/tokens/generate.py régénère Theme.qml, experiments/common/soratokens.h (C++ : décoration, Qt Widgets, mako), les palettes qt6ct et les schémas KDE ; les fichiers générés sont versionnés (pas de Python au build) et le test ctest « tokens » échoue s'ils divergent. Les valeurs ont été reprises à l'identique, seule exception : couleur « lien visité » des applications KDE alignée sur le jeton. Suite : module QML compilé, Gallery, styles natifs Qt Quick Controls, Qt Widgets et GTK, accessibilité dans chaque composant, mesures mémoire et lancement.

Texte sur l'accent (19 décembre 2026, choix de Getsugah) : bleu nuit #13202b (jeton accentText, contraste ≈ 5,5:1) au lieu du blanc (3,0:1, sous le seuil WCAG AA) ; l'accent #609bc5 ne change pas. Blanc conservé sur les pastilles colorées et sur le rouge (jetons tintText, dangerText), sur les photos et les avatars.

Couleurs dans le QML (19 décembre 2026) : toute couleur passe par un jeton (Theme). Exception admise et visible : une ligne marquée « // fixe : raison » (couleur posée sur une photo ou sur l'écran, illustration, interface de capture toujours sombre). Le test ctest « couleurs » (ui/tokens/lint-colors.py) l'impose ; le greeter et la vue d'ensemble KWin sont listés « à migrer ». Jetons ajoutés : series (couleurs catégorielles : avatars, courbes de Myaku) ; warning et success alignés sur les teintes déjà employées par Tana et Myaku (#e3b264, #7cbf7a).
Style Sora.Controls et palette : les contrôles lisent la couleur du texte dans la palette Qt (buttonText, windowText, text), avec les jetons comme valeurs par défaut fixées par le style ; une application peut donc la surcharger localement (actions dangereuses de Hako en rouge), comme avec tout style Qt Quick Controls.

Style Qt Widgets « Sora » (19 décembre 2026) : QProxyStyle sur Fusion (ui/qtstyle), qui redessine boutons, champs, listes déroulantes, compteurs, cases, curseurs, barres de défilement fines, onglets, menus et bulles arrondis (fenêtres translucides) à partir de la palette de l'application et des rayons des jetons. Fusion reste la base pour tout le reste : aucune application ne casse. Distribué comme greffon Qt (/usr/lib/<triplet>/qt6/plugins/styles/libsorastyle.so) sélectionné par qt6ct (style=Sora, migration unique depuis l'ancien défaut Fusion dans sora-qt-theme), et lié directement dans Fude et Kotoba (applySoraPalette) dont les feuilles de style ne gardent que leurs éléments propres, couleurs tirées des jetons. Banc d'essai sora-widgets-demo (--capture, test ctest « widgets »).

Applications GTK aux couleurs Sora (19 décembre 2026) : pas de thème GTK écrit de zéro. GTK3 : thèmes Sora et Sora-sombre (/usr/share/themes) qui importent l'Adwaita intégré à GTK puis le recolorent (couleurs nommées et règles des éléments visibles : barres de titre, vues, barres latérales, sélection, champs, boutons, cases, menus, bulles), générés depuis les jetons (ui/tokens/templates/gtk3.css.in). GTK4/libadwaita : variables CSS (--accent-bg-color, --window-bg-color…) dans /usr/lib/sora/share/gtk-4.0/Sora-{sombre,clair}.css ; GTK 4.18 ignore @media (prefers-color-scheme), donc le shell écrit à chaque ouverture et bascule ~/.config/gtk-4.0/gtk.css (une ligne @import vers la variante active), seulement si le fichier est absent ou porte la marque de Sora : un gtk.css personnel n'est jamais touché. Limite : une application GTK4 ouverte garde ses couleurs jusqu'à sa réouverture ; les applications Flatpak ne lisent pas ~/.config/gtk-4.0 sans autorisation.

## 19 décembre 2026 — Dépendances des ISO Sora

Pour toutes les ISO Sora, la construction de l’image et l’installation depuis celle-ci doivent inclure uniquement les paquets explicitement sélectionnés pour Sora et leurs dépendances obligatoires. Aucun paquet ne doit être ajouté au titre de `Recommends` ou de `Suggests`. Chaque étape utilisant APT doit désactiver les deux options avec `--no-install-recommends --no-install-suggests`. Cette règle complète la décision du 18 décembre et laisse inchangés les réglages APT de l’utilisateur après installation.

## 19 décembre 2026 — ISO : installeur Debian conservé, sous-volumes au formatage, pas de Calamares

Choix validé par Getsugah, qui n'aime pas Calamares : l'installeur officiel de Debian reste, habillé aux couleurs de Sora (menus GRUB et ISOLINUX, thème GTK et bandeau), sans installeur en mode texte maison. Calamares sort de la feuille de route (remplace la mention de la première décision).

- Sous-volumes `@rootfs, @home, @log, @cache, @tmp, @flatpak, @snapshots` créés juste après le formatage par scripts/iso/sora-sous-volumes, placé dans l'initrd sous /usr/lib/partman/finish.d (étape prévue par Debian). `@rootfs` garde son nom Debian. En cas d'erreur, l'installation continue avec les dossiers dans `@rootfs`.
- `@cache` couvre tout /var/cache, dont la base debconf : après une restauration, elle peut être plus récente que le système. Sans conséquence connue, à surveiller.
- sora-instantanes reconnaît les deux dispositions (ISO Sora, et Debian avec `@rootfs` seul comme sur le PC actuel).
- Règle « aucun recommandé » appliquée à l'installeur lui-même : base-installer/install-recommends=false, tasksel sauté (il force les recommandés) au profit d'une liste explicite, matériel détecté sans recommandés. Conséquences à gérer explicitement : GRUB signé pour Secure Boot, AppArmor.
- sora-session déclare `Provides: polkit-1-auth-agent` : sinon nm-connection-editor fait venir un autre agent.
- Le support d'installation est retiré de la liste des disques et « utiliser le plus grand espace disponible » est supprimé (scripts/iso/sora-disques) : avec Ventoy, ce choix présélectionné visait la clé elle-même.

## 23 décembre 2026 — Consommation du processeur lisible par la session (Mado)

Getsugah a demandé la consommation du processeur dans Mado. Le compteur RAPL (`/sys/class/powercap/intel-rapl:*/energy_uj`, Intel comme AMD) n’est lisible que par root depuis Linux 5.10, à cause de l’attaque par canal auxiliaire « Platypus », qui en déduit une partie des calculs en cours. sora-session installe une règle udev qui le rend lisible par tous (0444). Le risque, faible sur un poste personnel à un seul utilisateur, est accepté. Il serait à reconsidérer pour un poste partagé ou une machine exposée : retirer `70-sora-rapl.rules` supprime seulement l’affichage de cette valeur.

## 24 décembre 2026 — grub-btrfs empaqueté par Sora, démarrage sur un instantané en mémoire

Getsugah a demandé si récupérer les sources de grub-btrfs (absent de Debian 13) était jouable ; Claude Code a jugé que le gain valait le risque : sans lui, un système qui ne démarre plus après une mise à jour ne se répare qu'avec une clé USB et des commandes Btrfs. Getsugah a donné son accord à cette condition.

- Paquet `grub-btrfs` (4.14-0sora1, Architecture all) construit par scripts/grub-btrfs/construire.sh depuis l'archive officielle v4.14, vérifiée par SHA-256. Une seule retouche du code (sora.patch) : seuls les instantanés Snapper du système (`@rootfs/.snapshots/N/snapshot` ou `@snapshots/N/snapshot`) qui contiennent le script d'initramfs de Sora sont proposés, avec des libellés français. Les instantanés pris avant l'installation du paquet n'apparaissent donc pas : leur initramfs ne saurait pas les démarrer.
- Démarrage : `scripts/local-bottom/sora-instantane` (initramfs-tools, outils de klibc seulement) ne s'active que si `rootflags` désigne un tel instantané. Il pose une couche overlayfs sur tmpfs (la moitié de la mémoire) et note le chemin dans /run/sora-instantane/source. Un démarrage normal n'est pas modifié. Le noyau reçoit aussi `systemd.mask` pour Snapper, grub-btrfsd et systemd-remount-fs.
- Le menu principal de GRUB ne change que par update-grub (sous-menu « Instantanés du système » qui lit /boot/grub/grub-btrfs.cfg) ; grub-btrfsd ne réécrit que ce fichier, à chaque instantané et au démarrage. Si le script échoue, il s'arrête sans erreur et l'ancien menu reste.
- « Garder cet état » (Musubi, `sora-instantanes garder`) reprend la restauration existante : `@rootfs` actuel renommé `@rootfs-avant-…`, copie de l'instantané démarré en `@rootfs`.
- sora-session dépend de grub-btrfs ; installer-sora.sh et l'ISO prennent `grub-btrfs_*.deb` dans le dossier des paquets.

## 24 décembre 2026 — Eiga, application des vidéos

Getsugah a demandé un lecteur vidéo avec quelques outils simples, comme l'app Photos de l'iPhone : recadrer, couper, assembler. Toutes les vidéos se lisent et se modifient dans une application à part, Eiga (映画). Kagami pourra lire une vidéo simplement, sans outils.

- Lecture : libmpv (API de rendu OpenGL dans un QQuickFramebufferObject, donc Qt Quick forcé en OpenGL pour cette application). `hwdec=auto-safe` décode par la carte graphique (VA-API sur AMD) sans copie grâce à l'affichage Wayland transmis à mpv. Position reprise d'une ouverture à l'autre (watch-later dans ~/.local/state/eiga).
- Modifications : ffmpeg en programme externe (pas de liaison aux bibliothèques FFmpeg), annulable, avec progression. Encodage H.264 par `h264_vaapi` si l'essai au premier usage réussit, sinon par libx264 ; un échec VA-API relance une fois en x264. Le résultat est une copie « nom (modifiée).mp4 » à côté de l'original (ou dans Vidéos si le dossier est en lecture seule) ; l'original n'est jamais modifié.
- Taille de sortie : 1080p, 720p et 480p désignent le petit côté, pour qu'une vidéo de téléphone en hauteur garde sa forme. Jamais d'agrandissement.
- Assemblage : forme de la première vidéo et plus grand petit côté de l'ensemble, bandes noires pour les autres, images par seconde de la plus fluide (au plus 60), son silencieux ajouté aux vidéos qui n'en ont pas.
- sora-session dépend de libmpv2, ffmpeg et mesa-va-drivers.

## 25 décembre 2026 — Tomo dans le centre de contrôle (phase 8 de Tomo)

Tomo (assistant, dépôt ../Tomo) a sa tuile dans le centre de contrôle, à côté de Zen, quand son service est sur le bus (org.sora.Tomo1) ; sinon rien n'apparaît et rien n'est lu. La tuile allumée signifie « Tomo propose » ; un clic met en pause une heure ou reprend ; la flèche ouvre la page Tomo : suggestions en attente avec leur bouton principal (souvent « Analyser »), Plus tard et Non, puis « Ouvrir Tomo ». Les actions proposées (relancer une unité, réglage Musubi) restent dans la fenêtre de Tomo : certaines demandent Musubi et ton mot de passe, ce que le centre de contrôle ne gère pas. L'état est relu au signal Changed de Tomo, sans relevé périodique (pont `panel/tomo.h`).

Pas dans Mado : Mado montre une activité en cours, sans bouton, effacée au plus tard après 5 minutes. Une suggestion attend une réponse et peut rester des heures ; le centre de contrôle a déjà des boutons et une page par sujet. L'icône de Tomo reste dans la zone de notification (point d'attention quand une suggestion attend).

Application active : le shell expose `org.sora.ActiveApplication1` sur `/ActiveApplication` (nom org.sora.Probe) : `Watch()` rend l'identifiant de l'application au premier plan (fiche .desktop, jamais le titre de la fenêtre) et abonne l'appelant ; le signal `Changed(s)` n'est émis que tant qu'un abonné est présent, après une seconde de stabilité. Sans abonné (capteur `fenetre_active` de Tomo désactivé par défaut), rien n'est diffusé. Ce n'est pas une fuite nouvelle : tout client de la session peut déjà interroger KWin par D-Bus ; le choix limite seulement ce que le shell diffuse de lui-même.

## 25 décembre 2026 — Inactivité déclarée à logind (phase 9 de Tomo)

Le shell déclare l'inactivité de la session à logind (`SetIdleHint true`) après 5 minutes sans activité, ou à l'extinction de l'écran si elle est réglée plus tôt, et la retire (`SetIdleHint false`) à la première activité ; au démarrage, il la remet à faux. KWin seul ne la pose pas, et rien d'autre ne le faisait dans une session Sora : `IdleHint` restait faux, ce qui privait Tomo (et tout autre client standard de logind) de la classe « inactif ». Mesure par KIdleTime, déjà utilisé pour l'écran : aucun réveil ajouté. 5 minutes : assez pour ne pas basculer pendant une lecture, assez court pour que Tomo retienne ses suggestions non urgentes quand tu t'es éloigné. Pas de réglage visible : la valeur ne change que le moment où les clients de logind te considèrent absent, sans effet à l'écran.


## 26 décembre 2026 — Demandes « écran allumé » des applications

Constat (Getsugah, vidéo Prime dans le navigateur) : l'écran s'éteignait pendant la lecture. KIdleTime (6.13) suit l'inactivité du clavier et de la souris (`get_input_idle_notification`) et ignore les applications qui la bloquent ; Firefox appelle `org.freedesktop.ScreenSaver.Inhibit`, que le verrou d'écran de KWin relaie à `org.kde.Solid.PowerManagement.PolicyAgent.AddInhibition`, service de PowerDevil absent de Sora : la demande se perdait.
Décision : le shell (power.h) fournit `org.kde.Solid.PowerManagement.PolicyAgent` et `org.freedesktop.PowerManagement.Inhibit`, et lit les verrous `idle` de logind. Tant qu'une demande tient : ni extinction, ni veille, ni marque d'inactivité ; à la levée de la dernière, le décompte repart de zéro. Le verrouillage automatique de KWin respecte déjà ses propres demandes. Eiga pose une demande pendant la lecture d'une vidéo. Non couvert : le protocole Wayland idle-inhibit seul (sans D-Bus), que KIdleTime ne voit pas.

## 29 décembre 2026 — Zen vidéo annulé ; suppression définitive hors corbeille

Getsugah annule les scènes vidéo du mode Zen (docs/EVOLUTIONS.md §2) : le Zen garde sa scène dessinée. Dans Hako, Maj+Suppr et l'entrée « Supprimer définitivement » du menu suppriment sans passer par la corbeille, après la même confirmation que dans la corbeille (« Cette action est irréversible »). Un lien est retiré sans toucher à sa cible.

## 29 décembre 2026 — Karakuri (dossiers automatisés)

Demande de Getsugah. Réglage dans Hako (« Action automatique… »), exécution dans le shell pour fonctionner Hako fermé, sans démon supplémentaire. Une action par dossier, originaux gardés par défaut, seuls les fichiers arrivés ensuite traités. Détails et limites dans docs/KARAKURI.md. Enchaînements et scripts personnalisés écartés de la version 1.

## 29 décembre 2026 — Karakuri, évolution complète

Demande de Getsugah. Karakuri reste dans le shell, mais chaque traitement passe par un processus à part : outils de Debian (FFmpeg, libvips, exiftool, ocrmypdf, LibreOffice sans interface, b3sum) ou `sora-karakuri-task` (libarchive, détection Vulkan). Ces processus sont isolés (mémoire limitée, sans réseau, priorité basse). Agrandissement haute qualité par Real-ESRGAN ncnn Vulkan (paquet `sora-upscale`, binaire officiel, licences MIT et BSD-3), sans Electron, ROCm, CUDA ni LLM, et sans repli silencieux. Les dépendances OCR et LibreOffice sont intégrées à `sora-session` (poids accepté), en variantes `-nogui` quand LibreOffice n'est pas déjà installé. Fichier des règles en version 2, la version 1 restant relue. Détails dans docs/KARAKURI.md.

## 31 décembre 2026 — mako corrigé dans le dépôt Sora

Bulle de notification figée après une capture, signalée deux fois par Getsugah. Cause trouvée dans mako 1.10 (et toujours présente dans la 1.11) : quand KWin tient encore ses deux tampons, `send_frame` écrit « no buffer available » et abandonne. La surface reste marquée à redessiner, mais `set_dirty` ignore alors toute demande suivante : la bulle reste à l'écran et les notifications suivantes de cet écran ne s'affichent plus. Reproduit dans un KWin imbriqué (rafales de notifications remplacées puis fermées). Plutôt que de contourner côté shell, Sora publie `mako-notifier 1.10.0-1sora1` : le paquet Debian, plus un correctif (`scripts/mako/tampon-occupe.patch`) qui réessaie 16 ms plus tard, puis toutes les 250 ms après 60 essais, en n'écrivant le message qu'une fois par série. `sora-session` exige cette version (Depends, au lieu de Recommends). L'installeur et l'ISO prennent `mako-notifier_*sora*.deb` dans le dossier des paquets. À proposer en amont ; à retirer quand Debian livrera une version corrigée.
