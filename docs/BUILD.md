# Compilation et environnement

Kaji : Debian minimale, Ryzen 9 3900 (Zen 2), RX 6700 XT. Cible initiale : Ryzen 7 7800X3D (Zen 4), RX 7800 XT, 32 Gio, 2560×1440 à 120 Hz. Les outils de développement restent sur Kaji, pas dans l’installation finale.

Profil C/C++ proposé : `-march=znver4 -mtune=znver4 -O2 -flto`. Rust : `-C target-cpu=znver4`, LTO en release. Vérifier compatibilité des dépendances, mesurer les gains et ajuster par composant. Pas de SIMD maison ni d’AVX-512 obligatoire dans les outils hôtes. Kaji peut compiler pour Zen 4 mais ne peut pas exécuter les binaires utilisant AVX-512 ; séparer les outils exécutés pendant le build et les binaires cibles. Prévoir un profil de test hôte et un profil x86-64-v3 ultérieur.

Utiliser les systèmes de build natifs (CMake/Ninja, Cargo), documenter versions, commandes, dépendances et installation. Préférer les bibliothèques système et Backports compatibles. Ne pas embarquer Qt Designer, Linguist, Assistant, compilateurs ou paquets de développement dans le runtime. Ne pas retirer les bibliothèques réellement nécessaires. Mesurer avant de recompiler Mesa, KWin ou l’ensemble de Debian.
