# État du projet

## Résumé (au 19 décembre 2026, preview78)

**26 décembre 2026 — preview108** : fiche de Takumi mise à jour (préparation des impressions, nouvelle capture), `takumi-orca` autorisé par publier.sh (9088f71) ; ctest 64/64, check.sh success ×2 ; publié et relu avec takumi-orca 2.5.4-1 et takumi alpha6.

**26 décembre 2026 — preview107** : fiche de Takumi dans Tana (a8884d8, 289a5f4), `takumi` autorisé par publier.sh ; ctest 64/64, check.sh success ×2 ; publié et relu. Fiche non vérifiée dans Tana.

**Version installée sur le PC de Getsugah** — `sora-session 0.1~preview78`. Les previews 56 à 76 (Codex) sont dans le commit `de432f8`, les suivantes ont chacune leur commit. Rien n’est poussé.

**Musubi Qt en cours de portage.** La maquette V2 de `design/maquettes/musubi/v2/` guide l’interface. L’accueil résume la machine et donne accès aux actions courantes. Les six rubriques regroupent les réglages par usage. Le principe reste la détection automatique avec une action directe quand elle est possible.

- **Preview57** — Accueil, recherche, bureau, dock, notifications, énergie et réglage du clic dans Hako avec Qt Quick, Sora.UI et Sora.Controls.
- **Previews 58 à 60** — Wi-Fi et Bluetooth, son avec noms personnalisés et test par sortie, écrans avec schéma et retour automatique après 15 secondes sans confirmation.
- **Previews 61 à 63** — Clavier et souris, date et heure, applications par défaut et démarrage automatique XDG.
- **Preview65** — Système → Disques en Qt avec Kura, état SMART, montage au démarrage et entretien.
- **Preview66** — Appareils → Imprimantes et scanners en Qt avec Inku, pilotes et partage.
- **Preview67** — Système → Services en Qt, vues Simple et Avancé pour le système et la session utilisateur.
- **Preview68** — Système → Démarrage du système en Qt avec Hajime, durée, noyaux, menu et journal.
- **Preview69** — Appareils → Manettes et périphériques en Qt avec Sobi, pilotes et écrans DDC/CI.
- **Preview70** — Réseau et partage → Partage et accès à distance en Qt avec Tsunagu, dossiers réseau, Samba, NFS et SSH.
- **Preview71** — Réseau et partage → Transfert entre ordinateurs en Qt avec Hashi, association, réception et transferts.
- **Preview72** — Entretien → Pilotes et micrologiciels en Qt avec Kudo, matériel, calcul GPU et sources.
- **Preview73** — Entretien → Santé et mises à jour en Qt avec Mamori, diagnostic, mises à jour, nettoyage et mémoire.
- **Preview74** — Entretien → Sauvegarde en Qt avec Kaeru, destination, restauration et conservation.
- **Preview75** — Applications → Jeux en Qt avec Gaming, Steam et Proton, Vulkan et performances.
- **Preview76** — Système → Matériel et performances en Qt, détection et lancement de GameShift.
- **Preview77** — Outils en Qt (profils, historique avec annulation, modules, À propos), fonds d’écran personnels, son avancé, recherche par mots-clés et bouton Retour. Les modules masqués quittent le menu et la recherche.

Les 29 entrées ont une page Qt. Le mot de passe Samba, certaines options de démarrage et les accès de secours ouvrent encore Musubi GTK. La version GTK est conservée pour les essais ultérieurs sur Fedora. Le journal détaillé des déploiements figure en fin de fichier.

**À reprendre** — Finir l’audit de parité GTK et Qt : mot de passe Samba et options de démarrage encore dans Musubi GTK, puis décider du sort de l’entrée « Musubi GTK » du menu.

**Fondations (14–15 décembre, surtout Codex).** KWin Wayland validé seul, sans Plasma (fenêtres, focus, XWayland, vue d'ensemble). Prototypes du panneau, du dock (Minato) et de la vue des fenêtres (mosaïque, réorganisation). Maquettes V1, V2, puis V3 « Intention » retenue. Dépôt Git et documents de référence (décisions, design, interactions).

**Shell.**
- Dock : applications ouvertes, menu du clic droit, masquage intelligent, réduction ; cliquable dans la vue des fenêtres.
- Îlots du haut : nom de l'application active ; horloge, calendrier (jours fériés français), son, réseau (route réellement utilisée), zone de notification, centre de contrôle.
- Super seul : vue des fenêtres, jamais la grille des applications.
- Grille et recherche d'applications, Hoshi (recherche universelle), historique du presse-papiers (Super+V), mode Zen.
- Multi-écran. Agent polkit Sora en français, à la place de LXQt.

**Démarrage et session.** Écran de connexion graphique (sora-greeter) et transition vers le bureau. Thèmes GRUB et Plymouth. Installateur pour Debian 13 minimal (KDE au strict minimum). Instantanés Btrfs. Image ISO habillée, sous-volumes Btrfs créés au formatage (preview80), essais en VM.

**Applications.**
- Hako (fichiers) : onglets, double panneau, vignettes, glisser-déposer, corbeille, disques et clés USB, transferts avec progression, AppImage, envoi avec Hashi.
- Kotoba (terminal), Fude (texte), Kagami (photos), Tsutsumi (archives), Tana (logithèque), Myaku (moniteur système), sora-capture (captures d'écran et vidéo).
- Kotoba affiche le bouton « + » sous le titre dès le premier onglet. Le nouvel onglet reprend le dossier actif (preview56).
- Hako ouvre les fichiers et dossiers au simple clic par défaut. Le réglage est partagé entre « Bureau → Hako · Fichiers » et « Appareils → Clavier et souris ». Ctrl et Maj permettent la sélection multiple.

**Sora UI, fondation graphique (18–19 décembre).**
- Audit (docs/AUDIT-UI.md).
- Source unique des couleurs (ui/tokens/sora.json) ; fichiers générés et vérifiés par test.
- Module QML compilé et Gallery. Style Sora.Controls, utilisé par le shell et Tana.
- Texte bleu nuit sur l'accent (contraste 5,5:1). Plus de couleurs en dur sans justification (test « couleurs »).
- Composants partagés : Caption, Title, PageTitle, AppIcon.
- Style Qt Widgets « Sora » : Fude, Kotoba et les applications Qt tierces.
- Couleurs Sora dans GTK3 et GTK4/libadwaita, clair et sombre (preview55).

**Incidents notables corrigés.** Écrans superposés au premier essai sur le PC ; saisie bloquée à l'écran de connexion après déconnexion ; décoration absente du paquet ; mako lancé en double ; droits des dossiers du paquet. Saccade au déplacement de fenêtre sur le grand écran : mesurée, **non résolue**.

**Validation de la preview63.** Les 19 tests ciblés de Musubi passent. Les associations et le démarrage automatique ont été testés dans un profil XDG isolé. Sur le PC, les deux nouvelles pages ont été lancées hors écran et les empreintes des fichiers installés vérifiées. La configuration personnelle est restée inchangée. Le lancement automatique à la reconnexion reste à vérifier, ainsi que les interactions matérielles réelles, notamment l’association Bluetooth et le test sonore.

**Prochaine étape proposée** — Porter les imprimantes et scanners en Qt avec détection et ajout direct. Le menu Options de Hako est prévu plus tard.

**Autres travaux en attente**
- greeter et vue d'ensemble KWin sur les jetons ;
- Alt+Tab et menu de fenêtre ;
- portails Sora (sélecteur de fichiers) et notifications dans le shell ;
- Kazu (calculatrice) ;
- la saccade.

Phase 0 en cours — Codex, 14 décembre 2026. Dépôt Git créé le 15 décembre 2026 (voir fin du fichier) ; les mentions « Git non initialisé » ci-dessous sont historiques.

- Ajout de docs/KWIN.md et scripts/check-kwin.sh avec scripts/check-windows.js. Installation Debian détaillée dans le bilan. Aucune compilation.
- bash -n scripts/check-kwin.sh puis bash scripts/check-kwin.sh. Deux passages réussis sur sortie virtuelle avec OpenGL Radeon, XWayland, énumération, focus vers Wayland et cycle Overview sans plasmashell.
- Limites et incidents dans docs/KWIN.md. Pas encore de session physique ni de validation du verrouillage.
- Prototype experiments/panel ajouté, compilation CMake/Ninja ciblée et installation de trois paquets Layer Shell. Commandes et résultats dans docs/KWIN.md.
- Trois essais du panneau réussis, suivi des deux clients, activation X11 → Wayland → X11 confirmée, fermeture détectée. Test Overview rejoué avec succès.
- Géométrie et reprise — experiments/panel/check.sh, geometry.js et main.cpp. Compilation CMake/Ninja et bash -n, trois passages réussis de check.sh dont deux sur compilation neuve. Maximisation X11 à 1280 × 656, plein écran à 1280 × 720 devant le panneau, retour correct. Relances pilotées après sortie Qt et SIGKILL avec mêmes clients et focus bidirectionnel. Overview rejoué avec succès. Détails et commandes dans docs/KWIN.md.
- Extension experiments/panel — client.cpp, supervise.sh, CMakeLists.txt, main.cpp, geometry.js et check.sh. Compilation CMake/Ninja neuve, bash -n sur les deux scripts, deux passages réussis du scénario étendu et nouveau passage de scripts/check-kwin.sh. Aucun processus de test restant. Résultats et limites dans docs/KWIN.md.
- Phase 0 — géométrie Wayland native, relance supervisée sur bus privé, déplacement interbureaux via KWin et trois réglages Overview validés. Suite proposée — vérifier la faisabilité du sélecteur de mosaïque dans Overview et le maintien du dock. Aucune intégration systemd ou session physique à ce stade.
- Overview Sora — ajout de experiments/overview/ (paquet QML, pilote et test). bash -n puis deux passages de bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Effet distinct, deux dispositions, restauration et interpolation vérifiées. Overview intégré toujours utilisable. Installation de kde-spectacle et 26 dépendances Debian pour la capture, refusée dans le bus isolé. Détails et reproduction dans docs/KWIN.md.
- Suite proposée — contrôle visuel sur affichage de test, actualisation des miniatures, dock et commandes physiques. L'effet reste expérimental et temporaire. Aucun commit.
- Contrôle visuel — experiments/overview/check.sh et nest.sh, experiments/panel/client.cpp, docs/KWIN.md et six PNG dans docs/captures/overview/. Compilation incrémentale, bash -n, scénarios Overview --visual et standard puis test panneau réussis. Dock visible, deux miniatures actualisées, décalage ponctuel au redimensionnement. Aucun paquet ajouté. Suite proposée — synchroniser les aperçus et vérifier les commandes physiques. Aucun commit.
- Aperçu différé et interactions ajoutés dans experiments/overview et experiments/panel. Tests standard, --visual et panneau réussis. Six captures dans docs/captures/preview. Aucune entrée physique vérifiée, absence de session graphique hôte. Mode --interactive documenté dans docs/KWIN.md.
- Trois propositions QML dans design/maquettes, rendues par bash design/maquettes/render.sh et vérifiées en 2560 × 1440. Détails dans design/MAQUETTES.md. Aucune installation ni dépôt Git. Suite proposée — essai physique des commandes et avis de Getsugah sur les maquettes avant de retenir la direction visuelle.
- Maquettes V2 dans design/maquettes, documentation design/MAQUETTES.md. Titres affinés, groupes supérieurs détachés, aperçu comparatif et réglages du dock. bash render.sh et node preview.mjs réussis. Vérification du PNG Fenêtres et de 18 combinaisons par test de logique Node, sans test de pointeur. V1 conservée. Aucun changement de session ou de shell natif. Avis sur la V2 attendu.

- V2 — numéros optionnels dans design/maquettes, masqués par défaut. Rendu QML et génération HTML réussis, six états vérifiés par Node. Préférence consignée dans design/INTERACTIONS.md.
- 14 décembre 2026 — Codex. Options consignées dans docs/DECISIONS.md et design/OPTIONS.md. Démo design/maquettes/Atelier.html, sources experiments/atelier, captures docs/captures/atelier. node build.mjs et node check.mjs réussis depuis experiments/atelier. Rendus Chromium hors écran. Deux passages de bash experiments/kioku/check.sh /tmp/tmp.gEWF9DZ2oA réussis avec vérifications Kioku et Shoji. Aucun paquet ajouté ou service persistant. Aucune localisation envoyée. Essai manuel de Kioku à venir, météo réelle et interactions physiques non testées. Aucune intégration permanente dans le shell.
- 14 décembre 2026 — Overview et dock dynamiques dans experiments/overview et experiments/panel. Recompilation ciblée de sora-client. node experiments/overview/check-layout.mjs, scénarios standard, --dynamic, --dynamic-visual et tests du panneau réussis. Six captures dans docs/captures/dynamic. Effectifs 0 à 5, mosaïque à 3 et 4, fenêtre isolée sur un deuxième bureau, reprise du panneau. Lancement --interactive 4 observé sous Cage, attente manuelle interrompue au délai du banc. Sortie vérifiée séparément via déchargement D-Bus dans une copie temporaire. Pas d'essai physique. Aucun paquet installé, aucun commit. Suite proposée — permettre de choisir la fenêtre principale et réordonner les zones.
- 14 décembre 2026 — Réorganisation interactive ajoutée au prototype experiments/overview. Sources main.qml, Layout.js, check-layout.mjs, dynamic.qml.in, dynamic.sh et check.sh. Captures dans docs/captures/reorder et commandes dans docs/KWIN.md. bash -n, node experiments/overview/check-layout.mjs et bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA en modes standard, --dynamic et --dynamic-visual réussis. Échange et annulation de l'aperçu, choix de la principale et géométries natives vérifiés via les fonctions QML. Pas de test physique du glisser-déposer ou du clavier. Aucun paquet installé ni commit. Suite proposée — vérifier les commandes en session graphique et rapprocher l'habillage de la V2.
- 14 décembre 2026 — Codex. Intégration native V2 dans experiments/desktop, experiments/panel, experiments/overview et design/maquettes/Landscape.qml. Compilation CMake/Ninja neuve, bash experiments/desktop/check.sh, node experiments/overview/check-layout.mjs, scénarios Overview standard et --dynamic, panneau et Kioku réussis. Sept captures et galerie dans docs/captures/desktop-v2. Commandes dans experiments/desktop/README.md. Pas de paquet ajouté, de session permanente ni de commit. Suite proposée — essai physique de Minato et du déplacement des fenêtres, puis intégration des lanceurs XDG.
- 14 décembre 2026 — Codex. Hako navigable en lecture seule dans experiments/desktop, historique, adresse, zoom, volumes et partages montés, compteur et espace libre. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA --output-on-failure (1/1), bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Captures KWin dans docs/captures/hako. Aucun commit, Git non initialisé. Suite — essais physiques Ctrl+molette et clavier, validation avec disque amovible et partage réseau monté.
- 15 décembre 2026 — Codex. Hako distingue les téléphones MTP des partages GVfs. Tests hors écran sur les fonctions QML de zoom et de navigation, dossiers GVfs temporaires SMB et MTP. Cache QML du test isolé après un rafraîchissement parasite. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 et bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Git non initialisé. Suite — essais physiques dès qu’une session Wayland, un périphérique et un partage sont disponibles.
- 15 décembre 2026 — Codex. Opérations de fichiers dans experiments/desktop/Hako.qml et hako.cpp, sélection, menu, vue liste, ouverture par Qt, copie, déplacement sur un même volume, renommage, création et corbeille. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 réussis après création du dossier de données manquant pour la corbeille. Tests sur dossiers temporaires, interception de l’URL sans lancement externe. bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi en grille et sur copie temporaire initialisée en liste. Captures docs/captures/hako/{grille,liste}.png. Git non initialisé. Suite — validation physique des raccourcis, menus, presse-papiers Wayland et associations de fichiers dans un profil de test. Opérations réelles, conserver les essais dans l’accueil temporaire.
- 15 décembre 2026 — Codex. HakoWorkspace.qml, onglets par panneau, F3, vignettes asynchrones, Ctrl+F dans le dossier courant et presse-papiers commun. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 réussis, dont historiques séparés et déplacement entre modèles. bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi en mode normal et avec une copie temporaire initialisée en double panneau avec trois PNG locaux. Captures docs/captures/hako/onglets.png et panneaux.png. Git non initialisé. Suite — essais physiques du focus clavier et des raccourcis Wayland. Recherche limitée au dossier actif.
- 15 décembre 2026 — Codex. Glisser-déposer interne avec choix copie ou déplacement, favoris Qt partagés, propriétés et aperçu dans experiments/desktop. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 réussis, avec transferts, conflits, favoris, propriétés et texte tronqué. bash check.sh /tmp/tmp.gEWF9DZ2oA sur copies temporaires initialisées en aperçu et propriétés sous KWin réussi. PNG dans docs/captures/hako. Git non initialisé. Suite — essais physiques du geste de dépôt, du menu de transfert et des raccourcis en session Wayland. Profil de test temporaire.
- 15 décembre 2026 — Codex. Prise en main par les débutants inscrite dans design/DESIGN_SYSTEM.md pour tout Sora. Reprise différée du volet Propriétés de Hako consignée dans docs/APPLICATIONS.md. Relecture documentaire uniquement, interface inchangée. Git non initialisé. Prochaine vérification lors de la reprise du volet — compréhension des droits sans connaître les codes Unix.
- 15 décembre 2026 — Codex. Personnalisation de Minato dans experiments/desktop et experiments/panel, distinction des surfaces dans Overview. Trois tailles, fond opaque, repères, réinitialisation, infobulles et QSettings par profil. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA, bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA, node experiments/overview/check-layout.mjs et bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Vérification du fichier de préférences temporaire et captures dans docs/captures/minato. Git non initialisé. Suite — essais physiques du survol et de la navigation clavier, puis lanceurs XDG.
- 15 décembre 2026 — Codex. Lanceur XDG via GIO dans experiments/panel, grille et recherche dans experiments/desktop, épinglage Minato et adaptation de la géométrie dans experiments/overview. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA, node experiments/overview/check-layout.mjs, bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA et bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Fiche témoin lancée dans le HOME temporaire, fiche NoDisplay exclue, recherche sans accents et épinglage vérifiés. Overview avec dock de 463 puis 400 px. node experiments/desktop/gallery.mjs /tmp/tmp.0SoA6ZS7HA, galerie et PNG dans docs/captures/applications. Git non initialisé. Aucun paquet ajouté. Suite — essais physiques de Super+A, ouverture et rappel d’applications graphiques réelles, notamment celles nécessitant un terminal. Limite de six épingles supplémentaires dans ce prototype.
- 15 décembre 2026 — Codex. Intégration de Musubi existant au panneau Réglages de Sora, six modules et accueil, numéro du bureau facultatif, retour GTK par D-Bus. Sora sans dépôt Git. Worktree Git indépendant ../musubi-sora sur sora-integration, base locale github/main ec6d773 (0.5.3), aucun commit ni push. Paquet Debian 0.5.2-1 inchangé. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et CTest réussis. cargo build/test --offline --locked -p musubi-gtk avec CARGO_PROFILE_DEV_DEBUG=0 réussis (7 tests et 1 test de session exécuté séparément). bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST réussi après correction du préfixe des modules Debian. Captures dans docs/captures/musubi. Aucun test de modification système ou de volume réel. Suite — essais physiques, Wi-Fi, Bluetooth, affichage et périphériques de saisie selon docs/INTEGRATION.md.
- 15 décembre 2026 — Codex. Style Sora pour Musubi dans ../musubi-sora, variantes claire et sombre, état Indisponible en l’absence de choix. Réglages Fond et horloge, trois fonds, photo depuis Hako, format 12/24 h et secondes. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et CTest réussis. cargo build/test --offline --locked -p musubi-gtk avec CARGO_PROFILE_DEV_DEBUG=0, 8 tests réussis et test D-Bus séparé réussi. bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST réussi, contrôle des valeurs et du refus d’un fichier non image. Captures GTK supplémentaires KWin virtuel pour palette claire et session hors Sora. PNG dans docs/captures/apparence. Paquet système inchangé. Aucun commit. Suite — essais physiques du menu de Hako et périphériques de saisie dans une vraie session.
- 15 décembre 2026 — Codex. Panneau Matériel et connexions, accès réseau depuis Tsunagu dans ../musubi-sora. Installation Debian libkscreen-bin et libkf6screen8. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et CTest réussis. bash experiments/panel/test-devices.sh /tmp/tmp.gEWF9DZ2oA réussi après correction de la relecture des états, écran virtuel 100 → 125 → 100 % en 15,08 s après démarrage du compte à rebours. Cargo build/test musubi-gtk --offline --locked réussis, 8 tests et test D-Bus intégré à bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST réussi. Captures docs/captures/materiel. Ethernet actif. Pas de matériel Wi-Fi, Bluetooth, pavé tactile ou souris configurable dans cette session. Un seul mode écran et une seule disposition clavier. Aucun commit ni publication. Suite — essais matériels, gestion des nouveaux réseaux et de l’association initiale, disposition multi-écrans.

- 18 décembre 2026 — Calendrier (preview36) : clic sur la date de l'îlot, mois, semaines ISO, jours fériés français ; vérifié en VM, installé sur le PC. Prochaine tâche : Fude (éditeur de texte), puis Kagami, Tsutsumi, Tana, Myaku, Kazu (docs/APPLICATIONS.md).
- 18 décembre 2026 — Zone de notification (preview33) : StatusNotifierWatcher/hôte dans le shell (tray.h), icônes dans l'îlot de droite, menus dbusmenu dans le menu du dock, nm-applet et blueman masqués. ctest 4/4, VM vérifiée avec fake-tray (clic, clic droit, menu, alerte, retrait). PC : installé, non vérifié (Kura devrait apparaître).
- 18 décembre 2026 — Dock (preview31) : icônes fixes redessinées dans le style du thème (experiments/desktop/dock, Glyph.qml). Vérifié en VM par capture, survol non vérifié. Kagami et Fude ouvrent encore des maquettes.
- 18 décembre 2026 — Îlot (preview30) : l'icône réseau suit la route par défaut (filaire ou Wi-Fi réellement utilisé), l'autre connexion est signalée « en secours ». Testé par tables simulées et sur le PC (filaire seul) ; deux connexions réelles non essayées.
- 18 décembre 2026 — Thème d'icônes Sora (preview29) : 7 icônes d'apps (Hako, Kotoba, Capture, Réseau filaire + Wi-Fi, Bluetooth, éditeur, qt6ct), thème /usr/share/icons/Sora héritant d'Adwaita, activé par sora-qt-theme. Vérifié en VM (grille), installé sur le PC (effet à la prochaine connexion, non vérifié). Reste : icônes fixes du dock (Glyph.qml) différentes de la grille pour Hako et Musubi ; zone de notification (StatusNotifierItem) dans l'îlot de droite.

## 15 décembre 2026 — Réglages intégrés dans Musubi

Le client GTK du worktree voisin musubi-sora porte les quatre pages de session, la navigation et la recherche. La barre ouvre Musubi et Minato ouvre Bureau et dock. Les anciennes vues sont conservées dans experiments/desktop/legacy-settings hors du lancement. Le prototype détecte le binaire de développement local. Aucun changement du paquet Debian.

Validations réussies sur Debian invité avec compilation ciblée du prototype, ctest (Hako), cargo build et cargo test --offline --locked -p musubi-gtk (8 tests, le neuvième exécuté sur le bus privé), git diff --check dans musubi-sora, bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST (voir README du prototype), bash experiments/panel/test-devices.sh (125 % puis 100 % après 15 s). Captures dans docs/captures/musubi-centre. Les ouvertures ont été vérifiées par les méthodes de session, sans simulation de clic. Restent à vérifier sur matériel réel le Wi-Fi, le Bluetooth, les périphériques de pointage et les écrans multiples. Les captures utilisent des instances GTK isolées.

## 15 décembre 2026 — Interface commune et multi-écran

Journal détaillé et commandes dans [REPRISE.md](REPRISE.md), à compléter à chaque étape selon AGENTS.md. Aucun commit. Interface GTK unifiée dans ../musubi-sora. Écrans actifs en ligne ou colonne, priorité et rotation, commandes VRR/HDR/gamme étendue selon les capacités détectées par KScreen. Tests réussis de compilation ciblée, Hako, Musubi (8 + 1 sur bus privé), bureau et --screens-test, test-devices.sh avec deux sorties et retour automatique après 15 s. Reste à valider sur dalle compatible. Avertissements de mesure GTK sur l’accueil. Aucun paquet système modifié.

## 15 décembre 2026 — Première image KVM Sora

Guide docs/KVM.md et scripts/kvm. Livraison locale dist/kvm/Sora-Debian13-amd64.qcow2 autonome 32 Gio, SHA256SUMS et lanceur de secours. Debian 13 amd64, Sora, Musubi 0.5.3, AT-SPI. Session KWin DRM avec écran de première connexion et menu de session. CMake incrémental, CTest, test d’intégration du bureau et contrôles qemu-img et SHA-256 réussis. Démarrage BIOS jusqu’au choix du mot de passe, UEFI jusqu’au bureau sur surcouche de test hors ligne. VirGL confirmé avec KWin et Radeon RX 6700 XT. Capture GTK sous Cairo. Voir REPRISE.md pour les commandes, les avertissements et les limites. Aucun commit ni publication. Prochaines vérifications sur Fedora, saisie du premier mot de passe, rendu GTK interactif, accès réseau, commandes de session. La suite fonctionnelle prévue pour les écrans, périphériques et effets reste ouverte.

## 15 décembre 2026 — Arrêt utilisateur à 4 % de quota

Développement suspendu. Résumé complet à la fin de REPRISE.md. Preview 2 dans dist/preview2/ avec paquet de mise à jour et image KVM séparée. Accueil Musubi allégé, menu Hako et accès rapides de session revus. Compilation, tests du bureau et intégrité du disque validés. Dernier essai KVM terminé, résultat à consulter dans /var/tmp/sora-p2.xVvK16lR à la reprise. Aucune installation sur la VM utilisateur, aucun commit ni push.

## 15 décembre 2026 — Claude Code, document d'évolutions

Document de Getsugah ajouté tel quel dans docs/EVOLUTIONS.md, référencé dans README.md et résumé dans docs/DECISIONS.md. Aucune modification de code, aucune compilation ni test. Divergence signalée : modes Simple/Avancé de Musubi demandés mais retirés dans ../musubi-sora. Maquettes claires de référence absentes du dépôt. L'arrêt de développement demandé reste en vigueur jusqu'à nouvelle demande.

## 15 décembre 2026 — Claude Code, arbitrages thèmes et Musubi

Getsugah retient le thème sombre par défaut et le thème clair en option. Il abandonne les modes Simple/Avancé de Musubi, ce qui confirme l'état actuel de ../musubi-sora. Mises à jour de docs/DECISIONS.md, docs/EVOLUTIONS.md et design/DESIGN_SYSTEM.md. Documentation uniquement, aucun test.

## 15 décembre 2026 — Claude Code, dépôt Git

Dépôt Git initialisé dans Sora (branche main, commit eba1312) avec .gitignore excluant dist/ (images QCOW2 et paquets, reconstruits par scripts/kvm). Identité Git globale renseignée avec l'adresse noreply GitHub de getsugah, déjà utilisée par les commits Musubi ; c'est elle qui manquait pour commiter. Dans ../musubi-sora, travaux d'intégration commités sur sora-integration (083e93d), sans push. Vocation personnelle, priorités et correction du dock consignées dans docs/DECISIONS.md. Prochaine tâche technique proposée : vérifier X-KDE-Wayland-Interfaces pour donner à Minato un accès direct à la gestion des fenêtres. Aucun test exécuté.

## 15 décembre 2026 — Claude Code, maquette V3 « Intention »

Maquette statique dans design/maquettes/v3 (Intention.qml, render.cpp, render.sh), décrite dans design/MAQUETTES.md. Principes de macOS sans ses signes distinctifs, boutons de fenêtre à droite, versions sombre et claire. Commande : bash design/maquettes/v3/render.sh. Rendu réussi en quatre PNG, vérifiés visuellement. Aucune modification du shell. Suite : avis de Getsugah, puis application aux décorations KWin et à Hako si validé.


## 15 décembre 2026 — Claude Code, essai KVM preview2 et accès du dock

Essai preview2 contrôlé dans /var/tmp/sora-p2.xVvK16lR : paquet 0.1~preview2 installé par-dessus preview1, qemu-img check sans erreur, SHA-256 correct, bureau affiché au démarrage UEFI (boot.C7oXWY/3.png). Mentions du bouton Réglages corrigées dans docs/KVM.md et experiments/desktop/README.md ; dist/kvm/LIRE-MOI.md décrit la première image et reste inchangé.

Accès direct du dock aux fenêtres vérifié : experiments/wm-probe (probe.c, check.sh, sora-applications.menu). Paquet Debian plasma-wayland-protocols installé. bash experiments/wm-probe/check.sh réussi deux fois : client non déclaré refusé ; client déclaré reçoit org_kde_plasma_window_management v18, liste une fenêtre Wayland et une X11, et en active une. Indispensable : un menu XDG pour KService. Détails dans docs/KWIN.md. Pas de VM ni de nouvelle image, à la demande de Getsugah (quota). Suite proposée : Sora UI première version, puis remplacement du pont du dock par ce protocole.


## 15 décembre 2026 — Claude Code, profil Zen 4 abandonné

Décision de Getsugah : compilation x86-64 générique, profil Zen 4 abandonné. docs/BUILD.md, docs/DECISIONS.md, docs/ROADMAP.md et docs/PERFORMANCE.md mis à jour. Le PC cible Zen 4 reste la machine de référence pour les mesures. Documentation uniquement.


## 15 décembre 2026 — Claude Code, Sora UI première version

Module QML ui/Sora/UI (Theme et dix composants) tiré de la maquette V3, galerie ui/gallery. bash ui/gallery/check.sh réussi : chargement sans avertissement QML, rendus sombre et clair vérifiés visuellement (docs/captures/sora-ui). Interactions (survol, clic, animations) écrites mais non testées au pointeur. Non intégré au prototype. Suite : focus clavier dans les composants, puis utilisation dans Hako avec la barre unifiée et passage du dock au protocole org_kde_plasma_window_management.


## 15 décembre 2026 — Claude Code, clavier dans Sora UI

FocusRing ajouté. IconButton, SidebarItem, Switch et Segmented prennent le focus avec Tab et réagissent à Entrée, Espace, aux flèches, à Début et à Fin. bash ui/gallery/check.sh réussi avec sept vérifications clavier OK et sans avertissement QML. Capture docs/captures/sora-ui/galerie-focus.png. Événements clavier envoyés à une fenêtre hors écran, pas de clavier physique. Suite : Hako avec la barre unifiée et Sora UI.


## 15 décembre 2026 — Claude Code, refonte de Hako (V3)

experiments/desktop/Hako.qml, HakoWorkspace.qml et Sample.qml utilisent Sora UI. Une seule barre de 52 unités réunit navigation, emplacement, affichage, recherche et menu « Plus », qui reprend nouveau dossier, onglet, deux panneaux, favoris, adresse et actualisation. La barre latérale occupe toute la hauteur. Les onglets n'apparaissent qu'à partir de deux. Les boutons de fenêtre sont à droite, dessinés par le cadre. Le thème est sombre ou clair. Kagami et Fude ont une barre de titre simple. La logique, les raccourcis et les menus sont inchangés. sample.cpp ajoute l'import Sora UI (SORA_UI_PATH ou sources), la capture hors écran SORA_SAMPLE_CAPTURE et SORA_SAMPLE_LIGHT. Glyph gagne up, plus, split, tab, star, refresh et phone.

Commandes : cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest (hako réussi avec QML_IMPORT_PATH), captures hors écran sombre et claire (docs/captures/hako-v3), bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi sans erreur QML, capture KWin en mosaïque docs/captures/hako-v3/kwin-mosaique.png. Non testés : pointeur et clavier réels, menu « Plus », onglets et deux panneaux à l'écran. À faire avant la prochaine image : scripts/kvm/package.sh doit installer le dossier ui et définir SORA_UI_PATH. L'icône de fichier texte reste un rectangle vide sans thème d'icônes.


## 15 décembre 2026 — Claude Code, dock natif

Minato suit et active les fenêtres par org_kde_plasma_window_management (experiments/panel/windowtracker.h, KWayland). Le script windows.js ne sert plus que de secours. Paquet kwayland-dev installé. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest, bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA (SORA_NATIVE_WINDOWS true, SORA_NATIVE_ACTIVATE_OK, aucune erreur QML) et bash experiments/panel/check.sh /tmp/tmp.gEWF9DZ2oA (secours) réussis. Pas de VM. À faire pour la prochaine image : fiche .desktop du shell, menu XDG, XDG_MENU_PREFIX et dépendance KWayland dans scripts/kvm (voir docs/KWIN.md), ainsi que le dossier ui. Suite possible : retirer windows.js des scripts de session une fois l'image validée, puis réduction et menu contextuel des fenêtres depuis le dock.


## 15 décembre 2026 — Claude Code, paquet preview3 préparé (sans image)

scripts/kvm/package.sh : version 0.1~preview3. Ajout de ui/Sora/UI dans /usr/lib/sora/ui, de /usr/share/applications/org.sora.Shell.desktop (X-KDE-Wayland-Interfaces) et de /etc/xdg/menus/sora-applications.menu. Nouvelles dépendances libkwaylandclient6 et libkf6service-bin. scripts/kvm/sora-session exporte XDG_MENU_PREFIX=sora- et SORA_UI_PATH, puis lance kbuildsycoca6 avant KWin. scripts/kvm/start-desktop attend la propriété native et ne charge windows.js qu'en secours (journal sora-session). bash -n réussi. Paquet construit hors dist, dans un répertoire temporaire : dpkg-deb -c et -f contrôlés, fiche et Glyph à jour, ldd sans bibliothèque manquante (libKWaylandClient.so.6). Aucune image ni VM. Pour preview3 : reconstruire le paquet dans le répertoire de travail KVM, puis scripts/kvm/update-image.sh ou la chaîne complète (REPRISE.md). Dans la VM, vérifier journalctl -t sora-session : « suivi natif des fenêtres : true ».


## 15 décembre 2026 — Claude Code, îlot et réduction depuis le dock

Top.qml affiche le titre de la fenêtre active dans l'îlot gauche, jusqu'à 220 unités, avec une largeur variable. main.cpp recalcule le masque d'entrée selon leftWidth à chaque changement. Minato : un clic sur l'application déjà active la réduit, en mode natif seulement (WindowTracker::minimize, Bridge.minimize, slot de test minimizeWindow). bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi : SORA_NATIVE_WINDOWS true, ACTIVATE_OK, MINIMIZE_OK. Capture docs/captures/hako-v3/ilot-application-active.png. Limite : l'îlot affiche le titre de la fenêtre et non le nom de l'application, ce qui peut être long pour un navigateur.


## 15 décembre 2026 — Claude Code, nom d'application dans l'îlot

Applications::nameFor(appId) cherche dans le catalogue, dans l'ordre : identifiant + .desktop, puis StartupWMClass, puis dernier segment d'un identifiant inversé (org.kde.dolphin → dolphin). Top.qml affiche ce nom, sinon le titre de la fenêtre (cas des fenêtres de démonstration Hako, Kagami et Fude). check.sh vérifie nameFor firefox-esr, qui doit renvoyer le Name= de la fiche, et le retour vide pour sora-sample-0 (SORA_APP_NAME_OK). bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi, sans erreur QML. L'îlot affiche toujours « Sora | Hako ». Limite : aucune vraie application tierce n'a été ouverte dans le test. Seule la correspondance a été vérifiée.


## 15 décembre 2026 — Claude Code, menu contextuel de Hako

Constat sur les captures hors écran : le menu suivait déjà le thème, mais en sombre il était plus foncé que la fenêtre (#22262d sur #2a2f37) et en clair il restait blanc sur blanc, sans ombre. Ajout dans Sora UI des jetons menu (#363c47 en sombre, #ffffff en clair), menuBorder et shadow, et d'un composant Shadow (anneaux superposés, sans MultiEffect). HakoMenu les utilise. Vérifications : captures sombre et claire (docs/captures/hako-v3/menu-contextuel.png), bash ui/gallery/check.sh et ctest réussis. Non vérifié : le rendu de l'ombre sur l'écran réel et dans la VM. Les infobulles et dialogues de Hako n'utilisent pas encore Shadow.


## 15 décembre 2026 — Claude Code, jauge de disque dans Hako

hako.cpp calcule usage = 1 − bytesFree/bytesTotal (QStorageInfo du dossier courant, -1 si inconnu), exposé en propriété usage. Hako.qml affiche une jauge de 64×5 à gauche de l'espace libre : couleur d'accent, rouge au-delà de 90 %, nom accessible « Disque occupé à N % ». Le compteur d'éléments est tronqué au besoin. hako-test vérifie 0 < usage ≤ 1 (ctest réussi). Captures hors écran sombre et claire (docs/captures/hako-v3/jauge-disque.png). Sur le dossier personnel de Kaji, la jauge montre 23 %, ce qui correspond à df. Non vérifié : le passage au rouge au-delà de 90 % et l'affichage dans la VM.


## 15 décembre 2026 — Claude Code, Zen simple

Zen.qml : surface LayerShell en couche overlay, sur tout l'écran, avec clavier exclusif. Elle affiche Background.qml avec une respiration très lente (échelle de 1 à 1,06 sur 45 s), entrée en 900 ms et sortie en 450 ms. La surface est masquée par main.cpp après le fondu. Sortie au clic, à la molette, à une touche ou à un mouvement de plus de 12 px, ignorée pendant les 900 premières ms. Desktop::zen et toggleZen ; l'îlot et le dock glissent et s'effacent en 600 ms. Bouton lune (weather-clear-night-symbolic, Adwaita rendu en 64 px) dans l'îlot de droite. Raccourci Meta+Z dans launcher.js : D-Bus vers /Zen org.sora.Zen.toggle, seule action exposée. check.sh compare les captures du bureau, du Zen et du retour, puis le Zen avec fenêtres ouvertes contre le Zen à vide (SORA_ZEN_OK, SORA_ZEN_WINDOWS_OK). Tests réussis : experiments/desktop/check.sh, experiments/panel/check.sh et ctest. Captures dans docs/captures/zen/. Non vérifié : Super+Z au vrai clavier (le test passe par le même appel D-Bus), le rendu des notifications mako par-dessus le Zen, et le Zen dans la VM.


## 15 décembre 2026 — Claude Code, AppImage dans Hako (GameShift)

experiments/desktop/appimage.{h,cpp} :
- detect : ELF marqué AI\x02.
- run : chmod +x seulement si l'utilisateur l'autorise, puis startDetached sans QT_WAYLAND_SHELL_INTEGRATION.
- integrate : décalage de l'archive égal à la fin de la table des sections ELF64 ; unsquashfs de *.desktop et .DirIcon (cible suivie si c'est un lien), sans exécuter le programme ; copie dans ~/Applications ; fiche ~/.local/share/applications/<id>.desktop avec Exec="chemin" et les arguments d'origine, Icon absolue dans ~/.local/share/icons/sora-appimages, et suppression de TryExec, Actions et des groupes d'actions ; X-AppImage-Path ; ancienne copie retirée lors d'une mise à jour.

Hako : clé appimage dans les entrées ; activate demande confirmation (signal confirmRun) ; options de menu « Lancer » et « Ajouter aux applications » ; dialogues info et run. sora-sample --integrate FICHIER effectue la même action en ligne de commande.

Appariement fenêtre et fiche : le dernier segment de l'app_id (io.github.gameshift.GameShift) correspond à gameshift.desktop, dans Applications::nameFor et dans Minato. Ajout de WindowTracker::close et du slot de test closeWindow.

Tests :
- hako-test : faux AppImage (/usr/bin/true marqué, plus mksquashfs) en deux versions ; refus sans autorisation, fiche, icône, remplacement, original intact et lancement autorisé (SORA_APPIMAGE_OK).
- SORA_APPIMAGE=…/GameShift-ventilation-directe-20261110-x86_64.AppImage bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA : ajout, recherche dans le lanceur, lancement par la fiche, fenêtre io.github.gameshift.GameShift suivie, îlot « GameShift », fermeture par le protocole (SORA_APPIMAGE_LAUNCH_OK, SORA_APPIMAGE_CLOSED).
- desktop/check.sh sans AppImage, panel/check.sh et ctest : réussis.

Paquet : dépendance squashfs-tools, libfuse2t64 recommandé. Captures dans docs/captures/appimage/.

Non vérifié :
- la boîte de confirmation et le menu à la vraie souris (capture hors écran seulement) ;
- les AppImage de type 1 et ceux sans fiche ;
- les icônes PNG ou les .DirIcon en lien vers un sous-dossier.

Conseil pour GameShift : nommer la fiche embarquée io.github.gameshift.GameShift.desktop, comme son app_id.


## 15 décembre 2026 — Claude Code, Envoyer avec Hashi dans Hako

experiments/desktop/sendto.{h,cpp} :
- entries lit les [Desktop Action] (Name, Exec) de kio/servicemenus/hashi-envoyer.desktop ;
- split découpe Exec selon la spécification (guillemets, échappements) ;
- run remplace %F et %U par la sélection, %f et %u par le premier élément, puis lance startDetached.

Hako::sendTargets et Hako::send : refus de toute commande absente du menu Hashi. Hako.qml : section « Envoyer à … » entre deux séparateurs, relue à chaque ouverture du menu (Instantiator), absente sans sélection ou si Hashi n'a pas publié de menu. Icône document-send-symbolic.

Tests :
- hako-test : découpage Exec ; aucune entrée sans fichier ; deux machines lues ; commande non publiée refusée ; arguments reçus « envoyer ab12 fichier dossier » par un faux hashi (SORA_SENDTO_OK).
- desktop/check.sh et ctest réussis.

Capture : docs/captures/hashi/menu-envoyer.png.

Non vérifié :
- un vrai envoi entre deux machines (aucun pair disponible ici) ;
- le clic à la vraie souris.

Sur Kaji, les menus Hashi ne sont pas activés (aucun fichier servicemenus) : lancer « hashi menus on », ou l'option correspondante dans Musubi, pour que les entrées apparaissent. Piste : l'activer au premier lancement d'une session Sora si Hashi est installé.


## 16 décembre 2026 — Claude Code, Hako application et autostart XDG

- sora-sample 0 [dossier|file://…] : Hako s'ouvre sur ce dossier (un fichier ouvre son dossier parent) ; contexte startPath, HakoWorkspace l'utilise.
- scripts/kvm/hako (enveloppe vers /usr/lib/sora/sora-sample 0), scripts/kvm/share/applications/org.sora.Hako.desktop (MimeType inode/directory, StartupWMClass sora-sample-0), scripts/kvm/sora-mimeapps.list installé dans /etc/xdg : Hako est le gestionnaire par défaut des dossiers en session Sora seulement, le mimeapps.list de l'utilisateur restant prioritaire.
- start-desktop : systemctl --user daemon-reload puis start xdg-desktop-autostart.target (autostart XDG via systemd-xdg-autostart-generator, filtré par XDG_CURRENT_DESKTOP=Sora). Le moteur Hashi en démarrage automatique publie ainsi ses menus pour Hako.
- package.sh : installe hako, la fiche et sora-mimeapps.list. Paquet reconstruit en répertoire temporaire et contenu vérifié.

Tests : check.sh vérifie que gio mime inode/directory renvoie org.sora.Hako.desktop, que gio open ~/Documents ouvre une seconde fenêtre Hako, la capture (Hako sur Documents) et la fermeture (SORA_HAKO_DEFAULT_OK) ; desktop/check.sh réussi. L'autostart XDG ne peut pas être testé dans le KWin imbriqué : il le sera par le test de démarrage de l'image.


## 16 décembre 2026 — Claude Code, image preview3 construite et testée

Répertoire de travail /var/tmp/sora-p3.* (le dernier est noté dans /tmp/claude-1001/s/393867533734/p3wd).
- update-image.sh : guestfish --network, apt-get install du paquet et de libfuse2t64, contrôles étendus. Le premier essai a montré que dpkg -i ne suffit plus (nouvelles dépendances).
- boot-test.sh : SORA_TEST_SHOTS. check-session.sh : contrôles écrits dans /var/tmp/sora-checks.txt, relus après l'arrêt sur boot.*/test.qcow2, avec une entrée autostart de test dans la surcouche uniquement.
- Premier essai : autostart=inactive, car xdg-desktop-autostart.target et graphical-session.target ont RefuseManualStart=yes. Ajout de scripts/kvm/sora-session.target (BindsTo graphical-session, Wants xdg-desktop-autostart), installé dans /usr/lib/systemd/user. start-desktop le démarre et l'arrête à la fin de la session.

Résultat du second essai (UEFI, llvmpipe), dans la vraie session greetd :
- native=true ; journal « suivi natif des fenêtres : true » ;
- gio mime inode/directory renvoie org.sora.Hako.desktop ; gio open $HOME ouvre Hako, suivi dans le snapshot ;
- autostart active, sora-session.target et graphical-session.target actifs, entrée autostart de test exécutée ;
- unsquashfs et libfuse.so.2 présents ; Zen déclenché par D-Bus (code 0) ;
- captures docs/captures/preview3/vm-{3,5,7,9}.png : Hako sur Accueil avec l'îlot « Hako », puis le Zen.

Livrables locaux, non versionnés : dist/preview3/kvm/Sora-Debian13-amd64.qcow2 (SHA256SUMS vérifié, qemu-img check sans erreur), lancer-sora, dist/preview3/sora-session.deb (0.1~preview3) et LIRE-MOI.md. Rien n'est publié.

Non vérifié : souris et clavier réels dans la VM (Super+Z, clics du dock), son, Machines sous Fedora, multi-écran, vrai envoi Hashi.


## 16 décembre 2026 — Claude Code, décorations de fenêtres Sora (première version)

experiments/decoration :
- module KDecoration3 org.sora.decoration (paquets libkdecorations3-dev et libkf6coreaddons-dev installés sur Kaji) ;
- palette sombre et claire reprise de Theme.qml, choix du thème clair dans ~/.config/sora/decoration.conf ;
- boutons réduire, agrandir et fermer fixes à droite. Le créateur du groupe renvoie nullptr pour ignorer les réglages Plasma : le premier essai affichait les boutons en double ;
- barre arrondie par union de tracés : le premier essai, en règle pair-impair, rendait la barre noire ;
- ombre en couches.

check.sh : cage, KWin imbriqué, xmessage et qdbusviewer (/usr/lib/qt6/bin), captures active, maximise et inactive. Résultats :
- bash experiments/decoration/check.sh /tmp/claude-1001/s/393867533734/deco : réussi, décoration Sora appliquée aux fenêtres X11 et Qt Wayland, état agrandi plat avec l'icône restaurer, différence entre active et inactive ;
- variante « clair » : réussie.

Captures dans docs/captures/decoration/.

Paquet : SORA_DECORATION_BUILD facultatif installe le module et /usr/lib/sora/xdg/kwinrc ; dépendance libkdecorations3-6 ; sora-session préfixe XDG_CONFIG_DIRS. Paquet de contrôle construit, contenu vérifié. Image non reconstruite : preview3 ne contient pas les décorations.

Non vérifié :
- survol et clic des boutons, déplacement par la barre et double-clic à la vraie souris ;
- échelle fractionnaire ;
- infobulles des boutons ;
- les applications Qt elles-mêmes gardent le style Fusion clair, ce qui demandera un thème Qt ou une palette Sora à part.


## 16 décembre 2026 — Claude Code, Kotoba (terminal) et nano par défaut

- sora-session : EDITOR=nano VISUAL=nano.
- experiments/kotoba : Kotoba sur QTermWidget 6, compilé par experiments/panel (add_subdirectory). Paquets installés sur Kaji : libqtermwidget-dev, libutf8proc-dev (dépendance CMake manquante de qtermwidget), fonts-jetbrains-mono, qt6-translations-l10n (raccourcis « Ctrl+Maj »). qml-module-termwidget, Qt5 seulement, a été installé puis retiré.
- Kotoba : onglets, division, palettes Sora-sombre et Sora-clair générées depuis Theme.qml, menu contextuel en français, raccourcis Ctrl+Maj, palette Fusion Sora, barre de défilement stylée, titre « QTermWidget » remplacé par le dossier.
- Thème partagé ~/.config/sora/theme.conf, utilisé aussi par la décoration (decoration.conf abandonné, rien n'était encore déployé).
- Hako : « Ouvrir un terminal ici » (Hako::openTerminal, kotoba puis x-terminal-emulator, icône utilities-terminal-symbolic).
- Paquet : kotoba, color-schemes, org.sora.Kotoba.desktop, xdg-terminal-exec, lien x-terminal-emulator vers kotoba dans /usr/lib/sora ; dépendances libqtermwidget6-2, fonts-jetbrains-mono, qt6-translations-l10n et nano.

Tests :
- bash experiments/kotoba/check.sh /tmp/tmp.gEWF9DZ2oA : 9 OK, dont EDITOR et VISUAL à nano, TERM xterm-256color, dossier avec espace, fermeture après -e, formes nue et -e chaîne, captures couleurs, nano en français, htop et menu ;
- hako-test : SORA_TERMINAL_HERE_OK (faux kotoba qui reçoit --working-directory) ;
- desktop/check.sh : une application Terminal=true lancée par le lanceur ouvre Kotoba (« Kotoba nano », SORA_TERMINAL_OK) ;
- decoration/check.sh avec SORA_KOTOBA : Kotoba décoré par Sora dans KWin ;
- panel/check.sh et ctest réussis ;
- paquet de contrôle construit, contenu vérifié.

Captures dans docs/captures/kotoba/.

Non vérifié :
- clavier et souris réels : sélection à la souris puis Copier, collage multiligne, glisser-déposer d'un fichier ;
- Maj+clic droit dans htop ;
- liens cliquables ;
- image non reconstruite : Kotoba n'est pas dans la preview3.


## 16 décembre 2026 — Claude Code, palette Sora pour les applications Qt

- qt6ct installé sur Kaji. scripts/kvm/share/qt6ct/colors/Sora-{sombre,clair}.conf générés dans l'ordre des rôles QPalette, à partir de Theme.qml (contours sombres atténués après la première capture).
- scripts/kvm/sora-qt-theme écrit qt6ct.conf une seule fois (Fusion, Inter 10, JetBrains Mono 10, icônes Adwaita) ; start-desktop l'appelle ; sora-session exporte QT_QPA_PLATFORMTHEME=qt6ct si le module est présent.
- Paquet : sora-qt-theme, palettes et dépendance qt6ct.

Tests :
- SORA_QT_THEME=1 bash experiments/decoration/check.sh <deco> [clair] : qdbusviewer sombre ou clair aux couleurs de Sora, avec la décoration Sora (docs/captures/decoration/applications-qt.png) ;
- sora-qt-theme : thème sombre par défaut, clair si theme.conf contient dark=false, configuration existante conservée ;
- paquet de contrôle vérifié.

Limite : le style Fusion garde des cadres visibles en sombre. Pas d'image reconstruite.


## 16 décembre 2026 — Claude Code, état des lieux de Musubi en session Sora

docs/MUSUBI_SORA.md : deux renvois cassés vers d'autres bureaux (tsunagu : gnome-control-center network ; sobi : écrans, Bluetooth et souris), tableau des domaines (déjà fait, manquant, moyen, effort) et ordre proposé. Vérifié : le verrouillage d'écran existe (kscreenlocker_greet, org.freedesktop.ScreenSaver dans la VM preview3). L'extinction de l'écran et la veille automatiques manquent. Aucune modification de code. En attente de l'accord de Getsugah sur l'ordre.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étapes 1 et 2

Étape 1, renvois cassés (musubi-sora 76e92ce) : dans Sora, les actions Écrans, Bluetooth et Souris de Sōbi lancent musubi --sora screens, connections et input. Le renvoi réseau de Tsunagu ouvrait déjà la page Connexions. Tests :
- cargo test -p musubi-module-sobi : 14 réussis ;
- les trois actions exécutées avec un faux musubi dans le PATH ont reçu les bons arguments.

Étape 2, thème unique :
- experiments/common/soratheme.h (lecture, écriture et surveillance de theme.conf) et sorathemeqml.h (singleton Theme de chaque moteur QML) ;
- shell : clé dark, qt6ct et gsettings suivent ; Top, Minato, Launcher, SessionMenu, DockHint et HakoDetails passent aux jetons ; nouveaux jetons hover, warm, cardHover, field ;
- décoration et Kotoba basculent à chaud ;
- Musubi (musubi-sora, commit suivant 76e92ce) : choix Thème Sombre/Clair, suit theme.conf par GFileMonitor, palette Sora graphite.

Tests :
- desktop/check.sh : SORA_THEME_OK (shell sombre 62/46, clair 196/255 en luminance, qt6ct basculé, gsettings 'default', Musubi clair 221) ;
- decoration/check.sh avec SORA_QT_THEME=1 : bascule à chaud de la décoration et du contenu d'une application Qt (qt6ct relit sa configuration en moins de 2,5 s) ;
- kotoba/check.sh : bascule en clair pendant l'exécution ;
- ctest, panel/check.sh et cargo test -p musubi-gtk réussis.

Captures dans docs/captures/theme/.

Limites :
- les applications GTK ne suivent à chaud que si un portail Settings est présent : aucun backend xdg-desktop-portal n'est installé dans la session Sora, à traiter avec la prochaine image ;
- le fond d'écran Ardoise et les icônes du dock restent identiques dans les deux thèmes ;
- pas d'image reconstruite.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 3 (son)

Hibiki (Musubi) gérait déjà la sortie, le volume, la coupure et le micro par pactl. Il est visible dans la session Sora.
- musubi --sora sound ouvre Hibiki (sora::route) ; le shell accepte openMusubi("sound") ; un clic sur l'icône son de la barre ouvre la page (la molette règle toujours le volume).
- Hibiki : volume du micro ; les entrées dont toutes les prises sont « not available » sont masquées, car WirePlumber refuse d'en faire l'entrée par défaut (constaté sur Kaji, sans micro branché) ; une entrée « .monitor » est signalée.
- Musubi : les choix aux noms longs sont coupés dans le bouton, complets dans la liste.
- Paquet : Recommends pipewire-pulse et pulseaudio-utils (déjà présents dans l'image de base).
- Kaji : pipewire-pulse et pulseaudio-utils installés pour les tests.
- check.sh : la comparaison Zen ignore la zone de l'horloge (échec ponctuel au changement de minute).

Tests :
- cargo test : hibiki 2, sobi 14, musubi-gtk 9 réussis ;
- sur le vrai matériel de Kaji : sortie optique vers HDMI puis retour (pactl get-default-sink confirmé) ; micro analogique sans prise branchée refusé par PipeWire, puis masqué ;
- desktop/check.sh réussi (le premier essai avait échoué sur Zen, à cause de l'horloge) avec musubi-sound.png ;
- capture docs/captures/son/hibiki-kaji.png (matériel réel).

Non vérifié :
- réglage du volume du micro avec un vrai micro (aucun sur Kaji) ;
- Bluetooth audio.


## 16 décembre 2026 — Claude Code, accès rapide au son dans l'îlot

Demande de Getsugah : choisir la sortie et l'entrée sans ouvrir les réglages.
- experiments/panel/audiodevices.h : sorties et entrées via pactl (JSON), mêmes règles que Hibiki (ni moniteurs, ni entrées sans prise branchée). Libellé = prise active (« HDMI / DisplayPort »), détail = carte. choose() refuse un appareil absent de la liste.
- experiments/desktop/SoundMenu.qml : panneau sous l'îlot droit (surface sora-sound). Il contient le volume (−, coupure, +), la sortie, le micro et un bouton « Réglages du son… » vers Hibiki. Un seul panneau ouvert à la fois : le menu de session, la grille d'applications et Zen le ferment. Échap le ferme aussi.
- Top.qml : un clic sur l'icône son ouvre le panneau ; la molette règle toujours le volume.
- QuickStatus::reread relit le volume après un changement de sortie.

Tests :
- desktop/check.sh avec un faux pactl (experiments/desktop/fake-pactl) : SORA_SOUND_OK ; choix de la sortie HDMI et du micro USB écrits ; micro débranché et appareil inconnu refusés ; la grille d'applications ferme le panneau. Capture docs/captures/son/ilot-son.png ;
- lecture réelle sur Kaji (petit programme de test) : HDMI et S/PDIF lus, S/PDIF actif ;
- ctest réussi.

Limites :
- les noms des prises viennent de PipeWire en anglais (« Digital Output (S/PDIF) »), selon la langue du service PipeWire ;
- le panneau ne se ferme pas d'un clic ailleurs (comme le menu de session) ;
- pas de curseur de volume, seulement des boutons ;
- non essayé à la vraie souris.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 4 (Wi-Fi et Bluetooth)

Shell (experiments/panel) :
- connections.{h,cpp} : lecture nmcli -t -e yes (réseaux visibles hors enregistrés, un par nom, triés par signal ; 802.1X et WEP non pris en charge) ; joinWifi par D-Bus (AddAndActivateConnection, suivi de l'état, profil supprimé si échec) ; appareils Bluetooth à proximité ; contrôle des adresses ;
- Devices : scan, join, forget et pair ; connexion Wi-Fi avec état connecté et déconnexion ; association arrêtée dès la réponse (fonction until) ; motifs d'échec précis ;
- clés de session scan, join, forget et pair ;
- paquet : wpasupplicant en Recommends (absent de base.sh : l'image preview3 n'a probablement pas de Wi-Fi utilisable).

Musubi (musubi-sora, commit suivant 7467ea3) :
- page Connexions avec réseaux et appareils enregistrés (Connecter/Déconnecter, Oublier) et sections « à proximité » (Rechercher, Se connecter, Associer) ;
- fenêtre de mot de passe (adw::AlertDialog, bouton actif à partir de 8 caractères) ;
- bouton « Réglages avancés (VPN, adresse IP…) » vers nm-connection-editor ;
- MUSUBI_CAPTURE_CLICK pour les captures.

Banc d'essai (scripts/test-radios.sh start|reset-bt|stop) :
- Wi-Fi : mac80211_hwsim (2 cartes), hostapd WPA2 « Sora-Test » / sakura2026 et dnsmasq (DHCP) ;
- Bluetooth : btvirt -l2 avec faux casque associable sans saisie ;
- installés sur Kaji : hostapd, wpasupplicant, iw, bluez, bluez-test-tools. Le service bluetooth est démarré ;
- hors session locale active, polkit refuse NetworkManager à l'utilisateur. Pendant les tests, une règle temporaire /etc/polkit-1/rules.d/49-sora-wifi-test.rules autorisait kaji ; elle est retirée. Pour refaire les tests, la recréer (polkit.addRule : actions org.freedesktop.NetworkManager.* pour l'utilisateur kaji → YES), puis la supprimer.

Tests :
- connections-test (ctest, 2/2) : lecture et refus ; avec SORA_WIFI_SSID : mauvais mot de passe refusé sans profil laissé, bon accepté avec adresse DHCP, mot de passe enregistré par NetworkManager (fichier root 600), reconnexion sans mot de passe ;
- desktop/check.sh avec SORA_WIFI_* et SORA_BT_ADDRESS : SORA_WIFI_OK et SORA_BT_OK par l'API de Musubi (oubli, recherche, mauvais puis bon mot de passe ; recherche et association Bluetooth en 15-16 s). Captures docs/captures/connexions/ ;
- échecs rencontrés puis corrigés : polkit hors session, DHCP absent du point d'accès, délai de session de test dépassé, agent par défaut du faux casque, association persistante côté casque (reset-bt), point d'accès démarré trop tôt, pkill -f qui visait ma propre commande.

Non vérifié :
- vrai matériel Wi-Fi et Bluetooth ;
- WPA3 seul ;
- clavier Bluetooth à code ;
- saisie réelle à la souris dans la fenêtre de mot de passe.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 5 (énergie)

Demande de Getsugah : profils d'énergie, en choix manuel.

Shell :
- experiments/panel/power.h, classe Power, qui gère quatre choses :
  - profil par power-profiles-daemon (D-Bus système, propriété ActiveProfile) ;
  - extinction de l'écran après 2, 5, 10, 15 ou 30 min, ou jamais (10 min par défaut) ;
  - veille après 15, 30, 60 ou 120 min, ou jamais (jamais par défaut), proposée seulement si logind répond CanSuspend=yes ;
  - verrouillage : écrit ~/.config/kscreenlockerrc ([Daemon] Autolock, Timeout, LockOnResume) puis demande à KWin de relire sa configuration.
- Réglages dans ~/.config/Sora/Desktop.conf, groupe [Power].
- Clés de session : profile, screenOff, suspend, autolock et lockOnResume ; « read » renvoie power.
- SORA_IDLE_UNIT_MS : pour les tests, une minute devient une durée courte, sans vraie veille.
- Dépendances : KF6IdleTime à la compilation (libkf6idletime-dev, installé sur Kaji) ; le paquet dépend de libkf6idletime6 et recommande power-profiles-daemon.

Musubi : page Sora « Énergie » (profil avec explication, inactivité, verrouillage).

Tests :
- power-profiles-daemon 0.30 sur Kaji (pilote amd_pstate). En root, les profils changent bien l'EPP du processeur : power-saver → power, performance → performance, balanced → balance_performance (réglage d'origine, remis).
- desktop/check.sh : SORA_POWER_OK.
  - lecture des 3 profils ;
  - profil inconnu refusé ;
  - délai hors liste refusé ;
  - kscreenlockerrc écrit (Timeout, Autolock, LockOnResume) ;
  - écran éteint après 2 s d'inactivité simulée (SORA_IDLE screen-off).
  - SORA_THEME_OK et SORA_TERMINAL_OK passent toujours.
  - Capture : docs/captures/energie/page.png.
- ctest 2/2 ; panel/check.sh OK ; cargo test musubi-gtk 9 OK.

Non vérifié (la session de test n'est pas une session locale active) :
- changement de profil depuis Musubi (polkit le refuse ici, l'autorise en session réelle) ;
- vraie mise en veille ;
- verrouillage réel par KWin et retour de l'écran au mouvement de la souris.
Ces points sont à tester sur la prochaine image, comme le Wi-Fi.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 6 (clavier, heure, notifications, applications, démarrage)

Shell (experiments/panel/preferences.h) :
- Keyboard : 20 dispositions proposées (AZERTY, BÉPO, Belge, Suisse romand, QWERTY…), une principale et une seconde facultative (kxkbrc, signal org.kde.keyboard reloadConfig) ; délai et vitesse de répétition (kcminputrc, notification KConfig ConfigChanged) ; fichiers KConfig modifiés clé par clé ;
- Clock : fuseau et mise à l'heure automatique par systemd-timedated, en appel asynchrone (polkit demande le mot de passe administrateur) ;
- Notices : ~/.config/mako/config écrit par Sora (couleurs du thème, sous la barre du haut, durée 5/10/30 s ou jusqu'au clic, urgent toujours affiché), jamais si le fichier a été écrit à la main ; « ne pas déranger » par makoctl mode, rétabli au démarrage de mako ;
- Power : changer le délai rallume un écran éteint ; en test (SORA_IDLE_UNIT_MS), pas de vraie extinction DPMS ;
- DockHint : texte tronqué proprement ; messages courts.
Écran de verrouillage : scripts/kvm/share/plasma/shells/org.kde.plasma.desktop (voir DECISIONS.md). Avant, le verrou de KWin plantait faute de modules Plasma, y compris dans l'image preview3 (vérifié en lisant la liste des paquets de l'image, sans la démarrer) : un verrouillage aurait bloqué la session.
xdg-terminal-exec : suit ~/.config/xdg-terminals.list (X-TerminalArgExec), Kotoba sinon.
Musubi (musubi-sora e349e92) : pages Clavier (complétée), Date et heure, Notifications, Applications par défaut, Démarrage automatique.
Kaji : installés mako-notifier, libnotify-bin, libkf6idletime-dev (étape 5), power-profiles-daemon (étape 5).

Tests :
- desktop/check.sh : SORA_POWER_OK, SORA_KEYBOARD_OK (KWin annonce 2 puis 1 disposition ; répétition annoncée aux applications 40/250 puis rétablie), SORA_CLOCK_OK (485 fuseaux ; changement refusé sans autorisation avec message clair ; vrai changement possible avec SORA_CLOCK_TEST=1 et une règle polkit, non lancé), SORA_NOTIFICATIONS_OK (configuration, durée, mode ne pas déranger vérifié par capture), SORA_LOCK_OK (verrou KWin actif, écran Sora affiché, aucun repli). Captures docs/captures/reglages/ ;
- cargo test musubi-gtk 11 (dont démarrage automatique : désactiver/réactiver une entrée système, ajouter/retirer, entrées d'autres bureaux et techniques masquées ; terminal) ; ctest 2/2 ; panel/check.sh et kotoba/check.sh OK ;
- xdg-terminal-exec essayé avec un faux terminal (arguments et X-TerminalArgExec respectés).

Pièges de test rencontrés :
- le KWin imbriqué ne redessine plus après un cycle DPMS (d'où l'extinction simulée) ;
- le verrou marque la session logind de l'appelant (LockedHint) : check.sh la remet à zéro avant et après ;
- signal KConfig : QByteArrayList doit être enregistré pour D-Bus, sinon le signal part vide.

Problème ouvert, à vérifier en VM en priorité : dans le KWin imbriqué, après ouverture puis fermeture de la vue des fenêtres (effet soraoverview), la première notification de mako fige l'affichage (les fenêtres ouvertes ensuite n'apparaissent plus). Reproduit hors du test complet (cage + KWin imbriqué, effet réel), pas sans l'effet ; décharger l'effet après fermeture ne suffit pas dans la reproduction réduite. Peut venir de l'imbrication. Essai VM : Super (vue des fenêtres), Échap, puis notify-send test, puis ouvrir une application.

Non vérifié : déverrouillage réel par mot de passe (le dialogue suit l'écran de secours de kscreenlocker) ; changement de fuseau avec mot de passe ; bascule de disposition au clavier (Méta+Alt+K) ; choix des applications par défaut cliqué ; démarrage automatique au prochain login.


## 16 décembre 2026 — Claude Code, textes sobres

Demande de Getsugah : pas de phrases du type « Que souhaitez-vous régler ? » dans Musubi et les applications. Règle ajoutée à design/DESIGN_SYSTEM.md.
- Musubi (musubi-sora, commit après e349e92) : accueil sans « Bienvenue dans Musubi » ni « Que souhaitez-vous régler ? » ; entrée « Découvrir Musubi » (visite guidée) retirée du menu ; textes des pages Sora raccourcis (énergie, clavier, heure, notifications, applications, démarrage, Bluetooth) ; page Modules raccourcie.
- Shell : grille des applications sans phrase d'aide en bas (seules les erreurs s'affichent), « Aucune application trouvée » ; menu de session : « Les documents non enregistrés seront perdus. ».
Tests : desktop/check.sh complet OK (tous les SORA_*_OK), cargo test musubi-gtk 11 OK.


## 16 décembre 2026 — Claude Code, installation sur un vrai ordinateur

Décision avec Getsugah : premier usage réel sur un disque libre de son PC, par un Debian 13 minimal (installeur Debian, aucun bureau coché, serveur SSH et utilitaires usuels), puis scripts/installer-sora.sh. Pas d'ISO à ce stade.
scripts/installer-sora.sh [--utilisateur NOM] [--nvidia] [--verifier] DOSSIER (musubi_*.deb + sora-session.deb) :
- contrôles (root, trixie, amd64, aucun gestionnaire de connexion actif, réseau), affiche processeur et carte graphique ; --verifier ne modifie rien ;
- dépôts contrib, non-free, non-free-firmware ; micrologiciels (Wi-Fi Intel/Realtek/Atheros/Broadcom, son SOF, AMD), microcode selon le processeur, pilote NVIDIA propriétaire en option (nouveau sinon) ;
- services de bureau (greetd, polkit, udisks2, upower, NetworkManager, bluez, power-profiles-daemon, PipeWire), NTFS/exFAT, Firefox ESR en français, puis Musubi et sora-session avec leurs dépendances ;
- compte : groupes sudo, video, render, audio, plugdev, netdev, bluetooth ; kxkbrc selon /etc/default/keyboard ;
- connexion greetd + agreety vers sora-session, graphical.target ;
- réseau : l'interface déclarée par l'installeur Debian reste active jusqu'au redémarrage (SSH non coupé) ; un service unique (sora-reseau) ne laisse ensuite que lo dans /etc/network/interfaces (copie interfaces.avant-sora) pour que NetworkManager gère tout ;
- relançable ; journal /var/log/sora-installation.log.
Essai : mmdebstrap trixie (variant important, ifupdown avec une interface DHCP, compte testeur), paquets musubi 0.5.3-1 et sora-session 0.1~preview3 construits aujourd'hui : --verifier OK, installation OK, services activés (greetd, NetworkManager, bluetooth, sora-reseau), cible graphique, groupes, écran de verrouillage Sora installé, seconde exécution OK. Non essayé : démarrage réel, matériel, pilote NVIDIA.


## 16 décembre 2026 — Claude Code, instantanés Btrfs (demande de Getsugah)

scripts/sora-instantanes (installé dans /usr/sbin) : preparer, liste, restaurer N, oublier @rootfs-avant-…, premier-demarrage (service sora-instantanes, une fois). installer-sora.sh l'appelle si la racine est en Btrfs sur @rootfs (option --sans-instantanes). Choix et limites : voir DECISIONS.md.
Essai réel sur Kaji (disque Btrfs simulé par un fichier, disposition de l'installeur Debian) :
- @rootfs + mmdebstrap trixie + compte avec un fichier personnel, puis installer-sora.sh complet ;
- résultat : @home créé et ajouté à fstab, configuration Snapper root, instantané « Sora : installation », /var/tmp en sous-volume ;
- redémarrage simulé (@rootfs et @home remontés) : premier-demarrage efface l'ancienne copie de /home et crée la configuration home ; fichier personnel intact ;
- crochet apt de Debian : instantanés pre/post créés à l'installation de figlet (il passe par snapperd, donc D-Bus : un bus système de test a été lancé dans l'essai puis arrêté par son identifiant) ;
- restaurer 2 puis redémarrage simulé : figlet absent, paquets antérieurs présents, liste des instantanés conservée, fichier personnel intact ; oublier supprime l'ancien système avec ses sous-volumes imbriqués ;
- disque d'essai démonté et supprimé.
Non essayé : démarrage réel de GRUB sur un système restauré, disque physique.


## 16 décembre 2026 — Claude Code, shell sur plusieurs écrans (demande de Getsugah)

Matériel cible : deux écrans, 1440p 185 Hz FreeSync et 1080p 165 Hz. Avant : fond, îlots et dock créés une seule fois, donc second écran vide.
Modifications :
- experiments/panel/outputs.h : surfaces par écran. Fond partout ; îlots sur l'écran principal (priorité 1 lue par kscreen-doctor -j) ; dock sur les autres selon secondScreen (dock par défaut, all, none). Reconstruction à l'ajout ou au retrait d'un écran et au changement d'écran principal. Fenêtres surgissantes sur le dernier écran touché par le pointeur ; Zen sur l'écran principal.
- Piège Qt : à sa création, une fenêtre est rattachée à l'écran qui contient le centre de sa géométrie ; une fenêtre vide placée au coin (1440,0) a son centre en 1439, donc sur le premier écran. Correctif : géométrie initiale 2×2 dans l'écran voulu.
- Docks indépendants : windowtracker.h publie rect [x, y, l, h] ; Minato.qml filtre par centre de fenêtre quand il y a plusieurs docks (perScreen).
- Desktop::secondScreen (Minato.conf), clé secondScreen dans org.sora.Settings1 ; Musubi 26e6936 : ligne « Autres écrans » dans la page Écrans (deux écrans ou plus).
- check.sh : nettoyage final qui garde le statut du script. Avant, le mode --screens-test sortait en 1 même après réussite : le statut de la dernière commande du nettoyage remplaçait celui du script.
Essais réels :
- check.sh --screens-test (KWin virtuel, 2 sorties 1440×1000) réussi : surfaces 2 fonds / 1 îlot / 2 docks, chacun sur sa sortie ; fenêtre Hako déplacée sur le second écran → docks 0 et 1 fenêtre ; all → 2 îlots ; none → 1 dock avec la fenêtre ; lanceur ouvert sur Virtual-1 puis Virtual-0 selon l'écran touché ; SORA_SCREENS_OK ; capture docs/captures/ecrans/deux-ecrans.png.
- check.sh complet (un écran) réussi, rc 0, tous les marqueurs dont LOCK, NOTIFICATIONS, NATIVE_ACTIVATE.
- CTest 2/2, panel/check.sh, cargo test musubi-gtk 11 réussis.
Non essayé : vrais écrans, fréquences mixtes, FreeSync, branchement à chaud réel, survol réel à la souris (l'écran touché est simulé par OutputTest.touch).


## 16 décembre 2026 — Claude Code, ISO d'installation Sora (demande de Getsugah)

scripts/iso/construire-iso.sh DEBIAN.iso PAQUETS SORTIE.iso [--essai], preseed.cfg, preseed-essai.cfg (machine virtuelle seulement : tout automatique, efface /dev/vda), fin-installation.sh (late_command). Guide docs/INSTALLATION.md. Paquets : sora-session 0.1~preview4 (nouvelle version), musubi 0.5.3-1 reconstruit depuis 26e6936 (même numéro de version).
ISO de base : debian-13.8.0-amd64-netinst.iso, SHA512 et signature Debian CD vérifiées. Sortie : /var/tmp/sora-iso/sora-preview4.iso (+ .sha256), environ 809 Mo.
Corrections trouvées par les essais :
- installer-sora.sh : la source « deb cdrom: » reste active pendant la commande finale de l'installeur ; apt-get update échouait (code 100). Elle est maintenant commentée.
- installer-sora.sh : sora-reseau.service s'exécutait avant le remontage en écriture de la racine (mv : système en lecture seule) ; ajout de After=local-fs.target systemd-remount-fs.service.
- fin-installation.sh : in-target envoie déjà la sortie au journal de l'installeur (Alt+F4, puis /var/log/installer/syslog) ; pas de journal séparé. Statut d'échec propagé (code 100 vu dans un essai).
- Console série (essai) : le français y est refusé par l'installeur, l'essai passe en anglais ; ISO réelle vérifiée en UEFI : installeur graphique directement en français, première question le clavier.
Essais réels (QEMU/KVM, UEFI OVMF, 6 Go, disque 40 Go) : installation entière sans intervention jusqu'à l'extinction ; au démarrage : greetd sur tty7, connexion → bureau Sora affiché (capture d'écran), / sur @rootfs, /home sur @home, configurations Snapper root et home, instantanés « Sora : installation » et « boot », NetworkManager gère la carte filaire (Wired connection 1), interfaces réduite à lo, SSH actif, aucun service en échec, source cdrom désactivée.
Non essayé : vrai PC, clé USB, choix manuel du disque dans l'installeur graphique, Wi-Fi pendant l'installation, démarrage BIOS (le menu UEFI a été vérifié).


## 16 décembre 2026 — Claude Code, premier essai sur le PC de Getsugah : écrans qui se chevauchent

Constat (ssh getsugah@192.168.1.5, clé ~/.ssh/kaji_to_sora de Kaji) : DP-1 2560×1440 à 0,0 et DP-2 1920×1080 à 2227,0, donc 333 px de chevauchement et îlot visible sur les deux écrans. Cause : passage du 1440p de 115 % à 100 % ; 2227 = 2560 / 1.15, le second écran n'avait pas été déplacé. Corrigé à chaud (kscreen-doctor output.DP-2.position.2560,0).
Correction du code : DisplayOptions::realign() ; Devices::display() replace tous les écrans bord à bord, dans le même ordre, après un changement de définition ou de zoom, et l'annulation des 15 s rétablit aussi les positions. Test unitaire du cas réel dans devices-test (et second écran à gauche). bash experiments/panel/test-devices.sh réussi. CTest : un échec au premier passage (test non identifié), puis 11 passages à 2/2 ; instabilité à surveiller. sora-session passe en 0.1~preview5.
Autres constats : le 1440p n'offre que 180 Hz au maximum par DP (pas 185) ; secondScreen=all choisi par Getsugah ; copier-coller défaillant dans Kura (pas dans Kotoba).


## 16 décembre 2026 — Claude Code, applications ouvertes dans le dock (retour de Getsugah)

Constat sur son PC : le dock reçoit bien les fenêtres (Kotoba sur chaque écran, Kura) mais n'affichait que les épinglées et les icônes fixes. Ajout dans Minato.qml d'une icône par application ouverte non épinglée (6 au plus), après les épinglées ; chaque dock ne montre que celles de son écran ; clic = activer, ou réduire si active. Applications::entryFor (fiche .desktop d'une fenêtre). Indicateurs des icônes fixes Hako et Musubi reliés aux vraies applications. DockLayout.countFor accepte 12 icônes en plus.
Essais : check.sh complet réussi (rc 0, tous les marqueurs) ; --screens-test réussi avec SORA_DOCK_ICONS « avant 6 6 après 6 7 » (Kotoba déplacé sur le second écran). sora-session 0.1~preview6.


## 16 décembre 2026 — Claude Code, décoration Sora absente du paquet (retour de Getsugah)

Constat sur la capture de son PC : barre de titre de Kotoba claire (Breeze) dans une session sombre. Cause : le module org.sora.decoration était facultatif dans package.sh et n'a été mis dans aucun paquet livré (preview4 à preview6, ISO preview4 comprise). package.sh l'exige désormais (SORA_DECORATION_BUILD, ou « aucune » pour un essai). sora-session 0.1~preview7 avec le module et /usr/lib/sora/xdg/kwinrc.
Essais : cmake -S experiments/decoration -B …/deco ; SORA_KOTOBA=<panel> bash experiments/decoration/check.sh …/deco : rc 0, capture de Kotoba avec la barre sombre Sora. Paquet : module et kwinrc présents (dpkg-deb -c). Pas encore vérifié sur le PC de Getsugah.
Kura (Claude Code / Codex) : ces programmes captent la souris et copient par OSC 52, que VTE 0.80 ignore ; copier-coller correct dans un shell simple. Proxy PTY dans Kura proposé, refusé pour le moment (Kotoba suffit).


## 16 décembre 2026 — Claude Code, masquage intelligent du dock (retour de Getsugah : « sans masquage il y a beaucoup de vide »)

Minato.conf autoHide (vrai par défaut), clé autoHide de l'API de session, interrupteur « Masquer automatiquement » dans Musubi 0.5.4 (commit 1b5e8cd de musubi-sora). Dock masqué : zone exclusive 0 au lieu de 84, Minato.qml cache la barre (glissement de 220 ms) quand une fenêtre non réduite de l'écran touche sa zone ; Outputs::shape réduit la région d'entrée à 2 px en bas (QWindow::setMask) ; retour au survol, 600 ms de délai au départ ; visible avec la grille ou le menu de session. Grille des applications : marge basse 92 px quand le dock ne réserve plus de place. Champ reduced (fenêtre réduite) ajouté au snapshot (nom choisi pour garder l'ordre des clés attendu par check.sh). check.sh : scripts KWin chargés sous un nom unique (un même nom rechargé échouait).
Essais : --screens-test rc 0 : SORA_DOCK_HIDE « bas False/False True/True haut False/False False/False » (seul le dock du second écran se cache, masque d'entrée actif), SORA_DOCK_MAXIMIZED bas 1000 (fenêtre agrandie jusqu'au bord). check.sh complet rc 0, tous les marqueurs. cargo test musubi-gtk : 11 réussis. Non essayé : le retour du dock au pointeur (pas de pointeur simulé dans KWin virtuel). sora-session 0.1~preview8 et musubi 0.5.4 copiés sur le PC de Getsugah, pas encore installés.


## 16 décembre 2026 — Claude Code, glisser de Hako vers les autres applications (retour de Getsugah)

Constat : un fichier glissé depuis Hako s'arrêtait au bord de la fenêtre (glisser QML interne seulement). Hako::dragOut : quand le glisser sort de la fenêtre, Hako.qml annule le glisser interne et lance un QDrag système (text/uri-list + texte), exécuté hors du gestionnaire QML ; dragOutDone remet l'état. Le glisser interne entre dossiers est inchangé.
Nouvel outil d'essai sora-pointer (experiments/panel/pointer.cpp, compilé si libei-dev est présent ; libei-dev installé sur Kaji) : pointeur simulé par l'interface EIS de KWin (org.kde.KWin.EIS.RemoteDesktop.connectToEIS), commandes move/down/up/wait sur stdin. Réutilisable pour le retour du dock au pointeur (pas encore fait).
check.sh : essai SORA_DRAG_OUT_OK (note.txt glissé d'une fenêtre Hako vers Kotoba lancé sur « cat > dropped » ; Kotoba reçoit le chemin), fenêtres de l'essai refermées ensuite.
Essais : check.sh complet rc 0, tous les marqueurs dont SORA_DRAG_OUT_OK. CTest : premier passage en échec, test hako cette fois identifié (LastTestsFailed.log : hako), puis 8 passages à 2/2 ; instabilité de hako-test à examiner. sora-session 0.1~preview9 copié sur le PC de Getsugah, pas encore installé.
Question de Getsugah sur les applications KDE du lanceur : kwin-common recommande plasma-desktop et lxqt-policykit dépend de lxqt-session ; l'installation avec les Recommends a tiré environ 850 paquets (Plasma, Discover, KDE Connect, PCManFM-Qt…). Proposé : installer-sora.sh sans Recommends avec liste explicite (à valider en VM), puis nettoyage ciblé simulé sur son PC. En attente de sa réponse.


## 16 décembre 2026 — Claude Code, nettoyage du PC de Getsugah et Steam dans Musubi

Nettoyage : ~/nettoyage-sora.sh écrit sur son PC (apt-get install --autoremove --purge, garde xdg-desktop-portal(-gtk), Spectacle, curseurs Breeze, git, rsync, fwupd, gvfs-fuse, smartmontools, GStreamer good, Blueman ; retire plasma-desktop, plasma-workspace, Discover, KDE Connect, systemsettings, LXQt applications, Zutty, XScreenSaver…). Simulation : 445 paquets ; aucun programme retiré appelé par Sora hors blueman-manager (gardé). Lancé par Getsugah : plasma-desktop retiré, 1324 paquets installés, session Sora en marche, aucun service système en échec. mako.service utilisateur en échec (« Failed to acquire service name ») : Sora lance déjà mako, doublon sans effet, antérieur au nettoyage ; à régler. Reste à faire : installer-sora.sh sans Recommends (liste explicite) et ISO, à valider en VM.
Musubi 0.5.5 (commit 2571b00 de musubi-sora) : Jeux → Installer Steam passe sur Debian par steam-installer (section contrib via le code de kudo/sources.rs, dpkg --add-architecture i386, apt-get update, installation) ; Flatpak conservé ailleurs ; Steam en /usr/games détecté. Essai : chroot mmdebstrap trixie (main seul, /proc /sys /dev montés) : rc 0, sources.list « main contrib », i386, steam-installer et steam-libs-i386 installés, steam.desktop présent, état « Déjà installé ». Premier essai sans /dev monté : échec de passwd propre au chroot. Paquet copié sur le PC, pas encore installé.


## 16 décembre 2026 — Claude Code, essai Sora sur Plasma (sora-plasma)

Demande de Getsugah : comparer Sora à un Plasma scripté façon Sora. Dossier plasma/ (voir plasma/README.md) : thème global org.sora.desktop, couleurs KDE Sora, fond rendu en PNG, logo, Kiosk, paquet sora-plasma 0.1~essai1 (dépend de sora-session pour la décoration, Hako, Kotoba et Musubi).
Essais : chroot /var/tmp/plasma-chroot (mmdebstrap trixie, plasma-desktop sans Recommends) ; cage sans écran + kwin_wayland imbriqué + plasmashell ; captures : fond Sora, panneaux sombres, police Inter, décoration Sora sur Kotoba, menu Kickoff aux couleurs Sora, fenêtre agrandie sous l'îlot. Limites : deux îlots en haut impossibles à aligner (empilement Layer Shell) → menu Sora dans le dock ; masquage du dock non vérifiable ici (PlasmaWindowManagement refusé à plasmashell dans l'environnement d'essai) ; zone de notification vide (pas de services). Sur le PC de Getsugah : installation simulée, 137 paquets sans Recommends ; sora-plasma-essai1.deb copié, rien d'installé.



## 17 décembre 2026 — Claude Code, essai sora-plasma abandonné

Getsugah juge le résultat sur captures : « un mauvais dessin de monsieur patate ». Décision consignée dans docs/DECISIONS.md : Sora reste un shell propre sur KWin. Dossier plasma/ conservé comme trace, sans suite ; sora-plasma-essai1.deb retiré du PC (rien n'y avait été installé). Prochaines tâches : installeur sans Recommends (liste explicite, validation par installation complète en VM), double lancement de mako.


## 17 décembre 2026 — Claude Code, touche Super seule (preview10)

Constat de Getsugah : Super seul sans effet. Cause : rien ne reliait Super à la vue des fenêtres ; seul le clic en haut à gauche l'ouvrait. KWin 6.3 n'a plus de clé [ModifierOnlyShortcuts] dans kwinrc (essayée d'abord, sans effet, vérifié dans les sources v6.3.6) : la touche Meta seule est un raccourci global ordinaire de KGlobalAccel, déclenché au relâchement sans autre touche.
Modifications : launcher.js déclare SoraOverview = « Meta » ; le bureau expose org.sora.Probe /Overview org.sora.Overview.toggle (experiments/panel/main.cpp), qui ouvre la vue ou la ferme si soraoverview est actif (Desktop::toggleOverview, desktop.h) ; sora-pointer accepte press/release meta, a, escape (clavier EIS) ; check.sh : SORA_SUPER_OK (action D-Bus dans les deux sens, Super ouvre, Super referme, Super+A ouvre la grille sans la vue).
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0, tous les marqueurs (ZEN … SUPER, DRAG_OUT, POWER, KEYBOARD, CLOCK, NOTIFICATIONS, LOCK) ; captures super.png (vue des fenêtres) et super-a.png (grille seule) vérifiées. Sur le PC : ~/.config/kglobalshortcutsrc sans Meta seul attribué (aucun conflit). Paquet SORA_DECORATION_BUILD=…/deco bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA …/p10 : sora-session 0.1~preview10, copié sur le PC (~/sora-session-preview10.deb), pas encore installé. Non vérifié : vrai clavier sur le PC.


## 17 décembre 2026 — Claude Code, vue des fenêtres à la GNOME (preview11, preview12)

Demande de Getsugah : « le même effet que GNOME avec la touche Super ».
- Super seul : déclaré dans launcher.js (raccourci KGlobalAccel « Meta ») ; le script lit activeEffects et charge soraoverview s'il n'est pas affiché ; affichée, la vue reçoit Super elle-même (Keys.onReleased) et se referme en animant. L'objet D-Bus /Overview du bureau du commit e5ae0a5 devient org.sora.Overview.shown(bool), appelé par l'effet.
- experiments/overview/contents/ui/main.qml : mode par défaut « mosaïque » : ExpoLayout/ExpoCell de org.kde.kwin.private.effects (placement naturel de KWin, sans les QML Plasma de WindowHeap), partialActivationFactor animé 0→1 (260 ms) puis 1→0 (220 ms) : les fenêtres glissent de leur place réelle ; fond assombri ; titre sous chaque fenêtre, cadre au survol, bouton fermer ; champ « Tapez pour rechercher une application » ; une frappe appelle org.sora.Applications.find(texte) (nouvelle méthode, grille ouverte avec le texte) ; Tab/flèches/Entrée ; clic dans le vide, Échap ou Super ferment. Un écran ne montre que ses fenêtres, son fond, son îlot et son dock (bug multi-écran corrigé, vu sur le PC). L'ancien écran de dispositions devient le mode « Disposer les fenêtres » (bouton, 2 à 4 fenêtres) ; les pilotes d'essai l'activent avec deux fenêtres.
- Dock : Minato le montre pendant la vue (desktop.overview).
- sora-pointer : touches tab et enter.
Essais Kaji : bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0 (SORA_SUPER_OK : Super ouvre, Super referme, bureau informé, frappe « a » → grille ouverte avec « a », Tab+Entrée active, Super+A grille seule) ; --screens-test rc 0 ; experiments/overview/check.sh rc 0 ; captures super.png et super-recherche.png vérifiées.
Essais sur le PC (session ouverte, sans déconnexion) : sora-session 0.1~preview12 et libei1 installés (sudo) ; script sora-launcher rechargé ; Super par sora-pointer : vue ouverte puis refermée ; nouvelle vue chargée sous un identifiant d'essai (KWin garde en cache le QML déjà chargé) : deux écrans corrects, Tab sélectionne. Copie d'essai retirée de ~/.local/share/kwin. Non vérifié sur le PC : dock pendant la vue et frappe vers la grille (le bureau en mémoire est l'ancien ; actif à la prochaine connexion), vrai clavier et souris.


## 17 décembre 2026 — Claude Code, applications KDE aux couleurs de Sora (preview13)

Constat de Getsugah : bulles système, polkit et fenêtres KDE blancs. Sur le PC : aucun kdeglobals (KF6 prend Breeze clair) ; l'agent polkit qui tourne (lxqt-policykit-agent) est sombre (fenêtre affichée par pkcheck --allow-user-interaction sur le processus du bureau, capturée) : le polkit blanc vu par Getsugah venait sans doute de l'agent KDE d'avant le nettoyage.
Modifications : schémas SoraSombre/SoraClair déplacés de plasma/ vers scripts/kvm/share/color-schemes (plasma/build-deb.sh suit) ; paquet : /usr/share/color-schemes/Sora*.colors et /usr/lib/sora/xdg/kdeglobals (Sora sombre, session seulement) ; bureau : followKde (settings.h) écrit les couleurs SoraClair dans ~/.config/kdeglobals en clair et les retire en sombre, au démarrage et à chaque bascule, sans toucher aux autres réglages ni à un schéma non Sora.
Essais : check.sh rc 0, tous les marqueurs ; SORA_THEME_OK vérifie kdeglobals (clair : ColorScheme=SoraClair, [Colors:Window], SingleClick conservé ; sombre : couleurs retirées). PC : sora-session 0.1~preview13 installé ; Spectacle lancé avec l'environnement de la session : interface sombre (capture). Fenêtre polkit de l'essai refermée (closeWindow), Spectacle arrêté. Non vérifié : bascule claire sur le PC (le bureau en mémoire est l'ancien), « bulles système » à préciser.


## 17 décembre 2026 — Claude Code, mako lancé une seule fois (preview14)

Getsugah confirme que les « bulles système » blanches étaient les infobulles (corrigées par kdeglobals, preview13). Décision : les applications KDE installées par l'installeur seront traitées avec la vraie ISO installable.
mako : mako.service (paquet Debian, WantedBy=graphical-session.target) démarrait avec sora-session.target, et start-desktop lançait aussi mako ; le service échouait (« Failed to acquire service name »). start-desktop demande désormais systemctl --user start mako.service et ne lance mako lui-même qu'en cas d'échec.
Essais : bash -n ; paquet sora-session 0.1~preview14 installé sur le PC. Non vérifié : effet réel, à la prochaine connexion de Getsugah (attendu : mako.service actif, un seul processus mako). Le banc check.sh lance son propre mako et ne couvre pas start-desktop.

## 17 décembre 2026 — Claude Code, menu du clic droit dans le dock (preview15)

Demande de Getsugah : avancer sur le cahier des charges (bureaux virtuels laissés de côté) ; choix du point 1, le dock contextuel (docs/EVOLUTIONS.md §8).
Modifications : experiments/panel/dockmenu.h (état du menu partagé entre les docks et la surface du menu ; /DockMenuTest en essai) ; Applications::actionsFor, startAction, isPinned (Desktop Actions par GIO, même environnement de lancement que start) ; main.cpp : surface Layer Shell « sora-dock-menu » plein écran transparente en couche Overlay, clavier exclusif, refermée par la grille, la session, le son, Zen et la vue Super ; experiments/desktop/DockMenu.qml (titre, actions, fenêtres si plusieurs, épingler/retirer, fermer ; flèches/Tab, Entrée, Échap, clic extérieur) ; Minato.qml : un seul gestionnaire de clic droit qui trouve l'icône sous le pointeur (grille, session et fond du dock : réglages Musubi comme avant), dock gardé visible pendant le menu ; actions « Nouvelle fenêtre » et « Téléchargements » (sh -c avec xdg-user-dir) dans org.sora.Hako.desktop ; sora-pointer : rdown/rup (bouton droit) et touche down.
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; ctest 2/2 ; bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0, tous les marqueurs dont SORA_DOCK_MENU_OK (clic droit réel par EIS sur une application d'essai épinglée : actions lues, Entrée lance la première, clic extérieur ferme, flèches puis Entrée retirent du dock ; clic droit sur Hako : actions Nouvelle fenêtre et Téléchargements, fenêtre listée, pas d'épinglage) ; captures menu-dock.png et menu-dock-hako.png vérifiées ; --screens-test rc 0. Un passage intermédiaire a échoué parce que l'essai mesurait le dock avant son rétrécissement : mesure refaite avant chaque clic. Action Téléchargements essayée par GLib (Gio.DesktopAppInfo.launch_action) : la ligne sh -c est bien interprétée ; xdg-user-dir présent sur le PC (~/Téléchargements), absent de Kaji.
PC : sora-session 0.1~preview15 installé (sudo) ; preview14.deb retiré. Session pas encore relancée par Getsugah (mako.service toujours en échec dans la session ouverte avant preview14). Non vérifié sur le PC : le menu lui-même, actif à la prochaine connexion. Firefox ESR de Debian ne déclare aucune action rapide sur le PC (seuls Spectacle et Mousepad en ont).

## 17 décembre 2026 — Claude Code, dispositions depuis la fenêtre (preview16)

Demande de Getsugah : point 2 du cahier des charges, tiling depuis la fenêtre. Décision consignée dans docs/DECISIONS.md (tuilage rapide natif de KWin, raccourcis Super+flèches de KWin conservés).
Constat : Super+← / → / ↑ / ↓ et Super+Page préc. sont déjà actifs sur le PC (raccourcis par défaut de KWin, ~/.config/kglobalshortcutsrc).
Modifications : décoration (soradecoration.cpp/.h, lien Qt6::DBus) : pointeur posé 450 ms sur agrandir → org.sora.Probe /Snap org.sora.Snap.offer, withdraw au départ ou au clic. Shell : experiments/panel/snap.h (offer lance un script KWin éphémère qui renvoie « x y identifiant » de la fenêtre sous le pointeur ; apply(zone) active la fenêtre et appelle slotWindowQuickTile<zone> ou setMaximize ; fermeture différée de 400 ms, keep() quand le pointeur entre dans le menu) ; surface Layer Shell « sora-snap » (Overlay, sans clavier, ancrée en haut à gauche, marges depuis le bord de l'écran sous le pointeur) ; experiments/desktop/SnapMenu.qml (vignettes moitiés, quarts, agrandie ; nom de la zone et raccourci). sora-pointer : touches up, left, right.
Piège KWin trouvé dans le source 6.3.6 (scripting.cpp) : loadScript numérote par scripts.size(), donc après un unloadScript le nouveau script reçoit le numéro (et le chemin /Scripting/Script<n>) d'un script existant ; run sur ce chemin relance l'ancien. snap.h utilise un nom neuf à chaque appel et Scripting.start() ; la fonction script de check.sh appelle aussi start().
Essais : cmake --build ; ctest 2/2 ; check.sh rc 0, tous les marqueurs dont SORA_SNAP_OK (offer → menu sur Kagami, clic simulé sur « Moitié gauche » → 0 56 640 664 ; Super+→ → 640 56 640 664 ; Super+↑ → 640 56 640 304 ; « Agrandir » par le menu → 0 56 1280 664 ; withdraw ferme) ; capture dispositions.png vérifiée ; --screens-test rc 0 ; SORA_POINTER=…/sora-pointer bash experiments/decoration/check.sh …/deco : « offer 1, withdraw 1 » au survol réel du bouton agrandir. Durée maximale de la session d'essai portée de 100 à 150 s (250 avec Wi-Fi/Bluetooth) : le passage précédent était coupé pendant le test du verrouillage. Le test du menu du dock mesure désormais le dock jusqu'à stabilité (échec intermittent vu une fois).
PC : sora-session 0.1~preview16 installé (sudo). Non vérifié sur le PC : tout cela n'agit qu'à la prochaine connexion (décoration chargée par KWin au démarrage). Les applications GTK/libadwaita à décoration propre n'ont pas le menu au survol.

## 17 décembre 2026 — Claude Code, historique du presse-papiers Super+V (preview17)

Demande de Getsugah : point suivant du cahier des charges (docs/EVOLUTIONS.md §8, Super+V). Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/panel/clipboard.h/.cpp (wlr-data-control v2 par QtWaylandClient, protocole copié depuis le source de KWin dans experiments/panel/protocols ; lecture des offres hors du fil principal avec plafond 1 Mio texte / 16 Mio image et 3 s d'inactivité ; texte, image/png, text/uri-list ; x-kde-passwordManagerHint ignoré ; doublons remontés ; 50 non épinglés ; épinglés en JSON 600 ; reprise de la sélection quand elle devient vide ; SIGPIPE ignoré) ; CMakeLists : Qt6::WaylandClient, langage C pour le code du protocole généré par qt6_generate_wayland_protocol_client_sources (sans C, les interfaces n'étaient pas compilées) ; main.cpp : /Clipboard (D-Bus) et surface « sora-clipboard » (Overlay, clavier exclusif, centrée) ; experiments/desktop/ClipboardPanel.qml ; launcher.js : raccourci Meta+V ; sora-pointer : touche v ; paquet : dépendance libqt6waylandclient6. wl-clipboard installé sur Kaji pour les essais seulement (absent du paquet).
Essais : cmake --build ; ctest 2/2 ; check.sh rc 0, tous les marqueurs dont SORA_CLIPBOARD_OK (wl-copy texte ×2, image PNG 40×20, fichier en uri-list ; Super+V par clavier simulé ouvre le panneau ; flèche + Entrée remet l'image : wl-paste --list-types image/png ; copy(id) remet « Premier texte » et le remonte ; wl-copy tué → wl-paste rend encore le texte ; épinglage écrit presse-papiers.json en 600 ; x-kde-passwordManagerHint non retenu ; rien pendant la pause ; clear garde l'épinglé) ; capture presse-papiers.png vérifiée (hauteur ensuite réduite pour ne plus toucher le dock sur un écran de 720 px) ; --screens-test rc 0.
PC : sora-session 0.1~preview17 installé (sudo). Non vérifié sur le PC (actif à la prochaine connexion) ; non essayé : vraies applications GTK/Qt/Firefox comme sources, KeePassXC.

## 17 décembre 2026 — Claude Code, centre de contrôle dans l'îlot (preview18)

Demande de Getsugah : point suivant du cahier des charges (docs/EVOLUTIONS.md §8, îlots en centre de contrôle), à faire pendant son absence. Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/panel/controlcenter.h (org.sora.ControlCenter sur /ControlCenter : open, page « » / wifi / bluetooth / son, état lu par SessionSettings::Request comme Musubi, relecture des appareils toutes les 6 s pendant l'ouverture, recherche Wi-Fi différée après la lecture en cours ; lecture en cours MPRIS par D-Bus avec PropertiesChanged et NameOwnerChanged ; luminosité /sys/class/backlight + logind SetBrightness, SORA_BACKLIGHT_DIR pour les essais ; describe pour les essais) ; status.h : setVolume (seule la dernière position attend, réactive le son), SORA_VOLUME_TEST ; audiodevices.h : état d'ouverture retiré (page Son du centre) ; experiments/desktop/ControlCenter.qml (tuiles, curseurs, profils, carte média, pages Wi-Fi avec mot de passe en ligne, Bluetooth, Son) remplace SoundMenu.qml (supprimé) ; main.cpp : surface « sora-control » plein écran transparente (Overlay, clavier exclusif), fermée par la grille, la session, le menu du dock, Super+V, Zen et la vue Super ; Top.qml : icônes réseau et son ouvrent le centre ; icônes ajoutées à render-icons.py (bluetooth, notifications-disabled, display-brightness, media-*, go-previous, pan-end, power-profile). Banc : fake-mpris (lecteur MPRIS en Python/Gio), fake-wpctl, fake-nmcli (copié dans le PATH le temps de l'essai), faux rétroéclairage ; mesure du dock dans le test du menu du dock : attend aussi le changement de largeur après le retrait (échec vu une fois de plus).
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; ctest 2/2 ; bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0, tous les marqueurs dont SORA_SOUND_OK (page Son, choix sortie et micro, la grille ferme le centre) et SORA_CONTROL_OK (lecteur MPRIS : titre, artistes, lecture ; PlayPause → en pause, Next → « Ciel clair », commande inconnue refusée, lecteur arrêté → carte retirée ; luminosité 128/255 lue 50 %, réglée à 40 % → 102 écrit ; ne pas déranger → makoctl mode do-not-disturb puis retiré ; clic réel sur l'icône réseau de l'îlot ouvre, clic à côté ferme ; clic réel aux trois quarts du curseur de volume → 78 %, clic sur l'icône → son coupé ; page Wi-Fi : « Maison » enregistré, « Café de la gare » et « Voisins » proches, connexion à « Maison », clic réel sur la tuile Wi-Fi → nmcli radio wifi off ; Échap page Son → principale → fermé) ; --screens-test rc 0 ; captures centre-controle.png, centre-controle-volume.png, centre-controle-wifi.png, centre-controle-wifi-tuile.png, son.png vérifiées. Paquet sora-session 0.1~preview18 (SORA_DECORATION_BUILD=…/deco bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA …/p18).
PC : Wi-Fi présent mais inutilisé (Ethernet branché), Bluetooth hci0, profils performance/équilibré/économie, pas de rétroéclairage (curseur de luminosité absent, normal sur un PC fixe). sora-session 0.1~preview18 installé (sudo), preview17.deb retiré. Non vérifié : sur le PC (actif à la prochaine connexion), vrai Bluetooth (page non affichée sur Kaji, sans adaptateur), mot de passe Wi-Fi saisi au clavier, vrai lecteur (Firefox, mpv), vrai wpctl, logind SetBrightness, thème clair du panneau.

## 17 décembre 2026 — Claude Code, Hoshi, recherche universelle (preview19)

Demande de Getsugah : dernier point du cahier des charges (docs/EVOLUTIONS.md §8, Hoshi), à poursuivre pendant son absence. Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/panel/hoshicalc.h (calculatrice par descente récursive, profondeur bornée, sans moteur JavaScript ; conversions longueur, masse, volume, données, durée, vitesse, température ; affichage français sans séparateur) et hoshi-test.cpp (ctest « hoshi », 30 cas) ; experiments/panel/hoshi.h/.cpp (org.sora.Hoshi sur /Hoshi : toggle, show, close, query, activate, describe ; sections Calcul, Conversion, Applications, Actions et Réglages dès deux lettres, Fichiers dès deux lettres ; fichiers relus en arrière-plan à l'ouverture, au plus une fois par minute, dossier personnel au premier niveau et dossiers XDG usuels sur cinq niveaux, 40 000 entrées au plus ; seconde validation pour se déconnecter, redémarrer, éteindre) ; Applications::match (tri : début du nom, début d'un mot, reste), openUri (application par défaut, hors rôle Layer Shell), find émet findRequested (la frappe dans la vue Super ouvre Hoshi) ; Clipboard::copyText ; Desktop::systemAction (menu de session et Hoshi ; ajout de la veille) ; experiments/desktop/Hoshi.qml (surface « sora-hoshi » plein écran transparente, Overlay, clavier exclusif) ; launcher.js : Meta+Space ; icône system-search ; sora-pointer : toutes les lettres (positions QWERTY) et espace. Objet Hoshi créé avant les vues (détruit après elles : sinon TypeError à la fermeture, relevé par le banc).
Essais : cmake --build ; ctest 3/3 ; check.sh rc 0 (trois passages sur quatre ; l'échec intermittent du menu du dock, déjà vu, est revenu une fois : la largeur du dock reste 463 après le retrait de l'épingle ; une capture echec-menu-hako.png est désormais prise dans ce cas), tous les marqueurs dont SORA_SUPER_OK (frappe dans la vue → Hoshi ouvert avec « a », grille fermée) et SORA_HOSHI_OK (Super+Espace au clavier simulé ouvre ; frappe réelle « fire » → Firefox ESR en tête ; « 2+3*4 » → « = 14 », Entrée → wl-paste rend 14 ; « 10 km en mi » → 6,21371192237 ; « rapport » → Rapport annuel 2026.odt dans ~/Documents ; « feuille » → ~/Documents/Projets ; « wifi » → Connexions ; « sombre » → Passer au thème clair ; « éteindre » : première validation demande confirmation, seconde lance l'action (sans effet hors vraie session) ; aucun résultat pour « zzzqqq » ; Échap ferme) ; --screens-test rc 0 ; captures hoshi-application.png, hoshi-confirmation.png, super-recherche.png vérifiées. Paquet sora-session 0.1~preview19 installé sur le PC (sudo), preview18.deb retiré.
Non vérifié : sur le PC (actif à la prochaine connexion, raccourci compris), ouverture réelle d'un fichier par son application, temps de parcours sur un gros dossier personnel. Connexions Kura non faites (coffre chiffré, interface à ajouter dans Kura).

## 17 décembre 2026 — Infobulles des îlots aux couleurs Sora (preview20)

Retour de Getsugah après reconnexion sur le PC (preview19) : vue Super, menu du dock, dispositions, Super+V, centre de contrôle et Hoshi fonctionnent ; seules les infobulles des boutons de l'îlot (accès rapide) restaient blanches.
Cause : ToolTip attaché du style Basic (fond blanc). Une infobulle en fenêtre propre (popupType Window) est refusée par LayerShellQt (« Cannot attach popup of unknown type ») ; la surface des îlots ne faisait que 56 px, l'infobulle n'avait pas la place en dessous.
Modifications : experiments/desktop/Top.qml (ToolTip propre : fond S.Theme.menu, bordure menuBorder, texte Inter 12, sous le bouton, aligné à droite ; surface portée à 88 px, zone exclusive inchangée à 56 px, masque d'entrée inchangé : la bande ajoutée est transparente et laisse passer les clics) ; experiments/overview/contents/ui/main.qml (topInset = min(hauteur de la surface, 56) pour les dispositions ; vignette des îlots à la hauteur réelle) ; check.sh (hauteur attendue 88, capture infobulle-ilot.png au survol du bouton Zen) ; package.sh preview20.
Essais : cmake --build ; ctest 3/3 ; check.sh rc 0, 21 marqueurs, dispositions toujours à 0,56 (SORA_APPLIED inchangé) ; --screens-test rc 0 ; capture infobulle-ilot.png vérifiée (infobulle sombre, texte lisible, sous l'îlot). sora-session 0.1~preview20 installé sur le PC (sudo apt-get), preview19.deb retiré.
Non vérifié : sur le PC (actif à la prochaine connexion) ; thème clair de l'infobulle (fond blanc du thème clair, texte sombre, non capturé).

## 17 décembre 2026 — Boutons réduire et agrandir des applications GTK (preview21)

Demande de Getsugah : réduire, redimensionner, agrandir sur les fenêtres. La décoration Sora (applications Qt et X11) avait déjà réduire, agrandir, fermer ; les applications GTK à décoration propre (Firefox, Musubi…) suivaient le défaut GNOME, fermer seul (gsettings org.gnome.desktop.wm.preferences button-layout = 'appmenu:close', relevé sur le PC ; portail xdg-desktop-portal-gtk actif).
Modifications : experiments/panel/settings.h (gtkButtons, au démarrage du shell : lecture asynchrone du réglage, remplacé par 'appmenu:minimize,maximize,close' seulement s'il vaut 'appmenu:close' ou ':close' ; un choix personnel est conservé) ; check.sh (contrôle du réglage avant SORA_THEME_OK) ; package.sh preview21.
Essais : cmake --build ; check.sh rc 0, 21 marqueurs, « boutons gtk : 'appmenu:minimize,maximize,close' » ; capture musubi-clair.png : Musubi (GTK4) affiche réduire, agrandir, fermer. sora-session 0.1~preview21 installé sur le PC ; réglage appliqué aussi tout de suite à la session ouverte (gsettings set, relu : 'appmenu:minimize,maximize,close').
Non vérifié : affichage sur le PC (Firefox et Musubi ouverts doivent le prendre à chaud) ; Firefox n'affiche ces boutons que si sa barre de titre est celle de Firefox (« Barre de titre » décochée dans Personnaliser).

## 17 décembre 2026 — Fond d'écran : galerie dans Musubi, dossier Images/Fonds d'écran (preview22)

Demande de Getsugah : choisir le fond d'écran depuis Musubi (dossier caché ou choix de dossier ?). Retenu avec son accord : un dossier visible, Images/Fonds d'écran (dossier XDG des images + « Fonds d'écran »), créé par le shell au démarrage ; galerie de vignettes dans Musubi ; « Ajouter une image… » copie l'image dans ce dossier. Décision consignée dans docs/DECISIONS.md.
Modifications Sora : experiments/panel/settings.h (wallpaperDir, wallpapers : images du dossier par nom, 200 au plus, extensions jpg/jpeg/png/webp/avif/jxl/bmp/gif/tif/tiff ; scenePreviews : vignettes des paysages par XDG_DATA_DIRS sora/wallpapers/*.png ; Request « wallpaper » accepte un chemin d'image lisible, « addWallpaper » copie dans le dossier, nom suffixé « (2) » si un autre fichier porte ce nom, aucune copie si le même fichier, de même taille, y est déjà ; état « read » enrichi de wallpaperDir, wallpapers, scenes) ; scripts/kvm/share/sora/wallpapers/{night,dawn,slate}.png (320×180, rendus de design/maquettes/Landscape.qml par qmltestrunner hors écran) installés dans /usr/share/sora/wallpapers ; check.sh (copie des vignettes, bloc SORA_WALLPAPER_OK, capture musubi-fonds.png) ; package.sh preview22.
Modifications Musubi (dépôt musubi-sora) : crates/musubi-gtk/src/sora.rs (groupe « Fond d’écran » : FlowBox de vignettes 208×117 recadrées au centre, décodées hors du fil de l'interface par gdk-pixbuf, orientation EXIF appliquée, cache par chemin et date ; sélection soulignée ; boutons « Ajouter une image… » (FileDialog filtré image/*, ouvert dans Images) et « Ouvrir le dossier » (FileLauncher) ; ancien menu déroulant et mention de Hako retirés) ; sora.css (wallpaper-tile).
Essais : cmake --build ; cargo build sans avertissement ; cargo test (toutes suites ok) ; check.sh rc 0, 22 marqueurs dont SORA_WALLPAPER_OK (dossier « Fonds d'écran » créé ; ajout de desktop.png copié et choisi ; second ajout sans doublon ; liste triée aube.png, desktop.png ; choix d'une image du dossier par Request ; check.sh refusé avec message, fond inchangé) ; capture musubi-fonds.png vérifiée (trois paysages, images, portrait recadré, sélection). sora-session 0.1~preview22 installé sur le PC (premier essai resté en preview21 : ligne de version décalée, corrigé).
Non vérifié : sur le PC (le shell en cours est l'ancien : la page Bureau de Musubi ne fonctionnera qu'après reconnexion) ; sélecteur de fichiers réel ; « Ouvrir le dossier » réel ; écrans HiDPI (vignettes en 1×).

## 17 décembre 2026 — Incident sur le PC : saisie impossible à l'écran de connexion après déconnexion

Retour de Getsugah : après la déconnexion (pour activer preview22), impossible de taper son identifiant à l'écran de connexion (« que des symboles »), redémarrage forcé, puis erreurs USB au démarrage.
Constat (journalctl -b -1, sudo, sur le PC) : déconnexion normale à 19:43:51 (sora-session.target arrêtée, session PAM fermée) ; agreety relancé sur tty7 ; à 19:43:57 greetd refuse la réponse : « protocol error: invalid type: string "\u{1b}G\u{1b}E\u{1b}T\u{1b}S\u{1b}U\u{1b}G\u{1b}A\u{1b}H\u{1b}" ». Chaque touche arrive précédée d'Échap et en majuscule : la console texte croit Alt enfoncé (et Maj ou Verr. Maj). Cause d'origine non établie (aucun raccourci Alt dans la déconnexion de Sora, qui ferme le shell puis KWin ; une seule occurrence relevée dans le journal), non reproduite.
USB : « usb 1-5: device descriptor read/64, error -110 » au démarrage = clé USB LogiLink « UDisk », lente à répondre, reconnue ensuite (lsusb) ; sans gravité. Journal « uncleanly shut down » : conséquence du redémarrage forcé.
Nouvelle session vérifiée par ssh : preview22 actif, ~/Images/Fonds d'écran créé, vignettes des paysages trouvées dans /usr/share/sora/wallpapers, boutons GTK conservés.
Contournement si cela se reproduit : appuyer puis relâcher chaque Alt et chaque Maj (et vérifier Verr. Maj), ou Ctrl+Alt+F2 puis Ctrl+Alt+F7. Correction durable proposée : écran de connexion graphique à la place d'agreety (en attente de l'accord de Getsugah).

## 17 décembre 2026 — Écran de connexion graphique (sora-greeter, preview23)

Demande de Getsugah après l'incident de saisie à l'écran texte : écran de connexion graphique. Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/greeter/greeter.cpp (sora-greeter : client greetd, protocole JSON longueur native + corps sur GREETD_SOCK ; create_session → réponse au mot de passe → start_session de /usr/bin/sora-session ; erreur d'authentification → cancel_session et « Mot de passe incorrect. » ; messages PAM info/erreur acquittés ; seconde invite (2FA) refusée proprement ; comptes UID 1000–59999 avec shell de connexion ; Redémarrer/Éteindre par logind ; écrans en coordonnées de la fenêtre, carte sur l'écran principal ; code 3 si l'interface ne charge pas) ; Greeter.qml (paysage par écran, heure, date, initiale, nom, flèches si plusieurs comptes, champ identifiant si aucun compte, mot de passe, Se connecter, Redémarrer, Éteindre) ; sora-greeter-session (lanceur greetd : clavier de /etc/default/keyboard, langue de /etc/default/locale, cage -s -m extend, messages dans journalctl -t sora-greeter ; sans code 0, retour à agreety avec une ligne d'explication) ; fake-greetd et check.sh (essai cage sans écran + wtype) ; CMake : cible sora-greeter ; package.sh preview23 (sora-greeter, Greeter.qml, lanceur ; dépendance cage) ; installer-sora.sh (cage, config greetd sur le lanceur) ; docs/INSTALLATION.md.
Essais : cmake --build ; experiments/greeter/check.sh rc 0, SORA_GREETER_OK (mauvais mot de passe : create_session essai, réponse refusée, cancel_session, pas de start_session ; bon mot de passe : start_session ["/usr/bin/sora-session"], code 0 ; comptes nologin ignorés ; capture erreur.png vérifiée). VM (copie jetable /var/tmp/sora-greeter-vm/vm.qcow2 sur /var/tmp/sora-iso/essai.qcow2, UEFI, virtio-vga, preview23 installé par guestfish --network, mot de passe de test) : écran graphique affiché par le vrai greetd ; mauvais mot de passe → Vérification… puis refus ; bon mot de passe → bureau Sora ; déconnexion au clavier par Hoshi → retour à l'écran graphique → reconnexion réussie ; programme retiré → « Écran de connexion graphique indisponible », invite agreety, connexion texte → bureau Sora ; programme remis → chemin normal revérifié avec le lanceur final. Piège relevé : retirer Greeter.qml ne casse pas l'écran, Qt recharge l'interface depuis son cache QML (~_greetd/.cache/sora-greeter/qmlcache).
PC (sudo) : sora-session 0.1~preview23 installé (cage 0.2.0-2 ajouté), /etc/greetd/config.toml remplacé, ancienne configuration gardée dans /etc/greetd/config.toml.agreety ; greetd non redémarré (la session ouverte en dépend) : actif au prochain redémarrage du PC (une simple déconnexion garde la configuration chargée par greetd au démarrage).
ctest : test hako instable, environ 1 échec sur 20 (hako-test.cpp:328, fichier enregistré par l'envoi Hashi), antérieur, sans rapport ; non corrigé.
Non vérifié : sur le PC (deux écrans : la carte va sur l'écran que cage déclare principal, non maîtrisé ; RX 7800 XT ; clavier latin9 réel ; Redémarrer et Éteindre depuis l'écran de connexion).

## 18 décembre 2026 — Transition connexion → bureau et pavé numérique (preview24)

Retour de Getsugah : redémarrage et connexion parfaits ; la transition affiche quelques secondes le terminal ; souhaite le pavé numérique actif à la connexion et dans le bureau.
Constat sur le PC (journal) : fin de l'écran de connexion 07:52:14,5, session prête 07:52:16,3 ; aucun message de KWin dans le journal (ils allaient sur la console tty7, visible pendant ce temps). Le greeter n'avait pas accès au GPU (« amdgpu_cs_ctx_create2 failed (-13) », _greetd hors des groupes video et render ; rendu logiciel).
Modifications : sora-greeter-session (console vidée et curseur masqué avant cage, curseur rendu au repli agreety) ; Greeter.qml (fondu au noir 300 ms à l'ouverture, sortie à 360 ms ; touches du pavé traduites en chiffres quand Verr. Num est éteint, cage ne sachant pas l'allumer) ; scripts/kvm/sora-session (sortie vers systemd-cat -t sora-session si stderr est un terminal) ; package.sh (/usr/lib/sora/xdg/kcminputrc [Keyboard] NumLock=0, preview24) ; installer-sora.sh (usermod -aG video,render _greetd) ; fake-greetd et check.sh (essai du pavé).
Essais : experiments/greeter/check.sh SORA_GREETER_OK (11 touches du pavé, Verr. Num éteint → « 0123456789. ») ; VM (copie jetable, preview24, _greetd dans video/render) : 40 captures à 0,1 s après le mot de passe : fondu, ~1 s de noir complet, bureau ; aucun texte de console ; dans le bureau, pavé seul dans Hoshi : « 12+3 » → « = 15 » (Verr. Num allumé par KWin).
PC (sudo) : preview24 installé, _greetd ajouté à video et render. Actif à la prochaine connexion (greeter et session relus à chaque lancement ; greetd lui-même inchangé).
Non vérifié : sur le PC ; voyant Verr. Num à l'écran de connexion (reste éteint : chiffres traduits par le greeter, limite de cage) ; rendu GPU du greeter sur le PC.

## 18 décembre 2026 — Menus du dock et des îlots : ouverture sans biais (preview25)

Retour de Getsugah : le menu du clic droit du dock et les panneaux des îlots s'ouvrent et se ferment en biais ; garder l'effet, mais plus propre.
Cause : ces surfaces Layer Shell sont plein écran ; KWin 6.3 donne le type « normal » à toute portée (scope) inconnue (sora-control, sora-dock-menu…), et son effet Échelle (/usr/share/kwin/effects/scale, isScaleWindow : normalWindow || dialog) agrandit alors la surface depuis le centre de l'écran : un menu placé en coin glisse en diagonale. Mesuré dans le banc : script KWin → normalWindow true ; rafale de six captures à l'ouverture du centre de contrôle : panneau plus petit et décalé à la première image.
Modification : experiments/panel/main.cpp, portée « utility » (type utilitaire, ni Échelle ni fondu des menus de KWin) pour le centre de contrôle, le menu du dock, les dispositions, le presse-papiers, Hoshi, la grille d'applications, le menu de session et l'infobulle du dock ; anciens noms gardés en commentaire. Zen inchangé (plein écran centré). L'animation de Sora (fondu et glissement vertical de quelques pixels) reste seule. check.sh : rafale ouverture-1..6.png et SORA_POPUP_TYPE (centre de contrôle utilitaire ; seul le fond reste « normal »). package.sh preview25.
Essais : cmake --build ; check.sh rc 0, 22 marqueurs ; captures ouverture-*.png : panneau à sa taille et à sa place dès la première image ; --screens-test rc 0. sora-session 0.1~preview25 installé sur le PC (sudo).
Non vérifié : sur le PC (actif à la prochaine connexion) ; fermeture image par image (même cause, même correction).

## 18 décembre 2026 — Démarrage graphique : thème GRUB et Plymouth (preview26)

Demande de Getsugah : GRUB graphique et Plymouth (puis mako, paquets KDE au strict minimum, outil de capture d'écran avec vidéo). Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/boot/make-assets.sh (génère les images : paysage de nuit 2560×1440 rendu par qmltestrunner puis assombri, logo, cadres arrondis en neuf morceaux ; polices GRUB Inter 20/26 et Inter Light 40 par grub-mkfont, nommées « Sora Regular N », « Sora Light Regular 40 ») ; experiments/boot/grub/sora/theme.txt (logo, « Sora », menu dans une carte, sélection arrondie, « Démarrage dans %d s ») ; experiments/boot/plymouth/sora (module script : dégradé graphite, logo, trois points qui respirent, invite de mot de passe pour disque chiffré, messages) ; experiments/boot/sora-boot-theme (copie le thème dans /boot/grub/themes/sora, /etc/default/grub.d/sora.cfg : GRUB_THEME, GRUB_GFXMODE=auto, GRUB_TIMEOUT_STYLE=menu, GRUB_GFXPAYLOAD_LINUX=keep, ajout de splash ; Plymouth : thème sora, update-initramfs ; greetd après plymouth-quit ; update-grub) ; package.sh (/usr/share/sora/boot, /usr/lib/sora/sora-boot-theme, preview26) ; installer-sora.sh (paquet plymouth, appel de sora-boot-theme).
Essais VM (copie jetable) : apt-get install plymouth + preview26, sora-boot-theme ; image de test installée par console série (GRUB_TERMINAL=serial ajouté par l'installateur Debian, retiré pour l'essai seulement) ; captures toutes les 0,5 s : menu GRUB graphique, Plymouth (logo, points), ~0,5 s de noir, écran de connexion. Premier essai avec « plymouth quit --retain-splash » : greetd démarre mais ne bascule jamais sur sa console, tty1 reste affichée → option retirée. Retouches : sélection centrée (coins de 10 px, GRUB agrandit la sélection de la taille des coins), carte plus basse.
PC (sudo) : apt-get install --no-install-recommends plymouth (24.004.60-5) et preview26 ; sora-boot-theme : thème trouvé par update-grub, Windows Boot Manager toujours détecté (12 entrées), splash ajouté, initramfs avec amdgpu, ses micrologiciels et le thème (128 Mo, sur la partition système). Actif au prochain démarrage.
Non vérifié : sur le PC (GRUB en 2560×1440 sur deux écrans, Plymouth avec amdgpu, passage Plymouth → écran de connexion) ; écran d'extinction (service plymouth-poweroff vu démarré dans la VM, non capturé) ; invite de mot de passe (pas de disque chiffré).

## 18 décembre 2026 — mako lancé une seule fois (preview27)

Constat sur le PC : mako.service en échec (« Failed to acquire service name ») alors qu'un mako tournait, lancé par activation D-Bus (cgroup dbus.service, fichier fr.emersion.mako.service sans SystemdService=) au premier appel de makoctl par le shell, avant que graphical-session.target ne démarre le service.
Correction : scripts/kvm/start-desktop démarre mako.service avant le shell (Type=dbus, rend la main quand le nom est pris) ; mako n'est lancé directement qu'à défaut de service.
Essai VM : preview27 par dpkg, connexion par l'écran graphique (essai/test), bureau affiché ; journal : un seul « Started mako.service », aucune erreur, aucun autre mako.
PC : preview27 installé (apt=0). Effet à la prochaine connexion, non vérifié sur le PC.

## 18 décembre 2026 — Installateur sans paquets « recommandés » (KDE au strict minimum)

Demande de Getsugah : garder le strict minimum de KDE. installer-sora.sh installe maintenant tout avec --no-install-recommends (système, Sora et Musubi, Snapper) ; les recommandés utiles sont repris explicitement et commentés : son des portables (alsa-ucm-conf, alsa-topology-conf), Wi-Fi (wireless-regdb, micrologiciels Intel/MediaTek/Atheros), systemd-cryptsetup, dnsmasq-base (partage de connexion), usb-modeswitch, vidéo accélérée (mesa-va-drivers, mesa-vdpau-drivers ; intel-media-va-driver et firmware-intel-graphics sur Intel), libavcodec61 (vidéo de Firefox), qt6-svg-plugins, qt6-image-formats-plugins, portail xdg-desktop-portal(-gtk), nm-connection-editor, blueman, gvfs-fuse, bluez-obexd, usbmuxd, pkexec, fonts-noto-core, fonts-noto-cjk, hunspell-fr, outils courants (git, rsync, less, fdisk, e2fsprogs, pciutils, usbutils, zstd, fwupd, smartmontools), libfuse2t64, gstreamer1.0-plugins-good ; NVIDIA : + firmware-nvidia-graphics, nvidia-vulkan-icd.
Mesure (mmdebstrap trixie minbase, simulation apt de la liste de l'installateur + musubi 0.5.5 + sora-session preview27) : 1606 paquets avec les recommandés (plasma-desktop, plasma-workspace, Discover, KDE Connect, systemsettings, kinfocenter, khelpcenter, kwalletmanager, drkonqi, partitionmanager, Spectacle, pcmanfm-qt, lximage-qt, qlipper, qps, Zutty, XScreenSaver, kup-backup, plasma-vault…) ; 851 avec la nouvelle liste. KDE restant : kded6, kio6, kwallet6, plasma-desktoptheme (dépendances obligatoires de KWin), sans aucune application.
Essai réel : ISO d'essai (construire-iso.sh … --essai, /var/tmp/sora-iso2), installation automatique complète en VM UEFI (≈6 min, qemu=0) ; démarrage : Plymouth Sora puis écran de connexion graphique ; connexion essai → bureau Sora ; grille des applications : Advanced Network Configuration, Bluetooth Manager, Firefox ESR, Hako, Kotoba, Mousepad, Musubi, Qt6 Settings, Text Editor Settings ; 1046 paquets (système Debian standard compris) ; erreurs du journal : systemd-ssh-generator (vsock, propre à la VM), obexd sans evolution-data-server (carnet d'adresses Bluetooth, sans effet).
Limite relevée : Hako, Kotoba, nm-connection-editor et qt6ct ont une icône générique (Icon=system-file-manager, utilities-terminal… absentes d'Adwaita 48, thème des applications Qt de Sora). Papirus essayé dans la VM : sans effet (le thème choisi reste Adwaita), retiré. Le PC a le même réglage (icon_theme=Adwaita). À traiter : icônes propres à Hako et Kotoba.
Non fait : retirer du PC les paquets KDE restants du premier essai (kde-spectacle, ksshaskpass, polkit-kde-agent-1, breeze…), à faire une fois l'outil de capture de Sora en place.

## 18 décembre 2026 — Outil de capture d'écran et vidéo : sora-capture (preview28)

Demande de Getsugah : un outil de capture aussi simple que celui de GNOME, avec la vidéo. Décision dans docs/DECISIONS.md.
Fonctionnement : Impr. écran (launcher.js, raccourci SoraCapture) appelle org.sora.Capture.Activate ; le programme est lancé par activation D-Bus (/usr/share/dbus-1/services/org.sora.Capture.service). Calque sur chaque écran (layer-shell, portée utility) avec l'image figée de l'écran (KWin ScreenShot2 CaptureScreen, résolution native) ; modes Sélection (tracer, déplacer, poignées aux coins, dimensions en pixels réels, sélection mémorisée), Écran (celui du pointeur), Fenêtre (fenêtre du dessus par défaut, clic pour en choisir une ; liste par org_kde_plasma_window_management) ; bascule photo/vidéo, pointeur inclus ou non ; déclencheur rond (blanc photo, rouge vidéo) ; Entrée capture, Échap ferme ; touches S, E, F, V, P comme GNOME. Photo : ~/Images/Captures d'écran/Capture d'écran du AAAA-MM-JJ hh-mm-ss.png, copiée dans le presse-papiers (wl-copy), notification « Capture d'écran — Copiée dans le presse-papiers », clic → ouverture. Vidéo : zkde_screencast (stream_region ou stream_window) → PipeWire → KPipeWire (H.264 MP4 de préférence, VA-API si disponible ; sinon VP9 ; sinon le premier proposé), ~/Vidéos/Enregistrements d'écran/ ; pastille « ● 0:12 ■ » en haut à droite, clic ou Impr. écran pour arrêter. Accès réservés de KWin déclarés dans org.sora.Capture.desktop (X-KDE-DBUS-Restricted-Interfaces, X-KDE-Wayland-Interfaces).
Fichiers : experiments/capture/{capture.cpp,Capture.qml,Recording.qml,org.sora.Capture.desktop,check.sh} ; experiments/panel/CMakeLists.txt (cible sora-capture si KPipeWire et PlasmaWaylandProtocols, qt6_generate_wayland_protocol_client_sources) ; experiments/desktop/launcher.js ; scripts/kvm/package.sh (programme, QML, fiche, service D-Bus ; Depends wl-clipboard, libkpipewirerecord6 ; preview28). Kaji : libkpipewire-dev et wl-clipboard installés.
Défauts trouvés et corrigés : lecture du tube de ScreenShot2 sans fin (le message D-Bus gardait une copie du descripteur) ; KWin ne répond plus aux captures quand un client se termine pendant la fermeture de son calque → fin différée de 1,2 s, annulée si Impr. écran rouvre ; mode Fenêtre sans cible tant qu'aucun clic (liste reçue après l'ouverture) → fenêtre du dessus par défaut ; fenêtre visée dessinée au-dessus de la barre → barre au premier plan ; encodeur VP8 choisi par défaut → préférence H.264 puis VP9.
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; bash experiments/capture/check.sh /tmp/tmp.gEWF9DZ2oA → SORA_CAPTURE_OK (sélection 640x360 avec image/png au presse-papiers, écran 1280x720 ; une session KWin imbriquée par capture). Limites de l'emboîtement cage+KWin constatées : KWin cesse parfois de répondre aux captures suivantes, vidéo quasi vide (261 octets), mode Fenêtre sans fenêtres ; d'où l'essai réel en VM.
VM (installation de l'ISO d'essai, /var/tmp/sora-iso2/disque.qcow2, preview28 par dpkg, SSH par clé jetable, touches par le moniteur QEMU) : Impr. écran → calque (capture vérifiée), Entrée → PNG 640x400 + image/png au presse-papiers ; écran 1280x800 ; Échap puis Impr. écran immédiat → capture suivante réussie ; fenêtre Mousepad 640x520 (décoration comprise, fenêtre mise en évidence) ; vidéo de sélection H.264 640x400 4,1 s ; vidéo de fenêtre H.264 640x480 3,2 s (arrêt par Impr. écran, pastille vérifiée sur capture) ; ffprobe sur chaque vidéo.
Essai du bureau : bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA, 3 passages avec le nouveau launcher.js : rc 0, 1, 1 (menu de Hako non ouvert) ; 2 passages avec l'ancien launcher.js : rc 0, 1 (session interrompue après SORA_ZEN_WINDOWS_OK) → instabilité préexistante de l'essai, sans lien avec Impr. écran ; à examiner.
PC : preview28 installé (apt=0), kde-spectacle retiré (purge, il occupait Impr. écran). Impr. écran active à la prochaine connexion (launcher.js). Non vérifié sur le PC : capture sur deux écrans 2560×1440, encodage matériel VA-API (mesa-va-drivers présent), notification cliquable avec mako.

## 18 décembre 2026 — Claude Code, Fude : éditeur de texte (preview37)
Première application de la liste de Getsugah (périmètre validé : « Non c'est nickel »). experiments/fude : Qt Widgets comme Kotoba, coloration KSyntaxHighlighting (KF6, Debian) ; textio.h (détection BOM UTF-8/UTF-16, UTF-8 strict, sinon Windows-1252 ; fins de ligne LF/CRLF conservées ; encodage incapable de représenter le texte → rien n'est écrit, proposition d'UTF-8) ; page.h/.cpp (numéros de ligne, ligne courante, indentation automatique, Tab/Maj+Tab sur plusieurs lignes, Origine intelligente, tabulations si le fichier en utilise, recherche surlignée avec reprise aux extrémités, remplacement global en une seule annulation, ligatures désactivées, pas de coloration au-delà de 4 Mo, refus des binaires, dossiers et fichiers > 256 Mo) ; fude.h/.cpp (onglets dans l'en-tête, Ouvrir/Nouveau/Enregistrer/menu, recherche et remplacement en bas, barre d'état : position, sélection, langage, LF/CRLF, encodage avec « Rouvrir en », confirmation à la fermeture, bandeau si le fichier change ou disparaît hors de Fude, rechargement silencieux sans modification locale, session ~/.config/sora/fude.conf écrite 1,5 s après chaque changement, bascule clair/sombre en direct) ; main.cpp (instance unique org.sora.Fude, les lancements suivants transmettent leurs fichiers) ; fude-test.cpp (13 cas). experiments/common/sorapalette.h (palette Fusion, Kotoba garde sa copie). Fiche org.sora.Fude.desktop, associations texte dans sora-mimeapps.list, bouton Fude du dock (desktop.h, Minato.qml), package.sh (Depends libkf6syntaxhighlighting6, preview37). Kaji : libkf6syntaxhighlighting-dev, qt6-svg-dev.
Défauts trouvés et corrigés : document marqué modifié dès sa création (l'onglet vide n'était pas remplacé) ; BOM non écrit (Flag::WriteBom sans effet avec Stateless) ; thème clair sans effet sur les barres (palette figée par la première feuille de style), puis éditeur illisible en bascule directe (palette ignorée sous feuille de style → éditeur décrit dans la feuille de style) ; noms d'onglets coupés en session (largeur calculée avec la police du thème) ; session perdue si Fude est arrêté sans fermer la fenêtre (déconnexion) ; en-tête du menu d'encodage invisible.
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; fude-test 13/13 (trois passages de 11/11 avant les deux derniers cas) ; ctest 5/5 sur trois passages (hako a échoué une fois au tout premier passage juste après compilation, non reproduit ensuite) ; captures hors écran sombre/clair. VM preview37 avec sora-pointer et touches QEMU : dock → Fude, second lancement → fichiers transmis à la même fenêtre, onglet vide remplacé, coloration Python, fichier Windows-1252 CRLF modifié et enregistré (od : é/â et \r\n conservés), menus d'encodage et principal, Ctrl+F « 1 sur 1 », dialogue de fermeture → « Ne pas enregistrer » (fichier intact), bandeau « modifié par un autre programme », session retrouvée après kill, bascule clair/sombre en direct, xdg-open d'un .txt → Fude. Captures docs/captures/fude/.
PC : preview37 installé (apt=0, libkf6syntaxhighlighting6 ajouté), démarrage hors écran vérifié dans un dossier temporaire. Non vérifié : sur le PC en session, glisser-déposer, dialogues Ouvrir/Enregistrer sous, Aller à la ligne, fichiers très gros, Maj affiché en français (VM en anglais). Limites : pas d'enregistrement automatique des modifications (perdues à la déconnexion sans enregistrement), pas d'édition de fichiers système (pkexec), fenêtre existante pas forcément mise au premier plan par KWin lors d'un second lancement. Observation hors Fude : l'îlot n'a pas suivi une seconde écriture rapide de theme.conf en VM, non examiné.
Suite : avis de Getsugah sur Fude, puis Kagami (photos).

## 18 décembre 2026 — Claude Code, Kagami : visionneuse de photos (preview38)
Demande de Getsugah : visionneuse pour l'instant, terrain préparé pour une photothèque. experiments/kagami : photos.h/.cpp (socle sans interface : PhotoModel indépendant de la source — setFolder ou setPaths —, tri naturel ou par date, surveillance du dossier ; miniatures freedesktop ~/.cache/thumbnails normal/large, PNG 0600 avec Thumb::URI/MTime, décodage réduit ; EXIF par Exiv2 : date de prise de vue, appareil, objectif, réglages, orientation ; rotation sans perte des JPEG/TIFF par la balise d'orientation, pixels réécrits pour PNG/BMP/QOI, refus pour les autres ; corbeille freedesktop avec annulation) ; kagami.h (fournisseurs d'images asynchrones image://photo et image://thumb, actions pour QML) ; Kagami.qml (grille du dossier avec tri Nom/Date, visionneuse : miniature affichée pendant le décodage, zoom molette/pincement/clavier centré sur le pointeur, déplacement, double-clic, flèches au survol, bande de miniatures, volet d'informations, menu Plus, plein écran, diaporama 4 s, message « Annuler » 6 s après la corbeille, GIF/WebP animés) ; main.cpp ; kagami-test.cpp (10 cas). Sora UI : pictogrammes rotate-left/right, info, fullscreen, copy, play. Fiche org.sora.Kagami.desktop, types image → Kagami (sora-mimeapps.list), bouton Kagami du dock (desktop.h, Minato.qml), package.sh (preview38 ; Depends libexiv2-28, kimageformat6-plugins, qt6-image-formats-plugins, libheif-plugin-libde265). Kaji : kimageformat6-plugins, qt6-image-formats-plugins, libexiv2-dev.
Défauts trouvés et corrigés : adresse d'image cassée par QString::arg (« %2F » du chemin pris pour un emplacement) ; cache de miniatures jamais réutilisé (QImageReader::text coupe les clés au « : ») — l'ancien test ne le voyait pas, remplacé par une preuve (miniature marquée relue) ; titre de fenêtre non posé ; Sora UI introuvable quand Kagami est lancé hors du shell (cherché aussi dans /usr/lib/sora/ui). Test Hako instable depuis l'ajout de « Envoyer à » (lecture du fichier avant son remplissage) : attente du contenu, 0 échec sur 30 passages (environ 1 sur 12 avant).
Essais : formats relus après écriture sur Kaji (HEIC, AVIF, JPEG XL, WebP, TIFF, PNG, JPEG) ; kagami-test 10/10 sur trois passages ; ctest 6/6 ; captures hors écran (grille, visionneuse + informations EXIF, portrait orienté, menu). VM preview38 : dock → grille de ~/Pictures (miniature HEIC comprise), clic → visionneuse, I → informations, R → balise d'orientation 6 écrite (octets lus) et image tournée, Suppr → corbeille + message, Annuler cliqué dans le délai → image revenue et fiche .trashinfo supprimée (premier essai hors délai : image restée dans la corbeille, comportement attendu), Fin + 1 → HEIC à 100 %, xdg-open d'un JPEG → Kagami (types image associés), bascule clair en direct. Captures docs/captures/kagami/.
PC : preview38 installé (apt=0, greffons d'images et Exiv2 ajoutés), démarrage hors écran vérifié (code 0, capture produite). Dossier Images du PC : ~/Images. Non vérifié : sur le PC en session, vraies photos de téléphone (HEIC iPhone réels, RAW), très grands dossiers, pincement au pavé tactile, diaporama, GIF animé. Limites : rotation refusée pour WebP/HEIC/AVIF/RAW (réencodage avec perte non voulu), pas de retouche, pas de photothèque (prévue : index SQLite alimentant PhotoModel::setPaths, miniatures déjà partagées).
Suite : avis de Getsugah, puis Tsutsumi (archives).

## 18 décembre 2026 — Claude Code, Hako : disques et clés USB (preview39)
Signalé par Getsugah : Hako n'affichait ni clés USB ni autres disques. Cause : aucun montage automatique dans Sora, et Hako ne listait que les volumes déjà montés (QStorageInfo). Sur son PC : clé Ventoy (sdb), disque Windows (NTFS) et disque Fedora (btrfs) présents mais jamais montés.
Fait : experiments/common/volumes.{h,cpp} (UDisks2 par D-Bus système : GetManagedObjects relu à chaque InterfacesAdded/Removed/PropertiesChanged ; tri : systèmes de fichiers non ignorés, hors montages système, hors partitions EFI / réservée Microsoft / récupération Windows / amorçage BIOS, petites partitions sans nom masquées ; nom = étiquette sinon « Volume de 999 Go » ; montage par Filesystem.Mount avec autorisation interactive (polkit) ; éjection = démontage de toutes les partitions du support puis PowerOff ou Eject ; messages d'erreur en français, dont Windows en démarrage rapide). Hako : section Périphériques alimentée par Volumes, clic sur un volume démonté = montage puis ouverture, bouton Éjecter sur les supports amovibles (retour à l'accueil si le dossier affiché est sur le support), /home et autres montages système plus listés comme périphériques (défaut ancien : « home » apparaissait, sous-volume btrfs), mise à jour des emplacements qui était perdue si elle arrivait pendant un calcul (attente de 10 s). Shell (sora-probe --desktop) : montage automatique des supports amovibles au branchement (HintAuto, sans mot de passe, jamais au démarrage ni pour un disque interne). Sora UI : pictogrammes usb et eject.
Essais : hako-test avec la configuration exacte du PC de Getsugah reproduite (résultat : Ventoy, fedora, « Volume de 999 Go » ; EFI, récupération, /boot Fedora, swap, système masqués ; montage auto uniquement pour la clé nouvellement apparue) ; ctest 6/6 deux fois. VM preview39 avec un second disque ext4 « Données » et une clé USB branchée à chaud par le moniteur QEMU : « Données » listé dès l'ouverture, clic → fenêtre polkit (lxqt-policykit) → mot de passe → monté dans /media/essai/Données et ouvert ; clé branchée → montée automatiquement (/media/essai/CLE-SORA) et listée avec Éjecter ; ouverte (vacances.jpg) ; Éjecter → démontée, mise hors tension (/dev/sda disparu), Hako revenu à l'accueil. PC : preview39 installé (apt=0) ; liste lue sur le PC par un petit programme utilisant volumes.cpp : Ventoy (amovible), fedora, Volume de 999 Go. Captures docs/captures/hako/.
Limites : montage auto actif seulement après reconnexion (le shell en cours sur le PC est l'ancien) ; Ventoy déjà branché ne sera pas monté automatiquement (seulement au clic, sans mot de passe) ; volumes chiffrés (LUKS), téléphones (MTP par gvfs inchangé), erreur NTFS « démarrage rapide » non essayés ; fenêtre polkit de LXQt (style non Sora, icône cassée dans le dock pendant qu'elle est ouverte) ; pas de notification au branchement.

## 18 décembre 2026 — Claude Code, Tsutsumi : archives (preview40)
Périmètre validé par Getsugah. experiments/tsutsumi : archive.{h,cpp} (cœur : libarchive pour ZIP, tar.gz/xz/zst/bz2, RAR en lecture, ISO, deb, cab, cpio, .gz/.xz/.zst seuls ; 7-Zip (paquet 7zip) pour tout le 7z car libarchive ne gère pas son chiffrement ; extraction sûre : chemins absolus ramenés dans la destination, « .. » refusé, liens symboliques sûrs (ARCHIVE_EXTRACT_SECURE_SYMLINKS), setuid/setgid retirés, rien d'écrasé (nom libre « (2) »), nettoyage complet après annulation/échec/mauvais mot de passe ; « Extraire ici » : un élément à la racine posé tel quel, sinon dossier au nom de l'archive ; création ZIP (AES-256 si mot de passe), 7z (-mhe : noms chiffrés), tar.xz/zst/gz via fichier .part renommé à la fin) ; tsutsumi.h (pont QML : navigation, tâches en arrière-plan avec progression/annulation, mot de passe redemandé puis action relancée, ouverture d'un fichier par extraction dans ~/.cache/sora/tsutsumi, glisser vers l'extérieur différé hors du gestionnaire QML comme Hako) ; Tsutsumi.qml (modes parcourir / extraire / compresser) ; main.cpp (--extract-here, --extract-folder, --compress ; fenêtre d'extraction seulement après 400 ms, ou pour mot de passe/erreur) ; tsutsumi-test.cpp (17 cas). Sora UI : Button et TextField. Hako : entrées « Extraire ici », « Extraire dans un dossier », « Compresser… » (archives reconnues par type MIME d'après l'extension), pictogrammes archive-extract et package-x-generic ; Hako accepte désormais les fichiers glissés depuis une autre application (action importCopy : copie vers le dossier visé ; auparavant seuls ses propres glisser étaient reçus). Icône org.sora.Tsutsumi (baluchon), fiche .desktop, types d'archives → Tsutsumi (sauf .deb et .jar), package.sh preview40 (Depends libarchive13t64, 7zip, qml6-module-qtquick-dialogs).
Défauts trouvés et corrigés : une archive à un seul fichier était extraite dans un dossier ; titre de fenêtre écrasé par main.cpp ; glisser vers Hako sans effet (QDrag lancé depuis le gestionnaire QML, puis refus de Hako des fichiers extérieurs).
Essais : tsutsumi-test 17/17 (aller-retour des 5 formats avec accents, fichier caché, dossier vide, lien ; plusieurs racines ; sélection depuis un sous-dossier sans écraser ; .gz seul ; mots de passe ZIP et 7z, mauvais mot de passe sans reste ; archives piégées « ../ », chemin absolu, lien vers l'extérieur puis écriture au travers, setuid ; annulation en création et en extraction ; archive endommagée et tronquée ; interface) ; ctest 7/7 trois fois. VM preview40 : clic droit Hako → Extraire ici (sans fenêtre, dossier créé) ; secret.7z → fenêtre mot de passe, « Mot de passe incorrect. » puis extraction dans « Vacances 2025 (2) » ; Compresser… → 7z + mot de passe → archive dont même la liste exige le mot de passe (7z l vérifié) ; xdg-open d'un .zip → Tsutsumi ; parcours d'un dossier, ouverture d'un fichier de l'archive (Fude) ; glisser du dossier de l'archive vers Hako → copié entier. PC : preview40 installé (apt=0, 7zip ajouté), extraction et fenêtre hors écran vérifiées. Captures docs/captures/tsutsumi/.
Non vérifié : fenêtre de progression à l'écran (600 Mo extraits en moins de 400 ms, fenêtre jamais affichée), annulation à l'écran (vérifiée par les tests), RAR réel (aucun outil pour en créer), « Extraire vers… » (FolderDialog), très grosses archives listées (100 000 fichiers). Limites : RAR et ZIP chiffrés à l'ancienne ou RAR chiffrés selon libarchive ; pas de modification d'une archive existante ; un fichier ouvert depuis l'archive puis modifié n'est pas réécrit dans l'archive ; glisser hors de Tsutsumi extrait d'abord (attente sur de gros fichiers) ; mot de passe 7z passé en argument à 7-Zip (visible dans la liste des processus locaux).
Suite : avis de Getsugah, puis Tana (logithèque, Flatpak et sources).

## 18 décembre 2026 — Claude Code, Hako : transferts avec progression (preview41)
Demandé par Getsugah : progression des opérations de Hako intégrée en bas de la fenêtre. Avant : copie d'un bloc (std::filesystem::copy), « Chargement… » sans pourcentage, pas d'annulation, fenêtre bloquée pendant l'opération.
Fait : experiments/desktop/transfers.{h,cpp} (file unique pour tout le processus, une opération à la fois, les suivantes « En attente » ; copie par copy_file_range avec repli read/write, attributs, dates et liens conservés ; chaque élément écrit sous « .nom.hako-partiel » puis renommé sans écraser ; vérification avant de commencer : noms libres, dossier dans lui-même, espace libre, fichier de plus de 4 Go vers FAT32 ; annulation : rien ne reste d'une copie ; déplacement entre volumes = copie puis suppression des originaux seulement après syncfs ; corbeille élément par élément ; fin annoncée après syncfs de la destination (« Écriture sur le support… ») ; vers un support amovible (sysfs removable ou chemin /usb), écriture cadencée par tranches de 16 Mo avec sync_file_range : la barre suit la vitesse réelle et l'annulation répond tout de suite). Hako : copier/couper-coller, glisser et corbeille passent par cette file ; Hako reste navigable ; panneau en bas (titre, quantité, temps restant, barre, bouton Annuler ; panneau actif seulement en double panneau) ; éjection refusée pendant un transfert vers le support ; rafraîchissement à la fin.
Défauts anciens trouvés et corrigés : (1) couper-coller faisait toujours une copie en session Wayland (l'état « couper » était effacé par QClipboard::dataChanged, qui revient de façon asynchrone sous Wayland ; invisible hors écran) → marque dans le presse-papiers lui-même (application/x-kde-cutselection, x-special/gnome-copied-files, compris aussi par Dolphin/Fichiers) ; (2) boîte de dialogue de Hako (erreur, renommer, corbeille…) illisible en thème sombre : style Qt de base à fond blanc sous un texte clair → fond, titre et boutons Sora (S.Button, S.TextField).
Essais : hako-test (copie de 18 Mo avec progression et phases, lien, aucun reste caché, refus d'écraser, annulation au milieu sans reste, dossier dans lui-même, déplacement entre deux systèmes de fichiers /tmp → /dev/shm, file de deux opérations dont une annulée en attente) ; ctest 7/7. VM preview41, clé USB FAT32 de 8 Go branchée à chaud : copie de 2,6 Go (barre, quantité, temps restant) ; fichier de 4,6 Go refusé avec le message FAT32 ; éjection pendant une copie refusée avec message ; clé bridée à 20 Mo/s (block_set_io_throttle) : avant correction la barre courait à 800 Mo puis l'annulation attendait 20 à 30 s l'écriture du cache, après correction progression à la vitesse réelle (214 Mo à 10 s) et annulation en 0,13 s sans reste ; navigation vers Images pendant la copie ; couper-coller de 300 Mo vers la clé : « Déplacement », original supprimé après écriture, somme MD5 identique. PC : preview41 installé ; seule la clé Ventoy (sdb) est vue comme amovible. Captures docs/captures/hako/transfert-cle.png, transfert-annulation.png, erreur-fat32.png.
Non vérifié : double panneau avec transferts, corbeille de milliers de fichiers (progression par élément), disque USB externe non « removable » (reconnu par le chemin /usb, non essayé physiquement), NTFS/exFAT réels. Limites : pas de « remplacer / garder les deux » en cas de conflit (refus comme avant) ; pas de pause ; Tsutsumi garde sa propre fenêtre de progression ; un déplacement annulé laisse à destination les éléments déjà arrivés (originaux supprimés pour ceux-là seulement).
Suite : avis de Getsugah, puis Tana.
Complément (même jour) : débit affiché pendant la copie (« 163,6 Mo sur 2,6 Go · 20,2 Mo/s · environ 2 min »), moyenne lissée déjà utilisée pour le temps restant, affichée après 1,5 s. ctest 7/7 ; VM : 20,2 Mo/s affichés pour une clé bridée à 20 Mo/s ; PC : réinstallé.

## 18 décembre 2026 — Claude Code, Tana : logithèque (preview42)
Périmètre validé par Getsugah, maquette retenue (catégories variante A). experiments/tana : catalog.{h,cpp} (AppStreamQt : Debian DEP-11 + Flathub fusionnés par identifiant, offres par origine, catégories, recherche, source conseillée), debian.{h,cpp} (PackageKit-Qt : installer, retirer avec dépendances devenues inutiles, mises à jour avec tailles, .deb local inspecté puis installé), flatpakapps.{h,cpp} (libflatpak système : installer avec progression, retirer avec bibliothèques inutilisées, mises à jour, Flathub ajouté/désactivé, autorisations lues dans les métadonnées et modifiées par compte), sources.{h,cpp} + tana-helper + org.sora.tana.policy (Backports, extrepo avec 14 dépôts d'éditeurs choisis et accès à tous les autres, sources manuelles validées, correctifs automatiques), tana.{h,cpp} (pont QML, file d'opérations une à une avec annulation, liste unique des installées : Debian, Flatpak, AppImage), Tana.qml (Découvrir, catégories à bandeau et filtres, recherche, fiche avec choix de la source, captures, autorisations, Mises à jour, Installées, Sources, fenêtre .deb, opérations en bas), main.cpp (tana, tana FICHIER.deb, --updates, --check : notification, clic → Tana sur les mises à jour), tana-test.cpp. Paquet : tana, Tana.qml, tana-helper, politique polkit, fiche org.sora.Tana.desktop (.deb associés à Tana), icône (étagère), minuteur sora-tana-check (10 min après l'ouverture puis toutes les 6 h, lancé par sora-session.target), réglage APT des icônes, Depends packagekit, libpackagekitqt6-1, libappstreamqt3, appstream, flatpak, libflatpak0, extrepo, pkexec ; Recommends unattended-upgrades ; preview42. Kaji : packagekit, libpackagekitqt6-dev, libappstreamqt-dev, libflatpak-dev, extrepo installés, Flathub ajouté (système), icônes DEP-11 activées.
Défauts trouvés en essai et corrigés : PackageKit refusait sans demander de mot de passe (indice « interactive=true » manquant) ; le dépôt Mozilla publie aussi des paquets arm64 que le filtre d'architecture de PackageKit laisse passer (installation échouée) → tri sur l'architecture du système ; rétablir une autorisation Flatpak écrivait « --filesystem=chemin » et donnait la lecture-écriture à un accès demandé en lecture seule → l'exception est effacée ; un clic sur Désinstaller dans la liste ouvrait aussi la fiche ; boîte de confirmation inopérante (affectation QML) ; clic sur la notification sans effet (Tana tué avec le service systemd du minuteur → lancé dans sa propre unité par systemd-run) ; « ✓ Installé » d'un dépôt d'éditeur non relu ; icônes et captures Debian introuvables (adresses périmées sur appstream.debian.org) → icônes locales, captures absentes masquées.
Essais : tana-test 7/7 (autorisations, retirer/rétablir dans un XDG_DATA_HOME temporaire, sources sur une racine temporaire, règles du catalogue, catalogue réel de 5 516 applications) ; ctest 8/8. Captures hors écran sur Kaji. VM preview42 (session Sora, pointeur EIS) : Flathub activé depuis Sources (mot de passe polkit) → catalogue rechargé ; galculator (Debian) installé avec mot de passe, ouvert, désinstallé depuis la liste ; Flatseal (Flathub, avec la bibliothèque GNOME 50) installé en 20 s sans mot de passe, autorisation retirée puis rétablie (fichier d'exceptions vérifié), ouvert, désinstallé (bibliothèque retirée aussi) ; .deb double-cliqué dans Hako → fenêtre Tana avec la dépendance manquante (libquadmath0) → installé ; correctifs automatiques activés (unattended-upgrades configuré par tana-helper) ; dépôt Mozilla activé puis Firefox 162 amd64 installé ; mise à jour simulée par un dépôt local (sora-essai 1.0 → 1.1) : notification « Une mise à jour disponible », clic → Tana sur la page des mises à jour, « Tout mettre à jour » → 1.1 installée. PC : preview42 installé (apt=0, PackageKit, Flatpak, extrepo, pkexec, unattended-upgrades ajoutés), icônes Debian téléchargées, Tana hors écran : catalogue et liste des installées corrects, une mise à jour en attente. Flathub pas encore activé sur le PC (à faire depuis Tana → Sources). Captures docs/captures/tana/.
Non vérifié : mises à jour Flatpak réelles et mise à jour automatique Flathub, AppImage réelles dans la liste, sources manuelles et Backports en VM, annulation d'une installation en cours, redémarrage conseillé après un noyau. Limites : fenêtre de mot de passe de LXQt (anglais, style non Sora) ; descriptions Flathub souvent en anglais ; captures Debian absentes pour les applications sans équivalent Flathub ; nouvelle icône visible dans le dock seulement après reconnexion ; pas d'avis ni de notes (écarté).
Suite : avis de Getsugah (activer Flathub, installer une application), puis Myaku (moniteur système).

## 18 décembre 2026 — Claude Code, Myaku : moniteur système (preview43)
Maquette validée par Getsugah (onglets Aperçu / Applications / Processus, fiche détaillée par ressource, courbes par moteur de la carte graphique). experiments/myaku : parse.{h,cpp} (lecture pure de /proc/stat, meminfo, PID/stat|status|io|cgroup, fdinfo DRM, diskstats, dmidecode, smartctl JSON, base udev, formats français), rowmodel.h (liste QML mise à jour par différence : lignes déplacées, pas recréées), monitor.{h,cpp} (relevé chaque seconde dans un fil à part ; processeur et cœurs, mémoire, carte graphique avec moteurs 3D/Calcul/Vidéo/Copie par fdinfo et capteurs amdgpu, disques, Ethernet et Wi-Fi par NetworkManager ; regroupement des processus par application ; fermeture forcée et arrêt : SIGTERM puis SIGKILL au bout de 2 s si le même processus vit encore), Myaku.qml, main.cpp (une seule instance, org.sora.Myaku.Activate ; fournisseur d'icônes avec les dossiers XDG et Flatpak), myaku-test.cpp, myaku-hwinfo (service système : dmidecode et smartctl sans numéros de série dans /run/sora/hardware, toutes les heures). Shell : les applications lancées par le dock, la grille et la recherche vont dans un scope systemd app-sora-ID-PID.scope (applications.cpp, desktop.h) ; Ctrl+Maj+Échap ouvre Myaku (launcher.js) ; start-desktop transmet aux programmes lancés par D-Bus/systemd XDG_DATA_DIRS, XDG_CONFIG_DIRS, XDG_MENU_PREFIX, QT_QPA_PLATFORMTHEME et SORA_UI_PATH (sinon Myaku lancé par le raccourci n'avait ni icônes ni fiches de Sora). Icône org.sora.Myaku (moniteur, pouls), aussi pour utilities-system-monitor. Paquet preview43 : Depends libqt6opengl6, libdrm-amdgpu1 ; Recommends smartmontools, dmidecode ; module drivetemp chargé (températures SATA).
Défauts trouvés en essai et corrigés : le shell (fiche cachée org.sora.Shell) était pris pour une application et nommé « plus gros consommateur » → composants du bureau (KWin, Xwayland, sora-probe…) toujours dans Système, fiches cachées jamais retenues comme applications, ligne de tête affichée seulement au-dessus de 5 % du processeur, 10 % de la mémoire ou 10 % de la carte ; programmes de démarrage (app-…@autostart.service, ex. blueman) comptés comme applications → Système ; Myaku proposait de se fermer lui-même et d'arrêter KWin ou le shell → refusé (« fait partie du bureau Sora ») ; « Utilisation » de la carte à 3 % pendant un encodage vidéo à 100 % (gpu_busy_percent ne compte que le 3D) → moteur le plus chargé ; icônes absentes hors session (Qt ne cherchait que :/icons) ; relevé trop coûteux : /proc/net/tcp remplacé par /proc/net/sockstat, lectures /proc directes, mémoire par statm, capteurs lents toutes les 5 s.
Commit 82a3cd1. Essais : myaku-test 16/16 (lecteurs, formats, modèle de liste, relevé réel en 13 ms pour 75 processus, arrêt d'un processus qui ignore SIGTERM, fil de relevé, refus de soi-même et d'un autre compte) ; construction complète réussie. Coût mesuré sur Kaji : fil de relevé 27 tops/20 s (1,35 % d'un cœur), fil d'interface 15 tops/20 s ; VM (rendu logiciel) environ 4 % d'un cœur. VM preview43 : Ctrl+Maj+Échap ouvre Myaku ; Fude et Kagami lancés par la grille → app-sora-org.sora.Fude-PID.scope ; onglet Applications (icônes du thème, Forcer la fermeture → confirmation → Kagami arrêté) ; Processus (sélection, Détails) ; charge processeur visible sur un cœur. PC (session ouverte, non redémarrée) : preview43 installé, sora-hardware-info actif, /run/sora/hardware sans numéro de série (0 ligne serial/uuid/asset, serial_number vides), drivetemp chargé ; capture hors écran : RX 7800 XT, 16 Go GDDR6, PCIe 4.0 ×16, 212 W max., Firefox ESR et Kura (Flatpak) avec leurs icônes ; ffmpeg VA-API (décodage H.264 4K + encodage HEVC) : le pilote ne publie que drm-engine-enc → case « Vidéo » à 100 %, utilisation de la carte suivie.
Non vérifié : raccourci et scopes sur le PC (après reconnexion seulement), tri et filtre au clavier dans la VM, Wi-Fi connecté (le PC est en filaire), disques SATA chauds (drivetemp chargé, pas de lecture comparée), autres cartes que AMD (moteurs par fdinfo génériques, capteurs amdgpu seulement). Limites : regroupement heuristique pour les applications non lancées par le shell (terminal, Flatpak par leur propre scope) ; sur RDNA3 décodage et encodage confondus dans « Vidéo » ; données dmidecode/SMART rafraîchies toutes les heures ; « max. 2 124 MHz » est le plus haut palier DPM, la carte peut dépasser en boost.
Suite : avis de Getsugah après reconnexion (Ctrl+Maj+Échap), puis Kazu (calculatrice).

## 18 décembre 2026 — Claude Code, démarrage et barre de titre (preview44)
Retours de Getsugah après redémarrage : logo Plymouth décalé à droite, erreur USB avant Plymouth, barre de titre trop haute, déplacement de fenêtre saccadé.
- Plymouth (experiments/boot/plymouth/sora/sora.script) : avec deux écrans de tailles différentes, Plymouth dessine sur une zone de la taille du plus grand et y centre les autres ; Window.GetX() sans indice rend le décalage du plus petit (320 px sur le PC), que le script ajoutait au centre → logo 320 px trop à droite partout. Centre = milieu de la zone, hauteurs relatives au plus petit écran, mise en page refaite si un écran arrive en cours de route. Même script : champ du mot de passe et message étaient des variables locales (le champ ne disparaissait pas, le message s'effaçait aussitôt) → global. plymouth-label manquait (aucun texte : ni intitulé du mot de passe ni message) → Recommends du paquet et liste de l'installateur.
- Erreur USB : « usb 1-5: device descriptor read/64, error -110 » = clé Ventoy (LogiLink UDisk) qui répond mal à la première lecture puis fonctionne ; sans conséquence. sora-boot-theme ajoute loglevel=3 (erreurs du noyau au journal, plus à l'écran).
- Le paquet relance sora-boot-theme quand les fichiers de démarrage changent (empreinte /var/lib/sora/boot-theme.sum), sinon une mise à jour du thème n'atteignait jamais l'initramfs.
- Barre de titre (experiments/decoration) : 40 → 32 px, boutons 22 → 20 px (avec l'en-tête des applications de 52 px, 92 px de bandeaux empilés).
Essais : VM relancée avec deux sorties virtio (QEMU gtk sous Xvfb, qemu-system-gui installé sur Kaji, video=Virtual-1:1280x800 video=Virtual-2:800x600 provisoirement) ; Plymouth lancé à la main (greetd arrêté, plymouthd --mode=boot, show-splash, display-message, ask-for-password), capture de chaque tête par `screendump f.png -f png gpu <tête>` : ancien script décalé à droite sur les deux écrans, nouveau centré sur les deux, intitulé et message visibles avec plymouth-label. VM preview44 : postinst → sora-boot-theme (GRUB « quiet splash loglevel=3 », script et label-pango dans l'initramfs) ; barre de titre de 32 px vérifiée par capture. PC : preview44 installé (plymouth-label ajouté, mêmes vérifications sur grub.cfg et l'initramfs) ; démarrage réel pas encore observé, barre de titre après reconnexion.
Saccade au déplacement : pas encore expliquée. Relevé sur le PC : DP-1 2560×1440 à 180 Hz (VRR automatique, gamme étendue activée), DP-2 1920×1080 à 165 Hz, souris MX Master 2S par récepteur Unifying (≈ 125 rapports/s), KWin 6.3.6 ; journal KWin propre (une erreur de commit isolée) ; le shell ne suit pas les déplacements de fenêtres. Hypothèse principale : 125 positions de souris par seconde pour 180 images → environ une image sur trois sans mouvement. À mesurer pendant un déplacement réel (cadence de la souris, images de KWin, fréquence du GPU).
Mesures de la saccade (même soir, 5 relevés de 40 s pendant que Getsugah déplaçait une fenêtre ; script dans REPRISE.md) : souris 125 rapports/s ; pendant le glisser, le grand écran (DP-1, 180 Hz) reste figé par moments de 50 à 200 ms (jusqu'à ~1 s), 90 à 100 trous ≥ 3 images en 30 s, alors que le petit (DP-2, 165 Hz, Firefox animé) affiche toutes ses images pendant ces gels ; GPU occupé à 7 % (70–150 MHz), aucun ioctl de KWin refusé, toutes les vérifications atomiques amdgpu réussies (≈ 400 tests/s sur le fil principal de KWin). Écartés par mesure : VRR (Never → identique, remis en Automatique), gamme de couleurs étendue (désactivée → identique, réactivée), charge GPU, refus du pilote. Fluide sous Windows et sous les autres distributions selon Getsugah (KWin plus récent ?). Pistes restantes : ce que fait KWin pendant un gel (sched_switch + piles du fil principal et du fil de validation DP-1), scripts Sora (windows.js publie au shell à chaque changement de titre : Kotoba change le sien en continu), KWin 6.3.6 de Debian contre une version plus récente (Fedora sur le Samsung 980), essai sans Firefox animé sur DP-2. Remarque annexe : myaku-relevé fait un ioctl refusé (EOPNOTSUPP) à chaque relevé, à identifier ; la boucle de wpctl lancée par le shell (plusieurs par seconde ?) à vérifier.
Suite (19 décembre 2026, nuit) : relevés avec ordonnancement des fils de KWin (sched_switch + piles, sched_waking). Pendant les gels du grand écran, le fil principal de KWin dort à 95 % (ppoll), le fil de validation DP-1 ne fait rien, le fil libinput de KWin se réveille bien à chaque mouvement de souris : la souris est lue, mais aucune image (ni curseur) n'est produite pour DP-1 ; DP-2 continue à 165 images/s. Le phénomène est intermittent (secondes parfaitement fluides à 165–178 images/s, d'autres à 15–30 avec la même activité de souris). Le fil principal est réveillé ~1 000 fois/s même au repos (surtout Firefox « WaylandProxy », le fil Mesa cs0 et DP-2). Pas de KWin plus récent dans trixie-backports. Pistes : essai avec un seul écran actif (multi-écrans de KWin 6.3), corrélation avec la fenêtre survolée (script KWin cursorPosChanged : à corriger, stackingOrder ne trouvait pas Firefox), compilation d'un KWin plus récent en dernier recours.
Jonction entre écrans « comme un trottoir » (Getsugah) : barrière de bord de KWin (EdgeBarrier, 100 px par défaut). Mise à 0 et CornerBarrier=false sur le PC (kwriteconfig6 + reconfigure, à chaud), et dans le kwinrc par défaut de Sora (package.sh). Confirmé par Getsugah (« c'est top »).

## 19 décembre 2026 — Claude Code, dock cliquable dans la vue des fenêtres (preview45)
Demande de Getsugah : après Super, pouvoir cliquer sur une application du dock. Dans l'effet soraoverview, le dock n'est qu'une image (KWin.WindowThumbnail) et l'effet capte tous les clics ; le code ne gérait que les fenêtres d'essai « sora-sample » et fermait la vue sinon. Désormais l'effet envoie « index x y » (texte : DBusCall de KWin ne transmet pas les nombres QML en entiers, « no slot matched » avec int ou double) à org.sora.Overview.dock du shell, qui émet Desktop::dockRequested ; le dock de l'écran concerné (Minato.qml) rejoue le clic sur le bouton, en ramenant la fenêtre active au lieu de la réduire ; puis la vue se ferme. Fichiers : experiments/overview/contents/ui/main.qml, experiments/panel/main.cpp, desktop.h, experiments/desktop/Minato.qml ; package.sh preview45.
Essais VM : Super puis clic sur Fude → Fude ouvert ; Super puis Kagami → ouvert ; Super puis Fude (déjà ouvert, derrière Kagami) → passé devant ; Super puis grille → grille des applications. PC : preview45 installé, effectif après reconnexion (le shell doit être relancé). Non vérifié : deux écrans (le dock de chaque écran filtre par la position envoyée), clic droit sur le dock dans la vue (toujours sans effet).

- 19 décembre 2026 — Agent polkit de Sora (preview46) : experiments/panel/polkitagent.{h,cpp} + experiments/desktop/PolkitDialog.qml, lxqt-policykit retiré (start-desktop, Recommends, installeur, base VM) ; dépendances libpolkit-qt6-1-1 et polkitd. Maquette design/maquettes/polkit (pas de ligne de compte s'il n'y a qu'un administrateur). VM : `systemd-run --user pkexec /usr/bin/id` → fenêtre Sora ; mauvais mot de passe → champ rouge « Mot de passe incorrect » ; bon mot de passe → uid=0, code 0 ; Échap → « Not authorized » ; Détails (commande, demandeur, action) ; phrase pkexec en français. PC : preview46 installé, actif à la prochaine connexion (non vérifié). Non vérifié : nom et icône de l'application demandeuse (Tana/PackageKit), plusieurs comptes administrateurs, deux écrans.

- 19 décembre 2026 — Audit Sora UI et intégration : docs/AUDIT-UI.md. Prochaine tâche proposée : P0 (thème GTK/portail au démarrage, curseur et police, portails Sora, restes de LXQt).
- 19 décembre 2026 — P0 de l'audit (preview47) : le shell applique à chaque ouverture (et à chaque bascule) les réglages GTK par GIO (experiments/panel/toolkits.cpp) : color-scheme, thème GTK3 « Sora »/« Sora-sombre » (nouveaux thèmes dans /usr/share/themes, Adwaita intégré à GTK pour l'instant), Inter 10, JetBrains Mono, curseur et icônes ; une valeur personnelle n'est pas écrasée. Curseur Adwaita 24 pour KWin (kcminputrc) et XWayland (XCURSOR_*). Portails : /usr/share/xdg-desktop-portal/sora-portals.conf (gtk, secrets gnome-keyring). VM : color-scheme prefer-dark, portail = 1, Mousepad et son sélecteur de fichiers en sombre, police Inter ; ctest 9/9. PC : installé, effet à la prochaine connexion (non vérifié). Reste : couleurs Sora dans GTK (gris et bleu d'Adwaita aujourd'hui), Alt+Tab et menu de fenêtre KWin à vérifier sur le PC.
- 19 décembre 2026 — Sora UI fondation (P1, en cours), preview49 installé sur le PC (effet complet à la prochaine connexion). Fait : source unique ui/tokens/sora.json + generate.py (Theme.qml, soratokens.h, qt6ct, KDE ; ctest « tokens ») ; module Sora.UI compilé (libsoraui.so) ; style Qt Quick Controls « Sora.Controls » (25 contrôles) ; Sora UI Gallery (/usr/lib/sora/sora-gallery, --capture ; ctest « gallery ») ; traductions Qt (soralocale.h). ctest 11/11, VM : shell, Myaku et Gallery OK. À faire, dans l'ordre : passer Tana, Myaku, Kagami, Tsutsumi, Capture et le shell sur Sora.Controls (supprimer leurs ScrollBar/Menu/Dialog locaux) ; style Qt Widgets Sora (QStyle, qt6ct style=Sora) pour Fude, Kotoba et les applications tierces ; couleurs Sora dans les thèmes GTK3 Sora/Sora-sombre et feuille libadwaita ; greeter et écran de verrouillage sur Sora UI ; Alt+Tab et menu de fenêtre de KWin. Question ouverte : contraste texte blanc / accent = 3,0:1.
- 19 décembre 2026 — P1 suite, preview52 installé sur le PC (effet à la prochaine connexion). Texte bleu nuit sur l'accent (choix de Getsugah, contraste 5,5:1). Le shell et Tana utilisent le style Sora.Controls (icônes par IconLabel, palette Qt honorée avec les jetons par défaut). Couleurs du QML sur les jetons, test « couleurs » (lint-colors.py, « // fixe : raison » pour les exceptions). ctest 12/12 ; vérifié en VM : shell sans avertissement QML, centre de contrôle identique au pixel près, Hako et son menu, Tana, Myaku. À faire : retirer les composants locaux en double de Tana (Txt, Dim, AppIcon), Myaku, Kagami, Tsutsumi, Capture au profit de Sora.UI ; style Qt Widgets Sora ; couleurs Sora dans les thèmes GTK ; greeter et vue d'ensemble KWin sur les jetons (signalés par le test) ; Alt+Tab et menu de fenêtre.
- 19 décembre 2026 — P1, preview53 à preview55. Composants communs Sora.UI (Caption, Title, PageTitle, AppIcon ; dialogues de Tana sur C.Dialog). Style Qt Widgets « Sora » (greffon qt6ct, Fude, Kotoba ; qt6ct lui-même dessiné en Sora) ; preview54 installé sur le PC. Couleurs Sora dans GTK (preview55) : thèmes GTK3 générés depuis les jetons, feuilles GTK4/libadwaita importées par ~/.config/gtk-4.0/gtk.css écrit par le shell selon le thème. Vérifié en VM : Mousepad (menu) et sélecteur de fichiers GTK3 en sombre et en clair (bouton Ouvrir à l'accent, sélection, barre latérale), Calculatrice GNOME (libadwaita, installée pour l'essai) en sombre et en clair, bascule du thème réécrit l'import. ctest 13/13, generate.py --check OK. Limites : application GTK4 déjà ouverte non recolorée avant réouverture ; Flatpak non traité. À faire : greeter et vue d'ensemble KWin sur les jetons, Alt+Tab et menu de fenêtre, portails Sora (P2).

### 19 décembre 2026 — Kotoba, nouvel onglet
Base d26a7b0, modifications locales sans commit. Barre visible dès le premier onglet sous le titre KWin, bouton « + » relié à la même action que Ctrl+Maj+T (dossier actif). README mis à jour. `cmake --build /tmp/tmp.gEWF9DZ2oA --target kotoba -j2` réussi, `head -n 27 experiments/kotoba/check.sh | bash -s -- /tmp/tmp.gEWF9DZ2oA` (5 contrôles hors écran OK), `git diff --check` OK. Reste à vérifier manuellement le clic, le focus et le défilement en fenêtre étroite sous Sora. Aucune installation.

Déploiement Kotoba preview56 (19 décembre 2026). Accord de Getsugah pour transférer et installer les changements Sora vérifiés sur son PC. package.sh passé à preview56. Construction directe interrompue (SORA_DECORATION_BUILD absent), reprise du contenu preview55 avec Kotoba recompilé et version actualisée via dpkg-deb --root-owner-group -b. scp vers ~/sora-preview56.deb sur sora, SHA-256 identique. apt-get -s install confirme uniquement sora-session. sudo -n apt-get install exige un mot de passe, PC toujours en preview55. Reste à installer puis vérifier le bouton.

Suite du déploiement — sudo apt-get -y --no-remove install ./sora-preview56.deb réussi après authentification. dpkg-query confirme preview56, SHA-256 du Kotoba installé identique au build. GRUB et initramfs régénérés par le paquet. Session conservée, vérification visuelle à faire dans une nouvelle fenêtre.

19 décembre 2026 — Maquette Musubi, base Sora d26a7b0 sans commit. Lecture de musubi-sora (be7cdfd, PC en 0.5.4-1), sidebar.rs et modules. Prototype dans design/maquettes/musubi (python3 generate.py, Chromium --headless --window-size=1220,820 --screenshot avec fragments #0, #1, #1-0, #2, #5, #recherche). Six rubriques, Outils à part. HTML autonome et six PNG envoyés par scp dans ~/Bureau/Maquettes Musubi sur sora, sha256sum -c 7/7. Données fictives, détails partiels, aucune modification de Musubi. Attendre le retour visuel avant intégration.

19 décembre 2026 — Musubi V2, base d26a7b0 sans commit. design/maquettes/musubi/v2, python3 generate.py (sources musubi-sora 1b5e8cd), 180 entrées à libellés statiques extraites, écrans Sora et commandes conditionnelles complétés manuellement. Accueil avec relevé matériel SSH, raccourcis simulés en un clic et sections avancées. Vérification du modèle avec Node (34 sous-pages, 52 sections référencées dont les renvois Sobi, 7 actions simulées), Chromium hors écran 1280×880, correction des proportions des écrans. HTML, inventaire et 8 PNG transférés par scp dans ~/Bureau/Maquettes Musubi/V2, 10/10 SHA-256 conformes. Maquette uniquement, états simulés, parité dynamique non vérifiée. Étape suivante selon retour visuel, privilégier la détection automatique et garder les modules internes.

19 décembre 2026 — preview57 sur le PC, base d26a7b0, sans commit. Premier port Musubi Qt Quick dans experiments/musubi, Sora.UI et Sora.Controls, accueil matériel local, navigation et recherche, réglages Bureau/dock, notifications et énergie via org.sora.Settings1, préférence Hako via QSettings Sora/Hako singleClick (true par défaut). Nouveau processus Hako nécessaire après mise à jour, sélection Ctrl/Maj et menu contextuel préservés. Menu Options Hako reporté. Minato ouvre l’accueil à la prochaine session. L’ancien exécutable embarqué (0.5.5 distinct du paquet Debian musubi 0.5.4-1) reste accessible par Autres réglages, --module et pages non portées. Aucun changement dans les sources GTK, test Fedora ultérieur.

Build ciblé `cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-sample hako-test -j3`. Premier test Hako en LC_ALL=C.UTF-8 en échec sur le tri des volumes, réussi avec fr_FR.UTF-8, locale fixée pour ce test. `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(hako|musubi-.*)$' -j3 --output-on-failure` 7/7. Captures QT_QPA_PLATFORM=offscreen avec D-Bus sur sora, correction du fond personnalisé et de la hauteur des raccourcis. bash -n scripts/kvm/package.sh et git diff --check OK. Paquet dérivé du contenu preview56 avec les seuls fichiers concernés, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour. Avertissement _apt sur le dossier temporaire privé. dpkg-query preview57, dpkg -V sans écart, six SHA-256 identiques et lancements hors écran des deux programmes installés OK. Aucune interaction simulée, aucune session relancée. Prochaine étape : vérifier clic, glisser et sélection sur le PC, poursuivre le port Qt des connexions et des actions directes sans exposer la gestion des modules.

19 décembre 2026 — preview58 installée sur sora (base d26a7b0, sans commit). Port Qt des connexions dans experiments/musubi/Radios.qml, entrées --sora connections et bluetooth, actualisation asynchrone, Wi-Fi, Ethernet, Bluetooth, confirmation avant oubli, mot de passe masqué, éditeurs avancés. Vérification de l’identité de la cible après relecture côté Musubi et dans Settings1 au prochain démarrage du shell. Lien Bluetooth de ControlCenter mis à jour. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-probe connections-test -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(connections|musubi-.*)$' -j3 --output-on-failure` 9/9. Rendus hors écran sur D-Bus isolé (dbus-run-session -- bash /tmp/fixture58.sh, données fictives et dialogues initialisés dans une copie). bash -n scripts/kvm/package.sh et git diff --check OK. Paquet dérivé de la preview57 via dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seul sora-session mis à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, 5 SHA-256 conformes, deux pages installées lancées hors écran. Wi-Fi actif, Bluetooth éteint comme initialement. Aucune connexion, association ou suppression réelle testée. Shell non redémarré. Prochaine étape proposée : port Qt du son et sélection des sorties.

19 décembre 2026 — preview59 installée sur sora (base d26a7b0, sans commit). Musubi Qt → Appareils → Son, sorties et micros, choix par défaut, volume/gain, sourdine, test paplay ciblé et renommage réversible. Noms par marque, produit et node.nick car pactl renvoie (null) sur ce PC. Préférences ~/.config/Sora/Audio.conf par nom technique PipeWire et prise active, partagées avec le panneau rapide à la prochaine session. Les alias ne modifient pas les autres applications. Réglages avancés via Hibiki GTK.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-audio-test musubi-qt sora-probe -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j3 --output-on-failure` 10/10. pactl simulé et configuration temporaire pour les tests des noms, volume et choix de périphérique. Rendu hors écran et dialogue vérifiés sur le PC, quatre sorties et deux micros visibles. Paquet dérivé de la preview58 avec dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, quatre empreintes conformes, capture installée OK. G933 à 40 % conservé. Pas de lecture sonore, changement audio réel ou reconnexion physique testé. bash -n scripts/kvm/package.sh et git diff --check OK. À vérifier en session : son de test et noms dans le panneau après reconnexion.

19 décembre 2026 — preview60 installée sur sora (base d26a7b0, sans commit). Port Qt de Musubi → Appareils → Écrans. Schéma proportionnel, disposition, écran principal, dock et îlots, résolution et fréquence séparées, échelle, orientation, options VRR/HDR/couleurs selon les capacités. Confirmation au niveau de la fenêtre et décompte du shell. Vérification du connecteur et du mode avant envoi et côté Settings1 à la prochaine session. GTK inchangé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-probe musubi-display-test devices-test -j3`, `bash experiments/panel/test-devices.sh /tmp/tmp.gEWF9DZ2oA` sur deux sorties KWin virtuelles (disposition, priorité et rotation, passage 125 % puis retour automatique 100 % en 15,131 s). Premier rendu QML en échec sur flatMap, remplacé par reduce. `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` 12/12. Dialogue vérifié sur bus isolé. bash -n scripts/kvm/package.sh et git diff --check OK. Paquet dérivé de la preview59 avec dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, quatre empreintes conformes et rendu hors écran vérifié sur le PC. Modes 2 et 55, positions et échelles inchangés. Aucun changement réel d’affichage ni redémarrage de session. Prochaine page envisagée : Clavier et souris.

19 décembre 2026 — preview61 installée sur sora (base d26a7b0, sans commit). Port Qt Clavier et souris via InputSettings.qml. Dispositions, répétition, zone de test, sélecteur de périphérique (interfaces de clavier en fin de liste), vitesse et options selon les capacités. HakoClicks.qml commun aux deux pages pour la préférence singleClick. Vérification des cibles par chemin et nom avant envoi et côté Settings1 à la prochaine session. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-probe musubi-input-test hako-test -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(musubi-.*|hako)$' -j4 --output-on-failure` 15/15. Hors écran sur sora : MX Master 2S, AZERTY et simple clic. Bus isolé : deux dispositions, pavé tactile et double clic via XDG_CONFIG_HOME temporaire dans les deux pages. Paquet dérivé de la preview60, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, cinq SHA-256 conformes et lancements des deux pages installées OK. Aucune modification interactive des périphériques ni redémarrage de session. bash -n scripts/kvm/package.sh et git diff --check OK. Prochaine page envisagée : Date et heure.

19 décembre 2026 — preview62 installée sur sora (base d26a7b0, sans commit). Port Qt Date et heure via DateSettings.qml, horloge locale, NTP, recherche dans les fuseaux de timedate1, aperçu avant application et réglages 12/24 h et secondes partagés avec la barre du haut. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-clock-test -j3`, correction d’un accès au parent encore nul du dialogue, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` 16/16. Conversion hiver/été, jour suivant, décalage fractionnaire, heure sur 12 h et zone inconnue. `dbus-run-session -- bash /tmp/test62.sh` avec copie QML et service fictif : recherche New York et quatre requêtes de réglage vérifiées, sans modifier l’heure du PC. Paquet dérivé de la preview61, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, trois empreintes conformes et rendu installé hors écran OK. Europe/Paris et NTP synchronisé conservés. Authentification Polkit réelle non exercée. bash -n scripts/kvm/package.sh et git diff --check OK. Prochaine page envisagée : Applications par défaut.

19 décembre 2026 — preview63 installée sur sora (base d26a7b0, sans commit). Applications par défaut et Ouverture de session en Qt, ApplicationSettings.qml et xdgsettings.cpp. Associations GIO, prise en compte des fiches Sora sans cache MIME, xdg-terminals.list avec conservation de la liste existante. Démarrage XDG avec recherche, activation, désactivation par copie utilisateur et retrait confirmé des entrées personnelles. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-xdg-test -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` 19/19. Tests XDG isolés (affectations, terminal, entrées utilisateur/système, chemins invalides), rendus hors écran des deux pages et du sélecteur. Paquet dérivé de la preview62, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, trois empreintes conformes et deux pages installées lancées hors écran. Configuration utilisateur inchangée, pas de reconnexion réelle pour tester le lancement automatique. bash -n scripts/kvm/package.sh et git diff --check OK. Prochaine piste : intégrer les imprimantes et scanners en Qt avec détection et ajout direct.

## 19 décembre 2026 — Tana, clés APT et Steam (preview64)

Base d26a7b0, changements locaux sans commit. Sur le PC, Steam et extrepo déclaraient le même dépôt avec deux chemins Signed-By pour la même clé. Sauvegarde dans `/var/backups/tana-steam.m9luL4`, puis `extrepo disable steam`. Le dépôt HTTPS de Valve reste actif. Succès de `apt-get -o APT::Update::Error-Mode=any update` avec Debian, Steam et Liquorix.

Tana reconnaît steam-stable.list, propose de désactiver le doublon éventuel et affiche les erreurs de rafraîchissement PackageKit. Réactivation par `extrepo update` pour restaurer la clé. Import manuel facultatif via curl et GPG avec URL HTTPS et empreinte complète, lié au dépôt par signed-by. Restauration du fichier et de la clé si la validation locale par `apt-get indextargets` échoue.

- `cmake --build /tmp/tmp.gEWF9DZ2oA --target tana tana-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^tana$' --output-on-failure` réussis (1/1). Syntaxe vérifiée par `bash -n experiments/tana/tana-helper`.
- `bash /tmp/test-tana64` sur copie isolée du helper avec curl et extrepo simulés, APT et GPG réels. Restauration après conflit, rejet des empreintes incorrectes et import d’une clé Debian vérifiés.
- Paquet reconstruit depuis le répertoire de préparation preview63 avec `dpkg-deb --root-owner-group -b`, installé sur le PC via `sudo apt-get -y --no-remove install ./sora-preview64.deb`. SHA-256 de tana, Tana.qml et tana-helper conformes. Capture hors écran `TANA_TEST=page:sources` réussie.
- Reste à tester un ajout manuel réel via l’interface et le rafraîchissement PackageKit associé. Le contrôle local ne vérifie pas la signature distante avant le rafraîchissement.

## 19 décembre 2026 — Cahier des charges des ISO

Base `d26a7b0`, sans nouveau commit. Exclusion des `Recommends` et `Suggests` consignée dans `docs/DECISIONS.md` et `docs/INSTALLATION.md`. Contrôle par `git diff --check` réussi. Aucun script modifié ni ISO construite. À vérifier lors de la prochaine préparation d’ISO.

## 19 décembre 2026 — Musubi Qt, Disques (preview65)

Base d26a7b0, sans commit. Page `--sora kura` reliée à `musubictl show kura --json` en asynchrone. Santé, espace, montage au démarrage, surveillance SMART, TRIM et statistiques. Confirmation avant action et vérification de la cible dans le dernier état lu. GTK conservé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-disk-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (21/21 après correction de la couleur secondaire). Paquet dérivé de preview64 via dpkg-deb, installé sur sora avec apt-get --no-remove. SHA-256 des trois fichiers et rendu hors écran vérifiés. Trois disques visibles, alerte de lecture Samsung signalée à Getsugah. Aucune action sur les disques réels. Tester les opérations en VM, puis poursuivre avec la page Services.

## 19 décembre 2026 — Musubi Qt, Imprimantes et scanners (preview66)

Base d26a7b0, sans commit. Page `--sora inku` via musubictl et recherche d’imprimantes via RunAction/JobEvent de musubid. Gestion CUPS, ajout, imprimante par défaut, page de test, partage, pilotes et détection des scanners. Exécution asynchrone commune avec Kura. GTK conservé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-disk-test musubi-print-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (23/23). Rendus hors écran sur sora et avec deux imprimantes simulées. Paquet dérivé de preview65 via dpkg-deb, installé sur sora avec apt-get --no-remove. SHA-256 des trois fichiers vérifiés. CUPS et outils de numérisation absents sur le PC, laissés à la demande. Reste à valider découverte, installation, impression et détection des scanners sur matériel réel.

## 19 décembre 2026 — Musubi Qt, Services (preview67)

Base d26a7b0, sans commit. Page `--sora services` via musubictl pour le système et `systemctl --user` pour la session. Recherche, filtre par état, actions validées sur le dernier relevé, redémarrage et lancement automatique dans le menu avancé. Confirmation des arrêts, redémarrages et retraits du démarrage.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-service-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (25/25). Capture initiale trop tôt, délai hors écran porté à 2,4 s pour Services. Vues système et session vérifiées sur sora (151 et 61 services en avancé). Paquet dérivé de preview66 via dpkg-deb, installé sur sora avec apt-get --no-remove. SHA-256 et rendu installé vérifiés. Actions testées sur données simulées, aucun service réel modifié. Suite prévue : Hajime (démarrage et noyaux).

## 19 décembre 2026 — Musubi Qt, Hajime (preview68)

Base d26a7b0, sans commit. Page `--sora hajime` via musubictl, onglets Durée, Noyaux, Menu et Journal. Confirmation avant modification. Suppression limitée aux noyaux proposés par le module. Édition libre des paramètres et redémarrage UEFI ponctuel accessibles via GTK.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-boot-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (27/27). Tests ciblés relancés après précision du dialogue os-prober (2/2). Quatre rendus hors écran vérifiés sur sora. Paquet dérivé de preview67 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Aucune modification réelle de GRUB, des noyaux ou du démarrage pendant les essais. À valider en VM. Suite prévue : Sobi (manettes et périphériques).

## 19 décembre 2026 — Musubi Qt, Sobi (preview69)

Base d26a7b0, sans commit. Page `--sora sobi` via musubictl, surveillance de /dev/input pendant la consultation, tests des commandes et vibrations, pilotes Xbox, écrans DDC/CI selon le schéma du module. Liens directs vers Bluetooth, clavier et souris et écrans Qt.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-peripheral-test musubi-boot-test musubi-service-test musubi-disk-test musubi-print-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (29/29). Rendu sur sora sans manette et simulation locale Xbox et écran HDMI. Paquet dérivé de preview68 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Aucun pilote activé. Branchement, vibrations et réglages DDC/CI restent à tester sur matériel réel. Suite prévue : Tsunagu (partage et accès à distance).

## 19 décembre 2026 — Musubi Qt, Tsunagu (preview70)

Base d26a7b0, sans commit. Page `--sora tsunagu` via musubictl, onglets Réseau, Partage et SSH. Adresses, nom de machine, découverte, dossiers mémorisés, Samba, exports NFS et réglages SSH. Mot de passe Samba conservé dans GTK pour éviter de le transmettre en argument de commande.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-sharing-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (31/31). Trois rendus hors écran sur sora, dialogue et partage simulés en local. Paquet dérivé de preview69 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Réglages des services inchangés. Partage réel, accès distant et modification des services à tester en environnement isolé. Suite prévue : Hashi (transfert entre ordinateurs).

## 19 décembre 2026 — Musubi Qt, Hashi (preview71)

Base d26a7b0, sans commit. Page `--sora hashi`, `--module hashi`, `--envoyer` et `--send` en Qt. Module utilisateur musubi-module-hashi en JSON, actions structurées sur l’entrée standard. Association par comparaison de codes, sélection du destinataire, réception, partages en lecture seule et suivi des transferts. Menu Hako existant conservé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-hashi-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(musubi-.*|hako)$' -j4 --output-on-failure` réussis (34/34). Rendu sur sora avec Hashi désactivé et simulation locale de la sélection et des demandes. Paquet dérivé de preview70 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Aucun fichier envoyé. Association et transfert réels à vérifier sur deux machines. Suite prévue : Kudo (pilotes et micrologiciels).

## 19 décembre 2026 — Musubi Qt, Kudo (preview72)

Base d26a7b0, sans commit. Page `--sora kudo` via musubictl, onglets Matériel, Calcul GPU et Sources. Commandes limitées aux propositions et réglages du module. Confirmation avant installation ou modification des dépôts.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-drivers-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (35/35). Trois rendus hors écran sur sora et simulation locale du dialogue de pilote tiers. Paquet dérivé de preview71 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. État Kudo inchangé, aucune installation de pilote ni vérification OpenCL réelle. Suite prévue : Mamori (santé et entretien).

## 19 décembre 2026 — Musubi Qt, Mamori (preview73)

Base d26a7b0, sans commit. Page `--sora mamori` via musubictl, onglets Santé, Mises à jour, Entretien et Mémoire. Actions validées sur le dernier relevé et le schéma du module. Confirmation des modifications et nettoyages. Avis de redémarrage en attente déjà présent avant installation.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-maintenance-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (37/37). Quatre rendus hors écran sur sora, dialogue de réduction du journal simulé en local. Paquet dérivé de preview72 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Réglages inchangés. Aucun nettoyage, redémarrage de service ou déploiement de mises à jour via Mamori. Actions réelles à tester en VM. Suite prévue : Kaeru (sauvegarde et restauration).

## 19 décembre 2026 — Musubi Qt, Kaeru (preview74)

Base d26a7b0, sans commit. Page `--sora kaeru` via musubictl, onglets Sauvegarder, Restaurer et Options. Choix du disque ou dossier hors du dossier personnel, planification, progression, copies accessibles individuellement, restauration de la dernière copie et conservation de 3 à 60 versions.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-backup-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (39/39). Rendu sur sora sans destination et trois onglets simulés avec disque USB. Paquet dérivé de preview73 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. État de Kaeru inchangé. Aucune sauvegarde ou restauration réelle, à tester sur données temporaires en VM. Suite prévue : Gaming (Steam, Proton et Vulkan).

## 19 décembre 2026 — Musubi Qt, Gaming (preview75)

Base d26a7b0, sans commit. Page `--sora gaming` via musubictl, onglets Steam et Proton, Vulkan, Performances. Actions limitées aux choix exposés par Gaming. Confirmation avant installation ou suppression. Accès à Sobi et Kudo.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-gaming-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (41/41). Trois rendus hors écran sur sora et simulation locale du dialogue de suppression de GE-Proton. Paquet dérivé de preview74 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. État Gaming inchangé. Steam installé mais dossier de compatibilité absent, i386 désactivé et Vulkan non vérifié. Lancement de Steam et modifications réelles non testés. Suite prévue : GameShift (matériel et performances).

## 19 décembre 2026 — Musubi Qt, GameShift (preview76)

Base d26a7b0, sans commit. Page `--sora gameshift` et `--module gameshift` en Qt. Découverte des exécutables et AppImages locales, choix mémorisé et résumé matériel. GameShift conserve sa propre fenêtre. Les 25 entrées principales de Musubi ont une route Qt.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-gameshift-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (43/43). Lancement simulé avec exécutable temporaire, détection de l’AppImage dans Téléchargements vérifiée hors écran sur sora sans lancer GameShift. Paquet dérivé de preview75 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement de la page installée vérifiés. Suite prévue : audit de parité GTK, doublons et harmonisation des pages Qt.

## 19 décembre 2026 — Claude Code, Musubi Qt, Outils (preview77)

Reprise après l’arrêt de Codex. Son travail est d’abord committé tel quel (`de432f8`), avec les cinq couleurs du bandeau d’accueil justifiées (test « couleurs » en échec avant). Ajout de `experiments/musubi/tools.h`, `ToolSettings.qml`, `tools-test.cpp` ; routes `--sora profiles|history|modules|about`. Messages de musubictl débarrassés de leurs conseils de terminal pour toutes les pages de modules.

`cmake --build /tmp/tmp.gEWF9DZ2oA -j8` et `ctest -j4` réussis (62/62). Paquet construit par `scripts/kvm/package.sh`, installé dans la VM et sur le PC (SHA-256 du binaire identique au paquet, page Historique rendue hors écran sur le PC).

Essais réels en VM, avec la fenêtre de mot de passe Sora : masquer puis réafficher Inku (la page quitte la rubrique Appareils), appliquer le profil Développement (échec « Aucun SSD détecté » bien annoncé), annuler la limite des journaux. Non testé : désinstaller et installer un module, annulation d’un réglage personnel. Les actions des autres pages Musubi restent à essayer en VM, comme noté par Codex.

## 19 décembre 2026 — Claude Code, boutons latéraux de la souris (preview78)

Demande de Getsugah : boutons retour et suivant de la souris dans l’interface. Composant `Sora.UI/NavButtons.qml`, branché dans Hako (dossier précédent et suivant, dans le panneau survolé), Musubi, Tana, Kagami (photo précédente et suivante), Tsutsumi (retour : dossier parent) et le centre de contrôle (retour). Musubi et Tana gagnent un historique « suivant » et Alt+Droite. Dans Tana, retour ferme d’abord l’image agrandie.

ctest 62/62. Vérifié en VM par de vrais clics latéraux (retour puis suivant) : Hako, Musubi, Tana, Kagami. Non essayés : Tsutsumi, centre de contrôle, double panneau de Hako. Installé sur le PC ; la MX Master 2S y déclare BTN_SIDE et BTN_EXTRA, appui réel à confirmer par Getsugah. Myaku, Fude et Kotoba n’ont pas de navigation à parcourir.

## 19 décembre 2026 — Claude Code, dossier partagé iPhone → PC

Besoin de Getsugah : envoyer des fichiers (hors photos et vidéos, qui passent par Immich) de l’iPhone au PC sans courriel. Sur le PC : Samba activé par `musubictl set tsunagu samba on`, puis partage « Depuis le téléphone » (~/Depuis le téléphone) écrit à la main dans /etc/samba/smb.conf (original : smb.conf.avant-sora) : mot de passe obligatoire, écriture, réseau local seulement, SMB3, partages par défaut de Debian coupés, `unix password sync = no`.

Vérifié depuis Kaji avec un mot de passe temporaire, effacé ensuite : aller-retour identique d’un fichier de 3 Mo au nom accentué, refus sans mot de passe, avec un mauvais mot de passe et vers le dossier personnel. Reste à Getsugah : choisir le mot de passe, puis essai réel depuis l’iPhone.

À corriger dans Musubi (Tsunagu) : « Partager un dossier » ne propose qu’un accès libre en lecture seule (aucun choix mot de passe et écriture) ; l’installation de Samba tire les paquets recommandés (winbind, PAM, contrôleur de domaine), retirés à la main ici ; pas de restriction au réseau local ; `unix password sync` laissé à yes. AirDrop : Owly (github.com/t4t5/owly, MIT, Rust) annonce l’AX210 pris en charge ; non essayé, option possible de Hashi.

## 19 décembre 2026 — Claude Code, première ISO Sora habillée (preview80)

Demande de Getsugah : « la première ISO, comme décidé niveau conf ». Installeur Debian conservé, sous-volumes au formatage, pas de Calamares (docs/DECISIONS.md). ISO : dist/iso/sora-debian13-preview80-2.iso (813 Mo, .sha256 à côté), sora-session 0.1~preview80 et musubi 0.5.5 reconstruit. Non installé sur le PC.

Fait :
- scripts/iso/sora-sous-volumes : @rootfs, @home, @log, @cache, @tmp, @flatpak, @snapshots, écrits dans fstab. sora-instantanes gère /.snapshots séparé (préparation et restauration) et l'ancienne disposition.
- Habillage scripts/iso/habillage : menus GRUB et ISOLINUX en français, installeur graphique sombre, police Inter, bandeau Sora. Nom « sora » proposé, question du domaine supprimée.
- Aucun paquet recommandé, installeur compris : 1074 paquets au lieu de 1168 au premier essai, 3,7 Go occupés.
- Défauts trouvés par les essais et corrigés : GRUB signé absent sans les recommandés ; ukui-polkit, Qt 5 et OpenCV entraînés par nm-connection-editor (sora-session fournit maintenant polkit-1-auth-agent) ; GRUB en texte quand la grande police était chargée avant gfxterm ; Hako montrait chaque sous-volume comme un périphérique ; Myaku comptait l'espace une fois par sous-volume.

Vérifié en VM :
- Installation graphique complète au clavier avec Secure Boot actif, puis démarrage, connexion et bureau (ISO preview79, mêmes scripts).
- Installation automatique en UEFI simple, répétée avec les paquets finals : session, sous-volumes, aucun service en échec, espace disque juste dans Myaku.
- Restauration d'un instantané : paquet et fichier ajoutés disparus, /home et /var/log conservés, ancien système supprimable.
- Hako, Kotoba, Fude, Kagami, Tsutsumi, Tana, Myaku, Musubi, Capture et Firefox s'ouvrent sur le système neuf. ctest 62/62.
- ISO finale : sommes de contrôle justes, menus UEFI et BIOS, installeur graphique lancé depuis le BIOS.

Non vérifié : vraie machine (Wi-Fi, Bluetooth, carte AMD, plusieurs disques), installation BIOS jusqu'au bout, disque chiffré, /home sur une partition séparée, modes expert, secours et synthèse vocale. Une connexion Internet est nécessaire pendant l'installation. Avec Secure Boot, GRUB refuse la police Inter et garde la sienne. Le menu du système installé garde les noms d'entrées de Debian, en anglais.

## 19 décembre 2026 — Claude Code, ISO et clé Ventoy (preview80-2)

Essai de l'ISO sur une clé Ventoy 1.1.19 virtuelle. Premier passage : le choix présélectionné « utiliser le plus grand espace disponible » visait la clé elle-même. Corrigé par scripts/iso/sora-disques (choix supprimé, support d'installation retiré de la liste des disques). Second passage : installation graphique complète depuis Ventoy en UEFI, avec un deuxième disque resté intact (début comparé avant et après), système démarré sans service en échec, session ouverte. Secure Boot avec Ventoy non essayé.

ISO sora-debian13-preview80-2.iso copiée sur la clé Ventoy de Getsugah (branchée sur son PC), somme relue sur la clé et identique ; les fichiers déjà présents n'ont pas été touchés. Prochaine étape : essai sur une vraie machine.

## 19 décembre 2026 — Claude Code, dépôt APT maison (lecture seule)

Dépôt aptly de Veyra sur le serveur ZimaOS joignable depuis Kaji (clé SSH dédiée) et depuis le PC. Canal alpha signé et valide, 8 paquets Veyra ; canal stable jamais publié. Rien créé ni publié pour Sora. Proposition : dépôt aptly séparé, préfixe « sora » et clé de signature propre, sans modifier nginx, Compose ni les dépôts Veyra. En attente de l'accord de Getsugah.

## 19 décembre 2026 — Claude Code, dépôt APT Sora en ligne

Avec l'accord de Getsugah : dépôt `sora` créé sur le ZimaOS, sora-session 0.1~preview80 et musubi 0.5.5-1 publiés. Voir docs/DEPOT.md.

Vérifié : signature et sommes relues par HTTP ; index et clé Veyra identiques avant et après ; republication de la même version refusée ; mauvaise empreinte refusée sans rien modifier ; machine virtuelle passée de preview78 à preview80 par `apt-get upgrade`, système `running`, aucun service en échec. Non vérifié : mise à jour depuis Tana, installation neuve de Musubi par le dépôt, publication d'une deuxième version.

Prochaine étape : configurer le PC de Getsugah (accord à demander), puis l'ISO.

## 19 décembre 2026 — Claude Code, PC de Getsugah branché sur le dépôt

Avec son accord : dépôt ajouté par `configurer.sh`, puis `apt-get install --only-upgrade` : sora-session preview78 → preview80, musubi 0.5.4 → 0.5.5 ; aucun autre paquet ajouté ni retiré, système `running`. Session non redémarrée : le nouveau shell sera chargé à la prochaine connexion, rien n'a encore été vu à l'écran par Getsugah. Prochaine étape : ajouter le dépôt à l'ISO, tester Tana avec la prochaine preview.

## 19 décembre 2026 — Claude Code, nom des applications au-dessus de leur icône (preview81)

Retour de Getsugah après redémarrage de son PC en preview80 (noyau Liquorix 7.3.9) : tout fonctionne. Demande : nom du dock au-dessus de l'icône survolée, et non au centre. Fait : l'étiquette occupe une bande de la largeur de l'écran et suit `desktop.hintX` ; les messages généraux (`hintX` = -1) restent au centre.

Vérifié : ctest 62/62 ; machine virtuelle en preview81, survol de quatre icônes fixes et disparition hors du dock. Non vérifié : plusieurs écrans, icônes épinglées, message « Copié », clics à travers la bande pendant qu'un message est affiché. Paquet non publié sur le dépôt : accord à demander.

## 19 décembre 2026 — Claude Code, preview81 publiée

preview81 publiée sur le dépôt Sora (deuxième version, `aptly publish update` vérifié) et installée par Getsugah depuis Tana (PackageKit, vu dans l'historique APT de son PC) : mise à jour par Tana validée. Sa session n'a pas encore été rouverte : le nouveau dock reste à confirmer à l'écran. Prochaine étape proposée : ISO qui configure le dépôt.

## 19 décembre 2026 — Claude Code, croix des onglets (preview82)

Demande de Getsugah : croix rouge des onglets de Kotoba. C'était la croix de fermeture par défaut de Fusion ; redessinée dans ui/qtstyle (PE_IndicatorTabClose), donc valable pour toute application Qt Widgets au style Sora. Info-bulle « Close Tab » traduite.

Vérifié : ctest 62/62, machine virtuelle en preview82 (repos, survol, fermeture d'un onglet), thème sombre. Non vérifié : thème clair. Non publié : accord à demander.

## 19 décembre 2026 — Claude Code, dock sans limite d'icônes (preview83)

Demandes de Getsugah : publier chaque correctif sur le dépôt sans redemander ; retirer la limite du dock. Les limites de 6 applications épinglées et de 6 ouvertes sont supprimées. Au-delà de la largeur de l'écran, les icônes se resserrent puis rapetissent. La vue des fenêtres transmet l'abscisse du clic et le dock trouve l'icône, au lieu de la déduire de sa largeur.

Vérifié : ctest 62/62 ; machine virtuelle en 1280 × 800 avec 26 icônes : clic direct et trois clics dans la vue des fenêtres lancent la bonne application, nom au-dessus de l'icône. Non vérifié : plusieurs écrans, plus de 6 applications ouvertes non épinglées, épinglage au clic droit au-delà de 6, petites et grandes icônes. preview83 publiée ; elle contient aussi la preview82 (croix des onglets).

## 19 décembre 2026 — Claude Code, Kura et g933ctl sur le dépôt

À la demande de Getsugah (« tous nos paquets ») : kura 0.3.1-1 et g933ctl 0.4.7-1 publiés, binaires identiques à ceux de son PC, où apt les rattache maintenant au dépôt. Non publiés, car absents de son PC : gameshift (alpha), coolerdisplay, rkclock.

## 19 décembre 2026 — Claude Code, GameShift, CoolerDisplay et rkclock sur le dépôt

À la demande de Getsugah : gameshift 0.5.0~alpha7-1, coolerdisplay 0.1.0-1 et rkclock 0.1.0-1 publiés. Dans la machine virtuelle : installation depuis le dépôt (avec kura et g933ctl) puis retrait sans erreur, système `running`, aucun service en échec. Non vérifié : ouverture des applications et fonctionnement avec le matériel concerné.

## 20 décembre 2026 — Claude Code, logiciels du dépôt dans Tana (preview84)

Demande de Getsugah : Kura, G933, GameShift, CoolerDisplay et rkclock n'apparaissaient pas dans Tana, faute de fiches AppStream. Catalogue Sora ajouté (experiments/tana/catalogue), source « Sora » distincte de Debian dans Tana, filtre « Sora » dans Installées, pas de bouton « Ouvrir » pour les services sans fenêtre. Voir docs/DEPOT.md.

Vérifié : ctest 62/62 ; machine virtuelle : les cinq fiches trouvées par la recherche, CoolerDisplay installé puis désinstallé depuis Tana. Non vérifié : ouverture de Kura, G933 et GameShift depuis Tana, mise à jour d'un de ces logiciels, thème clair. preview84 publiée sur le dépôt.

## 20 décembre 2026 — Claude Code, listes par source dans Tana (preview85)

Demande de Getsugah : parcourir les applications par source, dont son dépôt. Section « Par source » dans la barre latérale (Sora, Flathub, Debian), même page que les catégories, filtrable par catégorie. Une source absente ou désactivée n'est pas listée. Une fiche ouverte depuis une source la présélectionne.

Vérifié : ctest 62/62 ; machine virtuelle : liste Sora (5), Flathub (3416), Debian filtrée Audio et vidéo (284), OBS ouvert depuis Debian avec Debian présélectionné, clic dans la barre latérale. Non vérifié : Flathub désactivé, petite fenêtre, thème clair. preview85 publiée sur le dépôt.

## 20 décembre 2026 — Claude Code, capture d'écran sur deux écrans et gestes directs (preview86)

Défaut signalé par Getsugah : pour capturer l'écran de droite, l'image s'affichait sur celui de gauche. Cause : les calques de capture n'avaient pas de position et Qt les rattachait tous à l'écran de gauche. Chaque calque, et la pastille d'enregistrement, est maintenant placé sur son écran (`Capture::pin`, même règle que `Outputs::pin`).

Gestes en photo : la zone tracée est prise au relâchement, un clic prend la fenêtre ou l'écran visé ; plus de cadre au départ. Clic droit ou Échap ferme. En vidéo, la zone reste ajustable et le bouton rouge lance l'enregistrement.

Vérifié : ctest 62/62 ; `experiments/capture/check.sh` complété par un essai à deux écrans virtuels, en échec avec l'ancien programme (les calques tous à gauche) et réussi avec le nouveau ; machine virtuelle à un écran : zone 400 × 300, simple clic sans effet, clic droit, fenêtre, clic sur la barre sans effet, écran entier, vidéo d'une zone. Non vérifié : photo prise sur le second écran et pastille vidéo sur le second écran, à essayer sur le PC (2560×1440 et 1920×1080).

## 20 décembre 2026 — Shinka

Publication par scripts/depot/publier.sh de shinka, shinka-cli et shinka-server 0.6.0-1 et shinka-engine 13530-1. Signature, SHA-256, installation APT Debian 13 en conteneur, shinka engine et shinka-ui --check validés. Fiche Tana préparée pour la prochaine publication de sora-session.

## 20 décembre 2026 — Claude Code, Shinka dans Tana (preview87)

Fiche préparée par Codex, livrée avec sora-session preview87. Vérifié : ctest 62/62 ; machine virtuelle : Shinka dans la liste Sora (6 applications), fiche ouverte, installation par apt depuis le dépôt. Dans la fenêtre de Shinka, avec stories260K.gguf sur processeur : optimisation Quick, activation du profil, démarrage du serveur et réponse à une question. Non vérifié : installation depuis le bouton de Tana, bouton Parcourir, vrai modèle et GPU (Vulkan) depuis la fenêtre, RX 7800 XT.

## 20 décembre 2026 — Claude Code, Shinka 0.7.0

Projet ../Shinka (dépôt Git local créé, commits bd9dabf et fbe580d, rien en ligne). À la demande de Getsugah : catalogue de modèles avec indication de compatibilité, téléchargement vérifié, discussion suivie, interface simplifiée. Corrigé au passage : mesures refusées sur un système en français, plantage du pilote Mesa 25.0.7 avec Flash Attention (même version sur le PC), ancienne interface conservée après une mise à jour.

shinka, shinka-cli et shinka-server 0.7.0-1 publiés sur le dépôt. Vérifié : tests cargo et API en français, réglage de Gemma 4 12B sur la RX 6700 XT, mise à jour 0.6.0 vers 0.7.0 dans la machine virtuelle. Non vérifié : RX 7800 XT, autres modèles du catalogue, téléchargement réel depuis la fenêtre. Détails dans ../Shinka/TESTING.md.

## 20 décembre 2026 — Claude Code, Shinka 0.8.0

À la demande de Getsugah : discussions enregistrées sur le PC, liste, recherche et reprise. shinka, shinka-cli et shinka-server 0.8.0-1 publiés sur le dépôt (commit 6fe1b76 dans ../Shinka, rien en ligne). Vérifié : tests/discussions.sh, tests cargo et API, parcours complet dans la machine virtuelle. Non vérifié : fermeture pendant une réponse, grand nombre de discussions. Détails dans ../Shinka/TESTING.md.

## 20 décembre 2026 — Claude Code, Shinka 0.9.0

À la demande de Getsugah : droits du modèle sur un dossier (lecture, sur accord, écriture libre) et Internet avec recherche. Corrigé au passage : carte graphique écartée à tort pour Gemma 4 E4B. shinka, shinka-cli et shinka-server 0.9.0-1 publiés sur le dépôt (commit 9d2fb02 dans ../Shinka, rien en ligne). Vérifié : tests files, web, discussions, cargo et API ; Qwen3.5 9B et Gemma 4 E4B sur la RX 6700 XT ; parcours à la souris dans la machine virtuelle. Non vérifié : RX 7800 XT, Gemma 4 26B avec les outils. Détails dans ../Shinka/TESTING.md.

## 20 décembre 2026 — Claude Code, Shinka 0.10.0

À la demande de Getsugah : interface refaite, choix du contexte (4k à 128k) et de la réflexion (sans, courte, libre), vitesse affichée en direct, écran de réglage en cours avec des valeurs mesurées, réglage plus court. Corrigé au passage : message perdu juste après un changement de modèle. shinka, shinka-cli et shinka-server 0.10.0-1 publiés sur le dépôt (commit c15e51d dans ../Shinka, rien en ligne).

Vérifié : cargo 20 + 9, clippy, API, discussions, files, web ; Qwen3.5 4B et gpt-oss 20B sur la RX 6700 XT (réglage approfondi de gpt-oss : 20 essais, 269 s) ; mise à jour 0.9.0 vers 0.10.0 et parcours à la souris dans la machine virtuelle, thèmes sombre et clair. Non vérifié : durée du réglage sur la RX 7800 XT, contexte de 128k, fenêtre étroite, dossier et Internet avec un vrai modèle dans la nouvelle interface (seulement leurs tests automatiques). Détails dans ../Shinka/TESTING.md.

Prochaine tâche : retour de Getsugah sur le PC.

## 20 décembre 2026 — Claude Code, Shinka 0.11.0

À la demande de Getsugah : panneau de droite avec la place prise par le modèle sur la carte et en mémoire, et les températures de jonction et de mémoire de la carte. Corrigé après examen de ses mesures : vitesse en discussion longue très sous-estimée (25 affichés, 41 réels), place libre de la carte inutilisée par le réglage. shinka, shinka-cli et shinka-server 0.11.0-1 publiés sur le dépôt (commit d2b5b1a dans ../Shinka, rien en ligne).

Vérifié : cargo 22 + 9, clippy, API, discussions, files, web ; gpt-oss 20B et Qwen3.5 4B sur la RX 6700 XT ; mise à jour 0.10.0 vers 0.11.0 dans la machine virtuelle. Répartitions à 14, 12 et 10 couches mesurées sur la RX 7800 XT avec le moteur seul. Non vérifié : réglage 0.11.0 complet et nouveau panneau sur la RX 7800 XT, contexte de 32k ou plus avec Qwen4 35B. Détails dans ../Shinka/TESTING.md.

Prochaine tâche : retour de Getsugah après un nouveau réglage de Qwen4 35B sur son PC.

## 20 décembre 2026 — Claude Code, GameShift 0.5.0~alpha7-2

À la demande de Getsugah : alpha7-2 (changements de Codex) publiée sur le dépôt Sora et sur GitHub (préversion v0.5.0-alpha.7-2-20261220, même fichier). Paquet reconstruit sans les chemins de Kaji ; code inchangé. Commits : 860a3c6 dans ../gameshift (non envoyé sur Gitea), 04ece7e dans ../gameshift-github-distribution.

Vérifié : 226 tests, lintian, mise à jour alpha7-1 vers alpha7-2 dans la machine virtuelle, bouton « Configurer l'accès à la puissance CPU » affiché sur Kaji, fichiers GitHub retéléchargés et identiques. Non vérifié : activation du service depuis ce bouton, affichage des watts sur le PC. Pas d'AppImage alpha.7.

En attente de l'accord de Getsugah : lecture de la puissance CPU séparée du service GPU (GameShift) ; réunion de shinka, shinka-cli et shinka-server en un paquet, avec correction de leur classement sous « Système Debian » dans Tana.

## 20 décembre 2026 — Claude Code, Shinka 0.12.0

À la demande de Getsugah : jauges pour la mémoire du modèle (carte et RAM) et répartition des couches entre carte et processeur. shinka, shinka-cli et shinka-server 0.12.0-1 publiés sur le dépôt (commit b380328 dans ../Shinka, rien en ligne).

Vérifié : cargo 23 + 9, clippy, API, discussions, files, web ; répartition calculée sur une copie du réglage Qwen4 35B de Getsugah (73 % carte, 27 % processeur) ; mise à jour 0.11.0 vers 0.12.0 et modèle démarré dans la machine virtuelle. Non vérifié : jauge de la carte en direct dans cette version (lecture inchangée depuis la 0.11.0), affichage sur la RX 7800 XT.

## 20 décembre 2026 — Claude Code, Shinka 0.12.1

Remarque de Getsugah sur la mise en page de la conversation. Défaut trouvé : les messages restaient collés à gauche alors que la saisie était centrée (fenêtre de 1900 px : 264-1032 contre 672-1472). Messages, demandes d'accord et saisie partagent maintenant une colonne centrée de 860 px au plus ; fondu en haut et en bas. shinka, shinka-cli et shinka-server 0.12.1-1 publiés sur le dépôt (commit ad24357 dans ../Shinka, rien en ligne).

Vérifié : positions identiques à 860, 1180 (avec et sans panneau) et 1900 px ; cargo 23 + 9, clippy, API, discussions, files, web ; mise à jour 0.12.0 vers 0.12.1 dans la machine virtuelle. Non vérifié : demande d'accord et réponse en cours d'écriture dans la nouvelle mise en page, thème clair. À confirmer par Getsugah : que c'était bien la gêne signalée.

## 20 décembre 2026 — Claude Code, applications lancées deux fois (preview88)

Défaut signalé par Getsugah : Tana s'ouvrait deux fois. Journal du PC : doubles lancements à 15-18 ms d'écart, Tana surtout, Myaku une fois, juste après l'ouverture de la vue des fenêtres. Cause : avec un dock par écran, un clic sur le dock dans cette vue est transmis à tous les docks ; dans `Connections`, `Screen` désigne l'écran principal, donc tous se croyaient visés (deux lancements depuis l'écran principal, aucun depuis l'autre). `Minato.qml` passe maintenant par `root.here`.

Second défaut trouvé par l'essai : le dock du second écran ne revenait pas après avoir été désactivé puis réactivé dans la même session (`Glyph.qml` du dock en conflit avec celui de Sora.UI). Renommé `DockGlyph.qml`.

Vérifié : `check.sh BUILD --screens-test` complété ; ancien code : 2 et 0 lancements, nouveau : 1 et 1 ; dock réactivé, fenêtres surgissantes et pages Musubi correctes ; ctest 62/62 ; machine virtuelle à un écran : mise à jour depuis preview87, dock affiché, un seul lancement de Fude depuis la vue des fenêtres. KWin ne se ferme pas toujours après cet essai : la réussite est jugée sur le fichier `success`. Non vérifié : les deux écrans réels du PC, après mise à jour et réouverture de session. Publié sur le dépôt.

## 20 décembre 2026 — Claude Code, Shinka 0.13.0

Demande de Getsugah, dans la barre de droite : quantification, réglages llama.cpp (MTP toujours visible, cache KV, batch, ubatch, caches, couches, experts, threads, Flash Attention), compactage des discussions. shinka, shinka-cli et shinka-server 0.13.0-1 publiés sur le dépôt (../Shinka, commit 1feb2e7, rien en ligne). Défaut trouvé et corrigé : « Réflexion : sans » était refusé par Qwen4.

Mesures Qwen4 35B IQ3_XXS sur Kaji (RX 6700 XT, 20 couches avec experts en mémoire, une mesure par cas, tokens/s texte / code) : origine 23,8 / 24,2 ; MTP 1 : 26,1 / 30,7 ; MTP 2 : 23,2 / 34,2 ; MTP 3 : 21,9 / 35,7 ; 26 couches en mémoire et cache d'experts 2 Go : 34,6 / 32,8. Lecture d'un long message : 346, ubatch 2048 : 742, cache d'experts : 265. MTP prend environ 600 Mio sur la carte.

Vérifié : cargo 27 + 9, clippy, API, discussions, files, web ; trois modes de réflexion avec Qwen4 ; options, liste, application et compactage pilotés hors écran ; mise à jour en machine virtuelle. Non vérifié : qualité d'un résumé par un vrai modèle, MTP et cache d'experts ensemble, gpt-oss sans réflexion, RX 7800 XT, message d'erreur d'un réglage trop lourd. Modèle d'essai supprimé.

## 21 décembre 2026 — Claude Code, Shinka sur GitHub

À la demande de Getsugah : dépôt public https://github.com/getsugah/Shinka créé avec `gh repo create --public --source . --push`. Seule la branche main, au commit 1feb2e7, est en ligne. Avant l envoi, l historique a été vérifié : aucun mot de passe, aucune clé, aucun e-mail réel. Le projet n a pas de licence. Les 48 fichiers modifiés et non enregistrés sur Kaji ne sont pas en ligne. Copie de travail aussi envoyée sur le PC, dans ~/Dev/Shinka.

## 21 décembre 2026 — Claude Code, Shinka 0.18.0 publiée

Travail de Codex (0.14.0 à 0.18.0) enregistré tel quel, puis envoyé sur le dépôt APT et sur GitHub. Vérifié : clippy, cargo 30 + 9, api, discussions, files, memory-chat, web, memory.py, yume.py. Essai en machine virtuelle sans relecture du résultat, à la demande de Getsugah, qui teste lui-même. Les tests « live », browser.py et le moteur Shikō n ont pas été lancés.

## 21 décembre 2026 — À FAIRE dans Shinka (demande de Getsugah, après la remise à zéro du quota)

1. Barre de droite tronquée : les valeurs des réglages du moteur et de la vitesse sont coupées (« Compa », « 72 toke », « Processeur 3 »). Capture de Getsugah avec Qwen4 IQ4_XS.
2. Compactage : il échoue quand le contexte est presque plein (15,0 sur 16k). Le déclencher plus tôt, vers 75 %, pour laisser la place au résumé.
3. Budget d outils automatique : continuer tant que le travail avance, ne s arrêter que sur une boucle, un contexte presque plein ou un plafond de sécurité élevé ; nombre d outils utilisés affiché discrètement. Pas de profils.
Le moteur arrêté sur la capture n est pas un défaut : Getsugah l a coupé.

## 22 décembre 2026 — Claude Code, Shinka 0.18.1

Corrections 1 et 2 de la liste du 21 : `ui/Choice.qml` abrège le libellé et la valeur (150 px au plus) au lieu de déborder ; `ui/ChatPage.qml` compacte aussi dès que le contexte est rempli aux 3/4. Vérifié : `shinka-ui --check` hors écran, sans avertissement (une première version provoquait « recursive rearrange », corrigée). Non vérifié à l écran ni avec un vrai modèle : Getsugah teste. Publiée sur APT et GitHub. Reste : budget d outils automatique, tirage de Qwen sans réflexion.

## 22 décembre 2026 — Claude Code, Shinka 0.18.2

Retour de Getsugah : la barre de défilement recouvrait les valeurs. Barre de droite passée de 268 à 300 px (`ui/ChatPage.qml`), `rightPadding: 12` sur le ScrollView de `ui/SettingsPanel.qml`. Vérifié : `shinka-ui --check` sans avertissement. Non vérifié à l écran. Publiée sur APT et GitHub.

## 22 décembre 2026 — Claude Code, Shinka 0.18.3

Mots encore tronqués selon Getsugah : barre de droite passée à 320 px, « Budget des outils » devient « Outils ». `shinka-ui --check` sans avertissement ; non vérifié à l écran. Publiée sur APT et GitHub.

## 22 décembre 2026 — À FAIRE dans Shinka, retour du réglage 32k de Getsugah (Qwen4 IQ3_XXS, RX 7800 XT)

Résultat : 46 tokens/s, 41 en discussion longue, 42 couches, 12 experts en mémoire, VRAM libre min 0,87 Gio, pic RAM 26,9 Gio.
4. Passage de contexte sans relancer tous les essais : partir du profil existant, recalculer la place du cache KV.
5. Le réglage n a essayé ni le MTP (draft null) ni la Flash Attention (tous les essais « sans Flash », donc chaque essai Flash a échoué puis s est replié ; à 16k Flash marchait). Lire le journal du moteur sur le PC.
6. Écran de réglage : le JSON brut et les notes de développeur (KV q4, NUMA, mlock…) sont affichés ; les cacher derrière « Détails ».
7. Tirage de Qwen sans réflexion (boucles) : tirage plus varié et pénalité de présence automatiques.

## 22 décembre 2026 — Claude Code, Shinka 0.18.4

Point 5 de la liste : base des réglages du PC lue en lecture seule (run 3, contexte 32k, rapide). Les essais Flash (0, 2, 4, 6) et MTP (15) ont échoué avec « placement GPU non confirmé : aucun compteur GPU », pas par un plantage. `measure` dans `src/trial_server.rs` cherchait « offloaded N/ » dans les 256 derniers Ko du journal ; il lit maintenant les 8 premiers Mo (`head`). Vérifié : clippy, cargo 30 + 9, réglage complet de stories.gguf sur Kaji sans rejet. Non vérifié avec Qwen4 : le petit modèle ne reproduisait pas le cas ; Getsugah relance le réglage 32k. Publiée sur APT et GitHub.

## 22 décembre 2026 — Claude Code, Shinka 0.18.5

Demande de Getsugah après une analyse de optimizer.rs par Qwen4 (numéros de ligne comptés à la main, écarts jusqu à 22) : `read_file` (`ui/files.h`) préfixe chaque ligne par « numéro<TAB> », la description de l outil le dit, dernière ligne vide d un fichier retirée. Nouveau `ui/TextMenu.qml` : clic droit sur un message (copier, copier le message, tout sélectionner) et dans la saisie (couper, coller). Trouvé en testant : `tests/discussions.sh` échouait une fois sur deux, aussi sans ces changements ; le cache de `ui/discussions.h` comparait la date en millisecondes, il compare maintenant inode, date en nanosecondes et taille. Vérifié : files, memory-chat, web, api, discussions 6 fois sur 6, `shinka-ui --check` sans erreur. Non vérifié à l écran : le menu du clic droit. Publiée sur APT et GitHub.

## 22 décembre 2026 — Preview89, OSD et touches multimédias

Le shell affiche le volume, la sourdine et les états de Verr. Maj et Verr. Num. KWin route les touches du G933 vers la sortie active par le shell. Tests de compilation, QML, états et audio simulé réussis. Le DEB local est construit à partir de preview88 et vérifié. Affichage sur Sora et publication APT en attente.

Preview89 publiée à la demande de Getsugah. Le script du dépôt a vérifié la signature de l’index et le SHA-256 du DEB servi. La version 0.1~preview89 est visible dans `sora/trixie/main` pour amd64.

## 22 décembre 2026 — Preview90, presse-papiers

Correction du retour d’une ancienne copie après une sélection devenue vide. Les captures asynchrones d’offres remplacées sont ignorées. Régression reproduite avec l’ancien code et contrôlée avec le correctif sous KWin isolé. Le problème signalé au premier Ctrl+C après clic reste à confirmer dans les applications concernées. DEB local vérifié, publication et test sur Sora en attente.

Preview90 publiée sur APT à la demande de Getsugah. Le paquet est présent dans `sora/trixie/main` amd64. La signature et le SHA-256 servi ont été vérifiés. Les prochains correctifs Sora testés suivent ce même circuit.

## 23 décembre 2026 — Claude Code, presse-papiers validé sur le PC

Le bug persistait parce que la session du PC exécutait encore le shell lancé le 22 à 16 h 42, avant l installation de preview90 (`/proc/<pid>/exe` marqué « deleted »). Après redémarrage, shell lancé le 23 à 09 h 12 : Getsugah confirme que le test Firefox → Kotoba « semble concluant ». Correctif de Codex dans `experiments/panel/clipboard.{cpp,h}` toujours non enregistré dans Git, avec l OSD en cours ; rien commité par Claude pour ne pas mélanger ces travaux.

## 23 décembre 2026 — Mado

Mado ajoute un îlot centré avec les mesures CPU, GPU et RAM à 1 Hz et des détails au survol. Les applications publient des activités temporaires sur `org.sora.Mado1`. Le contrat et le client `sora-mado-demo` figurent dans `experiments/desktop/README.md`. Aucun commit ni paquet publié pour cette étape.

Compilation ciblée `cmake --build /tmp/tmp.gEWF9DZ2oA --target sora-probe sora-mado-demo mado-test myaku-test -j2` et CTest `mado|myaku|couleurs|tokens` réussis. QML Mado, syntaxe Bash et `git diff --check` vérifiés. Sous KWin isolé, le shell a affiché les compteurs AMD et validé fermeture, expiration, masque animé et respect de la zone exclusive de 56 px en maximisation et en plein écran. Le relevé seul a consommé environ 21 ms CPU sur 12 s. À reprendre sur une session réelle pour vérifier le survol au pointeur et le rendu avec les deux thèmes.

## 23 décembre 2026 — Réglages de Mado dans Musubi

Bureau → Bureau et dock → Mado permet de choisir indépendamment charge et température du CPU, charge et température du GPU et occupation de la RAM. Intervalle de 1, 2, 5 ou 10 s. Le shell applique et conserve les choix via `org.sora.Settings1`. Sans capteur, le relevé s’arrête et Mado apparaît uniquement pendant les activités.

Compilation incrémentale de `sora-probe`, CTest `mado|musubi-desktop|couleurs`, qmllint sur Mado et `git diff --check` réussis. Sous KWin isolé, choix appliqués par D-Bus, cadence de 5 s vérifiée, passage aux seules activités et retour à la RAM seule, puis relecture des choix après relance du shell. Musubi chargé hors écran sur le même bus. À vérifier au pointeur sur le bureau réel. Aucun commit ni déploiement.

## 23 décembre 2026 — Claude Code, preview91 (Mado, fermeture du shell)

Mado (Codex, 23 décembre) enregistré et publié. Avant publication, `check.sh` se figeait ou plantait à la fermeture du shell. Cause racine, établie sous gdb avec trois bancs réduits (shell seul, avec Mado, après verrouillage) : `quit()` atteint, `aboutToQuit` émis, puis `~PolkitAgent` → `PolkitQt1::Agent::Listener::~Listener` → `polkit_agent_listener_unregister` → `g_thread_join` sur un handle non initialisé (0x7ffff55f1b20). polkit-qt 0.200 laisse ce handle non initialisé tant qu’aucune inscription n’a eu lieu ; en `--selftest`, le shell ne l’inscrit jamais. Selon le déchet, blocage ou plantage GLib (`g_main_loop_quit` sur boucle libérée, `pthread_join` : No such process). Mado et le verrouillage hors de cause, `sora-sample` absent des bancs. Correctif : `PolkitAgent` devient un QObject ; `PolkitListener` (dérivé de Listener) n’est créé que dans `start()` pour s’inscrire. Bancs : fermeture en 0,3 s, ordre complet jusqu’à `exit_group`, aucun appel à `~Listener` sans inscription.

Autres défauts trouvés en validant :
- `qt6-svg-plugins` absent des dépendances de `sora-session` (icônes SVG du dock) ; ajouté. Il manquait aussi sur Kaji, installé.
- `check.sh`, étape Hako par défaut : la fenêtre ouverte par `gio open` était recherchée parmi les actives (échec sous `pipefail`), puis fermée avant d’être placée par KWin (rect nul), donc jamais fermée ; elle réapparaissait plus loin dans le dock à la place de l’épingle retirée. Le test ferme la nouvelle fenêtre par identifiant après son placement et vérifie sa disparition. Diagnostic de l’état du dock ajouté en cas d’échec du menu de Hako.
- Mado n’en était pas la cause : sans ses mesures 6/6, avec 5/6 avant correctif du test (minutage seulement).

Vérifié : `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 63/63, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` 8 passages sur 8 jusqu’à `success` (22 scénarios). Règle de publication ajoutée dans AGENTS.md. Non vérifié : Mado sur le bureau réel (survol, deux thèmes), zone transparente de la barre de 144 px face aux clics.

Publication preview91 (commit 0fae1aa) : décorations compilées depuis le même commit (`cmake -S experiments/decoration -B …/deco -DCMAKE_BUILD_TYPE=Release`), `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview91` → `dist/preview91/sora-session_0.1~preview91_amd64.deb` (dépend de `qt6-svg-plugins`). VM : installation réussie après `apt-get install -f` (un paquet Shinka plus ancien y laissait libqrencode4 et libqt6httpserver6 manquants, sans lien avec Sora), redémarrage, connexion : shell `/usr/lib/sora/sora-probe` de la preview91, Mado affiché. `scripts/depot/publier.sh` : publié et relu, l’index du dépôt annonce 0.1~preview91. Chez Getsugah : mise à jour puis redémarrage ou nouvelle session.

## 23 décembre 2026 (nuit) — Claude Code, preview92 : Mado déplié, consommation, activités, audit

Demande de Getsugah : vue dépliée de Mado à repenser (elle répétait la ligne compacte en liste), consommation en option, activités des applications tierces, audit ciblé. Travail fait sans validation intermédiaire (Getsugah couché).

- **Vue dépliée** (`desktop/Mado.qml`) : au survol, la ligne compacte s’efface et chaque mesure se détaille dans sa colonne (nom, valeur en grand, température, fréquence, consommation, ventilateur, jauge VRAM ou mémoire, swap). Plus de nom de pilote. Rendu vérifié hors session en sombre et en clair (outil de capture jetable dans le dossier temporaire), hauteur maximale environ 128 px dans la barre de 144 px.
- **Mesures** (`panel/madomonitor.cpp`) : réglage `madoPower` (« Consommation et fréquences, au survol », actif par défaut). Fréquence moyenne des cœurs (cpufreq), consommation du processeur par RAPL (`package-0`), consommation, limite, fréquence et ventilateur de la carte graphique (hwmon amdgpu), part de VRAM, swap. Essai sur le matériel de Kaji : `{"cpuFrequency":1886,"cpuPower":26,"gpuFan":0,"gpuPower":5,"gpuPowerCap":186,"swapUsed":"9,3 Go","vram":"47,3 Mo / 12 Go",…}`. La fréquence de la carte graphique au repos vaut 0 et n’est pas affichée. Sur le PC de Getsugah, valeurs lues à la main : 47 W, limite 212 W, 581 tr/min, 196 MHz.
- **RAPL** : `/usr/lib/udev/rules.d/70-sora-rapl.rules` (chmod 0444 de `energy_uj`) et `udevadm trigger` dans le postinst. Décision et risque Platypus dans docs/DECISIONS.md. Règle essayée sur Kaji (dans /run, puis retirée) : compteur lisible, 28 W.
- **Activités tierces** (`panel/madosources.cpp`, nouveau) : progression `com.canonical.Unity.LauncherEntry` (Firefox, Chromium, Electron), retirée avec `progress-visible` à faux, à la disparition de l’émetteur ou après dix minutes sans nouvelle ; lecture en cours MPRIS annoncée six secondes au début de la lecture et à chaque morceau, puis retour aux mesures. Réglages Musubi « Lecture en cours » et « Progression des applications ». `Mado::setLocal()` pour les activités du shell, `Describe()` pour les essais. Champs `caption` et `bar` pour l’affichage d’un morceau.
- **Tests** : `mado-test` couvre LauncherEntry (mise à jour partielle, application inconnue ignorée, retrait) et MPRIS (faux lecteur à deux interfaces, priorité de la progression, pause, réglage coupé, lecteur fermé). `check.sh` : scénario `SORA_MADO_OK` (émetteur Python vivant, capture `mado-activite.png`, retrait à la fermeture de l’émetteur).

Audit ciblé (après les déboires de la preview91) :
1. **Publication** : règle ajoutée dans AGENTS.md (commit 0fae1aa).
2. **Dépendances** : dans la VM preview91, bibliothèques réellement chargées par sora-probe et neuf applications Sora (272 fichiers, 188 paquets), comparées à la fermeture des dépendances de sora-session. Seul manque : gvfs (modules GIO, partages `smb://`/`sftp://` de Musubi). Installé par installer-sora.sh et donc par l’ISO ; ajouté aux Recommends pour les installations manuelles.
3. **Cycle de vie du shell** : tâches de fond relues (presse-papiers, Hoshi, Mado, périphériques, Wi-Fi). Aucune ne capture d’objet détruit avant elle ; ordre de destruction de main.cpp correct. Reste connu : quitter pendant une connexion Wi-Fi (jusqu’à 30 s) ou Bluetooth (15 s) retarde la fermeture, le pool de threads attendant la fin de la tâche.
4. **Suite de tests** : `check.sh` écrit désormais « check.sh : échec ligne N : commande » (piège ERR) et le répète dans le résumé en cas d’échec. Déjà utile ce soir : l’échec du nouveau scénario a été localisé à sa ligne du premier coup. Les autres fermetures de fenêtres de la suite attendent déjà leur fenêtre.

Vérifié : `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 63/63, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` 3 passages sur 3 jusqu’à `success` (23 scénarios). Non vérifié : survol réel de la vue dépliée dans la session de Getsugah ; Firefox et Chromium réels émettant LauncherEntry (seul le signal standard est testé) ; annonce MPRIS avec un vrai lecteur.

Publication preview92 (commit 91d9c07) : `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview92` → `dist/preview92/sora-session_0.1~preview92_amd64.deb` (règle RAPL, postinst `udevadm trigger`, Recommends gvfs-backends). VM : installation, redémarrage, connexion, shell preview92, aucune erreur QML ; survol de Mado avec `sora-pointer` : vue dépliée en colonnes (tirets, car la VM n’a ni capteurs ni RAPL). « Failed to load overview » (effet de vue d’ensemble intégré à KWin, kcmutils/milou absents) figure aussi dans les démarrages précédents : sans lien avec cette version, à traiter plus tard (désactiver cet effet dans la configuration KWin de la session). `scripts/depot/publier.sh` : publié et relu, l’index annonce 0.1~preview92. Chez Getsugah : mise à jour puis nouvelle session ; la règle udev s’applique dès l’installation.

Suite : vérifier sur le PC la consommation du processeur (règle RAPL), la vue dépliée avec les vraies valeurs, une progression Firefox (téléchargement) et l’annonce d’un morceau ; supprimer l’erreur de vue d’ensemble KWin ; Shinka (liste de la section Shinka).

## 24 décembre 2026 — Claude Code, instantanés Snapper dans Musubi (preview93, Musubi 0.5.6)

Demande de Getsugah : prise en charge de Snapper dans Musubi. Son PC avait déjà Snapper (configurations root et home, crochet apt, chronologie) via `sora-instantanes`, sans aucune interface.

- **Module kaeru** (dépôt musubi-sora, commit b33d7ab, version 0.5.6) : `modules/kaeru/src/snapper.rs`, section « Instantanés du système ». Liste (`snapper --jsonout`, du plus récent au plus ancien, libellés : régulier, avant/après une mise à jour des paquets, au démarrage, description libre), création (`--userdata important=yes`, nettoyage number : les 10 plus récents gardés), suppression, retour à un instantané par `sora-instantanes restaurer N --oui`, anciens systèmes `@rootfs-avant-…` (lus par `btrfs subvolume list`, supprimables par `sora-instantanes oublier`), interrupteurs : instantanés réguliers du système et des dossiers personnels (`snapper set-config TIMELINE_CREATE`), avant/après apt (`DISABLE_APT_SNAPSHOT` de /etc/default/snapper). Tant qu'une restauration attend le redémarrage : liste remplacée par « Restauration prête : redémarrez… », création et réglages verrouillés (ils modifieraient l'/etc de l'ancien système). Tests unitaires : JSON de Snapper, libellés, anciens systèmes, numéros.
- **sora-instantanes** : `restaurer N --oui` sans question, commande `anciens`, refus clair d'une seconde restauration avant redémarrage. Installé désormais par sora-session (/usr/sbin) ; installer-sora.sh ne le copie plus que s'il manque.
- **Musubi Qt** : page Sauvegarde, nouvel onglet « Instantanés » (8 premiers puis « Afficher les N instantanés », Supprimer et Restaurer par ligne avec confirmation, « Créer un instantané… » avec description facultative, anciens systèmes, instantanés automatiques). `backup.h` n'accepte que les numéros et noms présents dans le dernier relevé. Recherche « snapper », « instantanés », « btrfs » → onglet Instantanés. sora-session dépend de musubi (>= 0.5.6).

Vérifié :
- PC de Getsugah, lecture seule (module de test lancé en root puis supprimé) : 38 instantanés du système, 10 des dossiers personnels, interrupteurs à leur vraie valeur.
- VM (installation ISO, Btrfs, Snapper) avec musubi 0.5.6 et preview93 : Musubi ouvert depuis le dock, recherche « snapper », création « Avant essai » (autorisation polkit, instantané 282, important=yes), suppression, restauration de l'instantané 281 : `@rootfs-avant-20261224-001822` gardé, redémarrage, racine sur `@rootfs`, fichier témoin de /etc disparu, fichier témoin du dossier personnel conservé, aucun service en échec, Snapper fonctionnel (instantané de démarrage créé). Ancien système supprimé par `musubictl run kaeru forget_system`, les trois interrupteurs aller-retour par `musubictl set`.
- `cargo test --workspace` (musubi-sora) réussi, `cargo clippy -p musubi-module-kaeru` sans avertissement.
- `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 63/63, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : passage 1 `success`, passage 2 échec à l'étape du menu de Hako dans le dock (clic droit sans menu, minutage déjà rencontré, sans lien avec Musubi), passages 3 et 4 `success` (23 scénarios).

Limites : lancé par SSH hors de la session graphique, Musubi reçoit « Autorisation refusée » (pas d'agent polkit) : normal. Polkit redemande le mot de passe à chaque action (politique de Musubi, message anglais « Authentication is required to change system settings » à traduire). Pas de démarrage direct sur un instantané depuis GRUB (grub-btrfs absent de Debian 13). Instantanés des dossiers personnels : liste non affichée (dossier /home/.snapshots réservé à root), seulement le nombre.

Publication (commit 09aaf7b, musubi-sora b33d7ab) : `packaging/build-packages.sh deb` → musubi_0.5.6-1_amd64.deb ; `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview93` → `dist/preview93/sora-session_0.1~preview93_amd64.deb` (dépend de musubi >= 0.5.6, contient /usr/sbin/sora-instantanes). `scripts/depot/publier.sh` pour les deux : publiés et relus, l'index annonce musubi 0.5.6-1 et sora-session 0.1~preview93. Chez Getsugah : mise à jour, puis Musubi → Sauvegarde → Instantanés (pas besoin de redémarrer).

Suite : vérifier l'onglet sur le PC ; traduire le message polkit de Musubi ; menu de Hako dans check.sh (échec intermittent) ; erreur de vue d'ensemble KWin ; Shinka.

## 24 décembre 2026 — Claude Code, démarrage sur un instantané depuis GRUB (grub-btrfs, preview94, Musubi 0.5.7)

Question de Getsugah : récupérer les sources de grub-btrfs (absent de Debian 13) est-il jouable ? Réponse : oui, avec un risque maîtrisable ; Getsugah a donné son accord « si le risque en vaut la chandelle ». Décision détaillée dans docs/DECISIONS.md.

- **Paquet grub-btrfs** (`scripts/grub-btrfs/`) : `construire.sh [sortie]` télécharge l'archive v4.14 (SHA-256 vérifié), applique `sora.patch` (seuls les instantanés Snapper du système dotés du script d'initramfs Sora, libellés français, `LC_ALL=C.UTF-8`), installe `config` (sous-menu « Instantanés du système », 20 instantanés, colonnes date et description, `systemd.mask` de Snapper, grub-btrfsd et systemd-remount-fs), grub-btrfsd et son service (+ `sora.conf` : menu régénéré au démarrage), `sora-instantane.hook` (module overlay) et `sora-instantane.local-bottom` (couche overlayfs sur tmpfs, chemin noté dans /run/sora-instantane/source). postinst : `update-initramfs -u -k all`, grub-btrfsd activé, `update-grub` (échecs signalés sans bloquer apt). → `grub-btrfs_4.14-0sora1_all.deb`.
- **sora-instantanes** : détecte le démarrage sur un instantané (racine overlay + /run/sora-instantane/source), n'y autorise que `garder`, `etat`, `anciens` ; `garder [--oui]` = restauration de l'instantané démarré (fonction `restore` commune avec `restaurer`) ; `etat` : normal, restauration en attente, instantané N, instantané N gardé.
- **Musubi** (musubi-sora 80ecbd8, 0.5.7) : `keep_snapshot` « Garder cet état », message orange « Démarré sur l'instantané N du … », création et interrupteurs verrouillés, anciens systèmes lus via /run/sora-instantane/lower. Qt : bouton « Garder cet état… » à la place de « Créer un instantané… », `backup.h` (keep_snapshot sans valeur), tests 14 et 15 de backup-test.
- sora-session preview94 dépend de musubi (>= 0.5.7) et grub-btrfs (>= 4.14-0sora1) ; installer-sora.sh et construire-iso.sh exigent `grub-btrfs_*.deb` dans le dossier des paquets.
- check.sh, étape Zen : la zone de Mado (mesures processeur et mémoire) est masquée dans la comparaison avant/après, comme l'horloge ; un passage a échoué à 416 pixels pour 400 permis, uniquement dans Mado, pendant une compilation en parallèle.

Vérifié dans la VM (disposition Debian : `@rootfs/.snapshots`, comme le PC) :
- installation : initramfs avec `scripts/local-bottom/sora-instantane` et `overlay.ko`, grub-btrfsd actif, menu régénéré après chaque instantané (apt pre/post, boot, manuel) ; menu GRUB affiché à l'écran (réglage `GRUB_TERMINAL="console serial"` propre à la VM), libellés français.
- démarrage sur l'instantané 295 : racine overlay, fichier témoin de /etc créé après l'instantané absent, dossier personnel intact, écriture possible, Snapper et grub-btrfsd masqués ; seul échec systemd-remount-fs (corrigé ensuite par systemd.mask). `sora-instantanes garder --oui` puis démarrage normal : racine `@rootfs` dans l'état de 295, aucun service en échec, menu à jour.
- démarrage sur l'instantané 311 (« essai-grub ») : aucun service en échec ; Musubi ouvert depuis le dock, recherche « snapper », onglet Instantanés : message, « Garder cet état… », confirmation, mot de passe polkit, résultat « Redémarrez pour retrouver cet état… » ; redémarrage : `@rootfs` dans l'état de 311 (témoin absent), dossier personnel intact, aucun service en échec.
- `cargo test --workspace` réussi, clippy kaeru sans avertissement ; `cmake --build`, `ctest` 63/63.
- `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : un premier passage en échec à l'étape Zen (Mado, voir ci-dessus, avant correction) ; après correction, passage 1 en échec à l'étape du menu de Hako dans le dock (ligne 1047, échec intermittent déjà connu), passages 2 et 3 `success` d'affilée (23 scénarios).

Limites : seuls les instantanés pris après l'installation du paquet apparaissent dans le menu (le premier : l'instantané « après » de la mise à jour). Disposition ISO (`@snapshots` séparé) prévue dans les scripts mais non essayée. En mode instantané, « Stockage système » de Musubi montre la couche en mémoire. Colonnes du menu GRUB décalées d'un caractère par lettre accentuée (largeur en octets de printf dans bash). Sur le PC, `update-initramfs -k all` régénère les quatre noyaux à l'installation (un peu long).

Publication (commits 358606d et 5351ccc, musubi-sora 80ecbd8) : paquets reconstruits depuis le commit (`scripts/kvm/package.sh` → `dist/preview94/sora-session_0.1~preview94_amd64.deb`, `scripts/grub-btrfs/construire.sh dist/preview94`, `packaging/build-packages.sh deb` → musubi_0.5.7-1). `publier.sh` a d'abord refusé grub-btrfs (liste fixe de noms) alors que musubi et sora-session passaient : sora-session preview94 est resté quelques minutes sans sa dépendance (apt l'aurait seulement retenu). grub-btrfs ajouté à la liste (et à docs/DEPOT.md), puis publié ; l'index annonce grub-btrfs 4.14-0sora1 (Architecture all, servi dans binary-amd64), musubi 0.5.7-1 et sora-session 0.1~preview94. À l'avenir : publier une nouvelle dépendance avant le paquet qui la réclame.

Chez Getsugah : mise à jour (installe grub-btrfs et régénère les initramfs des quatre noyaux, un peu long). Le menu « Instantanés du système » apparaît dans GRUB dès l'instantané « après » de cette mise à jour ; les 38 instantanés antérieurs n'y figurent pas.

Suite : vérifier le menu sur le PC au prochain redémarrage ; essayer la disposition ISO (`@snapshots`) ; traduire le message polkit de Musubi ; menu de Hako dans check.sh (intermittent) ; erreur de vue d'ensemble KWin ; Shinka.

## 24 décembre 2026 — Claude Code, Eiga : vidéos (lecture, coupe, recadrage, assemblage), preview95

Demande de Getsugah : un lecteur vidéo avec quelques outils simples, comme l'app Photos de l'iPhone (recadrer, couper, assembler), avec la carte AMD. Toutes les vidéos se lisent et se modifient dans une application à part, Eiga ; Kagami pourra plus tard lire une vidéo simplement. Décision détaillée dans docs/DECISIONS.md.

- **experiments/eiga/** : `media.{h,cpp}` (ffprobe JSON : durée, taille, rotation, codecs, date ; vignettes du cache freedesktop ; arguments ffmpeg des modifications et de l'assemblage ; noms « nom (modifiée).mp4 » sans écrasement), `exporter.{h,cpp}` (ffmpeg en fond, progression, annulation, fichier `.part` renommé à la fin, h264_vaapi essayé une fois puis libx264 ; `EIGA_ENCODER=software` force x264), `mpvitem.{h,cpp}` (libmpv dans un QQuickFramebufferObject, décodage `hwdec=auto-safe`, reprise de la position, pistes son et sous-titres, boucle sur la partie gardée, `EIGA_DEBUG=v` : journal de mpv), `eiga.h` (modèle du dossier trié par date, durées lues en fond, vignettes et images de la bande), `main.cpp`, `Eiga.qml`, `eiga-test.cpp`.
- **Interface** : grille du dossier (Vidéos par défaut, menu de dossiers, « Ouvrir… », « Sélectionner » avec numéros d'ordre, corbeille avec Annuler), lecteur (commandes masquées après 2,5 s, Espace, flèches, J/L, virgule/point image par image, F plein écran, PageUp/PageDown, volet d'informations avec le décodage utilisé), « Modifier » : Couper (bande de 12 images, poignées, lecture en boucle de la partie gardée), Recadrer (Libre, Originale, 16:9, 4:3, Carré, 9:16, coins et déplacement, taille affichée), rotation, miroir, son, taille (Originale/1080p/720p/480p, petit côté, jamais d'agrandissement), « Enregistrer une copie » ; « Assembler » : liste ordonnée (monter, descendre, retirer), taille.
- Pictogrammes Sora UI ajoutés : pause, crop, cut, mute, mirror, check, film. Icône org.sora.Eiga (make-icons.py), org.sora.Eiga.desktop, vidéos par défaut dans sora-mimeapps.list.
- sora-session preview95 : installe eiga et Eiga.qml dans /usr/lib/sora, dépend de libmpv2, ffmpeg et mesa-va-drivers.
- Corrigé en cours de route : la vidéo chargée avant la création du contexte de rendu était lue sans image (« No render context set ») : chargement différé jusqu'au contexte ; sans sortie son utilisable, `ao=pipewire,pulse,alsa,null` garde la lecture.

Vérifié sur Kaji (RX 6700 XT, sous `kwin_wayland --virtual`) :
- `eiga-test` (ctest `eiga`) : lecture du JSON de ffprobe (rotation -90 → 1080 × 1920), tailles et arguments ffmpeg, noms libres, puis vrais fichiers : coupe recadrée 0,5–2 s (160 × 240, 1,5 s, son gardé), assemblage d'une vidéo 320 × 240 avec son et d'une 240 × 320 sans son (320 × 240, 5 s, son), vidéo de téléphone (rotation dans les métadonnées) recadrée dans l'image affichée (240 × 160), annulation sans fichier laissé. En x264 sous ctest et en VA-API lancé directement.
- Interface : captures des six vues (grille, lecteur avec informations « Décodage : Carte graphique (vaapi) », Couper, Recadrer 4:3, sélection, assemblage). Journal de mpv : « Using hardware decoding (vaapi) », « VO: [libmpv] 1920x1080 vaapi[nv12] ». Enregistrement lancé depuis l'interface (recadrage 4:3 d'une vidéo 1080p de 8 s) : progression « encodage par la carte graphique », message « Enregistrée : paysage (modifiée).mp4 · Afficher », fichier H.264 1440 × 1080, 8 s, son AAC, original intact.
- `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 64/64, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : passages 1 et 2 `success` d'affilée (23 scénarios).

### Eiga, corrections après l'essai dans la VM (même jour)

- La lecture pouvait se bloquer avant la première image (VM, rendu et décodage logiciels) : `MPV_RENDER_PARAM_ADVANCED_CONTROL` exige d'appeler `mpv_render_context_update()` à chaque rappel, ce qu'Eiga ne faisait pas. Option retirée.
- Image affichée à l'envers (passé inaperçu avec la mire, repéré au compteur de testsrc2) : `setMirrorVertically(true)` retiré. Vérifié avec une vidéo marquée « HAUT ».
- Miroir de l'aperçu sans effet avec le décodage par la carte graphique (le filtre `vf=hflip` de mpv ne traite pas les images VA-API) : miroir fait par Qt Quick à l'affichage (retournement horizontal, ou vertical après un quart de tour). Aperçu « miroir + quart de tour + carré » comparé au fichier enregistré : identiques.
- Réglages d'essai : `EIGA_HWDEC` (remplace `hwdec=auto-safe`), `EIGA_TRACE` (positions reçues de mpv), drapeau `turn` de `EIGA_TEST`.

Publication Eiga (commit d031a70) : `cmake --build`, `ctest` 64/64, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` passages 5 et 6 `success` d'affilée sur ce commit (avant les corrections : passages 1 à 4 `success`). `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview95` → `dist/preview95/sora-session_0.1~preview95_amd64.deb`, installé dans la VM (libmpv2 0.40, ffmpeg 7.1.6, mesa-va-drivers tirés de Debian) : grille, lecture au clic, image à l'endroit. `scripts/depot/publier.sh` : publié et relu, l'index annonce sora-session 0.1~preview95.

Limites : la grille ne montre pas les sous-dossiers (les enregistrements d'écran de « Vidéos/Enregistrements d'écran » s'ouvrent par le menu des dossiers → « Autre dossier… ») ; encodage en H.264 seulement (HEVC possible plus tard) ; pas encore d'essai sur la RX 7800 XT de Getsugah ni avec de vraies vidéos de téléphone (HEVC 10 bits, HDR) ; dans la VM sans carte graphique, lecture fluide mais rendu logiciel.

Suite : retour de Getsugah sur Eiga ; lecture simple dans Kagami (facultatif) ; sous-dossiers dans la grille ; menu de Hako dans check.sh (intermittent) ; traduire le message polkit de Musubi ; Shinka.

## 24 décembre 2026 — Claude Code, Hako : corbeille et fichiers cachés (preview96)

Demande de Getsugah : pas de corbeille visible dans Hako, pas d'option pour les fichiers cachés. Consigne : Sora doit rester simple, chaque fonction a une commande visible ; les raccourcis ne sont qu'un plus.

- **Corbeille** (freedesktop, `~/.local/share/Trash`, celle où Hako et les autres applications jettent déjà) : emplacement « Corbeille » dans les Favoris de la barre latérale. On y voit les éléments sous leur nom d'origine, les plus récemment jetés d'abord, et la barre d'état indique d'où vient l'élément choisi (« Venait de Accueil › Documents »). Bandeau toujours visible : « Restaurer », « Supprimer définitivement », « Vider la corbeille » ; mêmes choix au clic droit, Suppr = supprimer définitivement. Suppression et vidage demandent confirmation (« Cette action est irréversible. »). Une restauration ne remplace jamais rien : si le nom est repris, « nom (restauré) ». Rien ne peut être créé, collé ou déposé dans la corbeille (un élément sans fiche .trashinfo serait impossible à restaurer). Hako : `trashPath`, `inTrash`, `trashAction(restore|erase|empty)`, champs `origin` et `hidden` des éléments.
- **Fichiers cachés** : « Afficher les fichiers cachés » dans le menu « ⋯ » et au clic droit dans le vide (coche quand actif), Ctrl+H. Réglage gardé (`showHidden` de ~/.config/Sora/Hako.conf), appliqué à toutes les fenêtres et panneaux ouverts ; éléments cachés estompés.
- Pictogrammes de menu ajoutés (render-icons.py) : edit-undo, edit-delete, view-reveal.
- hako-test : corbeille (emplacement listé, origine, restauration, nom déjà pris, refus de créer dans la corbeille, suppression définitive, vidage), fichiers cachés (masqués par défaut, affichés, réglage gardé, masqués de nouveau).

Limite : seule la corbeille du dossier personnel est montrée ; les éléments jetés depuis une clé USB vont dans la corbeille de la clé (`.Trash-1000`), non affichée.

Vérifié : `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 64/64 (hako-test étendu) ; captures d'une vraie fenêtre Hako (sora-sample sous `kwin_wayland --virtual`) : corbeille avec bandeau et noms d'origine, accueil avec fichiers cachés estompés. `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : passage 7 en échec à la ligne 1047 (menu de Hako dans le dock, échec intermittent déjà connu), passages 8, 9 et 10 `success` d'affilée.

Correction après essai dans la VM (preview96 installée, session réelle) : avec l'ouverture au simple clic, un clic sur un fichier de la corbeille l'ouvrait (Fude) au lieu de le choisir. Dans la corbeille, un clic choisit seulement, rien ne s'ouvre ; texte du bandeau raccourci (« Choisissez des éléments. », coupé en fenêtre étroite). Vérifié ensuite dans la VM : clic → « 1 élément choisi », barre d'état « Venait de Accueil › Documents », « Restaurer » → fichier revenu dans Documents et fiche .trashinfo retirée, « Vider la corbeille » → confirmation « Cette action est irréversible. » (annulée).

Après correction : `ctest` 64/64, `check.sh` passages 11 et 12 `success` d'affilée.

Publication Hako (commit 806a1ce) : paquet reconstruit depuis le commit (`scripts/kvm/package.sh` → `dist/preview96/sora-session_0.1~preview96_amd64.deb`), `scripts/depot/publier.sh` : publié et relu, l’index annonce sora-session 0.1~preview96.

Suite : retour de Getsugah sur Eiga et sur la corbeille de Hako ; corbeilles des clés USB (.Trash-1000) ; sous-dossiers dans Eiga ; menu de Hako dans check.sh (intermittent).

## Claude Code, dock animé et menu des applications au choix (preview97)

Demande de Getsugah : petite animation du dock pour les applications, et nouveau menu d'applications (maquettes A panneau, B plein écran, C compact) ; préférence pour le plein écran, les trois au choix dans les réglages du bureau.

- Dock (`experiments/desktop/Minato.qml`) : survol, l'icône monte de 5 px et grossit de 10 % (150 ms) ; lancement, l'icône rebondit jusqu'à l'arrivée d'une fenêtre (6 s au plus), depuis le dock ou depuis le menu (signal `Applications::started`, icônes épinglées et fixes Hako, Kagami, Fude, Musubi) ; une seule barre bleue sous l'application active, qui glisse d'une icône à l'autre (260 ms), les autres applications ouvertes gardent leur point.
- Menu (`experiments/desktop/Launcher.qml`, réécrit) : surface Layer Shell sur tout l'écran (`main.cpp`, ancrée aux quatre bords, zone exclusive -1), transparente hors du contenu ; un clic en dehors ferme. Styles : 0 plein écran (défaut, voile sombre ou clair, grandes icônes 64 px, rubriques), 1 panneau (Récentes, rubriques, grille), 2 compact (Épinglées, liste). Sous chaque nom, le rôle (GenericName, sinon commentaire court). Rubriques Internet, Multimédia, Bureautique, Jeux, Système d'après les catégories freedesktop ; seules les rubriques présentes s'affichent. Épingler : bouton épingle au survol (bleu si déjà dans le dock, infobulle), Espace au clavier.
- `Applications` : champs `role` et `group`, propriété `recent` (12 dernières, clé `recent` de Minato.conf), signal `started`.
- Réglage : `Desktop::launcherStyle` (clé `launcherStyle`), API de session `{"key":"launcherStyle","value":0..2}` ; Musubi (musubi-sora, `sora.rs`) : « Menu des applications » (Plein écran, Panneau, Compact) en tête de la section Dock.
- `ui/Sora/UI/Glyph.qml` : pictogramme `pin`.

Vérifié dans la VM (shell, Sora.UI et musubi-gtk de ce build copiés) : plein écran, rubrique Bureautique, panneau avec Récentes après lancement de Fude depuis le menu, compact avec épingle au survol, choix dans Musubi enregistré (`launcherStyle=1`) et appliqué à chaud, survol du dock, barre active passée de Hako à Kagami. La VM est en anglais : les noms anglais (Calculator…) y viennent de la locale, pas du menu.
Tests : `ctest` 64/64 (après marquage « fixe » de la couleur du voile), `check.sh` passages 13, 14 et 15 `success` d'affilée.
Limite : le fond du plein écran est un voile, pas un flou (KWin ne floute pas une surface Layer Shell sans le protocole de flou).

Publication (commit cd40568, musubi-sora 981b144) : paquet reconstruit depuis le commit (`scripts/kvm/package.sh` → `dist/preview97/sora-session_0.1~preview97_amd64.deb`, musubi-gtk inclus), installé dans la VM (`apt-get install`), nouvelle session : menu plein écran par défaut, épingle au survol. `scripts/depot/publier.sh` : publié et relu, l’index annonce sora-session 0.1~preview97.

Suite : retour de Getsugah sur le dock et les trois menus ; flou derrière le plein écran (protocole de flou KWin) si le voile ne suffit pas ; corbeilles des clés USB.

## Claude Code, déplacer les icônes du dock (preview98)

Remarque de Getsugah : impossible de déplacer les icônes du dock.
- `Applications::dockOrder` (clé `dockOrder` de Minato.conf) : un seul ordre pour les icônes fixes (`sora:hako`, `sora:kagami`, `sora:fude`, `sora:musubi`) et les épinglées ; Applications reste en premier, Session en dernier, les applications ouvertes non épinglées après les autres. Par défaut : Hako, Kagami, Fude, épinglées, Musubi (Musubi passe donc avant les applications ouvertes non épinglées). `moveInDock(token, position)`.
- Dock : glisser une icône (DragHandler horizontal) ; les voisines font place avec une animation, l'ordre est enregistré au lâcher ; un glisser ne lance pas l'application.
- Option visible : « Déplacer à gauche » / « Déplacer à droite » dans le menu du clic droit, après « Épingler / Retirer du dock » (ordre gardé pour la navigation au clavier testée par check.sh).
Vérifié dans la VM : Hako glissé après Fude (Kagami et Fude décalés pendant le geste, ordre `sora:kagami, sora:fude, sora:hako, sora:musubi` enregistré, rien lancé), puis « Déplacer à gauche » dans son menu (ordre et barre active suivent).
Tests : `ctest` 64/64 ; `check.sh` passages 16 et 17 en échec à la ligne du menu du dock (les entrées Déplacer passaient avant « Retirer du dock »), corrigé, puis passages 18 et 19 `success` d'affilée.

Publication (commit cbfe3c4) : paquet reconstruit depuis le commit → `dist/preview98/sora-session_0.1~preview98_amd64.deb`, installé dans la VM, nouvelle session, glisser Kagami vers la droite → ordre enregistré. `scripts/depot/publier.sh` : publié et relu, l’index annonce sora-session 0.1~preview98.

Note Kaji (24 déc., hors Sora) : la TV branchée en HDMI sur Kaji affiche Seiya (suivi du Père Noël, http://192.168.1.78:8096, conteneur Zima) via l’unité transitoire `tv-seiya` (cage + Chromium en kiosque sur tty1, getty@tty1 arrêté, sortie passée en 1920×1080 par wlr-randr, son de la page déplacé vers le HDMI). Arrêt : `sudo systemctl stop tv-seiya && sudo systemctl start getty@tty1`. Disparaît au redémarrage.

## 24 décembre 2026 — Claude Code, nouveau thème Plymouth « Halo » (preview99)

Demande de Getsugah : démarrage « trop statique », thème à changer. Trois maquettes animées (lever du jour, halo, aurore) ; choix : halo.
Modifications (commit deddfc3) : experiments/boot/make-assets.sh génère halo.png (traînée de lumière en arc avec tête lumineuse, 240 px) et lueur.png (disque bleu flou) à la place de point.png ; sora.script : fond graphite plus sombre (#0b111c → #162334), halo tourné à chaque image (Image.Rotate, un tour en 1,8 s), lueur qui pulse (2 s), apparition en fondu (0,4 s) ; halo masqué pendant l'invite du mot de passe ; mise en page multi-écran inchangée. package.sh : preview99.
Essais : VM, Plymouth lancé à la main (greetd arrêté, plymouthd --mode=boot, show-splash) : halo qui tourne, message, invite du mot de passe puis retour au halo ; plymouthd ≈ 10 % d'un cœur (rendu logiciel de la VM). preview99 installée dans la VM : postinst → initramfs régénéré contenant halo.png et lueur.png ; redémarrage réel capturé : halo ≈ 2 s puis écran de connexion.
Publication : cmake --build (rien à refaire), ctest 64/64, check.sh /tmp/tmp.jVhVPtcUxu/success puis /tmp/tmp.nOIWitc39L/success ; publier.sh → index 0.1~preview99.
Non vérifié : sur le PC réel (amdgpu, deux écrans) ; écran d'extinction.

## 24 décembre 2026 — Claude Code, Shinka 0.20.1 et clic droit des champs (preview100)

Retours de Getsugah (Shinka 0.20.0, Glimmer 1.5 30B, analyse de Shinka) : réponse tronquée, défilement très lent, pas de clic droit pour coller un lien de téléchargement.
- Réponse tronquée : reproduite hors écran (qmltestrunner, réponse réelle copiée du PC en lecture seule) : écrite en texte brut puis passée en Markdown sur le même TextEdit, Qt 6.8.2 ne dessine plus les parties qui entrent dans la vue au défilement (zone vide alors que l'élément couvre la vue). Markdown dès la création : rendu correct. Correctif (../Shinka ui/ChatPage.qml) : Loader qui recrée le champ (composant Body) au passage écriture → Markdown ; bridge.airy appliqué au champ chargé.
- Molette : ~72 px par cran mesurés (flick de Qt). WheelHandler sur la liste : un huitième de la vue par cran (≥ 100 px), pixelDelta du pavé tactile gardé, suivi de la fin mis à jour.
- Clic droit : ui/Sora/UI/TextField.qml (commit 2ac892d) : menu Couper/Copier/Coller/Tout sélectionner posé sur la fenêtre, sans copie pour les mots de passe. Toutes les applications Sora qui utilisent S.TextField, et Shinka qui embarque Sora UI.
Essais VM : discussion du PC ouverte, défilement et clic droit sur la réponse ; lien collé par clic droit dans « Lien direct GGUF » (bouton Télécharger activé) ; réponse en direct du modèle stories puis remontée : texte entier.
Tests : Shinka tests/memory-chat.sh et tests/discussions.sh OK ; Sora cmake --build, ctest 64/64, check.sh /tmp/tmp.ERYJBgEeWA/success puis /tmp/tmp.vmZgrUnFU6/success.
Publication : sora-session 0.1~preview100 ; Shinka commit 8eb762c, packaging/build.sh, shinka, shinka-server, shinka-cli 0.20.1-1 (VM : installation et shinka-ui --check OK). GitHub de Shinka non poussé.
Non vérifié : sur le PC ; cran de molette réel (l'outil EIS de la VM n'envoie que des pixels ; mesure faite par qmltestrunner).

## 24 décembre 2026 — Claude Code, Shinka 0.20.2 (0.20.1 ne corrigeait pas le PC)

Retour de Getsugah après mise à jour (shinka 0.20.1 installé, shinka-ui relancé à 16 h 04, vérifié par ssh) : affichage toujours tronqué, défilement toujours lent ; demande un défilement comme Firefox.
- Cause de l'affichage (source Qt 6.8.2, qquicktextedit.cpp) : au-delà de 10 000 caractères (QQUICKTEXT_LARGETEXT_THRESHOLD), setText active ItemObservesViewport : seuls les blocs visibles sont dessinés et recalculés au défilement. La réponse fait 13 786 caractères. Correctif : Bridge::wholeText(item) retire ce drapeau après chaque changement du texte (Qt.callLater avec une fonction neuve par champ, sinon les appels sont regroupés). Journal qt.quick.viewport : plus de « text viewport » répétés pour la réponse.
- Molette : le WheelHandler de 0.20.1 ne recevait aucun événement dans Shinka (journalisé : rien ; la liste les prend avant), d'où aucun changement pour Getsugah. Remplacé par une MouseArea sans bouton posée au-dessus de la liste (parent: view, z 3). Mesure de Firefox ESR dans la VM avec un vrai cran (QEMU mouse_move 0 0 -1) : ≈ 140 px. Réglage : 140 px par cran, glissé de 160 ms, crans cumulés ; pixelDelta direct.
- Erreur trouvée en testant : la ligne `onContentHeightChanged: if (follow) positionViewAtEnd` avait été effacée en réécrivant la molette (discussion ouverte en haut, liste incomplète). Rétablie avant publication.
Essais VM : discussion du PC ouverte à la fin ; crans réels vers le bas et défilement EIS vers le haut ; remontée de 4 200 px : tableaux et sections tous dessinés ; tests/memory-chat.sh et tests/discussions.sh OK ; shinka-ui --check OK sur le paquet installé.
Publication : commit Shinka 7df6fe0, shinka, shinka-server, shinka-cli 0.20.2-1 (index relu). GitHub non poussé.
Non vérifié : sur le PC (molette MX Master, écran 2560×1440).

Confirmé sur le PC par Getsugah (« carrément top, nickel ») : affichage complet des longues réponses et molette de Shinka 0.20.2.

## 24 décembre 2026 — Claude Code, icônes de la zone d'une seule couleur (preview101)

Demande de Getsugah : icônes de la zone réduite de toutes les couleurs, à harmoniser (blanc en sombre, inversement en clair). Sur le PC : Kura (logo sur pastille orange), pont vidéo XWayland (video-display), G933 (audio-headset-symbolic, quasi noir sur le fond sombre).
Modifications (commit 22b33d0) : experiments/panel/tray.h — `image(key, side, ink)` : version « -symbolic » du thème si elle existe, sinon image d'origine teintée (`tint`) ; icône au trait : forme telle quelle ; icône pleine (> 45 % couverte) : fond pris sur le pourtour rendu transparent, dessin distinct teinté puis recadré à 86 % ; aplat sans dessin : forme gardée. Fournisseur `image://tray/…?rév&ink=couleur`. Top.qml passe S.Theme.text. tray-test : contrôle d'un aplat teinté.
Essais VM avec quatre icônes d'essai (dérivé de fake-tray : logo Kura en pixmap, video-display, audio-headset-symbolic, aplat orange) : avant (preview100) couleurs et casque invisible ; après, maison, écran, casque et carré dans la couleur du texte ; thème clair : tout en sombre.
Publication : cmake --build, ctest 64/64, check.sh /tmp/tmp.xfxOfiBBSb/success puis /tmp/tmp.GspeMTKUmZ/success ; preview101 construite depuis le commit, publiée (index 0.1~preview101).
Non vérifié : sur le PC (vraies icônes Kura et XWayland). Limite : une icône d'application colorée sans version symbolique devient une silhouette, moins reconnaissable que l'original.

## 24 décembre 2026 — Claude Code, fiche Tana de Tomo (preview102)

Demande de Getsugah : fiche Tana pour Tomo (paquet `tomo`, dépôt ../Tomo, publié le même jour) et nouvelle sora-session.
Modifications (commit 4ce95c1) : experiments/tana/catalogue/sora.xml (org.sora.Tomo, launchable org.sora.Tomo.desktop), icons/tomo.png (rendu de ../Tomo/ui/org.sora.Tomo.svg, même style que make-icons.py), captures/tomo.jpg (fenêtre réelle, 1200×800). Tomo 0.1.0-2 publié avant (icône dans le paquet, lanceur Icon=org.sora.Tomo).
Publication : cmake --build (rien à refaire), ctest 64/64, check.sh /tmp/tmp.mER80EEUXQ/success puis /tmp/tmp.VhvztBIV0X/success ; décorations compilées depuis le commit ; `SORA_DECORATION_BUILD=… bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview102` ; publier.sh → index 0.1~preview102.
Essai : pas de VM (clé SSH de la VM en cours introuvable) ; à la place, catalogue installé temporairement sur Kaji avec un sora.sources vide, `TANA_TEST="app:org.sora.Tomo" TANA_CAPTURE=… QT_QPA_PLATFORM=offscreen tana` : fiche complète (icône, capture, description, « Ouvrir »), puis fichiers retirés. appstreamcli validate : seules erreurs du même type que les fiches existantes (captures file://).
Retour de Getsugah : la fenêtre de Tomo se lance sur le PC et est « très propre ».
Non vérifié : Tana sur le PC après mise à jour.

## 24 décembre 2026 — Claude Code, capture Tana de Tomo 0.1.1 (preview103)

La capture de preview102 montrait le défaut corrigé par Tomo 0.1.1 (« 1 fois » pour 3 échecs). Nouvelle capture (commit ba862e2) : service /usr/bin/tomo 0.1.1 sur une base isolée, deux unités d'essai (3 échecs acceptés, 4 échecs en attente), `QT_SCALE_FACTOR=1.25 tomo-ui --capture`, 1200×800.
Publication : cmake --build (rien à refaire), ctest 64/64, check.sh /tmp/tmp.JzpVnAGK38/success puis /tmp/tmp.bKgrthG0rK/success ; décorations compilées depuis le commit ; package.sh → dist/preview103 ; capture du paquet identique au fichier du dépôt ; publier.sh → index 0.1~preview103.
Non vérifié : Tana sur le PC.

## 25 décembre 2026 — Claude Code, Tomo dans le centre de contrôle (non publié)

Phase 8 de Tomo : tuile Tomo dans le centre de contrôle (si le service tourne), page des suggestions en attente avec réponse, pause d'une heure par la tuile ; application active exposée aux seuls abonnés (`org.sora.ActiveApplication1`, identifiant seulement) pour le capteur facultatif de Tomo. Détails : DECISIONS du 25 décembre, REPRISE.
Tests : cmake --build /tmp/tmp.gEWF9DZ2oA, ctest 64/64, check.sh /tmp/tmp.OwVCEx2jn3/success puis /tmp/tmp.sfRSMHLzNs/success (texte de la tuile modifié entre les deux).
Puis /tmp/tmp.UQvxweyZLM/success sur le commit fdf58fb (avec sfRSMHLzNs : deux passages consécutifs sur le code final).
Validé par Getsugah sur les maquettes `docs/captures/tomo/`. Publication : version dans package.sh (commit 1b86d16), décorations compilées depuis le commit, `SORA_DECORATION_BUILD=/tmp/tmp.CjcC7AYAxs/deco bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview104` → sora-session_0.1~preview104_amd64.deb (sha256 f7e28f98…), publier.sh : publié et relu. tomo 0.4.0-1 (Tomo e7088ea, sha256 e5378d94…) publié et relu, installé sur Kaji (capteur désactivé par défaut, service arrêté). sora-session non installé sur Kaji (pas un poste Sora : dépendances absentes) ni dans la VM.
Chez Getsugah : mise à jour, puis nouvelle session pour le shell ; tuile Tomo visible si le service tomo tourne.


## 25 décembre 2026 — Claude Code, phase 9 de Tomo : inactivité, matériel, machines

Suite des phases 9 à 15 de ../Tomo/docs/ECARTS.md validée par Getsugah (« yep go »). Shell : inactivité déclarée à logind (`SetIdleHint`) après 5 min ou à l'extinction de l'écran, levée à la première activité (power.h, commit 4afcadf ; DECISIONS du 25 décembre). check.sh vérifie la marque dans le journal du shell et, en session graphique seulement, la valeur de logind (Kaji n'a qu'une session texte, où logind refuse l'appel : « Access denied »).
Commandes : `cmake --build /tmp/tmp.gEWF9DZ2oA`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA` (64/64), `bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : success (/tmp/tmp.EK9gKJ0oBt), échec connu du menu de Hako (/tmp/tmp.7gwfOjohkb, ligne 1093, avant l'étape d'inactivité), puis deux success consécutifs (/tmp/tmp.KLqfZS3GHy, /tmp/tmp.qSfdLVdAHR).
Publication : version dans package.sh (commit ddc45f4), `SORA_DECORATION_BUILD=/tmp/tmp.CjcC7AYAxs/deco bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview105` → sora-session_0.1~preview105_amd64.deb (sha256 0082bd42…), publié et relu. tomo 0.5.0-1 (../Tomo 6e2b7c7, sha256 841b0fde…) publié et relu : relevé matériel 30 s agrégé par heure, machines (moteurs distants, Hashi). Coût au repos 0,83 réveil/s.
Non vérifié : classe « inactif » sur une vraie session graphique (à voir sur le PC : `busctl get-property org.freedesktop.login1 /org/freedesktop/login1/session/auto org.freedesktop.login1.Session IdleHint` après 5 min). Prochaine tâche : phase 10 (écarts appris par mesure et par heure).


## 26 décembre 2026 — Claude Code, phases 10 à 15 de Tomo (nuit, en autonomie)

Demande de Getsugah : « continue toutes les phases, commit quand tu as besoin et fais les paquets pour installer sur sora à la fin ». Tout est dans ../Tomo (commits f302c48 à 29898c7, détails dans ../Tomo/STATUS.md et docs/DECISIONS.md). Le shell de Sora n'a pas changé : pas de nouvelle sora-session (preview105 reste la dernière).
Phases : 10 écarts appris par mesure, contexte et heure ; 11 projets et tâches (page dans la fenêtre de Tomo) ; 12 habitudes proposées au bon moment, SSH facultatif, interface Kura non faite ; 13 escalade automatique, N1 toujours désactivé ; 14 sources externes en liste blanche (HTTPS, version seule) ; 15 ton, objectifs, comparaison spontanée des moteurs.
Commandes : `cargo test --release --offline` (21 +1 ignoré / 32 / 2 / 39), `cargo clippy --all-targets`, `ui/build.sh`, `packaging/build.sh`, `scripts/mesure-repos.sh PID 900` (0,76 réveil/s, 0,029 % CPU, 13,9 Mio), `scripts/depot/publier.sh target/packages/tomo_0.11.0-1_amd64.deb` : publié et relu (sha256 827deda5…). Installé sur Kaji, service arrêté.
Limites : critères des phases 10 à 13 vérifiés en simulation seulement ; phase 15 à valider par Getsugah ; llama.cpp a changé de numérotation (`v1.2.0` au lieu de `bNNNN`), ce qui fausse la comparaison avec une version locale `bNNNN`.
Chez Getsugah : `sudo apt update && sudo apt install tomo` (0.11.0-1). Prochaine tâche : validation de la phase 15 et essai de plusieurs semaines sur le PC.

Shinka 0.20.6 (26 décembre 2026) : bouton « Démarrer » dans Modèles (commit Shinka 8203cad), test hors écran réel OK, paquets shinka/shinka-cli/shinka-server 0.20.6-1 publiés et relus.

Shinka 0.20.7 (26 décembre 2026) : bascule carte / processeur et choix des cœurs (commit Shinka 5af69e3), test réel sur la carte de Kaji, paquets 0.20.7-1 publiés et relus.

Tomo 0.11.2 (26 décembre 2026) : banc permis en observation, échecs visibles, Moteurs sous le mode (commit Tomo fc35d2a), publié et relu.

Hako : icônes par type de fichier (26 décembre 2026, preview106). Demande de Getsugah : distinguer archives, ISO, multimédia, présentations, etc. Commits 8c7fb2e (FileIcon.qml : page à coin plié, pastille colorée + pictogramme, extension ; hako.cpp : kindOf/placeOf, `application/vnd.efi.iso|img` de Debian 13 reconnus comme disque ; dossiers personnels avec pictogramme) et 2b65d39 (version). Commandes : `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 64/64, check.sh /tmp/tmp.QV9SnP0u4h/success, puis /tmp/tmp.dj6QuKBztr en échec (verrouillage, minutage), puis deux passes consécutives /tmp/tmp.UikLrnPXPt/success et /tmp/tmp.AJxpAiKgNX/success. package.sh → dist/preview106 (sha256 0aefe5de…), publier.sh : publié et relu, installé dans la VM depuis le dépôt et contrôlé dans Hako (15 types, grille et liste, menu Extraire sur l'ISO). Non vérifié sur le PC.

Animations des fenêtres (26 décembre 2026, preview109). Getsugah : ouvertures et fermetures « sèches ». Sur son PC (lecture seule) scale, squash, maximize, fadingpopups étaient chargés, aucun effet plein écran actif, durées par défaut (200 ms). Dans la VM, KWin coupe les animations sous llvmpipe : essai avec `KWIN_EFFECTS_FORCE_ANIMATIONS=1` (temporaire, retiré par la réinstallation), captures QEMU toutes les ~40 ms : fondu et zoom présents (6 images), 8 images avec le réglage. Commit 3c71d17 : kwinrc système [Effect-scale] Duration=280, InScale/OutScale=0.85, [Effect-squash] Duration=300. cmake (rien à refaire), ctest 64/64, check.sh /tmp/tmp.vUXTHsaLpk, /tmp/tmp.LCuTDJVJip, /tmp/tmp.KSWNFIxqcd : trois success consécutifs. preview109 (sha256 d074082c…) publié et relu, installé dans la VM, paquet intègre. Non vérifié sur le PC : la perception reste à confirmer par Getsugah.

preview110 (26 décembre 2026) : trois retours de Getsugah et une règle. Commit c1b9d62.
- Takumi : boîte « Ouvrir un fichier découpé » blanche et illisible (boîte de secours Qt Quick, palette de Takumi). Toutes les applications Qt de Sora passent par le portail (sélecteur GTK, sombre, en français) : qt6ct `standard_dialogs=xdgdesktopportal` (migration unique dans sora-qt-theme, repère ~/.config/sora/dialogues-portail), dépendance qt6-xdgdesktopportal-platformtheme (Debian). Piège évité avant publication : appliqué à KWin, ce réglage bloque le démarrage (KWin attend le portail qui attend KWin, écran noir) → sora-session lance KWin sans QT_QPA_PLATFORMTHEME, start-desktop le rend au bureau (SORA_QT_PLATFORMTHEME).
- Kotoba : plus de boîte « Coller des textes multiligne » (setConfirmMultilinePaste(false), collage entre balises, rien ne s'exécute avant Entrée).
- Hako : sélection au cadre depuis un espace vide (Ctrl/Maj : ajout, défilement aux bords). Piège : un enfant déclaré dans un GridView reste enfant de la vue, sous son contenu → `parent: grid.contentItem`. En liste, les lignes occupent toute la largeur : cadre seulement sous la dernière ligne.
- Règle : design/DESIGN_SYSTEM.md « Toutes les fenêtres suivent l'interface de Sora » + renvoi dans AGENTS.md.
Commandes : cmake --build, ctest 64/64, check.sh /tmp/tmp.OFPTQv9MPP, /tmp/tmp.OTscmdzW3i, /tmp/tmp.yLC7kkUlqR : trois success consécutifs. VM : paquet du commit installé (dpkg --verify OK), migration appliquée, deux connexions de suite sans écran noir, boîte de Tsutsumi par le portail, collage Kotoba sans boîte, cadre Hako (9 éléments). preview110 (sha256 8bba2410…) publié et relu. Non vérifié sur le PC ; boîte de Takumi vérifiée par l'équivalent Tsutsumi (même FileDialog Qt Quick), pas avec Takumi lui-même.

Écran allumé pendant les vidéos (26 décembre 2026, preview111). Getsugah : l'écran s'éteint pendant Prime. Cause (VM, dbus-monitor) : Firefox appelle org.freedesktop.ScreenSaver.Inhibit, le verrou de KWin relaie à org.kde.Solid.PowerManagement.PolicyAgent.AddInhibition (PowerDevil, absent) ; KIdleTime 6.13 ignore les blocages (get_input_idle_notification). Commit 9583e87 : power.h fournit PolicyAgent et org.freedesktop.PowerManagement.Inhibit, lit les verrous idle de logind ; demande en cours = ni extinction, ni veille, ni IdleHint ; à la levée, décompte repris (arm()). Eiga pose ScreenSaver.Inhibit pendant la lecture ; bouton pause d'Eiga qui basculait deux fois (TapHandler de la vidéo) corrigé. check.sh : essai de la demande (python3 Gio, AddInhibition), limite du passage cage 150 → 170 s (le passage dépassait : coupé pendant la capture Musubi « autostart », message « Terminated », sans erreur).
Commandes : cmake --build, ctest 64/64, check.sh /tmp/tmp.SPhF2v5Y6L, /tmp/tmp.raLHyWIxrN, /tmp/tmp.B62jnS79Tv : trois success consécutifs (155 s). VM (extinction 2 min) : vidéo Firefox 3 min sans extinction ni verrouillage, extinction 2 min après fermeture ; Eiga : vidéo de 10 min entière sans extinction, extinction 2 min après la fin, pause = demande levée. preview111 (sha256 a7a0f2bb…) publié et relu, installé dans la VM depuis le dépôt (dpkg --verify OK). Non vérifié sur le PC ni avec Prime lui-même (même appel de Firefox). Non couvert : applications qui n'utilisent que le protocole Wayland idle-inhibit.

Hako « Extraire vers… » (27 décembre 2026, preview112). Demande de Getsugah. Commit cddf096 : entrée du menu des archives (Hako.qml, hako.cpp → tsutsumi --extract-to) ; Tsutsumi ouvre le sélecteur de dossier du portail (FolderDialog, dossier de l'archive au départ), puis extractTo() = rangement de « Extraire ici » dans le dossier choisi ; Annuler = rien. Corrigé au passage : Qt.quit() ne quittait pas Tsutsumi (QQuickView ne relie pas QQmlEngine::quit) — processus resté invisible après Annuler, et bouton Fermer des erreurs inopérant.
Commandes : cmake --build, ctest 64/64, check.sh /tmp/tmp.b3U8JLU8yA, /tmp/tmp.xD3xgMHV3S, /tmp/tmp.5DdAD3QAQu : trois success. VM : zip à deux racines extrait dans Documents/Cible/test, Annuler sans extraction ni processus restant. preview112 (sha256 92228130…) publié et relu, installé dans la VM depuis le dépôt (dpkg --verify OK). Non vérifié sur le PC.

Bulle de mako figée (28 décembre 2026, preview113). Getsugah : notification de capture restée sur l'écran 1080p. Constat sur le PC (ssh, script KWin de lecture listant stackingOrder) : surface mako 376×72 à 4096,112 (DP-2) alors que makoctl list était vide ; journal : « mako: no buffer available » à 10:54:57, juste après deux captures à 5 s d'écart. Retirée à chaud par `makoctl reload` (rien redémarré). Captures de zone bien enregistrées (11:23:57, 1911×907). Commit 73f48b4 : sora-capture remplace sa notification précédente (replaces_id) au lieu d'en empiler. Précaution, cause exacte côté mako non reproduite (VM arrêtée). ctest 64/64, check.sh /tmp/tmp.GGMXJWuyj4, /tmp/tmp.MMdGvhUfSu, /tmp/tmp.3kaEJGXBQf : trois success ; experiments/capture/check.sh : SORA_CAPTURE_OK. preview113 (sha256 d0bde2d3…) publié et relu. Non vérifié sur le PC.

Icône « ne pas déranger » et historique (28 décembre 2026, preview114). Demande de Getsugah. Commit (HEAD~0 avant ce suivi) : Top.qml, icône notifications-disabled entre son et Zen, couleur S.Theme.text si actif, textDisabled sinon, clic = page « notifications » du centre de contrôle (Échap la ferme directement). controlcenter.h : propriétés quiet (lue au démarrage, SessionSettings::notificationState) et notifications (ListNotifications + ListHistory de fr.emersion.Mako, plus récentes d'abord) ; heure notée par le shell (NotificationClosed ou première lecture), mako ne la garde pas ; Tout effacer = DismissNotifications all + masquage des numéros passés (mako n'a pas de commande pour vider son historique) ; clic sur une notification encore affichée = action par défaut. preferences.h : max-history=50 dans la config mako générée. Tuile « Ne pas déranger » : flèche vers la page.
Commandes : cmake, ctest 64/64, check.sh (nouvel essai : historique lu, notification cachée par ne pas déranger présente, vidage) /tmp/tmp.evOcVr31AC, /tmp/tmp.khrXOmmjcW, /tmp/tmp.a7zVbF7fiD : trois success (un échec avant correction : Échap ne doit fermer directement que la page Notifications). VM : icône grisée/claire, historique avec heures, Tout effacer, thème clair vérifié. preview114 (sha256 d151942f…) publié et relu, installé depuis le dépôt (dpkg --verify OK). Non vérifié sur le PC. Limites : heure inconnue des notifications d'avant l'ouverture de session du shell ; historique vidé au redémarrage de mako.

Tomo 0.12.0 (28 décembre 2026) : imprimante 3D suivie par Takumi (commit Tomo 343f72c), publié et relu.

Saccade au déplacement des fenêtres (29 décembre 2026) : d'après Getsugah, elle n'est jamais revenue depuis le relevé du 19 décembre. Considérée comme disparue (cause jamais identifiée) ; à rouvrir seulement si elle réapparaît, avec le relevé décrit plus haut.

Kioku, lot 1 (29 décembre 2026, preview115). Demande de Getsugah (docs/KIOKU.md). Commits efbc6e7, eb160f7, 56e41bb, plus le passage du paquet à preview115. Cœur pur experiments/panel/kiokucore.h (clé d'écran fabricant|modèle|série sinon connecteur, mémoriser sans les fenêtres réduites, appariement en trois passes, placement en pixels si même zone sinon proportions avec titre gardé visible, protection du plein écran, écran absent → principal, fichier JSON version 1). experiments/panel/kioku.h : objet /Kioku (org.sora.Kioku), lecture et placement par scripts KWin éphémères (Snap::runScript), annulation du dernier rappel, réduction d'un plein écran sur demande seulement, applications manquantes rouvertes par Applications::reopen (jamais les jeux ni les fiches cachées ; seconde fenêtre par l'action new-window) puis placées dès qu'elles paraissent (20 s au plus), ~/.config/Sora/Kioku.json écrit par QSaveFile (illisible : mis de côté). Hako, Kagami, Fude (noms d'essai sora-sample-N) rattachés à leur fiche. Dock : icône « Activités » avant Session (dock/6.svg, make-icons.py), menu : rappeler sur cet écran (clic), tous les écrans (bouton écran), options (mettre à jour, renommer, supprimer avec confirmation), mémoriser sous un nom, annuler le dernier rappel, réduire le plein écran.
Commandes : cmake, ctest 65/65 (kioku-test 12/12 : deux fenêtres même application, manquante, revenue d'un autre écran, plein écran, un seul écran, écran absent, résolution, fichier). experiments/kioku/activites.sh (KWin virtuel deux sorties, kioku-host seul) : rappel, un écran, plein écran intouché avec focus gardé, annuler, réouverture, fichier — 4 passes OK. check.sh (nouvel essai SORA_KIOKU_DOCK_OK au pointeur ; largeur du dock 463/526) : /tmp/tmp.8JBYJSGv0L, uRuJEUI2Tz, YQpgikZgqi puis après l'alias 3HzWVEjIXF, Anv1B5BPd9 : success (un échec avant mise à jour de la largeur du dock). VM : mémoriser « travail » au clavier depuis le dock, Kotoba fermé puis rouvert et placé, Hako et Fude remis en place, annuler, options et confirmation de suppression, thèmes sombre et clair. preview115 (sha256 bfe1864c…) publié et relu. Non vérifié sur le PC (deux écrans réels, jeu en plein écran). Limites : fenêtre mémorisée sous la barre du haut remise juste dessous ; pas encore de cartes dans la vue Super (après le lot 1) ; terminaux rouverts dans le dossier personnel.

Hako : Maj+Suppr, volet Propriétés, dossiers automatisés Karakuri ; Zen vidéo annulé (29 décembre 2026, preview116). Demandes de Getsugah. Commits bd083b7 (Maj+Suppr : trashAction « delete » hors corbeille, remove_all sans suivre les liens, confirmation « irréversible », entrée « Supprimer définitivement » du menu ; volet Propriétés refait : type en clair, taille en octets, contenu des dossiers compté 2 s au plus, dimensions, emplacement copiable, « S'ouvre avec » par GIO, dates, accès Vous / Autres comptes, détails techniques repliés ; Zen vidéo annulé dans EVOLUTIONS et DECISIONS), 2b6e0f1 (Karakuri : karakuricore.h, karakuri.cpp dans le shell, objet /Karakuri ; HakoAutomation.qml, pastille sur les dossiers, ligne dans Propriétés ; docs/KARAKURI.md), 8a06d1d (paquet preview116).
Commandes : cmake, ctest 66/66 (karakuri-test 7/7, hako-test étendu : suppression définitive, lien, propriétés). bash experiments/karakuri/check.sh (vidéo copiée lentement puis remux MP4, JPEG, réduction 3000→1920 avec original à la corbeille, ZIP à racine unique ou multiple, tar.gz, déplacement, redémarrage, retrait) : 3 passes OK. check.sh : /tmp/tmp.et9wibXUVH success, ha2JYaaKnd échec (ligne 1094, menu du dock de Hako, intermittent déjà connu), puis ByhB1Mi9o9, HeFlKznmJq, sTAA8B4R4J success consécutifs. VM : Propriétés (fichier, dossier, détails, thèmes sombre et clair), Maj+Suppr protégé par la confirmation, Action automatique réglée à la souris sur Vidéos/Arrivée, MKV déposé → Convertis/vacances.mp4 et notification, pastille, choix de destination par le portail. preview116 (sha256 fdb78ec1…) publié et relu. Non poussé sur GitHub (pas demandé). Non vérifié sur le PC. Limites : type de fichier traduit selon la langue de la session (anglais dans la VM) ; fichiers arrivés session fermée non traités ; sous-dossiers non surveillés ; pas d'enchaînement d'actions.

Karakuri, évolution complète (29 décembre 2026, preview117). Demande de Getsugah (cahier des charges en 14 points). Commits 49194c4 (modèle des règles v2 avec paramètres et conditions ET/OU, reprise des règles v1 ; moteur réécrit en étapes isolées dans des processus à part : outils Debian et nouveau sora-karakuri-task pour libarchive et Vulkan ; systemd-run --scope MemoryMax=70 %, unshare --net, nice et E/S basses, groupe de processus tué à l'annulation ; actions vidéo MP4/MKV/WebM, son Opus/FLAC/Ogg/MP3/WAV, images PNG/WebP/AVIF/JPEG, redimensionnement classique ou haute qualité Real-ESRGAN, métadonnées personnelles ou toutes, OCR, bureautique LibreOffice, extraction sûre et compression, déplacement, renommage, classement, doublons BLAKE3, script ; HakoAutomation.qml en catégories repliables, réglages sous l'action, conditions repliées, suivi et « Arrêter » ; paquet sora-upscale, dépendances de sora-session, installeur et ISO ; docs/KARAKURI.md, DECISIONS), puis paquet preview117.
Commandes : cmake complet, ctest 66/66 (karakuri-test 10/10). bash experiments/karakuri/check.sh (16 lots réels) : 2 passes OK sans moteur haute qualité (refus clair vérifié), 1 passe OK avec SORA_UPSCALE_DIR (Real-ESRGAN sur la RX 6700 XT, 96×64 → 192×128) ; une passe précédente en échec à cause d'une course du script d'essai (corrigée : attente du résultat). check.sh : /tmp/tmp.E7bB324zVp échec (ligne 1094, menu du dock de Hako, intermittent connu), puis NkdxrihJaR et tsT4tfQQHX success consécutifs. VM (vraie session, isolement systemd-run et unshare actifs, sans Vulkan) : règle v1 reprise, fenêtre à la souris en sombre et clair, haute qualité refusée avec sa raison, conditions, photo 3000×2000 → 1920×1280 avec notification, RTF → ODT par LibreOffice, OCR d'image en TXT. Publiés et relus : sora-upscale 0.2.5.0-1sora1 (sha256 caf72c6f…) et sora-session 0.1~preview117 (sha256 77360bce…). Non vérifié sur le PC (VA-API, Vulkan RX 7800 XT). Limites : fichiers arrivés session fermée non traités, sous-dossiers non surveillés, pas d'enchaînement d'actions, haute qualité sans métadonnées ni profil de couleurs.

mako corrigé, bulle figée (31 décembre 2026, preview118). Getsugah : la notification de capture reste affichée, à nouveau. Constat sur le PC (lecture seule) : preview117, makoctl list vide, journal « mako: no buffer available » à 11:46:58, à la seconde de la capture. Bulle retirée par `makoctl reload` (rien redémarré). Cause dans mako 1.10 (identique en 1.11) : send_frame abandonne quand les deux tampons sont tenus par KWin, la surface reste dirty, et set_dirty ignore ensuite toute demande : bulle figée et notifications suivantes invisibles sur cet écran. Reproduit dans un KWin imbriqué (kwin_wayland --virtual, 40 rafales Notify + 4 remplacements + CloseNotification, surfaces comptées par un script KWin) : mako de Debian, 1 « no buffer », surface restée et notification suivante jamais affichée ; mako corrigé, 3 à 39 essais repris, surface retirée, notification suivante affichée puis retirée (3 passes). Commits 312e9d2 (scripts/mako/paquet.sh et tampon-occupe.patch : source Debian 1.10.0-1 vérifiée par sha256, nouvel essai 16 ms puis 250 ms après 60 essais, message une fois par série ; sora-session Depends mako-notifier (>= 1.10.0-1sora1) au lieu de Recommends ; installeur et ISO exigent mako-notifier_*sora*.deb ; DECISIONS ; 0.1~preview118) et suivant (publier.sh admet mako-notifier).
Commandes : cmake complet (un échec d'autogen de tsutsumi-test, fichier moc disparu du dossier de compilation : dossier autogen supprimé, recompilation rc 0), ctest 66/66. check.sh : JGQw8FoNC7 et YepxrPVPXb success avant la recompilation ; ensuite ZtpffvotUf success, puis XAkwfyvxe4, XEJC7zZKQD (deux passages lancés en même temps par erreur) et tnILgCqQnL (seul) en échec ligne 1094, menu de Hako : le dock ne rétrécit pas après le désépinglage (géométrie KWin restée à 526 px de large alors que le shell compte 8 icônes), défaut déjà vu le 29 (E7bB324zVp), sans lien avec mako ; puis IuSCh2FIwW et sA0QwmgrXc success consécutifs. VM : mako corrigé installé par-dessus celui de Debian, notification affichée puis retirée (cas des tampons occupés non produit dans la VM). Publiés et relus : mako-notifier 1.10.0-1sora1 (sha256 ac573e2b…) et sora-session 0.1~preview118 (sha256 ea6aef13…). Sur le PC, le nouveau mako ne tournera qu'à la prochaine ouverture de session après la mise à jour. À faire : enquêter sur le dock qui ne rétrécit pas (check.sh ligne 1094) ; proposer le correctif à mako en amont.

ISO preview118 (31 décembre 2026). Demande de Getsugah, pour son portable Yoga 500-14IHW (Intel Haswell). Commit 5ca4c1d : installer-sora.sh ajoute i965-va-driver aux machines Intel (intel-media-va-driver ne couvre que la 5ᵉ génération et après ; apt-get install -s vérifié). Paquets repris du dépôt Sora, sha256 vérifiées (sora-session 0.1~preview118, mako-notifier 1.10.0-1sora1, musubi 0.5.7-1, sora-upscale 0.2.5.0-1sora1, grub-btrfs 4.14-0sora1). scripts/iso/construire-iso.sh debian-13.8.0-amd64-netinst.iso → dist/iso/sora-debian13-preview118.iso (847 Mo, sha256 aa1b0279…), et variante --essai : installation automatique complète en VM UEFI (/var/tmp/sora-iso3, qemu=0), démarrage sur l'écran de connexion, connexion essai → bureau Sora ; versions installées relues sur le disque (dpkg status). i965 non vérifié (processeur AMD de la VM). Non essayé sur le Yoga.

Portables : luminosité et batterie (31 décembre 2026, preview119). Getsugah, Sora installé sur le Yoga 500-14IHW : batterie affichée mais pas cliquable, touches de luminosité sans effet. Cause : aucune touche de luminosité reliée (seul le volume l'était), îlot limité au pourcentage. Commit c758231 : launcher.js (Monitor Brightness Up/Down → org.sora.ControlCenter brightnessUp/brightnessDown ; pas de 5 %, 2 % sous 10 %, minimum 1 %), indicateur StatusOsd avec pictogramme soleil (Glyph brightness), rétroéclairage choisi par type firmware > platform > raw ; battery.h (sysfs power_supply : energy_* ou charge_* × tension, power_now ou current_now, temps restant ou de charge, santé, cycles ; SORA_POWER_SUPPLY pour les essais), QuickStatus.batteryState, pourcentage de l'îlot cliquable (« + » branché) vers la page « batterie » du centre de contrôle, bouton Batterie de la page principale, lien Réglages d'énergie.
Commandes : cmake rc 0, ctest 67/67 (battery-test 7/7 : énergie, charge, branchée sans charge, absente, sans batterie). check.sh /tmp/tmp.ablydPaG0M et /tmp/tmp.5CckfEDkRX success consécutifs. VM (fausse batterie et faux rétroéclairage par /etc/environment, retirés ensuite) : 62 % dans l'îlot, page Batterie sur batterie (2 h 30, 7,4 W, 75 %, 312 cycles) puis en charge (« + 62 % », 45 min, 15 W), thèmes sombre et clair ; luminosité 50 → 65 % en trois appels, indicateur affiché, descente jusqu'à 2 % ; raccourcis SoraBrightnessUp/Down enregistrés dans kglobalshortcutsrc comme ceux du volume. preview119 (sha256 66d60ff7…) publié et relu. Non vérifié sur le Yoga (touches réelles, vrai rétroéclairage, vraie batterie). À faire : autres touches Fn du Yoga (pavé tactile, mode avion, micro, écran), à relever sur l'appareil (libinput debug-events).

Portables, suite (31 décembre 2026, preview120 et preview121). Relevé sur le Yoga 500-14IHW par ssh (getsugah@192.168.1.80) : intel_backlight seul (raw, max 852), réglé par l'appel du shell (30 → 35 → 30 %) ; BAT0 energy_*/power_now, santé 71 % ; ideapad_acpi (conservation_mode, camera_power, fn_lock, usb_charging, fan_mode) ; i3-4005U sans turbo ni HWP, intel_pstate passif, power-profiles-daemon bascule (pilote intel_pstate, EPB 15 en économie) mais les écarts sont minimes ; 5,3 à 5,6 W au repos écran 30 %, 8,4 W centre de contrôle ouvert (deux kscreen-doctor et nmcli toutes les 6 s). Touches : F1-F3 son, F4 Alt+F4, F5, F6 KEY_TOUCHPAD_OFF/ON sur « Ideapad extra buttons » (pavé bloqué par le micrologiciel, confirmé par Getsugah), F7 KEY_RFKILL (radios basculées par le noyau, vu sur /sys/class/rfkill, Wi-Fi revenu seul), Ctrl+Alt+Tab, Super+P, luminosité sur Video Bus. Essai KWin : raccourcis « Touchpad On/Off/Toggle » enregistrés vides (codes au-delà de 255), essai retiré du Yoga.
Commits a6fa798 (preview120 : radiostate.h, /dev/rfkill, mode avion = toutes radios bloquées, annonce regroupée 400 ms ; specialkeys.h + 70-sora-special-keys.rules uaccess sur « Ideapad extra buttons » ; indicateurs avion et pavé ; centre de contrôle : Devices::refreshRadios sans écrans ni pointeurs, écran principal relu seulement si la liste des écrans change) et 39fa46c (preview121 : Ctrl+Alt+Tab → vue des fenêtres, Super+P → Musubi Écrans par ControlCenter.openScreens). Essais : ctest 69/69 (radiostate 4, specialkeys 3) ; check.sh preview120 KooiJ9qJu8 et HU3liDBo7Z success ; preview121 2fZjvi2fLC échec ligne 1094 (dock, intermittent connu), puis WsgZArQmBB et qIYmDB8rmU success consécutifs. VM : Ctrl+Alt+Tab ouvre la vue, Super+P ouvre Musubi sur Écrans. Publiés et relus : preview120 (f17579fd…), preview121 (0a2a168c…), installés sur le Yoga (apt-get install sora-session ; périphérique des touches Lenovo lisible par la session). Non vérifié sur le Yoga : indicateurs F6/F7, nouveaux raccourcis, consommation centre ouvert. Prochaines tâches : section Batterie (conservation_mode, économies poussées sans USB ni PCIe), réveils du shell au repos (3 % de processeur).

Énergie, section Batterie (31 décembre 2026, preview122). Mesures sur le Yoga avant : processeur déjà en états profonds (C8 à C10 majoritaires, intel_idle), SATA med_power_with_dipm, audio power_save 10 ; Mado à 1 s fait redessiner KWin 21 fois par seconde (5,17 W), à 10 s 3 fois (5,04 W) : gain d'environ 0,1 W, réglage rendu à 1 s. Commit f2926e3 : chargelimit.h (conservation_mode ideapad vers 60 %, sinon charge_control_end_threshold 80 %), sora-charge-limit sous pkexec (org.sora.battery.charge-limit, allow_active yes), Power : économie automatique au débranchement et profil rendu au rebranchement (restoreProfile), Musubi Énergie et veille : carte Batterie. Essais : ctest 70/70 (chargelimit 5) ; check.sh rzRQCrgVPA et YY7C0fYZah success consécutifs ; VM avec fausse batterie (/etc/environment, rétabli) : balanced → power-saver au débranchement, balanced rendu au rebranchement, restoreProfile effacé ; page en thèmes sombre et clair ; pkexec sans mot de passe vérifié (échec attendu sur /sys de la VM, message affiché). Publié et relu (f496c231…), installé sur le Yoga ; sora-charge-limit on/off y bascule conservation_mode (1 puis 0). Non vérifié sur le Yoga : bascule depuis Musubi et profil au débranchement (session à rouvrir).

Grille allégée (31 décembre 2026, preview123, commit 72bfdc9). Masqués de la grille et de la recherche (Applications::reload, supportTools) : qt6ct, org.xfce.mousepad-settings, blueman-manager, blueman-adapters, nm-connection-editor. Applet Blueman non lancé dans une session Sora (drop-in app-blueman@autostart.service.d/sora.conf, ConditionEnvironment=!XDG_CURRENT_DESKTOP=Sora ; blueman-applet + blueman-tray mesurés à 58 + 45 Mo sur le Yoga). Recommends : nm-connection-editor au lieu de network-manager-gnome. Essais : ctest 70/70 ; check.sh ccxyaidp2p échec (dispositions : quart non appliqué, minutage), f4xZ03GTWe échec ligne 1094 (dock, connu), puis I5lgEEAEfi et fUfDpd3CQ6 success consécutifs ; VM : grille sans ces entrées, blueman-manager s'ouvre à la demande, aucun processus Blueman à la connexion ; Yoga : condition vérifiée (unit sautée). Publié et relu (a30bea31…), installé sur le Yoga. La prochaine ISO reprendra preview123 depuis le dépôt.

Yoga, confirmé par Getsugah (31 décembre 2026) : F6 et F7 affichent bien leurs indicateurs (preview120). Dépôt GitHub poussé jusqu'à 48e40f9.
