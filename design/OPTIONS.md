# Atelier Sora — essais facultatifs

[Ouvrir la démo autonome](maquettes/Atelier.html). Trois fenêtres fictives se déplacent par leur titre et se redimensionnent depuis leur angle inférieur droit. Le dock est décoratif. Les commandes du bandeau sont propres à la démonstration. Les réglages et souvenirs sont temporaires. Chaque fonction possède son interrupteur dans Options.

- **Shoji** — maintenir Espace hors des champs de saisie ou utiliser le bouton Shoji. Glisser Lac.png vers Kagami. Les fenêtres reviennent pendant le glissement. Échap quitte la vue. Pour le futur shell, réserver une combinaison libre qui ne détourne pas la saisie.
- **Kioku** — sélectionner Lecture puis Restaurer. Revenir avec Annuler. Choisir Atelier, déplacer les fenêtres et mémoriser. Déranger la disposition puis la rappeler. La démo conserve les positions, tailles et ordre de superposition. Aucune sauvegarde de contenu. À évaluer avant adoption.
- **Déplacement** — opacité de 88 % pendant le geste dans la démo. Le futur shell devra retrouver l'opacité propre à chaque fenêtre à la fin ou à l'annulation.
- **Atmosphère** — désactivée initialement. Soleil, brume, pluie et neige sont simulés localement. Le choix Météo réelle puis Actualiser effectue une requête ponctuelle vers [Open-Meteo](https://open-meteo.com/en/docs) avec latitude et longitude saisies arrondies à deux décimales. Aucune localisation automatique, requête périodique ni conservation. La désactivation annule la demande en cours. Les champs current utilisés sont weather_code, is_day et temperature_2m.
- **Zen** — paysage, torii, pétales et heure. Déclenchement manuel ou après 30 secondes, 3 ou 10 minutes d'inactivité dans la page. Sortie au mouvement, au clic ou au clavier. Respecter la réduction des animations. Le futur écran de veille doit laisser la priorité au verrouillage sécurisé et à la mise en veille système.

## Reproduire les essais

Depuis la racine Sora, utiliser `node experiments/atelier/build.mjs` puis `node experiments/atelier/check.mjs`. Les fichiers graphiques de la V2 doivent exister. Rendus statiques dans docs/captures/atelier. Les tests de logique ne déclenchent aucune requête météo.

Pour les vérifications natives, compiler le client de experiments/panel comme indiqué dans docs/KWIN.md puis lancer `bash experiments/kioku/check.sh "$build"`. Session KWin isolée à deux clients sur une sortie virtuelle de 1280 × 720. La mémoire repose sur des identifiants internes valables dans la session. Le script compare les rectangles avant et après restauration, écarte les fenêtres avec 48 pixels visibles de chaque côté, puis vérifie la restauration avec une fenêtre fermée. Il ne valide ni la persistance intersessions, ni le transfert de fichiers, ni les raccourcis physiques.
