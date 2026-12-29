# Sora — Évolutions et idées du 15 décembre 2026

Document de transmission à Codex et Claude Code. Complément à la feuille de route existante, pas un remplacement. Les propositions techniques restent adaptables aux résultats des tests. Priorité : terminer le shell avant les applications et fonctionnalités secondaires.

## 1. Direction artistique — validée

La première des trois nouvelles maquettes claires est la référence artistique préférée. Rechercher la finesse de macOS et LordOS sans les copier : blanc nacré, nuances bleutées, relief discret, ombres diffuses, transparence satinée sur les éléments flottants, bordures fines, typographie agréable, icônes raffinées. Décliner le même langage graphique en graphite sombre. Éviter les grandes surfaces bleues opaques et les espacements excessifs dans Hako.

Palette indicative, non définitive : fond #F5F6FA, latéral #E3E7F0, outils #EDF0F6, sélection #7B9DBB, accent #609BC5, texte #202A38, secondaire #687789. Ajuster contrastes et lisibilité. Conserver Qt6/QML et OpenGL pour la première version.

## 2. Mode Zen — fonctionnalité appréciée, évolution souhaitée

Codex a commencé une ambiance dessinée bleue avec torii et pétales de sakura. Activation manuelle ou après une durée configurable. Ce mode contemplatif ne remplace ni le verrouillage sécurisé ni la gestion de veille.

Évolution souhaitée : scènes vidéo précalculées, éventuellement générées par IA en amont, sans IA à l'exécution. Caméra en travelling orbital très lent, visant un point fixe au loin, parallaxe naturelle, pétales, brume, reflets. Fondus enchaînés doux entre séquences ou entre fin et début d'une boucle.

Pistes : AV1/WebM, H.264 de secours, décodage VA-API, Qt Multimedia ou libmpv, 24–30 FPS, séquences de 60–120 s si disponibles, fondu de 4–8 s à ajuster. Tester qualité, consommation et fluidité ; aucun objectif de taille garanti. Fondu précalculé pour un seul flux ou dynamique pour des collections personnalisées. Arrêter le décodage lorsque l'écran est éteint. Import de vidéos utilisateur et optimisation FFmpeg. Horloge et sons facultatifs. Ambiances pluie, neige, lune, bambous, etc. Fonds d'écran vivants avec pause lorsqu'ils sont masqués : idée facultative. Nom Shizuka proposé, non définitif.

## 3. Musubi — décision structurante

Musubi existe déjà : ne pas le recréer. Examiner le dépôt https://github.com/getsugah/musubi et compléter les fonctions manquantes, notamment la gestion du matériel. À terme, Musubi devient le panneau de configuration officiel de Sora. Conserver autant que possible son fonctionnement autonome sur d'autres distributions.

Pistes de modules : apparence, dock, espaces de travail, tiling, animations, mode Zen, notifications, écrans (résolution, fréquence, VRR, HDR si disponible), audio PipeWire, énergie, périphériques, réseau, Bluetooth, Hashi, stockage, utilisateurs, sécurité, mises à jour, accessibilité, applications par défaut et démarrage automatique. Conserver les modes Simple/Avancé et les modules d'administration existants.

Matériel : inventaire PCI/USB, CPU/GPU/RAM, pilote associé, firmware, état, périphériques sans pilote, erreurs pertinentes des journaux, capacités, mises à jour fwupd. Exploiter udev, sysfs, D-Bus et services standard. Ne pas dupliquer les fonctions existantes de GameShift.

Architecture proposée : cœur universel, modules spécifiques à Sora détectés selon la session, interface commune Qt/QML. Les raccourcis du shell ouvrent directement la bonne page Musubi. Éviter les panneaux de configuration redondants.

## 4. Hashi — intégration demandée

Intégrer réellement Hashi à Sora, en réutilisant le moteur existant et l'intégration déjà réalisée dans Musubi. Hako : menu contextuel Envoyer avec Hashi, appareils découverts dans Réseau. Musubi : partages, permissions, historique. Shell : notifications de réception et progression, acceptation/refus. Centre de contrôle : découverte réseau. Dossiers automatisés : action d'envoi possible. Une interface D-Bus commune est une piste, à adapter à l'architecture existante. Conserver l'interopérabilité avec les autres distributions.

## 5. Migration des applications — après le bureau

Les interfaces GTK des applications maison doivent à terme migrer vers Qt6/QML : Musubi, Hashi, Kura, GameShift notamment. Réutiliser la logique métier Rust existante lorsque possible. Créer/stabiliser Sora UI : composants, palette, thèmes, menus, barres latérales, dialogues, typographie, animations, graphiques et indicateurs. Ne pas supprimer la compatibilité GTK des applications tierces. Garder les applications maison utilisables indépendamment de Sora.

## 6. Décorations de fenêtres — intégration à prévoir tôt

Maximiser la cohérence des applications tierces sans casser leur fonctionnement. Pistes : plugin KDecoration3 natif, négociation xdg-decoration, thème Qt, thème GTK, préférences système. Barres fines, boutons cohérents, ombres, coins, états actifs/inactifs, clair/sombre. Les applications CSD (GTK/libadwaita, Electron, etc.) peuvent imposer leur propre décoration : harmonisation partielle plutôt que hacks fragiles. Vérifier les API disponibles dans la version KWin retenue.

Firefox est particulièrement important. Conserver Firefox officiel sans fork. Options : décoration système via barre de titre si compatible, thème XPI Sora clair/sombre, extension dynamique browser.theme.update() et Native Messaging pour synchroniser avec Musubi si pertinent. userChrome.css facultatif seulement, car fragile lors des mises à jour. Valider les possibilités réelles de distribution et de synchronisation.

## 7. Hako — dossiers automatisés (idée future)

Il ne s'agit PAS de dossiers virtuels basés sur des recherches. Un vrai dossier déclenche une action lorsqu'un fichier y est déposé : par exemple conversion MKV vers MP4 via FFmpeg. Autres actions : conversion/compression d'images, extraction audio, archives, copie NAS, envoi Hashi, PDF, suppression EXIF, scripts personnalisés. Possibilité de chaîner les actions (conversion, renommage, transfert, notification).

Configuration depuis Hako : déclencheur, filtres, paramètres de traitement, destination, accélération matérielle, notifications, conservation des originaux par défaut. Piste Rust/inotify, surveillance ciblée, file d'attente, attendre la fin de copie, éviter les boucles et collisions, gérer erreurs et annulation. Scripts explicitement configurés par l'utilisateur, sans privilèges inutiles. Karakuri (絡繰) est un nom proposé, non validé. Fonctionnalité à développer après le shell.

## 8. Ergonomie du shell — propositions à explorer

Conserver la base existante : deux îlots supérieurs, dock central inférieur, Super seul = overview des fenêtres ouvertes, tiling hybride, flottant par défaut. Ne pas remplacer l'overview par une grille d'applications.

- Dock contextuel : actions rapides des applications, même fermées, via Desktop Actions des fichiers .desktop et intégrations natives. Hako téléchargements, Firefox navigation privée, Kura connexions SSH, Oto lecture.
- Îlots dynamiques : expansion naturelle en centre de contrôle, Wi-Fi/Bluetooth, audio, luminosité, Zen, silence ; affichage temporaire des transferts Hashi, conversions, mises à jour ou musique.
- Tiling depuis la fenêtre : survol prolongé du bouton maximiser avec choix graphique de dispositions, complément du tiling dans l'overview Super. Vérifier intégration KWin et accessibilité clavier.
- Espaces de travail enregistrables : mémoriser applications et disposition, rouvrir les applications manquantes. La restauration du contenu dépend des applications.
- Hoshi : recherche universelle d'applications, fichiers, paramètres Musubi, calculs, unités, connexions Kura et actions système. Indexation facultative ; confirmer les actions sensibles.
- Presse-papiers Super+V : historique textes/images/chemins, recherche, épinglage, mode privé, exclusion des secrets signalés par les applications, effacement configurable.
- Mode concentration distinct du Zen : masquer dock/îlots, suspendre notifications non prioritaires, conserver l'application active, sortie immédiate.

Priorité ergonomique proposée : dock, îlots, Hoshi et gestion des fenêtres. Ces idées ont été accueillies favorablement dans leur ensemble, mais leurs détails ne constituent pas tous des spécifications validées.

## 9. Première alpha et continuité entre agents

Tester en priorité la session réelle KWin, les animations à 120 Hz sur la machine cible, la réactivité, Super/tiling, RAM/CPU/GPU au repos, compatibilité applicative et cohérence visuelle. Ne pas annoncer de performances sans mesures.

Codex et Claude Code travaillent successivement sur le même dépôt. Consulter AGENTS.md et STATUS.md existants, mettre à jour l'état réel et les prochaines étapes lors des relais. Ce document ne suppose pas que les fonctionnalités proposées sont déjà implémentées. Vérifier le code existant avant de créer de nouveaux composants. Les choix d'implémentation restent libres dans le respect de la direction générale.

## Arbitrages ultérieurs — 15 décembre 2026

- Thème sombre par défaut (graphite), thème clair nacré proposé en option. Voir docs/DECISIONS.md.
- Pas de modes Simple/Avancé dans Musubi : la phrase correspondante du §3 est annulée.
- 29 décembre 2026, Getsugah : le Zen en vidéo (§2, scènes précalculées, « Shizuka ») est **annulé**. Le Zen reste la scène dessinée actuelle.
