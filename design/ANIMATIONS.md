# Animations

Naturelles, rapides, interruptibles, sans bloquer les entrées. Durées indicatives 100–250 ms, Overview environ 200 ms. Utiliser les effets KWin et animations Qt Quick existants. Éviter les rebonds excessifs, zoom du dock, cube, flous coûteux et animations décoratives permanentes. Respecter la réduction des animations.

Overview : état initial fenêtres normales ; transition progressive de position/échelle ; état final miniatures sélectionnables et espaces visibles. Retour inverse cohérent. Tiling : prévisualiser les zones, appliquer la géométrie sans saut inutile. Panneaux : apparition courte, fermeture réversible. Mesurer les frametimes à 120 Hz ; adapter les durées et courbes après essais réels.
