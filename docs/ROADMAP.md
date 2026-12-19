# Feuille de route

## 0 — Fondations
Installer et tester KWin autonome sur Debian 13 ; session standard, Qt6/QML OpenGL, XWayland, dépendances minimales raisonnables. Définir un build reproductible en x86-64 générique. Tester sur matériel réel dès que possible ; Kaji sert à compiler et tester les éléments compatibles.

## 1 — Shell (priorité)
Bureau, fond d’écran, barre supérieure, dock centré inférieur, lancement d’applications existantes, décorations, focus et gestion des fenêtres, espaces de travail. Super ouvre Overview des fenêtres existantes ; Super+A ouvre la grille. Ajouter recherche, animations et tiling hybride. Développer Sora UI progressivement avec le shell. Tester plein écran, clavier/souris, multi-écrans, fluidité et retour de session. Le bureau doit être utilisable sans application native Sora.

## 2 — Intégration du bureau
Centre de contrôle, notifications, calendrier simple, audio, réseau, Bluetooth, énergie, écrans, presse-papiers, Tobira/SDDM, verrouillage, Polkit, portails, intégration Musubi. Thèmes clair/sombre et accessibilité. Ces travaux peuvent commencer plus tôt si nécessaires à une session fonctionnelle.

## 3 — Accessoires natifs
Hako en premier, puis applications selon besoins. Réutiliser Sora UI et les interfaces communes. Aucun navigateur, suite bureautique ou logiciel spécialisé à développer. Voir APPLICATIONS.md.

## 4 — Distribution
Paquets DEB, dépôt APT signé, ISO installable (installeur Debian habillé, sans Calamares), GRUB/Plymouth, mises à jour de sécurité, éventuelle restauration Btrfs/Snapper. Profil x86-64-v3 ensuite, édition générique éventuelle. Recompilation plus large de Debian uniquement si bénéfices et maintenance justifiés.

État au 18 décembre 2026 : multi-écrans utilisé au quotidien par Getsugah (deux écrans), tiling essayé rapidement ; calendrier simple fait ; Fude (éditeur de texte), Kagami (visionneuse de photos), Tsutsumi (archives), Tana (logithèque) et Myaku (moniteur système) en première version ; l'accessibilité est traitée en tout dernier ; ordre des applications dans APPLICATIONS.md.

Les phases donnent une direction, pas un découpage rigide : les agents peuvent résoudre les dépendances techniques dans l’ordre le plus efficace.
