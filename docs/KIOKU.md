# Kioku — fiche de conception

Proposition du 29 décembre 2026, à placer dans `docs/KIOKU.md`. Rien n'est implémenté au-delà du prototype `experiments/kioku`. Établie par lecture du dépôt (jusqu'à preview114), sans exécuter Sora. Les points marqués **à vérifier** n'ont pas été testés.

## 1. But

Retrouver en un geste les fenêtres d'une activité, à leur place, sur un ou deux écrans.

Cas de référence, l'usage réel de Getsugah :

| Activité | Écran principal (DP-1) | Second écran (DP-2) |
| --- | --- | --- |
| Bidouille | deux terminaux | Firefox, Hako |
| Jeu | le jeu en plein écran | Firefox, GameShift |
| Quotidien | Firefox | autres applications |

Passer de l'une à l'autre ne doit jamais perturber un jeu en plein écran.

**Usage visé.** Getsugah travaille surtout à la souris. Au clavier, il se sert de Super et des classiques Ctrl+C et Ctrl+V. Tout doit donc se faire à la souris, avec Super seul comme aide. Aucune fonction ne doit dépendre d'un autre raccourci.

**Vocabulaire.** « Activité » dans l'interface. Dans le code, employer `Memory` : « activity » désigne déjà les progressions de Mado (`activityId` dans `org.sora.Mado1`).

## 2. Ce que Kioku ne fait pas

- Il ne ferme jamais une fenêtre.
- Il ne restaure pas le contenu : onglets, documents et historique restent l'affaire des applications.
- Il ne relance aucune commande de terminal.
- Il n'enregistre rien tout seul. Une activité ne change que sur « Mettre à jour ».
- Il ne remplace pas les bureaux virtuels et n'agit que sur les fenêtres du bureau courant.
- Il ne change ni profil d'énergie ni réglage GPU.

## 3. Pourquoi pas les bureaux virtuels

Avec KWin 6.3.6, changer de bureau virtuel change tous les écrans à la fois. On ne peut donc pas garder le jeu sur DP-1 et changer seulement DP-2. Kioku agit fenêtre par fenêtre, avec réduction et restauration, en se limitant aux écrans visés.

## 4. Comportement

### Mémoriser

Enregistre les fenêtres non réduites du bureau courant, sur tous les écrans. Sont exclus les surfaces du shell, les fenêtres absentes de la barre des tâches et les dialogues.

Pour chaque fenêtre : application (identifiant de la fiche `.desktop`), écran, géométrie, état (libre, agrandie, moitié, quart, plein écran), ordre d'empilement.

### Rappeler

Deux portées :

- **activité entière** : tous les écrans ;
- **cet écran** : seulement l'écran où l'on a cliqué, avec les fenêtres que l'activité y avait. Si elle n'en avait aucune, rien ne change et une notification le dit.

Sur chaque écran visé, dans cet ordre :

1. Si une fenêtre y est en plein écran, ignorer cet écran entièrement.
2. Retrouver les fenêtres de l'activité (§5).
3. Les sortir de la réduction, les placer, rétablir leur état et leur ordre.
4. Réduire les autres fenêtres ordinaires de l'écran, sauf celles marquées « conserver au-dessus » et celles qui ont un dialogue modal ouvert.
5. Activer la fenêtre du dessus, sauf si un écran a été ignoré à l'étape 1 : le jeu garde alors le focus.

Une fenêtre de l'activité déplacée sur un autre écran revient à sa place, sauf si elle se trouve sur un écran ignoré.

Si tous les écrans visés sont ignorés, ne rien faire et le signaler.

Pour atteindre les fenêtres cachées derrière un jeu, l'utilisateur le réduit lui-même avec l'entrée « Réduire » du menu (§8). Kioku ne le fait jamais de sa propre initiative.

### Annuler

Un seul niveau, en mémoire. Rétablit géométries, états et réductions d'avant le rappel. Les fenêtres fermées depuis sont ignorées. Les applications ouvertes par le rappel restent ouvertes.

## 5. Retrouver la bonne fenêtre

Par priorité :

1. l'identifiant interne KWin, valable seulement dans la session en cours ;
2. la même application sur le même écran ;
3. la même application sur un autre écran.

À égalité, prendre l'ordre d'empilement. Une fenêtre ne peut être attribuée qu'une fois.

**Limite assumée.** Après un redémarrage, deux fenêtres Firefox peuvent être inversées. Un second « Mettre à jour » corrige les associations pour la session. Ne pas promettre mieux dans l'interface.

**Vie privée.** Ne pas enregistrer les titres : ils contiennent des noms de pages et de fichiers.

L'appariement est une fonction pure (fenêtres mémorisées + fenêtres présentes → associations, manquantes, à réduire), testable sans KWin.

## 6. Deux écrans

- Identifier un écran par fabricant, modèle et numéro de série (`QScreen`), puis par connecteur si ces données manquent ou sont identiques.
- Enregistrer la géométrie en proportion de la zone utile de l'écran, avec les pixels d'origine. Reprendre les pixels si la zone n'a pas changé, sinon les proportions.
- Toujours garder la barre de titre atteignable.
- **Écran absent** : placer ses fenêtres sur l'écran principal, sans modifier l'activité. Elle retrouve sa forme au rebranchement.
- « Mettre à jour » avec un écran absent conserve ce qui était mémorisé pour lui.
- Un branchement ou un débranchement ne déclenche aucun rappel. S'il survient pendant un rappel, abandonner proprement ce qui reste.

## 7. Rouvrir les applications manquantes (lot 2)

Le prototype interdit de relancer une fenêtre fermée (`memory.js`), alors que `docs/EVOLUTIONS.md` §8 prévoit de rouvrir les applications manquantes. Proposition : réouverture seulement lors d'un rappel demandé par l'utilisateur, avec un interrupteur par application.

- Activée par défaut, sauf pour la catégorie `Game` et les applications sans fiche `.desktop`.
- Lancer par `Applications::start`. Pour une fenêtre supplémentaire d'une application déjà ouverte, utiliser son action de fiche `new-window` si elle existe, sinon ne rien lancer.
- Lancer seulement le nombre de fenêtres manquantes.
- Attendre chaque fenêtre 20 s au plus, sans bloquer le reste.
- Si l'utilisateur déplace la fenêtre avant son placement, la laisser où elle est.
- Un nouveau rappel annule les attentes du précédent.
- Un écran de chargement (GIMP, Steam) ne doit pas consommer l'attente : n'accepter qu'une fenêtre ordinaire.
- Les terminaux s'ouvrent dans le dossier personnel. Reprendre leur dossier est une évolution possible : Kotoba accepte déjà `--working-directory`, mais n'expose pas son dossier courant au shell.

## 8. Interface

Suivre `design/DESIGN_SYSTEM.md` : libellés et faits courts, composants `S.*`, aucune phrase d'invitation.

L'endroit du clic donne la portée : le dock d'un écran agit sur cet écran, la vue Super sur tous.

**Dock**, bouton « Activités » sur le dock de chaque écran. Un clic ouvre un menu au-dessus du bouton :

- une ligne par activité ; un clic la rappelle sur cet écran ;
- à droite de la ligne, un bouton « Tous les écrans » ;
- « Annuler », après un rappel ;
- « Réduire » suivi du nom de l'application, seulement si une fenêtre en plein écran protège un écran.

**Vue Super**, rangée de cartes : le nom et un petit schéma des écrans, dessiné d'après les géométries mémorisées, sans miniature.

- Clic : rappeler sur tous les écrans et fermer la vue.
- Clic droit : mettre à jour, renommer, supprimer.
- Carte « + » : mémoriser la disposition actuelle sous un nom.

Toutes les cibles ont une taille confortable et une infobulle. Rien ne s'ouvre au simple survol.

**À vérifier en premier** :

- certains jeux retiennent le pointeur sur leur écran : le dock du second est-il atteignable, et Super libère-t-il le pointeur sans réduire le jeu ?
- le dock masqué du second écran réapparaît-il pendant un jeu en plein écran sur le premier ?
- la vue Super, qui est un effet KWin, peut-elle lire la liste par D-Bus et afficher les cartes sans retarder son ouverture ?

**Raccourcis**, facultatifs et sans touche attribuée par défaut. Si on en ajoute, éviter Super+Maj+chiffre : en AZERTY, Maj sert déjà à obtenir les chiffres.

**Bouton du pouce** (MX Master 2S de Getsugah). Confort facultatif : tout reste faisable avec une souris ordinaire.

| Geste | Action |
| --- | --- |
| Appui | Super : vue des fenêtres et cartes |
| Maintenu, vers la gauche ou la droite (lot 3) | activité précédente ou suivante, sur l'écran du pointeur |

- Si l'écran du pointeur est protégé par un plein écran, le geste agit sur l'autre écran. Il reste donc utilisable quand un jeu retient le pointeur.
- Précédent et Suivant gardent leur rôle de navigation, déjà en place dans Hako, Musubi, Tana et Kagami.
- La molette du pouce garde le défilement horizontal.
- Réalisation proposée : logiops (`logid`), qui convertit le bouton (`cid 0xc3`) en touche. Le shell ne parle pas directement à la souris. Ne pas laisser Solaar régler les mêmes boutons.
- **Constaté sur le PC le 29 décembre 2026** : logiops, installé depuis Debian 13, reconnaît « Wireless Mouse MX Master 2S » par le récepteur. `logid -v` donne `0xc3` reprogrammable et compatible avec les gestes. L'appui simple est réglé sur Super dans `/etc/logid.cfg`. Au premier lancement, la souris n'a pas été détectée ; elle l'a été au suivant.
- **À vérifier** : détection après un redémarrage du PC, effet de l'appui dans un jeu en plein écran.

**Hoshi** (lot 3), section « Activités » : rappeler, mémoriser sous un nom, mettre à jour, annuler le dernier rappel.

**Musubi** (lot 2), page « Activités » dans Bureau : renommer, réordonner (l'ordre des cartes et du menu), supprimer avec confirmation, interrupteur « Rouvrir » par application, interrupteur général.

**Notifications** seulement quand le résultat diffère de l'attendu, en une ligne : « Bidouille : Hako introuvable ».

## 9. Technique

- Nouveau composant `experiments/panel/kioku.h/.cpp`, dans le shell. Aucun démon.
- Objet `/Kioku` du service `org.sora.Probe`, interface `org.sora.Kioku` : `Save(name)`, `Update(id)`, `Recall(id, scope)`, `Undo()`, `Reduce()`, `List()` et `Describe()` pour les essais.
- Bouton du dock dans `Minato.qml`, cartes dans l'effet `experiments/overview`. Chaque dock transmet l'écran sur lequel il se trouve.
- Lecture et placement par script KWin éphémère : réutiliser le mécanisme de `Snap::runScript` (nom neuf, `start()`). L'extraire si nécessaire, ne pas le recopier. `WindowTracker` ne suffit pas : il ne donne ni l'écran ni le moyen de placer une fenêtre.
- Tout placer dans un seul script par rappel, pour éviter les étapes visibles.
- Transmettre les données au script en JSON produit par `QJsonDocument`, jamais par concaténation de noms.
- Joindre un jeton à chaque demande et ignorer les réponses anciennes. Sans réponse après 2 s, abandonner et le journaliser.
- Moitiés et quarts : reprendre la logique de `Snap::apply`, après déplacement sur le bon écran, pour conserver la taille d'origine.
- Stockage dans `~/.config/Sora/Kioku.json`, champ `version`, écriture par `QSaveFile`. Un fichier illisible est mis de côté, jamais écrasé.

**À vérifier avant de coder** : affichage des fenêtres réduites dans la vue Super et dans le dock ; animation quand plusieurs fenêtres se réduisent ensemble ; lecture de l'état moitié ou quart depuis un script ; comportement des jeux sous XWayland.

**Saccade sur DP-1.** `STATUS.md` la donne non résolue au 19 décembre. Si elle est toujours présente, la version 1 place les fenêtres sans animation ajoutée.

## 10. Lots

1. **Mémoriser et rappeler** les fenêtres ouvertes : par écran, protection du plein écran, annulation, stockage, bouton du dock, cartes de la vue Super.
2. **Rouvrir** les applications manquantes, page Musubi.
3. **Compléments**, facultatifs : section dans Hoshi, gestes du bouton du pouce, raccourcis au choix.

Chaque lot est utilisable seul et reçoit sa preview. Essai réel d'une semaine entre le lot 1 et le lot 2.

## 11. Essais

**`kioku-test` (ctest)** : deux fenêtres de la même application ; fenêtre manquante ; fenêtre passée sur l'autre écran ; écran absent ; changement de résolution ; deux écrans de même modèle ; fichier absent, abîmé ou d'une version inconnue ; nom contenant guillemets, barre oblique inverse et accents.

**KWin virtuel à deux sorties**, en étendant `experiments/kioku/check.sh` :

1. Mémoriser, déranger, rappeler : géométries identiques.
2. Rappeler sur un seul écran : aucune fenêtre de l'autre ne change.
3. Plein écran sur la première sortie, rappel complet : sa géométrie, son état et son focus restent identiques.
4. Annuler : état initial exact, réductions comprises.
5. Fermer une fenêtre puis rappeler : les autres reviennent, aucune relance au lot 1.
6. Deux rappels rapprochés : seul le dernier compte.
7. Retirer une sortie, rappeler, la remettre, rappeler : disposition d'origine.
8. Redémarrer le shell : les activités sont conservées.
9. Clic dans le dock de chaque sortie : seule cette sortie change.
10. Tout le parcours (mémoriser, rappeler, annuler, mettre à jour) à la souris ; seul le nom se tape au clavier.

**Sur le PC**, par Getsugah : un vrai jeu sur DP-1, puis les trois activités rappelées depuis le dock de DP-2, sans perte de focus, sans sortie du plein écran ni à-coup visible.

La règle de publication d'`AGENTS.md` s'applique telle quelle.

## 12. Décisions pour Getsugah

| Question | Proposition |
| --- | --- |
| Que deviennent les fenêtres étrangères à l'activité ? | Réduites, jamais fermées |
| Rouvrir les applications fermées ? | Oui, sauf les jeux, au lot 2 |
| Quelle portée pour un clic ? | Dock : cet écran ; vue Super : tous |
| Comment quitter un jeu en plein écran ? | Entrée « Réduire » du menu, jamais automatique |

**Bilan après une semaine.** Garder Kioku si le passage de Bidouille à Jeu se fait sans y penser. Si le rappel est oublié, ou s'il faut corriger les fenêtres à la main presque à chaque fois, s'arrêter au lot 1 ou retirer la fonction.

## 13. Remarques avant de coder (29 décembre 2026)

- Sans réouverture des applications, un rappel après un démarrage ne fait rien : l'essai d'une semaine jugerait Kioku sur sa moitié la moins utile. Proposition : réouverture (§7) dans le lot 1.
- Les cartes de la vue Super sont la partie la plus incertaine (effet KWin, lecture D-Bus). Le menu du dock suffit pour tout faire : cartes après le lot 1.
- Réduire toutes les autres fenêtres peut encombrer le dock : à surveiller pendant l'essai.
- Saccade sur DP-1 : plus revue depuis le 19 décembre selon Getsugah (STATUS.md, 29 décembre). La réserve du §9 tombe.
