# Sora UI

Module QML `Sora.UI` partagé par le shell, Hako et, plus tard, l'interface QML de Musubi. Les valeurs viennent de la maquette V3 (design/maquettes/v3). Thème sombre par défaut ; `Theme.dark = false` bascule tout en clair.

Composants : `Theme` (jetons), `Label`, `Glyph` (pictogrammes provisoires au trait), `IconButton` (nom accessible et infobulle), `WindowButtons` (réduire, agrandir, fermer, à droite), `SidebarItem`, `SidebarHeading`, `Switch`, `Segmented`, `Card`, `SettingRow`.

Utilisation : ajouter le dossier `ui` aux chemins d'import QML, puis `import Sora.UI`.

Vérification : `bash ui/gallery/check.sh [dossier]` compile un petit rendu hors écran, charge la galerie en sombre puis en clair, et échoue sur la moindre erreur QML. Captures de référence dans docs/captures/sora-ui.

Pas encore fait : intégration au prototype (experiments/desktop), navigation clavier et focus visibles, jeu d'icônes définitif, test au pointeur réel.
