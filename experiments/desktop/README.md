# Bureau Sora V2 — prototype de phase 0

Démarrage depuis la racine du projet sur Kaji, avec les dépendances du panneau décrites dans docs/KWIN.md, Qt Network, Qt Concurrent, GIO (gio-unix-2.0, libglib2.0-dev), Inter, Cage et grim. GdkPixbuf (libgdk-pixbuf-2.0-dev) permet de lire les icônes SVG si Qt ne possède pas ce module. Le lanceur crée un HOME temporaire et un bus de session privé. Il ne modifie aucun fichier de session du compte. Aucun privilège administrateur nécessaire.

```bash
build=$(mktemp -d)
cmake -S experiments/panel -B "$build" -G Ninja
cmake --build "$build" -j2
ctest --test-dir "$build" --output-on-failure
bash experiments/desktop/check.sh "$build"
```

La commande affiche le répertoire des diagnostics. Le mode de capture utilise la sortie headless de Cage et /dev/dri/renderD128. Pour reconstruire la galerie à partir du dossier contenant les captures du bureau et du lanceur, utiliser `node experiments/desktop/gallery.mjs chemin/du/dossier`.

## Essai manuel

Depuis une session Wayland existante, avec le même répertoire de compilation :

```bash
bash experiments/desktop/check.sh "$build" --interactive
```

Une fenêtre KWin imbriquée contient le bureau de test. Le bouton Sora ouvre Overview. La grille de Minato ouvre les applications. Les trois icônes suivantes ouvrent ou activent les fenêtres de démonstration Hako, Kagami et Fude. Les curseurs ouvrent la personnalisation du dock. La flèche de sortie ferme uniquement le prototype et ses fenêtres. Dans Overview, sélectionner une application déjà ouverte dans le dock active sa fenêtre. Les autres icônes ferment la vue. Les touches et interactions de mosaïque sont décrites dans docs/KWIN.md.

## Applications installées

Cliquez sur la grille à gauche du dock ou utilisez Super+A. Tapez un nom, une fonction ou un mot-clé fourni par la fiche de l’application. La recherche ignore les accents et les majuscules. Cliquez sur une icône ou appuyez sur Entrée pour ouvrir le premier résultat. Échap ferme la grille. Les flèches permettent de parcourir la grille après y avoir placé le focus.

Le bouton « Épingler au dock » ajoute un raccourci. « Retirer du dock » l’enlève sans désinstaller l’application. Dans ce prototype, six raccourcis peuvent être ajoutés. Depuis le dock, une fenêtre du bureau courant est rappelée si sa classe correspond à l’identifiant ou au StartupWMClass de la fiche. Sinon, GIO lance l’application.

GIO recense à chaque ouverture les fiches visibles de la session et traite leurs commandes. Le lanceur de test utilise le catalogue système Debian et un profil utilisateur temporaire. Les applications lancées sont réelles et conservent les droits du compte. Les programmes nécessitant un terminal, un service de session ou un autre environnement peuvent être indisponibles.

## Personnaliser Minato

Survoler une icône pour lire son rôle. Cliquer sur les curseurs ou faire un clic droit sur le dock pour ouvrir « Bureau et dock » dans Musubi. Choisir la taille des icônes, rendre le fond opaque ou masquer les repères des applications ouvertes. Le résultat est immédiat. « Rétablir les réglages par défaut » remet la taille normale, la transparence et les repères.

Le fichier `~/.config/Sora/Minato.conf` appartient au profil actif. Le lanceur de test crée un profil temporaire distinct à chaque démarrage.

## Portée

Les trois fenêtres utilisent le même exécutable de démonstration. La photo est illustrative. Le texte de Fude peut être modifié mais n'est jamais enregistré. Les titres de 36 pixels appartiennent aux fenêtres de démonstration. Les autres applications conservent leurs décorations. Le dock conserve les trois démonstrations et accueille des applications XDG épinglées. La date et l'heure utilisent l'horloge du système. Le voyant réseau utilise l'état rapporté par Qt et ne mesure pas la qualité de connexion.

Le test de capture expose un contrôleur de test uniquement avec --selftest sur le bus privé. Il vérifie le lancement des fenêtres et la géométrie finale de la mosaïque, puis rouvre Overview avec trois fenêtres. Les gestes physiques et la fluidité sur moniteur à 120 Hz restent à vérifier.

## Hako

Le lanceur prépare huit dossiers dans un accueil temporaire. Hako lit les vrais répertoires accessibles à la session, y compris hors de cet accueil. Les opérations sont réelles. Pour les essais, restez dans cet accueil temporaire. La corbeille utilise le répertoire de données du profil de test. Le compteur exclut les éléments cachés.

- Un clic sur un dossier pour entrer. Musubi → Bureau → Hako · Fichiers permet de choisir le double clic. Ctrl+clic et Maj+clic sélectionnent sans ouvrir. Les segments de l’adresse sont cliquables. Le crayon ou Ctrl+L permet de saisir un chemin absolu, relatif ou commençant par `~/`. Entrée valide et Échap annule.
- Alt+Gauche, Alt+Droite et Alt+Haut parcourent l’historique et remontent au parent. F5 relit le dossier.
- Ctrl+molette sur la grille ou boutons − et + pour régler les icônes de 28 à 108 px.
- La barre latérale défilante recense les volumes montés et les partages tels que NFS, CIFS, SSHFS et les chemins GVfs locaux. Actualisation toutes les dix secondes. La découverte des serveurs et le montage ne sont pas inclus.
- Le bouton à droite du + alterne grille et liste. La liste affiche les tailles des fichiers et réduit de moitié la taille des icônes.
- Un clic (deux si configuré) ou Entrée pour ouvrir un fichier via son association système. La session isolée peut ne pas avoir d’application associée.
- Ctrl+clic ajoute ou retire un élément, Maj+clic sélectionne une plage et Ctrl+A sélectionne tout. Clic droit pour les opérations sur la sélection.
- Ctrl+C, Ctrl+X et Ctrl+V utilisent les adresses de fichiers du presse-papiers. Le déplacement fonctionne dans la même instance de Hako et sur le même volume. Les adresses locales externes sont copiées.
- Ctrl+Maj+N ou + crée un dossier. F2 renomme. Suppr demande confirmation avant la mise à la corbeille. Aucun effacement définitif de secours.
- Un conflit interrompt le lot sans écraser la destination. Les opérations déjà terminées restent effectives. Une copie interrompue peut être partielle.

### Onglets et panneaux

- Ctrl+T ouvre le dossier courant dans un nouvel onglet. Ctrl+Tab passe au suivant. Ctrl+W ferme l’onglet actif si le panneau en contient plusieurs. Le + du bandeau supérieur ouvre un onglet, celui de la barre d’adresse crée un dossier.
- F3 affiche ou masque le second panneau. Il reprend le dossier courant à la première ouverture et conserve ensuite ses onglets. Les panneaux se superposent verticalement sous 650 px de largeur. Cliquer dans un panneau pour y diriger les raccourcis. Le presse-papiers fonctionne entre les deux.
- Ctrl+F ou la loupe filtre les noms du dossier courant sans distinction de casse. La recherche ne parcourt pas les sous-dossiers. Échap efface le filtre. Ctrl+A dans la grille sélectionne les résultats visibles.
- Les vignettes PNG, JPEG, WebP, BMP et GIF sont chargées à la demande selon les décodeurs Qt disponibles. La capture de démonstration utilise trois PNG locaux du bureau.

### Transferts, favoris et aperçu

- Dans une même fenêtre Hako, faire glisser la sélection sur un dossier, un emplacement latéral ou le fond de l’autre panneau. Le menu propose de copier, déplacer ou annuler. Les règles de conflit et de volume du collage s’appliquent.
- Ctrl+D ajoute ou retire le dossier courant des favoris personnalisés. Le menu contextuel agit sur un dossier sélectionné. La croix retire un favori sans supprimer son dossier. Les emplacements standard restent disponibles. Les favoris sont partagés entre les onglets et enregistrés dans le profil Qt de Hako. Chaque lancement par check.sh crée un nouveau profil temporaire.
- Sur un élément sélectionné, Alt+Entrée affiche le chemin, le type, la taille du fichier, la date de modification, le propriétaire et les permissions Unix. Espace ouvre ou ferme l’aperçu. Les images prises en charge par Qt et le texte UTF-8 (64 Kio maximum) sont lus à la demande. Pour un dossier ou un format sans aperçu, les propriétés restent disponibles.

## Réglages et Musubi

Musubi s’ouvre depuis le panneau rapide en haut à droite, depuis le réseau (Connexions) ou depuis l’icône aux curseurs du dock (accueil, clic droit sur le fond du dock pour les réglages). Depuis la preview57, /usr/lib/sora/musubi utilise Qt Quick et Sora UI. Les pages encore en GTK et les commandes Hashi passent par /usr/lib/sora/musubi-gtk. Le prototype privilégie le binaire de développement de `../musubi-sora/target/debug` s’il existe. La variable `SORA_MUSUBI_BIN` permet de choisir un autre exécutable. Les pages intégrées exigent une version compatible. Les anciens panneaux QML sont archivés dans `legacy-settings` et exclus du lancement.

Depuis la racine de Sora après compilation du panneau, dans le même terminal avec la variable `build` ci-dessus, utiliser les commandes suivantes.

```bash
m=$(realpath ../musubi-sora)
(cd "$m" && CARGO_PROFILE_DEV_DEBUG=0 cargo build --locked --offline -p musubi-gtk)
test_bin=$(cd "$m" && CARGO_PROFILE_DEV_DEBUG=0 cargo test --locked --offline -p musubi-gtk --no-run --message-format=json | python3 -c 'import json,sys; print(next(x["executable"] for x in map(json.loads,sys.stdin) if x.get("executable") and x["target"]["name"] == "musubi"))')
SORA_MUSUBI_BIN="$m/target/debug/musubi" SORA_MUSUBI_TEST="$test_bin" bash experiments/desktop/check.sh "$build"
```

Le test contrôle plusieurs changements de réglages par le client Rust, leur restauration et le rejet de valeurs invalides. Il capture les quatre pages et les profils en mode local. En mode interactif, les actions système de Musubi sont réelles.

### Fond et horloge

Dans Musubi, ouvrez « Bureau et dock ». Choisissez Nuit, Aube ou Ardoise, l’heure sur 12 ou 24 heures et l’affichage des secondes. Le bouton de réinitialisation rétablit Nuit et le format 24 heures sans secondes. Le numéro de bureau et le dock restent inchangés.

Pour une photo, faites un clic droit sur une image dans Hako puis choisissez « Définir comme fond d’écran ». Le bureau conserve le chemin du fichier dans le profil courant, sans copier la photo. Si le fichier est indisponible au démarrage, le paysage de nuit sert de fond de secours. La méthode de session `org.sora.Settings1.SetWallpaper` reçoit le chemin absolu ou le nom interne du fond et renvoie un booléen.

### Matériel et connexions

Depuis Musubi, ouvrez « Connexions », « Écrans » ou « Clavier et souris ». Actualiser relit les états après le branchement d’un périphérique.

- Connexions utilise NetworkManager (`nmcli`) pour l’état du câble, la radio Wi-Fi et les profils sans fil déjà enregistrés. Pour le Bluetooth, BlueZ (`bluetoothctl`) gère la radio et les appareils déjà associés. L’éditeur de profils `nm-connection-editor` et le gestionnaire d’association `blueman-manager` sont proposés s’ils sont installés. Les autorisations de la session restent nécessaires.
- Écrans interroge `kscreen-doctor` (paquet Debian libkscreen-bin). Choisissez une résolution et une fréquence proposées par chaque écran actif ou une échelle entre 100 et 200 %. Le panneau demande confirmation et rétablit l’affichage précédent après 15 secondes sans réponse tant que le shell reste actif. Chaque écran actif propose une orientation. Les options de fréquence variable (VRR), de plage dynamique étendue (HDR) et de gamme de couleurs étendue apparaissent si KScreen signale un état reconnu.
- Saisie reprend les dispositions clavier configurées dans KWin. Selon les capacités exposées par KWin, il propose aussi la vitesse du pointeur, les boutons inversés, le défilement naturel et le toucher pour cliquer.

Pour tester le retour automatique depuis la racine de Sora, utiliser `bash experiments/panel/test-devices.sh "$build"`. Le script lance un KWin virtuel isolé et vérifie le passage à 125 % puis le rétablissement de 100 %. Le test utilise Virtual-0 et Virtual-1. Il vérifie aussi la priorité, la rotation et la disposition.

Avec plusieurs écrans actifs, choisissez l’écran principal. Dans « Aligner les écrans », choisissez celui à placer à gauche pour une rangée ou en haut pour une colonne. La position des autres écrans est calculée selon leur taille et leur échelle. Après un branchement ou un changement d’échelle, utilisez Actualiser puis réalignez si nécessaire. Le placement libre, la duplication et la réactivation d’un écran éteint restent hors du prototype.

Pour capturer la page avec deux écrans virtuels et l’accueil GTK, lancer `bash experiments/desktop/check.sh "$build" --screens-test` avec le client de développement compilé. Le bus système du client de test est volontairement indisponible.

### Mado

Sur le bus de session, appeler le service `org.sora.Probe`, objet `/Mado`,
interface `org.sora.Mado1`. Les appels renvoient un booléen.

- `Publish(s appId, s activityId, a{sv} fields) → b` crée l’activité ou remplace
  tous ses champs et renouvelle sa durée. Les deux identifiants acceptent
  lettres ASCII, chiffres, point, tiret et soulignement (128 caractères au plus,
  premier caractère alphanumérique). Employer le nom de la fiche d’application
  sans `.desktop` pour `appId`.
- `Close(s appId, s activityId) → b` clôture une activité encore en cours.
  Publier et clôturer depuis la même connexion D-Bus. L’identité de cette
  connexion isole les activités même quand deux clients choisissent les mêmes
  identifiants.

| Champ | Type D-Bus | Valeur |
| --- | --- | --- |
| `title` | `s` | Obligatoire, 120 caractères au plus |
| `description` | `s` | Facultative, 240 caractères au plus |
| `icon` | `s` | Nom d’icône du thème, facultatif |
| `progress` | `d` | De 0 à 1 ou −1 pour une progression indéterminée (défaut) |
| `details` | `as` | Jusqu’à 3 lignes de 120 caractères, visibles au survol |
| `priority` | `i` | De −100 à 100 (défaut 0) |
| `ttl` | `u` | De 1 à 300 secondes (défaut 15) |

Une activité expire à la fin de sa durée, même si son client a disparu. Le shell
affiche la plus prioritaire, puis la plus ancienne à priorité égale. Il accepte
jusqu’à 8 activités par connexion et 64 pour la session. Si la liste est vide,
Mado affiche les mesures disponibles. Dans Musubi, `Bureau → Bureau et dock → Mado`
permet de choisir les mesures et la fréquence. Sans mesure sélectionnée, l’îlot
apparaît uniquement pendant les activités et le relevé est arrêté. Le relevé GPU utilise les compteurs
exposés par le pilote DRM de la carte retenue (AMD en priorité) et ses capteurs
hwmon. Un tiret indique une valeur indisponible.

Sans aucune adaptation, Mado lit aussi ce que les applications publient déjà
(réglages « Lecture en cours » et « Progression des applications » dans Musubi) :

- **progression** : signal `com.canonical.Unity.LauncherEntry.Update`, émis par
  Firefox, Chromium et les applications Electron (`app.setProgressBar`), entre
  autres. L’application doit avoir une fiche `.desktop` installée, qui donne le
  nom et l’icône. L’activité disparaît avec `progress-visible` à faux, quand
  l’émetteur quitte le bus, ou après dix minutes sans nouvelle. Elle passe devant
  la lecture en cours (priorité 10) ;
- **lecture en cours** : MPRIS. Au début de la lecture et à chaque nouveau
  morceau, Mado affiche le titre six secondes (artiste au survol, nom du lecteur
  à droite), puis rend la place aux mesures. Les commandes de lecture restent dans
  le centre de contrôle.

`Describe() → s` renvoie l’activité affichée en JSON, pour les essais.

Au survol, la vue dépliée détaille chaque mesure dans sa colonne : valeur principale,
température, fréquence moyenne des cœurs et de la carte graphique, consommation
(processeur par RAPL, carte graphique et sa limite par hwmon), ventilateur, VRAM et
swap. Le réglage « Consommation et fréquences, au survol » masque ces précisions.
Le compteur RAPL n’est lisible que par root depuis Linux 5.10 : sora-session installe
`/usr/lib/udev/rules.d/70-sora-rapl.rules`, qui le rend lisible par tous (voir
docs/DECISIONS.md) ; sans lui, la consommation du processeur est simplement absente.

Compiler la cible `sora-mado-demo` et lancer le binaire dans une session
Sora. Il passe d’une progression indéterminée à un transfert chiffré, puis
clôture l’activité. Lancer deux instances avec des priorités différentes pour
observer l’arbitrage. `sora-mado-demo 10 --expire` laisse l’activité disparaître
au bout de cinq secondes.
