# Kagami 鏡 — visionneuse de photos

`kagami [IMAGE | DOSSIER]` : une image ouvre la visionneuse (les autres images du dossier à portée des flèches) ; un dossier ou rien ouvre la grille (Images par défaut).

Socle pensé pour la future photothèque (photos.h) : `PhotoModel::setPaths` accepte n'importe quelle source, miniatures au format freedesktop (`~/.cache/thumbnails`, partagées), métadonnées EXIF par Exiv2.

Touches : ←/→ (ou molette), Début/Fin, Échap (retour à la grille), Ctrl+molette ou +/−, 0 (ajuster), 1 (100 %), double-clic, R / Maj+R (rotation), I (informations), Suppr (corbeille, annulable), F ou F11 (plein écran), F5 (diaporama), Ctrl+C.

Essais : `QT_QPA_PLATFORM=offscreen kagami-test` ; capture : `KAGAMI_SIZE=1100x700 KAGAMI_TEST=info|menu|zoom|toast KAGAMI_CAPTURE=x.png QT_QPA_PLATFORM=offscreen kagami photo.jpg`.
