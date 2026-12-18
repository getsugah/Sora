# Audit de Sora UI et de l'intégration au bureau

19 décembre 2026 — état du dépôt au commit d2c8b20 (preview46), vérifié dans le code, dans la VM de test et sur le PC de Getsugah (lecture seule).

Légende : ✅ fonctionnel · ⚠️ partiel · ❌ absent · ❔ non vérifié

## Résumé

L'identité de Sora est forte dans tout ce que nous dessinons nous-mêmes : shell, applications Sora, décoration des fenêtres, écran de verrouillage, agent polkit. Sora UI n'est pas encore une vraie bibliothèque : c'est un petit kit de 15 composants et une palette, palette recopiée à la main à une dizaine d'endroits. Dès qu'on sort de nos applications, l'apparence redevient celle de GNOME (Adwaita) ou d'une application Qt générique (Fusion). Peu d'éléments de KDE restent visibles ; le vrai décalage vient de GTK et des dialogues système.

## 1. Sora UI

### Architecture actuelle

- Module QML `ui/Sora/UI` (≈ 490 lignes) : 15 composants (Button, TextField, Switch, Segmented, Card, SettingRow, SidebarItem, SidebarHeading, IconButton, WindowButtons, Label, Glyph, Shadow, FocusRing) et le singleton `Theme` (couleurs, rayons, espacements, tailles de police, deux durées d'animation).
- Simples fichiers QML copiés dans `/usr/lib/sora/ui`, trouvés par `SORA_UI_PATH` ou par un chemin compilé. Pas de compilation (`qt_add_qml_module`), pas de version, pas de partie C++, pas de tests, pas de catalogue.
- Thème actif : une seule valeur, `~/.config/sora/theme.conf` (`[Theme] dark=true|false`). `experiments/common/soratheme.h` surveille le fichier ; `sorathemeqml.h` relie chaque moteur QML au thème.
- Qt Widgets : `experiments/common/sorapalette.h` (Fusion + palette Sora), utilisé par Fude et Kotoba.

### Bilan

| Point | État |
|---|---|
| Bascule clair/sombre en direct (shell, Tana, Myaku, Kagami, Tsutsumi, Capture, Fude, Kotoba, décoration) | ✅ |
| Composants de base partagés | ✅ 15 composants ; shell (16 fichiers QML sur 19), Tana, Myaku, Kagami, Tsutsumi, Capture |
| Style Qt Quick Controls propre à Sora | ❌ style « Basic » de Qt, retouché localement (24 retouches de ScrollBar dans Tana) |
| Composants recréés dans chaque application | ⚠️ `Txt`, `Dim`, `AppIcon`, `Dialog`, `Badge`, `Chip`, `HakoMenu`, `Progress`… |
| Source unique des couleurs | ❌ palette recopiée dans Theme.qml, sorapalette.h, décoration, Fude, Kotoba, greeter, deux copies de l'écran de verrouillage, qt6ct, kdeglobals, mako. `design/tokens.json` existe mais n'est utilisé par rien |
| Couleurs en dur dans le QML des applications | ⚠️ shell 32, Tana 22, Capture 15, Myaku 12, Kagami 7 |
| Greeter (écran de connexion) | ❌ sans Sora UI, 15 couleurs en dur |
| Fude et Kotoba (Qt Widgets) | ⚠️ palette commune, mais deux feuilles de style différentes |

### Une modification du thème se répercute-t-elle partout ?

Oui pour la bascule clair/sombre. Non pour une vraie modification : changer l'accent ou la couleur des fenêtres demande de toucher une dizaine de fichiers.

### Ce qui est centralisé

- Décoration : ✅ module à nous, suit le thème, mais avec sa propre copie de la palette.
- Polices : ⚠️ Inter dans le QML et qt6ct ; Cantarell (non installée) côté GTK.
- Animations : ⚠️ deux durées dans `Theme` ; celles de la vue Super vivent dans l'effet KWin.
- Composants : ⚠️ voir le tableau.

## 2. Applications externes

| Type | Comment le thème arrive | État |
|---|---|---|
| Qt Widgets | qt6ct : style Fusion, palette Sora, Inter, icônes Sora ; `kdeglobals` pour les couleurs des applications KDE | ⚠️ bonnes couleurs, formes génériques |
| Qt Quick tiers | style par défaut de Qt ; Kirigami ne trouve pas de plugin pour Fusion | ⚠️ |
| Style Qt natif Sora (QStyle ou style Qt Quick Controls) | — | ❌ |
| GTK3 (Mousepad, nm-applet, Blueman) | Adwaita ; le thème GTK3 sombre n'est jamais réglé | ❌ toujours clair |
| GTK4 / libadwaita (dont Musubi) | `color-scheme` via gsettings et le portail | ⚠️ voir le bug ci-dessous |
| Electron, Firefox | `color-scheme` du portail | ⚠️ idem |

**Bug constaté sur le PC** : Sora est sombre par défaut, mais `org.gnome.desktop.interface color-scheme` vaut `default` et le portail renvoie 0 (aucune préférence). Le shell n'écrit ce réglage qu'au moment d'une bascule clair/sombre (`settings.h`, `followToolkits`), jamais au démarrage. Les applications GTK4, libadwaita, Firefox et Electron démarrent donc probablement en clair.

### Décorations CSD et SSD

- Applications Qt et XWayland : décoration Sora dessinée par KWin (SSD). ✅
- Applications GTK : elles dessinent toujours leur propre barre (CSD Adwaita). Deux styles de barre de titre coexistent ; c'est inévitable pour libadwaita.
- Plugin KDecoration3 : ✅ vrai plugin (`experiments/decoration`, ≈ 280 lignes), activé par défaut via `/usr/lib/sora/xdg/kwinrc`.

### Limites et moyens de les réduire

1. Écrire au démarrage de session les réglages lus par GTK : thème clair/sombre (GTK3 et GTK4), police, curseur.
2. Petit thème GTK3 « Sora » et feuille de couleurs pour libadwaita (couleurs seulement : GNOME ne permet pas proprement de changer les formes).
3. Style Qt Widgets « Sora » (dérivé de Fusion), puis style Qt Quick Controls Sora.

## 3. Intégration système

### Éléments KDE visibles

| Élément | État |
|---|---|
| Décoration, dock, vue Super, écran de verrouillage (kscreenlocker affiche le QML de Sora) | ✅ habillés par Sora |
| Sélecteur Alt+Tab de KWin (`thumbnail_grid`) | ❔ non vérifié (la VM ne maintient pas Alt) |
| Menu de fenêtre de KWin (Alt+F3, clic droit sur la barre de titre) | ❔ probablement au vocabulaire KDE |
| Messages à l'écran de KWin | ❔ |
| Curseur | ⚠️ Breeze (KDE) et Adwaita installés, sans choix commun : curseurs différents probables entre KWin et GTK |

### Agent polkit

Pertinent, et fait (preview46) : fenêtre Sora UI au-dessus de tout, mot de passe transmis à polkit-agent-helper, choix du compte seulement s'il y a plusieurs administrateurs. Testé dans la VM ; actif sur le PC à la prochaine connexion. Restes de LXQt : `lxqt-policykit` encore lancé dans la session actuelle, `xdg-desktop-portal-lxqt` installé.

### Portails et dialogues système

| Fonction | Aujourd'hui | État |
|---|---|---|
| Portails | xdg-desktop-portal + backend GTK ; aucune configuration pour Sora, choix implicite | ⚠️ |
| Choix de fichiers | GTK (Firefox, Flatpak), Qt Widgets (Fude), Qt Quick (Tsutsumi) : trois styles, aucun Sora | ❌ |
| Notifications | mako aux couleurs de Sora (géré par Musubi), séparé du shell, sans historique intégré | ⚠️ |
| Choix d'application (« Ouvrir avec ») | absent de Hako ; dialogue GTK via le portail | ❌ |
| Mots de passe Wi-Fi, appairage Bluetooth, trousseau | fenêtres GTK de nm-applet, Blueman, gcr | ❌ |
| Menu de session, polkit | Sora | ✅ |

## 4. Architecture à long terme

### Sora UI peut-il devenir l'équivalent de libadwaita ?

Oui, et Qt6/QML reste le bon choix :

- KWin, KDecoration, LayerShellQt et polkit-qt sont en Qt ;
- le shell est déjà en QML ;
- le rendu passe par le GPU (Qt Quick RHI) ;
- passer à GTK/libadwaita reviendrait à adopter l'identité de GNOME, l'inverse de l'objectif.

Le manque ne vient pas de l'outil mais du travail restant : 15 composants contre une soixantaine dans libadwaita. Coût à surveiller : mémoire et temps de lancement de chaque application QML ; un module compilé à l'avance le réduit.

### Ce qui doit changer

- **À refondre** : une source unique de jetons, d'où l'on génère Theme.qml, le C++, la décoration, qt6ct, kdeglobals, GTK, mako, le greeter et l'écran de verrouillage ; un module QML compilé et versionné.
- **À étendre** : un style Qt Quick Controls Sora ; les composants de structure d'une application (fenêtre, barre d'en-tête, barre latérale, dialogue, message éphémère, « À propos ») ; une application galerie et des tests.
- **À créer** : style Qt Widgets Sora ; backend de portail Sora (choix de fichiers, choix d'application) ; notifications intégrées au shell ; agents réseau et Bluetooth dans le shell.

## 5. Feuille de route

### P0 — corrections rapides, très visibles

1. Écrire au démarrage de session le thème clair/sombre pour GTK3, GTK4 et le portail, la police Inter côté GTK et un curseur unique.
2. Configurer explicitement les portails pour Sora ; retirer les restes de LXQt.
3. Vérifier sur le PC Alt+Tab, le menu de fenêtre et les messages de KWin, puis les habiller ou les remplacer.

### P1 — fondations de Sora UI

4. Source unique de jetons et génération de toutes les copies ; vérification qui refuse les couleurs en dur.
5. Module compilé, style Qt Quick Controls Sora, composants dupliqués ramenés dans Sora UI, migration des applications.
6. Greeter sur Sora UI.

### P2 — intégration

7. Portails Sora : choix de fichiers et choix d'application.
8. Notifications dans le shell, à la place de mako.
9. Style Qt Widgets Sora.
10. Couleurs Sora pour GTK3 et libadwaita (couleurs seulement).

### P3 — ensuite

11. Agents réseau, Bluetooth et trousseau dans le shell.
12. Galerie Sora UI et documentation.
13. Accessibilité.

P0 et P1 rapportent le plus : P0 fait disparaître la plupart des fenêtres claires ou étrangères pour peu de travail ; P1 évite que chaque nouvelle application ajoute des copies à maintenir.
