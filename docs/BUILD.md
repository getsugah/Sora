# Compilation et environnement

Kaji : Debian minimale, Ryzen 9 3900 (Zen 2), RX 6700 XT. Cible initiale : Ryzen 7 7800X3D (Zen 4), RX 7800 XT, 32 Gio, 2560×1440 à 120 Hz. Les outils de développement restent sur Kaji, pas dans l’installation finale.

Profil retenu : x86-64 générique (`-O2`, LTO en release si mesuré utile), identique pour Kaji et le PC cible. Pas de profil Zen 4 : le shell est limité par l'attente des événements et par la carte graphique, pas par le processeur, et Mesa et KWin restent les paquets Debian. Un binaire `-march=znver4` pourrait employer AVX-512, absent de Kaji (Zen 2), et ne plus s'y exécuter. Les bibliothèques de calcul (FFmpeg, glibc…) choisissent déjà leurs variantes optimisées à l'exécution. x86-64-v3 reste envisageable plus tard, compatible Zen 2 et Zen 4, seulement si une mesure montre un gain. Voir docs/DECISIONS.md, 15 décembre 2026.

Utiliser les systèmes de build natifs (CMake/Ninja, Cargo), documenter versions, commandes, dépendances et installation. Préférer les bibliothèques système et Backports compatibles. Ne pas embarquer Qt Designer, Linguist, Assistant, compilateurs ou paquets de développement dans le runtime. Ne pas retirer les bibliothèques réellement nécessaires. Mesurer avant de recompiler Mesa, KWin ou l’ensemble de Debian.
