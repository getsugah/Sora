# KWin autonome sur Kaji — 14 décembre 2026

Debian 13.8, KWin 6.3.6, Qt 6.8.2, RX 6700 XT. Continuer avec KWin sans fork pour le prototype. Aucun lancement de plasmashell.

## Reproduction

Paquets demandés avec apt-get install --no-install-recommends en trois lots (90, 24 puis 5 nouveaux paquets sur Kaji, XWayland déjà présent).

- kwin-wayland xwayland
- kwin-common kwin-data qt6-wayland
- milou qml6-module-org-kde-kcmutils

Les deux derniers modules QML ont débloqué l'ouverture d'Overview. Le statut chargé seul donnait un faux positif. Cette liste décrit le test, le minimum distribuable reste à établir.

Depuis Sora, exécuter `bash scripts/check-kwin.sh` avec accès au GPU et aux sockets X11. Outils déjà présents utilisés pour le test, notamment dbus-run-session, qdbus6, wayland-info, weston-simple-shm, xdpyinfo et xmessage. Le script crée un HOME temporaire, un bus privé et une sortie virtuelle. Il conserve les diagnostics dans le répertoire affiché. Les temporisations fixes peuvent nécessiter un ajustement sur un hôte plus lent.

## Observations

Deux passages successifs du test final. OpenGL sur Radeon vérifié dans supportInformation. XWayland répond à xdpyinfo. Un script chargé dans KWin via D-Bus énumère deux fenêtres normales avec leurs dimensions. Le signal windowActivated confirme le transfert de Xmessage vers weston-simple-shm. Le retour immédiat vers Xmessage tenté séparément reste non confirmé.

KGlobalAccel déclenche Overview. La liste activeEffects passe de l'absence de l'effet à sa présence puis à son absence avec les deux clients ouverts. Aucune validation visuelle des miniatures ni de la touche Super physique.

wayland-info annonce Layer Shell v5, bureaux virtuels KDE v2 et xdg_activation_v1. Le client ordinaire ne voit pas org_kde_plasma_window_management. Le script interne ne démontre donc pas un accès direct depuis un dock QML externe.

## Limites

Le bac à sable masquait le GPU et empêchait XWayland de créer son socket. Le test final utilise les accès normaux du compte. Un essai distinct imbriqué sous Weston headless GL avec llvmpipe a provoqué un SIGSEGV de KWin, cause inconnue. La sortie virtuelle native fonctionne.

Décoration Breeze introuvable, connexion PipeWire de capture en échec dans le bus isolé, avertissements RealtimeKit et libération de requête OpenGL à la fermeture. Vérifier en session logind réelle, avec verrouillage, Polkit, portails, déconnexion et affichage physique. Aucune mesure de fluidité.

## Panneau Qt Quick externe — 14 décembre 2026

Le prototype experiments/panel utilise LayerShellQt pour la surface et un script interne à KWin pour les fenêtres. Le script publie les identifiants internes, classes et états actifs sur le bus de session privé. Pour recevoir une demande du panneau, il attend une réponse D-Bus différée, renouvelée après 15 secondes sans demande. Il retrouve la fenêtre par identifiant avant de l'activer. Le panneau attend le changement d'état remonté par KWin avant de demander le retour vers X11.

Paquets ajoutés sur Kaji avec --no-install-recommends : layer-shell-qt, liblayershellqtinterface-dev et qml6-module-org-kde-layershell. CMake, Ninja, Qt6 Quick et DBus de développement déjà présents. Depuis la racine de Sora, avec les prérequis du premier test :

```bash
build=$(mktemp -d)
cmake -S experiments/panel -B "$build" -G Ninja
cmake --build "$build" -j2
bash -n experiments/panel/check.sh
bash experiments/panel/check.sh "$build"
```

Trois essais successifs réussis. La trace Wayland confirme la surface Layer Shell configurée, ancrée en bas, sans focus clavier et avec demande de réservation de 64 pixels logiques. Qt Quick RHI utilise OpenGL sur RX 6700 XT. Le modèle QML suit l'arrivée de weston-simple-shm puis de Xmessage. Le panneau demande le focus Wayland puis X11 et reçoit les deux confirmations. Après arrêt du client Wayland, seul Xmessage reste dans le modèle. Le script KWin est déchargé avant fermeture.

Limites : deux clients de test, sortie virtuelle, aucune vérification visuelle ou au pointeur. Le test appelle la même méthode QML que les boutons sans simuler de clic. La mesure de réservation est détaillée ci-dessous. Garder le prototype sur bus privé. Il ne valide pas les appelants, ne gère qu'une demande en attente et ne prévoit pas encore la reconnexion après panne.

## Géométrie et reprise du panneau — 14 décembre 2026

Même procédure de compilation et de test que ci-dessus. Trois passages réussis dont deux après compilation dans un répertoire neuf. Sortie virtuelle unique 1280 × 720. Le script geometry.js mesure le cadre de Xmessage et l'ordre des surfaces dans KWin. Chaque sonde est déchargée après usage. Lors du premier essai, conserver les sondes lors du déchargement du pont empêchait de recueillir la mesure suivante.

| État de Xmessage | Cadre en pixels logiques | Panneau |
|---|---|---|
| Maximisée | 1280 × 656 | Au-dessus |
| Plein écran | 1280 × 720 | Derrière |
| Retour maximisé | 1280 × 656 | Au-dessus |
| Panneau arrêté normalement ou par SIGKILL | 1280 × 720 | Absent |
| Après chaque relance | 1280 × 656 | Au-dessus |

Origine (0, 0) dans chaque état. Le panneau de 56 pixels demande 64 pixels de réservation. La mesure porte sur XWayland. Le client Wayland reste ouvert pour vérifier la continuité et le focus. Aucun jeu, écran physique ou contrôle visuel.

Le scénario normal demande une sortie Qt propre. Le scénario brutal envoie SIGKILL au seul processus du panneau de test et vérifie le statut 137. Une erreur D-Bus de destinataire déconnecté est attendue à cet instant. Le banc décharge le script de liaison et le recharge avec le nouveau panneau. Les PID des clients restent vivants, leurs deux identifiants KWin sont conservés et le cycle de focus fonctionne à nouveau. Ce test ne fournit pas de supervision autonome de session.

## Wayland natif, supervision et bureaux — 14 décembre 2026

Deux passages du scénario étendu avec la procédure CMake et check.sh ci-dessus. Les étapes précédentes restent exécutées. Le nouveau client Qt utilise le backend Wayland et dessine sans décoration. Les tailles de tampon consignées par le client et les cadres mesurés par KWin suivent le même cycle de 1280 × 656 à 1280 × 720 puis 1280 × 656. En plein écran la fenêtre est au-dessus de la surface Layer Shell.

Le test crée un deuxième bureau, y déplace uniquement le client Wayland, bascule vers ce bureau, puis rapatrie la fenêtre et supprime le bureau temporaire. Les contrôles portent sur les affectations et le bureau actif dans KWin. Xmessage reste sur le premier bureau. Aucune commande de déplacement depuis QML à ce stade.

Le superviseur expérimental supervise.sh fonctionne sur le bus privé. Après SIGKILL du panneau, il décharge le pont, attend une seconde, relance le panneau puis recharge le pont. Le test vérifie le changement de PID du panneau, les deux PID clients vivants, les identifiants KWin récupérés via la propriété snapshot et le retour de la réservation. Une sortie propre arrête la boucle. Limite de trois lancements. Le prototype ne traite pas toutes les erreurs de démarrage. Aucun service systemd installé. La déconnexion d'un appel D-Bus en attente peut produire un avertissement.

### Overview

Le test écrit uniquement dans le kwinrc temporaire, groupe Effect-overview. Après reconfigure puis reconfigureEffect overview, supportInformation confirme les changements en cours de session.

| Clé | Initiale | Testée |
|---|---|---|
| IgnoreMinimized | false | true |
| FilterWindows | true | false |
| OrganizedGrid | true | false |

L'effet s'ouvre et se ferme après modification. La durée signalée initialement vaut 300 ms. Les réglages vérifiés ne démontrent ni la possibilité d'insérer le sélecteur de mosaïque de Sora ni celle de conserver le dock dans Overview. Le rendu et les gestes restent à examiner.

## Prototype Overview Sora — 14 décembre 2026

Deux essais réussis sur KWin 6.3.6. Aucun point d'insertion du sélecteur n'a été validé dans Overview intégré. La voie expérimentée est un effet QML distinct, KWin.SceneEffect, chargé depuis un paquet déclaratif temporaire. Overview intégré reste disponible avant et après le test. Aucune modification de KWin ou des raccourcis du compte.

Depuis Sora, réutiliser le répertoire de compilation du panneau contenant sora-client et sora-probe.

```bash
bash -n experiments/overview/check.sh
bash experiments/overview/check.sh "$build"
```

Le script injecte driver.qml.in uniquement dans la copie temporaire. Il appelle la fonction de disposition depuis QML sans simuler d'entrée. Deux clients Wayland dédiés, une sortie 1280 × 720, réservation inférieure de 64 pixels fixée pour ce test. Les deux cadres 640 × 656 puis les cadres 853 × 656 et 427 × 656 occupent la zone prévue. Les clients confirment les tailles. Pour revenir au flottant, il faut copier les coordonnées initiales dans des Qt.rect indépendants. Conserver directement frameGeometry avait produit une restauration incorrecte. Les deux positions et dimensions sont maintenant vérifiées.

Le sélecteur modifie immédiatement les cadres. Entrée conserve le choix et Échap demande la restauration. Les entrées physiques restent à tester. Les transitions QML de 200 ms ont produit des largeurs intermédiaires, sans mesure de fluidité.

Deux objets WindowThumbnail et une représentation de la surface du panneau sont prévus dans la scène. La représentation ne relaie pas les clics au dock. La capture par grabToImage échoue sur cette scène hors écran. Spectacle installé avec ses dépendances Debian a reçu un refus d'autorisation de KWin dans la session isolée. Aucun contrôle désactivé. Spectacle n'est pas requis pour rejouer le test. Rendu réel, actualisation des miniatures et visibilité du dock à vérifier en session graphique. La liste des clients est figée à l'ouverture, limitée aux deux clients de test. Aucune validation multi-écrans, des tailles minimales ou des fenêtres modales.

## Contrôle visuel du 14 décembre 2026

Après compilation du panneau et du client, lancer `bash experiments/overview/check.sh "$build" --visual`. Le mode standard conserve la sortie virtuelle directe. La variante visuelle utilise Cage en mode headless, GLES2 via /dev/dri/renderD128 et grim sur la sortie dédiée à la fenêtre KWin imbriquée. Aucun accès à la session graphique personnelle. Le scénario espace les changements de disposition de 1200 ms et garde les transitions de 200 ms. Les PNG restent dans le répertoire temporaire annoncé.

Six captures brutes de 1280 × 720 sont conservées dans [captures/overview](captures/overview/). Sur [floating](captures/overview/floating.png) puis [live](captures/overview/live.png), le compteur A passe de 33 à 39 et B de 21 à 25. Les anneaux progressent indépendamment. La représentation du dock et le sélecteur restent visibles. Les deux boutons du dock portent le même nom de classe sora-client.

- [Deux colonnes](captures/overview/layout-0.png) avec deux surfaces de 640 × 656.
- [Transition](captures/overview/transition.png) avec B encore à 640 × 656 et A déjà à 427 × 656. Les deux mises à jour ne sont pas simultanées.
- [Principale à gauche](captures/overview/layout-1.png) avec 853 × 656 et 427 × 656.
- [Retour flottant](captures/overview/layout-2.png) avec deux surfaces de 400 × 300.

L'essai Xvfb initial ne permettait pas d'activer Overview. Le journal de la variante Cage contient un avertissement amdgpu à l'initialisation et des messages QSGTexture autour des passages dans Overview natif. Aucun constat de fluidité à 120 Hz. Le dock affiché est une miniature. Les entrées physiques et le relais de clic restent à vérifier.

## Aperçu différé et commandes du 14 décembre 2026

Depuis la racine du projet après compilation du panneau, lancer `bash experiments/overview/check.sh "$build" --interactive` depuis une session Wayland. Cette variante utilise un KWin imbriqué, son propre bus et deux clients de test. L'effet s'ouvre automatiquement et la session se ferme deux secondes après la sortie de l'effet. Aucun raccourci global installé.

Les flèches gauche et droite ou les touches 1 à 3 choisissent une disposition. Tab change la fenêtre sélectionnée. Entrée applique et active la sélection. Échap ferme sans modifier les cadres. Un clic sur une disposition prépare l'aperçu. Une miniature ou une zone du dock valide et active la fenêtre correspondante. Ces commandes restent à essayer physiquement. Le prototype suppose deux clients stables et un panneau de 440 × 56.

Les deux zones partagent une frontière animée pendant 200 ms. Les contenus conservent leurs proportions. Le pilote automatique vérifie après chaque prévisualisation que les cadres des clients sont inchangés et que la séparation vaut 24 pixels. Il applique ensuite les dispositions pour vérifier les dimensions et la restauration. Le mode interactif applique uniquement à la validation. Le moment auquel chaque application redessine son contenu après validation reste indépendant.

[Captures du prototype actualisé](captures/preview/) avec les titres Sora A et Sora B. Les mesures de la capture layout-1 indiquent la taille avant validation, tandis que les contours indiquent la disposition proposée.

## Overview dynamique — 14 décembre 2026

Le prototype accepte les fenêtres normales présentes dans la barre des tâches du bureau courant, y compris les fenêtres partagées entre bureaux. Le dock suit les changements de titre et de bureau. Un changement de la liste annule la disposition en attente. Les miniatures et les boutons sont ordonnés par identifiant de fenêtre. La sélection clavier reste indépendante du focus du bureau jusqu'à validation.

Depuis Sora, après compilation du panneau selon la procédure précédente :

```bash
node experiments/overview/check-layout.mjs
bash experiments/overview/check.sh "$build" --dynamic
bash experiments/overview/check.sh "$build" --dynamic-visual
bash experiments/overview/check.sh "$build" --interactive 4
```

Le dernier mode demande un hôte Wayland. Il accepte 2, 3 ou 4 clients et débute en mode flottant. Les flèches changent la disposition, Tab et Maj+Tab changent la sélection, Entrée valide et Échap ferme sans application. Les deux modes dynamiques utilisent une session jetable. Le mode visuel nécessite Cage et grim.

Résultats sur 1280 × 720 avec 64 pixels réservés. La liste passe de zéro à cinq puis revient à zéro avec quatre clients Qt Wayland et Xmessage. Le test vérifie les effectifs du dock par D-Bus et les cartes de l'effet. Une fenêtre déplacée sur le deuxième bureau garde son cadre (90, 80, 400, 300) et réapparaît à son retour.

- [Trois fenêtres](captures/dynamic/grid-3.png) avec une principale de 640 × 656 et deux secondaires de 640 × 328.
- [Quatre fenêtres](captures/dynamic/grid-4.png) de 640 × 328.
- [Cinq fenêtres](captures/dynamic/grid-5.png) en sélection flottante. Pas de mosaïque au-delà de quatre.

Les contrôles de calcul couvrent de 1 à 12 cartes sur trois tailles dont une impaire. La géométrie native est vérifiée sur une seule sortie. Réservation du dock encore fixée à 64 pixels. Le choix de la principale est déterminé par l'ordre des identifiants. Le glisser-déposer, les entrées physiques et les cas multi-écrans restent à tester.

## Réorganisation des miniatures — 14 décembre 2026

Dans le prototype, les zones et la liste du dock ont désormais des ordres indépendants. La première attribution suit les identifiants KWin. Une permutation change uniquement l'aperçu. La confirmation applique les cadres aux fenêtres correspondantes. Un changement de la liste des fenêtres réinitialise la sélection de disposition.

Pour un essai manuel, reprendre la compilation du panneau, puis lancer `bash experiments/overview/check.sh "$build" --interactive 3` depuis une session Wayland. Les nombres 2 et 4 sont aussi acceptés. Chaque essai se termine après la sortie de l'effet.

- Glisser une carte sur une autre propose un échange. Le survol de la cible colore sa bordure. Un dépôt dans un espace vide annule le geste. En mode flottant, un échange valide prépare la première mosaïque disponible.
- Tab et Maj+Tab parcourent les zones. Maj et les flèches horizontales échangent la sélection avec la zone précédente ou suivante.
- P ou « Mettre à gauche » attribue les deux tiers de gauche à la fenêtre choisie avec deux ou trois fenêtres. Quatre fenêtres conservent quatre zones de taille égale.
- Entrée ou un clic sur une miniature confirme. Échap abandonne l'aperçu. Si une fenêtre refuse la taille demandée, l'aperçu reste ouvert.

Les commandes de test précédentes restent valides. check-layout.mjs contrôle aussi les permutations et les limites des zones. Les scénarios --dynamic et --dynamic-visual appellent directement les fonctions QML. Ils vérifient les cadres avant et après annulation, puis la géométrie de chaque client après application avec deux, trois et quatre fenêtres. Aucun événement de souris ou clavier injecté. Le suivi du pointeur, les clics et les touches sont à confirmer physiquement.

Captures du rendu KWin sur écran virtuel avec [deux](captures/reorder/swap-2.png), [trois](captures/reorder/swap-3.png) et [quatre fenêtres](captures/reorder/swap-4.png).

## Bureau V2 — 14 décembre 2026

[Galerie des sept captures](captures/desktop-v2/Sora-V2.html) et [lancement du prototype](../experiments/desktop/README.md). Trois vues Qt Quick du processus sora-probe dessinent le paysage, les groupes supérieurs et Minato. Sur cette version de KWin, elles partagent la même classe de ressource. L'effet les distingue par leur position et leurs dimensions sur une seule sortie. La réservation supérieure mesure 56 pixels et celle du dock 84. Les clients de démonstration sont lancés sans hériter de QT_WAYLAND_SHELL_INTEGRATION pour obtenir des surfaces xdg-shell classiques.

Essai KWin imbriqué réussi à 1280 × 720. Deux fenêtres appliquées aux cadres (0, 56, 853, 580) et (853, 56, 427, 580), puis trois miniatures à la réouverture. Le mode de capture affiche encore des avertissements amdgpu, PipeWire et Breeze dans les diagnostics. Pas de validation multi-écrans ou de session logind physique.

## Accès direct à la gestion des fenêtres — 15 décembre 2026

Question : le dock Minato peut-il gérer les fenêtres sans script injecté dans KWin ? Réponse : oui. KWin 6.3.6 réserve `org_kde_plasma_window_management` (et d'autres protocoles privilégiés) aux clients dont le fichier `.desktop` déclare `X-KDE-Wayland-Interfaces`. KWin retrouve ce fichier en comparant le chemin réel de l'exécutable à la ligne `Exec` des applications indexées par KService.

Piège découvert : sans menu XDG `applications.menu`, KService n'indexe aucune application, et KWin ne trouve donc aucune déclaration. Plasma fournit ce menu ; Kaji n'en a aucun (`/etc/xdg/menus` absent). Sora devra installer `/etc/xdg/menus/sora-applications.menu` et définir `XDG_MENU_PREFIX=sora-` dans sa session. Modèle minimal : experiments/wm-probe/sora-applications.menu.

Reproduction depuis la racine, avec `plasma-wayland-protocols` installé (ajouté sur Kaji pour ce test) :

```bash
bash experiments/wm-probe/check.sh
```

Le script compile une sonde C (experiments/wm-probe/probe.c), ouvre un KWin virtuel isolé avec un client Wayland et un client X11, puis lance deux copies de la sonde. La copie non déclarée ne voit pas le protocole. La copie déclarée le reçoit en version 18, liste les deux fenêtres avec app_id, titre et état, puis active la fenêtre inactive et reçoit la confirmation. Deux passages réussis. Pour Qt, la bibliothèque KWayland déjà installée (libkwaylandclient6) fournit la même chose via la classe PlasmaWindowManagement.

Conséquence : le pont actuel (script KWin et D-Bus privé) peut être remplacé par ce protocole pour le dock, la liste des fenêtres, l'activation, la réduction et les bureaux. L'Overview reste un effet QML dans KWin. Non vérifié : comportement dans une vraie session logind et en multi-écran.

### Dock branché sur le protocole — 15 décembre 2026

experiments/panel/windowtracker.h suit les fenêtres avec KWayland (`PlasmaWindowManagement`, paquet Debian kwayland-dev installé sur Kaji). Il publie le même JSON que l'ancien pont (id, name = identifiant d'application, title, active), filtre les fenêtres hors barre des tâches et hors bureau courant (bureau lu sur org.kde.KWin /VirtualDesktopManager), et active une fenêtre en la sortant au besoin de la réduction. `Bridge` l'utilise en priorité et expose la propriété D-Bus `native`. Sans accès, le script windows.js reste le secours.

experiments/desktop/check.sh déclare `org.sora.Shell.desktop` avec X-KDE-Wayland-Interfaces, installe le menu XDG minimal et reconstruit KSycoca avant KWin. Il ne charge plus windows.js quand `native` vaut true. Il vérifie le suivi de Hako, Kagami et Fude, puis l'activation native de Hako (`SORA_NATIVE_WINDOWS true`, `SORA_NATIVE_ACTIVATE_OK`). experiments/panel/check.sh, sans déclaration, confirme que le secours par script fonctionne encore.

Pour l'image installable (non faite) : déclarer /usr/lib/sora/sora-probe dans un fichier .desktop avec X-KDE-Wayland-Interfaces, installer /etc/xdg/menus/sora-applications.menu, exporter XDG_MENU_PREFIX=sora- dans sora-session et ajouter libkwaylandclient6 aux dépendances.
