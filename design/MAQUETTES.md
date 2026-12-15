# Plan des maquettes — à produire et valider

Référence 2560×1440, avec dimensions en pixels logiques et règles HiDPI. Chaque maquette doit préciser état, interactions, marges, couleurs, typographie et adaptation aux autres résolutions. Les images définitives ne sont pas incluses dans ce lot documentaire.

| Fichier prévu | État représenté |
|---|---|
| 01-desktop.png | Bureau au repos |
| 02-windows.png | Fenêtres superposées, décorations |
| 03-overview.png | Super, fenêtres ouvertes |
| 04-workspaces.png | Déplacement entre espaces |
| 05-tiling.png | Dispositions et zones de dépôt |
| 06-tiling-applied.png | Bureau en mosaïque |
| 07-launcher.png | Super+A |
| 08-search.png | Recherche |
| 09-control-center.png | Réseau, audio, Bluetooth |
| 10-notifications.png | Notification et historique |
| 11-calendar.png | Horloge et calendrier |
| 12-dock-states.png | Normal, actif, masqué |
| 13-context-menus.png | Menus contextuels |
| 14-tobira.png | Connexion |
| 15-lock.png | Verrouillage |
| 16-polkit.png | Authentification |
| 17-power.png | Arrêt/redémarrage |
| 18-light.png | Thème clair |
| 19-overview-transition.png | Images successives 0/100/200 ms indicatives |
| 20-hako.png | Gestionnaire de fichiers, référence future |

Les agents peuvent prototyper le shell avant les images finales. Ne pas considérer une image illustrative comme une spécification pixel-perfect non validée. Priorité aux maquettes du shell ; accessoires ensuite.

## Première proposition du 14 décembre 2026

Trois études statiques, à valider. Rendu reproductible depuis Sora avec `bash design/maquettes/render.sh` (Qt Quick, compilateur C++, pkg-config et Inter). Les scènes utilisent 1600 × 900 unités logiques agrandies à 160 % pour les PNG 2560 × 1440. Ce facteur sert uniquement à l'export. Conserver les dimensions logiques de la barre et du dock en HiDPI, adapter la surface de travail à l'espace disponible.

- [Bureau](maquettes/01-desktop.png) — barre de 36 unités, marges de 22 à 24, indicateurs de bureaux centrés. Dock de 454 × 76 à 20 du bas, icônes de 46, sans grossissement. Menu Sora à gauche et accès aux applications en bas.
- [Fenêtres](maquettes/02-windows.png) — Hako et Kagami illustrent le recouvrement et le focus en mode flottant. Titres de 15, coins de 15, panneaux bleu nuit et dossiers bleu ciel. Réduire les dimensions et le nombre de colonnes sur petit écran.
- [Overview](maquettes/03-overview.png) — Super révèle les fenêtres, les bureaux en haut et les dispositions à 34 unités du dock. Conserver les proportions et réduire les aperçus si nécessaire. Cartes des bureaux et icônes provisoires.

Inter 13 à 17, texte #E9EDF2, sélection #A8C9E2, panneaux #162232 et #202E40. Le paysage est dessiné en QML. Horloge, indicateurs et applications illustrés sont fictifs. Ces études restent distinctes des captures du prototype.

## Deuxième proposition — 14 décembre 2026

Retour de Getsugah : alléger les titres, distinguer la partie supérieure de GNOME et garder le dock personnalisable. Essai V2 avec titres de 36 unités logiques au lieu de 52 et texte de 14. Deux groupes détachés de 36 unités de haut, à 14 du haut et 18 des côtés. Les bureaux numérotés passent à gauche avec le menu Sora. Le centre reste libre. Cette disposition reste à valider.

Le fichier autonome Sora.html ouvre les fenêtres de la V2 et permet de comparer chaque état avec la V1 conservée dans v1/Sora.html. Le dock reste centré en bas. Réglages de démonstration de 70 à 120 % et masquage au repos avec rappel au bord inférieur central. Overview garde le dock visible. Réglages temporaires de la maquette uniquement. Régénérer avec bash render.sh puis node preview.mjs depuis design/maquettes.

Option V2 — masquer par défaut les numéros de bureaux en haut à gauche, avec leur séparateur et leur zone de clic. Le menu Sora reprend une largeur de 94 unités. La case « Numéros des bureaux » rétablit le groupe de 222 unités. Les bureaux restent visibles dans Overview.

## Troisième proposition « Intention » — 15 décembre 2026

Étude statique dans design/maquettes/v3, rendue par `bash design/maquettes/v3/render.sh` (Qt Quick logiciel, Inter). Elle reprend les principes de macOS sans ses signes distinctifs : ni barre de menus globale, ni boutons colorés. Proposition à valider, elle ne remplace pas encore la V2.

- [Sombre graphite, par défaut](maquettes/v3/sora-v3-sombre.png) et [clair nacré, en option](maquettes/v3/sora-v3-clair.png). Détails des barres de titre : [sombre](maquettes/v3/sora-v3-sombre-detail.png), [clair](maquettes/v3/sora-v3-clair-detail.png).
- Barre unifiée de 52 unités : navigation, titre du dossier, affichage, recherche, menu et boutons de fenêtre réunis sur une seule ligne. Plus d'étages séparés pour le titre, les onglets et l'adresse. Les onglets n'apparaissent qu'à partir de deux. Le chemin devient modifiable au clic ou avec Ctrl+L.
- Boutons de fenêtre à droite, standard des bureaux Linux : réduire, agrandir, fermer, en cercles monochromes de 22 unités, plus pâles dans la fenêtre inactive. La couleur au survol reste à définir.
- Barre latérale pleine hauteur avec sections Favoris, Emplacements et Réseau, sélection en pastille d'accent #609BC5. Dans la fenêtre inactive, la sélection devient neutre.
- Musubi, en fenêtre inactive, partage la même structure que Hako. C'est la cohérence visée entre le shell et les applications maison.
- Îlots supérieurs de 30 unités : application active à gauche, indicateurs et heure à droite. Dock de 64 unités, icônes de 46 unités, point sous les applications ouvertes.
- Révision après retour de Getsugah, même jour. La barre latérale est plus contrastée : #1A1E25 sur un contenu #2A2F37 en sombre, #E3E8F1 sur blanc en clair, avec un séparateur plus marqué. Musubi est enrichi : pastilles pastel par rubrique, recherche, en-tête illustré, aperçu du fond et du dock, choix du fond et réglages groupés. Le côté pastel est apprécié.
- Ombres simulées par couches, car le rendu logiciel n'a pas MultiEffect. Pictogrammes dessinés au trait, provisoires.
