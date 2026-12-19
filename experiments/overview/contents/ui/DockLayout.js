.pragma library

// Largeur du dock pour sa taille (0 à 2) et son nombre d'icônes.
function pitch(size) { return [53, 63, 73][size] }
function widthFor(size, count) { return [334, 400, 466][size] + pitch(size) * (count - 6) }
