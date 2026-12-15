# Performance

Objectif : bureau réactif, vivant et sobre. Mesurer plutôt que promettre. Cible initiale 120 Hz (8,33 ms par image), animations courtes, faible consommation au repos. Repères exploratoires : environ 800 Mio pour le système graphique complet au repos hors cache récupérable et moins de 1 % CPU selon convention de mesure ; ce ne sont pas des seuils contractuels.

Comparer Debian/KWin minimal et Sora, puis GNOME si utile, sur matériel et versions comparables. Documenter résolution, fréquence, pilotes, noyau, services, durée de stabilisation, CPU (normalisation explicite), PSS/RSS, MemAvailable, VRAM, frametimes et images manquées. Tester Overview, tiling, déplacement, redimensionnement, multi-écrans, vidéo, jeu plein écran, veille/reprise. Comparer profils de compilation avant d’attribuer un gain à Zen 4. Favoriser événementiel, éviter polling permanent et copies inutiles.
