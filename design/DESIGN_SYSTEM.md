# Identité graphique

Sora (空) : sobriété japonaise contemporaine, profondeur légère, interface vivante, pas de cube ni effets tape-à-l’œil. Inspiration macOS pour la douceur et GNOME pour la lisibilité, sans copie. Hako : dossiers bleus légèrement en relief, sidebar sobre, contenu aéré, panneau détails facultatif. Cette direction a été appréciée par Getsugah.

Thème sombre par défaut, thème clair en option (décision du 15 décembre 2026, voir docs/DECISIONS.md et docs/EVOLUTIONS.md §1 pour la palette claire). Palette sombre indicative : nuit #151D28, ciel #8BAEC8, nuage #E9EDF2, ardoise #526F84. Thèmes clair et sombre, contraste lisible, transparence modérée, ombres discrètes, arrondis raisonnables. Comparer Inter et Manrope (polices libres) ; JetBrains Mono pour terminal, Noto Sans CJK JP en fallback. Tailles logiques proposées : barre 13, corps 14, titres fenêtre 15, section 20, secondaire 12. Adapter au HiDPI et aux écrans différents.

Composants QML communs : boutons, menus, champs, panneaux, dialogues, listes, états focus/survol/désactivé, icônes, animations. Français complet ; architecture traduisible. Ne pas imposer le thème aux applications tierces au détriment de leur fonctionnement.

Les dimensions exactes seront fixées avec les maquettes ; tokens.json est un point de départ modifiable.

## Prise en main par les débutants

Le bureau et les applications Sora doivent être utilisables dès la première prise en main, sans connaissance de Linux ni des raccourcis clavier.

- Rendre les actions courantes faciles à trouver dans l’interface. Donner aux boutons à icône un nom accessible et une infobulle explicite.
- Présenter d’abord les informations utiles dans un langage courant. Regrouper les précisions techniques dans une section dépliable.
- Avant une action risquée, expliquer ce qui va changer. En cas d’échec, indiquer ce qui a été fait et comment reprendre.
- Pour chaque tâche courante, vérifier qu’une personne qui découvre Sora peut trouver la commande, comprendre son effet et revenir en arrière quand c’est possible.

## Textes de l'interface (16 décembre 2026, demande de Getsugah)

Aucune phrase d'accompagnement dans Musubi, le shell et les applications Sora : pas de « Que souhaitez-vous régler ? », de « Bienvenue dans… », d'invitation (« Cliquez sur… », « Essayez… »). Titres, libellés et faits courts seulement ; une explication reste quand elle apporte une information réelle (conséquence, condition, raccourci).

## Toutes les fenêtres suivent l'interface de Sora (26 décembre 2026, demande de Getsugah)

Règle pour chaque fenêtre, boîte de dialogue, menu et confirmation visible dans Sora : le shell, les applications du paquet sora-session et les applications maison distribuées à part (Shinka, Takumi, Tomo, Kura…).

- **Composants Sora** : fenêtres et boîtes faites avec Sora UI (`S.*` : Dialog, Button, TextField, Menu…), couleurs et tailles par les jetons du thème. Une application maison qui n'utilise pas Sora UI reprend ses couleurs, rayons et polices.
- **Aucune boîte par défaut d'une bibliothèque** : pas de QMessageBox, de `MessageDialog` Qt Quick, de boîte de secours Qt Quick pour les fichiers, de confirmation intégrée d'un composant (QTermWidget, KDE…). Désactiver la boîte du composant, ou la remplacer par une boîte Sora.
- **Boîtes d'ouverture et d'enregistrement** : celles du portail (sélecteur de fichiers du système, en français et dans le thème), obtenues par qt6ct `standard_dialogs=xdgdesktopportal` ; jamais la boîte de secours Qt Quick, claire et en anglais, qui devient illisible quand l'application change sa palette.
- **Lisibilité** : texte toujours contrasté sur son fond ; pas de blanc sur blanc, pas de fenêtre blanche dans le thème sombre (ni l'inverse).
- **Vérification avant publication** : capture de chaque nouvelle fenêtre ou boîte, dans le thème sombre et dans le thème clair, à joindre au compte rendu. Une fenêtre étrangère au style de Sora (palette, textes en anglais, boutons d'une autre bibliothèque) est un défaut à corriger, pas une limite à signaler.
