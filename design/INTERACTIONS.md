# Interactions du shell

Barre supérieure : menu Sora à gauche, espaces de travail au centre, indicateurs/date/centre de contrôle à droite. Dock inférieur centré, sans grossissement des icônes. Masquage intelligent par défaut (réglage « Masquer automatiquement » de Musubi, Bureau et dock) : le dock ne réserve pas de place, s'efface quand une fenêtre non réduite de son écran touche sa zone, revient au bord bas de l'écran (bande de 2 px) et reste visible tant que la grille des applications, le menu de session ou le menu d'une icône sont ouverts. Désactivé : dock fixe, 84 px réservés. Clic droit sur une icône : menu avec les actions rapides de la fiche .desktop (même application fermée), la liste des fenêtres s'il y en a plusieurs, « Épingler au dock » / « Retirer du dock » et « Fermer la fenêtre » ; flèches, Entrée, Échap, un clic à côté le ferme. Clic droit sur la grille, la session ou le fond du dock : réglages du dock dans Musubi. Icônes de bureau facultatives.

Super seul (raccourci KGlobalAccel « Meta » du script launcher.js) : vue à la GNOME, les fenêtres glissent de leur place vers une mosaïque, saisie directe pour chercher une application, bouton « Disposer les fenêtres » ; une seconde frappe la referme, miniatures vivantes respectant leurs proportions, espaces de travail en haut, dock visible, déplacement entre espaces, clic pour activer. Super+A : grille des applications. Saisie pour rechercher ; Échap pour revenir ; Alt+Tab classique. Vérifier que Super seul ne se déclenche pas après un raccourci combiné.

## Tiling hybride
Mode flottant par défaut ; mosaïque à la demande depuis Overview. Proposition : sélecteur de dispositions au-dessus du dock, glisser les fenêtres vers des zones, appliquer au retour au bureau. Dispositions 2 colonnes, 3 fenêtres (1+2), 4 quadrants, principale + secondaire. Mode mémorisable par espace de travail. Super+T et Super+flèches proposés ; vérifier conflits KWin. Prévoir tailles minimales, redimensionnement, fenêtres modales, plein écran, restauration des géométries flottantes et multi-écrans. Étudier le tiling natif KWin avant d’ajouter un moteur dynamique ; l’API et l’intégration Overview restent à valider.

Centre de contrôle : audio, réseau, Bluetooth, énergie, écrans selon matériel, commandes média MPRIS et accès Musubi. Horloge : calendrier. Notifications : historique, actions et ne-pas-déranger. Tobira : écran de connexion cohérent avec verrouillage, sans confondre les mécanismes de sécurité.

Préférence de Getsugah pour Sora — indicateur des bureaux virtuels facultatif dans la barre supérieure, masqué par défaut dans la maquette. Conserver les bureaux dans Overview.

## Plusieurs écrans

Fond d'écran sur chaque écran. Écran principal (priorité 1 dans la page Écrans) : îlots et dock. Autres écrans, réglage « Autres écrans » de la page Écrans : dock (par défaut), dock et îlots, ou fond seul. Avec un dock par écran, chacun ne montre que les fenêtres placées sur son écran ; les applications épinglées restent sur tous les docks. Les fenêtres du shell (applications, session, son, info-bulle) s'ouvrent sur l'écran où le pointeur est passé en dernier ; Zen couvre l'écran principal.
