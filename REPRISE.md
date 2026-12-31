# Reprendre le développement de Sora

Lire ce fichier à chaque reprise. Ajouter une entrée après chaque étape avec date, objectif, méthode, fichiers, commandes, résultat, limites et point de reprise. Conserver les échecs utiles. Un journal ne sauvegarde pas les fichiers eux-mêmes.

## Environnement au 15 décembre 2026

Debian invité, sous /home/kaji/Dev. Sora est un répertoire sans Git. Musubi est le worktree voisin musubi-sora sur sora-integration. Conserver les deux arbres, les fichiers non suivis et les caches. Vérifier les consignes AGENTS.md et MIGRATION_ENVIRONMENT.md. Aucun déploiement système nécessaire pour le prototype.

## Historique initial

Les notes suivantes reprennent STATUS.md au début de cette étape. Les décisions ultérieures remplacent les anciennes. Les essais de design ne constituent pas des fonctions livrées.

Phase 0 en cours — Codex, 14 décembre 2026. Aucune branche ni commit, Git non initialisé.

- Ajout de docs/KWIN.md et scripts/check-kwin.sh avec scripts/check-windows.js. Installation Debian détaillée dans le bilan. Aucune compilation.
- bash -n scripts/check-kwin.sh puis bash scripts/check-kwin.sh. Deux passages réussis sur sortie virtuelle avec OpenGL Radeon, XWayland, énumération, focus vers Wayland et cycle Overview sans plasmashell.
- Limites et incidents dans docs/KWIN.md. Pas encore de session physique ni de validation du verrouillage.
- Prototype experiments/panel ajouté, compilation CMake/Ninja ciblée et installation de trois paquets Layer Shell. Commandes et résultats dans docs/KWIN.md.
- Trois essais du panneau réussis, suivi des deux clients, activation X11 → Wayland → X11 confirmée, fermeture détectée. Test Overview rejoué avec succès.
- Géométrie et reprise — experiments/panel/check.sh, geometry.js et main.cpp. Compilation CMake/Ninja et bash -n, trois passages réussis de check.sh dont deux sur compilation neuve. Maximisation X11 à 1280 × 656, plein écran à 1280 × 720 devant le panneau, retour correct. Relances pilotées après sortie Qt et SIGKILL avec mêmes clients et focus bidirectionnel. Overview rejoué avec succès. Détails et commandes dans docs/KWIN.md.
- Extension experiments/panel — client.cpp, supervise.sh, CMakeLists.txt, main.cpp, geometry.js et check.sh. Compilation CMake/Ninja neuve, bash -n sur les deux scripts, deux passages réussis du scénario étendu et nouveau passage de scripts/check-kwin.sh. Aucun processus de test restant. Résultats et limites dans docs/KWIN.md.
- Phase 0 — géométrie Wayland native, relance supervisée sur bus privé, déplacement interbureaux via KWin et trois réglages Overview validés. Suite proposée — vérifier la faisabilité du sélecteur de mosaïque dans Overview et le maintien du dock. Aucune intégration systemd ou session physique à ce stade.
- Overview Sora — ajout de experiments/overview/ (paquet QML, pilote et test). bash -n puis deux passages de bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Effet distinct, deux dispositions, restauration et interpolation vérifiées. Overview intégré toujours utilisable. Installation de kde-spectacle et 26 dépendances Debian pour la capture, refusée dans le bus isolé. Détails et reproduction dans docs/KWIN.md.
- Suite proposée — contrôle visuel sur affichage de test, actualisation des miniatures, dock et commandes physiques. L'effet reste expérimental et temporaire. Aucun commit.
- Contrôle visuel — experiments/overview/check.sh et nest.sh, experiments/panel/client.cpp, docs/KWIN.md et six PNG dans docs/captures/overview/. Compilation incrémentale, bash -n, scénarios Overview --visual et standard puis test panneau réussis. Dock visible, deux miniatures actualisées, décalage ponctuel au redimensionnement. Aucun paquet ajouté. Suite proposée — synchroniser les aperçus et vérifier les commandes physiques. Aucun commit.
- Aperçu différé et interactions ajoutés dans experiments/overview et experiments/panel. Tests standard, --visual et panneau réussis. Six captures dans docs/captures/preview. Aucune entrée physique vérifiée, absence de session graphique hôte. Mode --interactive documenté dans docs/KWIN.md.
- Trois propositions QML dans design/maquettes, rendues par bash design/maquettes/render.sh et vérifiées en 2560 × 1440. Détails dans design/MAQUETTES.md. Aucune installation ni dépôt Git. Suite proposée — essai physique des commandes et avis de Getsugah sur les maquettes avant de retenir la direction visuelle.
- Maquettes V2 dans design/maquettes, documentation design/MAQUETTES.md. Titres affinés, groupes supérieurs détachés, aperçu comparatif et réglages du dock. bash render.sh et node preview.mjs réussis. Vérification du PNG Fenêtres et de 18 combinaisons par test de logique Node, sans test de pointeur. V1 conservée. Aucun changement de session ou de shell natif. Avis sur la V2 attendu.

- V2 — numéros optionnels dans design/maquettes, masqués par défaut. Rendu QML et génération HTML réussis, six états vérifiés par Node. Préférence consignée dans design/INTERACTIONS.md.
- 14 décembre 2026 — Codex. Options consignées dans docs/DECISIONS.md et design/OPTIONS.md. Démo design/maquettes/Atelier.html, sources experiments/atelier, captures docs/captures/atelier. node build.mjs et node check.mjs réussis depuis experiments/atelier. Rendus Chromium hors écran. Deux passages de bash experiments/kioku/check.sh /tmp/tmp.gEWF9DZ2oA réussis avec vérifications Kioku et Shoji. Aucun paquet ajouté ou service persistant. Aucune localisation envoyée. Essai manuel de Kioku à venir, météo réelle et interactions physiques non testées. Aucune intégration permanente dans le shell.
- 14 décembre 2026 — Overview et dock dynamiques dans experiments/overview et experiments/panel. Recompilation ciblée de sora-client. node experiments/overview/check-layout.mjs, scénarios standard, --dynamic, --dynamic-visual et tests du panneau réussis. Six captures dans docs/captures/dynamic. Effectifs 0 à 5, mosaïque à 3 et 4, fenêtre isolée sur un deuxième bureau, reprise du panneau. Lancement --interactive 4 observé sous Cage, attente manuelle interrompue au délai du banc. Sortie vérifiée séparément via déchargement D-Bus dans une copie temporaire. Pas d'essai physique. Aucun paquet installé, aucun commit. Suite proposée — permettre de choisir la fenêtre principale et réordonner les zones.
- 14 décembre 2026 — Réorganisation interactive ajoutée au prototype experiments/overview. Sources main.qml, Layout.js, check-layout.mjs, dynamic.qml.in, dynamic.sh et check.sh. Captures dans docs/captures/reorder et commandes dans docs/KWIN.md. bash -n, node experiments/overview/check-layout.mjs et bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA en modes standard, --dynamic et --dynamic-visual réussis. Échange et annulation de l'aperçu, choix de la principale et géométries natives vérifiés via les fonctions QML. Pas de test physique du glisser-déposer ou du clavier. Aucun paquet installé ni commit. Suite proposée — vérifier les commandes en session graphique et rapprocher l'habillage de la V2.
- 14 décembre 2026 — Codex. Intégration native V2 dans experiments/desktop, experiments/panel, experiments/overview et design/maquettes/Landscape.qml. Compilation CMake/Ninja neuve, bash experiments/desktop/check.sh, node experiments/overview/check-layout.mjs, scénarios Overview standard et --dynamic, panneau et Kioku réussis. Sept captures et galerie dans docs/captures/desktop-v2. Commandes dans experiments/desktop/README.md. Pas de paquet ajouté, de session permanente ni de commit. Suite proposée — essai physique de Minato et du déplacement des fenêtres, puis intégration des lanceurs XDG.
- 14 décembre 2026 — Codex. Hako navigable en lecture seule dans experiments/desktop, historique, adresse, zoom, volumes et partages montés, compteur et espace libre. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA --output-on-failure (1/1), bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Captures KWin dans docs/captures/hako. Aucun commit, Git non initialisé. Suite — essais physiques Ctrl+molette et clavier, validation avec disque amovible et partage réseau monté.
- 15 décembre 2026 — Codex. Hako distingue les téléphones MTP des partages GVfs. Tests hors écran sur les fonctions QML de zoom et de navigation, dossiers GVfs temporaires SMB et MTP. Cache QML du test isolé après un rafraîchissement parasite. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 et bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Git non initialisé. Suite — essais physiques dès qu’une session Wayland, un périphérique et un partage sont disponibles.
- 15 décembre 2026 — Codex. Opérations de fichiers dans experiments/desktop/Hako.qml et hako.cpp, sélection, menu, vue liste, ouverture par Qt, copie, déplacement sur un même volume, renommage, création et corbeille. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 réussis après création du dossier de données manquant pour la corbeille. Tests sur dossiers temporaires, interception de l’URL sans lancement externe. bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi en grille et sur copie temporaire initialisée en liste. Captures docs/captures/hako/{grille,liste}.png. Git non initialisé. Suite — validation physique des raccourcis, menus, presse-papiers Wayland et associations de fichiers dans un profil de test. Opérations réelles, conserver les essais dans l’accueil temporaire.
- 15 décembre 2026 — Codex. HakoWorkspace.qml, onglets par panneau, F3, vignettes asynchrones, Ctrl+F dans le dossier courant et presse-papiers commun. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 réussis, dont historiques séparés et déplacement entre modèles. bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi en mode normal et avec une copie temporaire initialisée en double panneau avec trois PNG locaux. Captures docs/captures/hako/onglets.png et panneaux.png. Git non initialisé. Suite — essais physiques du focus clavier et des raccourcis Wayland. Recherche limitée au dossier actif.
- 15 décembre 2026 — Codex. Glisser-déposer interne avec choix copie ou déplacement, favoris Qt partagés, propriétés et aperçu dans experiments/desktop. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et ctest --test-dir /tmp/tmp.gEWF9DZ2oA --repeat until-fail:5 réussis, avec transferts, conflits, favoris, propriétés et texte tronqué. bash check.sh /tmp/tmp.gEWF9DZ2oA sur copies temporaires initialisées en aperçu et propriétés sous KWin réussi. PNG dans docs/captures/hako. Git non initialisé. Suite — essais physiques du geste de dépôt, du menu de transfert et des raccourcis en session Wayland. Profil de test temporaire.
- 15 décembre 2026 — Codex. Prise en main par les débutants inscrite dans design/DESIGN_SYSTEM.md pour tout Sora. Reprise différée du volet Propriétés de Hako consignée dans docs/APPLICATIONS.md. Relecture documentaire uniquement, interface inchangée. Git non initialisé. Prochaine vérification lors de la reprise du volet — compréhension des droits sans connaître les codes Unix.
- 15 décembre 2026 — Codex. Personnalisation de Minato dans experiments/desktop et experiments/panel, distinction des surfaces dans Overview. Trois tailles, fond opaque, repères, réinitialisation, infobulles et QSettings par profil. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA, bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA, node experiments/overview/check-layout.mjs et bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Vérification du fichier de préférences temporaire et captures dans docs/captures/minato. Git non initialisé. Suite — essais physiques du survol et de la navigation clavier, puis lanceurs XDG.
- 15 décembre 2026 — Codex. Lanceur XDG via GIO dans experiments/panel, grille et recherche dans experiments/desktop, épinglage Minato et adaptation de la géométrie dans experiments/overview. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest --test-dir /tmp/tmp.gEWF9DZ2oA, node experiments/overview/check-layout.mjs, bash experiments/overview/check.sh /tmp/tmp.gEWF9DZ2oA et bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussis. Fiche témoin lancée dans le HOME temporaire, fiche NoDisplay exclue, recherche sans accents et épinglage vérifiés. Overview avec dock de 463 puis 400 px. node experiments/desktop/gallery.mjs /tmp/tmp.0SoA6ZS7HA, galerie et PNG dans docs/captures/applications. Git non initialisé. Aucun paquet ajouté. Suite — essais physiques de Super+A, ouverture et rappel d’applications graphiques réelles, notamment celles nécessitant un terminal. Limite de six épingles supplémentaires dans ce prototype.
- 15 décembre 2026 — Codex. Intégration de Musubi existant au panneau Réglages de Sora, six modules et accueil, numéro du bureau facultatif, retour GTK par D-Bus. Sora sans dépôt Git. Worktree Git indépendant ../musubi-sora sur sora-integration, base locale github/main ec6d773 (0.5.3), aucun commit ni push. Paquet Debian 0.5.2-1 inchangé. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et CTest réussis. cargo build/test --offline --locked -p musubi-gtk avec CARGO_PROFILE_DEV_DEBUG=0 réussis (7 tests et 1 test de session exécuté séparément). bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST réussi après correction du préfixe des modules Debian. Captures dans docs/captures/musubi. Aucun test de modification système ou de volume réel. Suite — essais physiques, Wi-Fi, Bluetooth, affichage et périphériques de saisie selon docs/INTEGRATION.md.
- 15 décembre 2026 — Codex. Style Sora pour Musubi dans ../musubi-sora, variantes claire et sombre, état Indisponible en l’absence de choix. Réglages Fond et horloge, trois fonds, photo depuis Hako, format 12/24 h et secondes. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et CTest réussis. cargo build/test --offline --locked -p musubi-gtk avec CARGO_PROFILE_DEV_DEBUG=0, 8 tests réussis et test D-Bus séparé réussi. bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST réussi, contrôle des valeurs et du refus d’un fichier non image. Captures GTK supplémentaires KWin virtuel pour palette claire et session hors Sora. PNG dans docs/captures/apparence. Paquet système inchangé. Aucun commit. Suite — essais physiques du menu de Hako et périphériques de saisie dans une vraie session.
- 15 décembre 2026 — Codex. Panneau Matériel et connexions, accès réseau depuis Tsunagu dans ../musubi-sora. Installation Debian libkscreen-bin et libkf6screen8. cmake --build /tmp/tmp.gEWF9DZ2oA -j2 et CTest réussis. bash experiments/panel/test-devices.sh /tmp/tmp.gEWF9DZ2oA réussi après correction de la relecture des états, écran virtuel 100 → 125 → 100 % en 15,08 s après démarrage du compte à rebours. Cargo build/test musubi-gtk --offline --locked réussis, 8 tests et test D-Bus intégré à bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST réussi. Captures docs/captures/materiel. Ethernet actif. Pas de matériel Wi-Fi, Bluetooth, pavé tactile ou souris configurable dans cette session. Un seul mode écran et une seule disposition clavier. Aucun commit ni publication. Suite — essais matériels, gestion des nouveaux réseaux et de l’association initiale, disposition multi-écrans.

## 15 décembre 2026 — Réglages intégrés dans Musubi

Le client GTK du worktree voisin musubi-sora porte les quatre pages de session, la navigation et la recherche. La barre ouvre Musubi et Minato ouvre Bureau et dock. Les anciennes vues sont conservées dans experiments/desktop/legacy-settings hors du lancement. Le prototype détecte le binaire de développement local. Aucun changement du paquet Debian.

Validations réussies sur Debian invité avec compilation ciblée du prototype, ctest (Hako), cargo build et cargo test --offline --locked -p musubi-gtk (8 tests, le neuvième exécuté sur le bus privé), git diff --check dans musubi-sora, bash experiments/desktop/check.sh avec SORA_MUSUBI_BIN et SORA_MUSUBI_TEST (voir README du prototype), bash experiments/panel/test-devices.sh (125 % puis 100 % après 15 s). Captures dans docs/captures/musubi-centre. Les ouvertures ont été vérifiées par les méthodes de session, sans simulation de clic. Restent à vérifier sur matériel réel le Wi-Fi, le Bluetooth, les périphériques de pointage et les écrans multiples. Les captures utilisent des instances GTK isolées.

## 15 décembre 2026 — Diagnostic des écrans

KWin virtuel lancé avec --output-count 2. Vérification avec kscreen-doctor -j et -o. Le JSON expose modes, coordonnées et priorité. Cette version ne renseigne VRR, HDR et gamut que dans la sortie texte. Les deux sorties virtuelles annoncent ces technologies indisponibles. L'essai de position et de priorité fonctionne. Étape suivante, retirer le choix du niveau dans le client GTK.

## 15 décembre 2026 — Interface commune

Dans ../musubi-sora/crates/musubi-gtk/src, app.rs et pages/welcome.rs retirent les choix de niveau, y compris au premier démarrage et dans les modules autonomes. Les anciennes préférences sont ignorées et préservées sur disque. sidebar.rs affiche les fonctions en premier. pages/overview.rs regroupe résumé, accès rapides et tableau de bord. pages/rich_module.rs garde les réglages techniques dans leur rubrique. pages/search.rs supprime les renvois vers un changement de mode. Les éléments internes Hidden restent invisibles.

CARGO_PROFILE_DEV_DEBUG=0 cargo build puis cargo test avec --offline --locked -p musubi-gtk -j4. Compilation réussie, huit tests réussis, test de bus privé réservé à l’intégration. Avertissement remove_key inutilisé à corriger. Suite, gestion des sorties dans experiments/panel.

## 15 décembre 2026 — Moteur des écrans

experiments/panel/displayoptions.h lit les états VRR, HDR et gamut par connecteur et prépare des rangées ou colonnes. devices.cpp et devices.h appliquent des options autorisées par kscreen-doctor, relisent les valeurs et réutilisent la minuterie de 15 s. settings.h reçoit screenOption. La rotation modifie déjà la taille JSON, tandis que le zoom impose de diviser cette taille par l’échelle. À 125 %, 1280 pixels deviennent 1024 unités de placement. Première compilation arrêtée sur le conflit entre QObject::property et la fonction auxiliaire, corrigé en qualifiant DisplayOptions::property. devices-test.cpp et test-devices.sh passent à deux sorties virtuelles. Validation en cours.

## 15 décembre 2026 — Test multi-écran et page GTK

Compilation incrémentale réussie. bash experiments/panel/test-devices.sh /tmp/tmp.gEWF9DZ2oA a validé sur deux sorties KWin la disposition verticale, la priorité et la rotation, chacune suivie d’une restauration, puis le retour de 125 % à 100 % en 15,118 secondes. Le test vérifie les capacités sur du texte synthétique et le refus du VRR et du HDR sur sorties incompatibles. Pas de dalle physique compatible dans la VM.

Dans ../musubi-sora/crates/musubi-gtk/src/sora.rs, les options sont générées par sortie selon les états reconnus. Disposition en ligne ou colonne, priorité et coordonnées pour plusieurs écrans actifs. Recherche enrichie. README.md du client actualisé et méthode remove_key devenue inutile retirée. Étape suivante, vérification de l’intégration GTK et des captures.

## 15 décembre 2026 — Validation et point de reprise

Le nouveau scénario --screens-test de experiments/desktop/check.sh démarre deux écrans virtuels et capture Musubi sans interaction simulée. Contrôle visuel effectué dans docs/captures/musubi-centre/deux-ecrans.png et un-ecran.png. Lancement de l’accueil réussi en consultation seule avec le bus système neutralisé pour le test. GTK signale sur l’accueil des hauteurs naturelles inférieures de deux pixels aux hauteurs minimales. Aucun blocage observé. Le scénario complet du bureau avec le client de développement a réussi, y compris le neuvième test Rust sur le bus de session privé. CTest Hako et git diff --check dans le worktree réussis. Aucun commit ni déploiement.

### Commandes de reprise

Depuis Sora, utiliser le répertoire de compilation existant s’il est toujours présent. Les dépendances sont décrites dans docs/KWIN.md et experiments/desktop/README.md. Les commandes suivantes compilent uniquement le prototype et le client Musubi.

```bash
cd /home/kaji/Dev/Sora
build=/tmp/tmp.gEWF9DZ2oA
if [[ ! -f "$build/build.ninja" ]]; then
    build=$(mktemp -d)
    cmake -S experiments/panel -B "$build" -G Ninja
fi
cmake --build "$build" -j2
ctest --test-dir "$build" --output-on-failure
bash experiments/panel/test-devices.sh "$build"
m=$(realpath ../musubi-sora)
git -C "$m" status -sb
git -C "$m" diff --check
export CARGO_PROFILE_DEV_DEBUG=0
(cd "$m" && cargo build --offline --locked -p musubi-gtk -j4 && cargo test --offline --locked -p musubi-gtk -j4)
test_bin=$(cd "$m" && cargo test --locked --offline -p musubi-gtk --no-run --message-format=json | python3 -c 'import json,sys; print(next(x["executable"] for x in map(json.loads,sys.stdin) if x.get("executable") and x["target"]["name"] == "musubi"))')
SORA_MUSUBI_BIN="$m/target/debug/musubi" SORA_MUSUBI_TEST="$test_bin" bash experiments/desktop/check.sh "$build"
bash experiments/desktop/check.sh "$build" --screens-test
```

Le test matériel virtuel ne garantit pas les changements VRR, HDR ou gamut sur des dalles physiques. Sur matériel compatible, vérifier les états de kscreen-doctor -o, la confirmation et la restauration. Le prototype aligne les écrans déjà actifs, sans duplication, placement libre ni activation de sortie désactivée. Actualiser après branchement. Le client de développement et les modifications locales de Sora doivent être conservés ensemble. Voir AGENTS.md pour la mise à jour de ce journal à chaque étape.

## 15 décembre 2026 — Préparation de la VM Fedora

Vérification avec readelf -n des binaires sora-probe, sora-sample et musubi. Tous annoncent x86-64-baseline. GCC utilise -march=x86-64 et -mtune=generic. À la demande de Getsugah, priorité à une image QCOW2 Debian 13 pour GNOME Machines. scripts/kvm/base.sh construit une racine neuve avec mmdebstrap en espace de noms utilisateur, paquets Debian signés, noyau amd64, Mesa, VirtIO, KWin et outils invités. Aucune copie du système personnel. Répertoire de fabrication temporaire indiqué dans /tmp/sora-kvm-workdir.

## 15 décembre 2026 — Racine Debian et session installable

La racine mmdebstrap a été créée en 102 secondes. scripts/kvm/package.sh assemble le paquet sora-session.deb avec Sora et son client GTK privé, sans écraser /usr/bin/musubi. scripts/kvm/sora-session démarre KWin DRM et XWayland. start-desktop charge les scripts KWin, le panneau, mako, l’agent Polkit et l’agent SPICE. Vérification des trois ELF baseline réussie après strip sur copies. scripts/kvm/disk.sh prépare un fichier sparse GPT de 32 Gio avec partition BIOS, EFI et ext4 par libguestfs. Les périphériques /dev/sda mentionnés dans guestfish sont internes à son appliance uniquement.

## 15 décembre 2026 — Installation et premier démarrage

scripts/kvm/configure.sh crée un disque différentiel lié au fichier brut de Debian. inside-guest est exécuté exclusivement par guestfish, qui installe musubi_0.5.3-1_amd64.deb et sora-session.deb, crée le compte sora, prépare greetd, le clavier français et GRUB BIOS/EFI. Les deux installations GRUB et la vérification des bibliothèques dynamiques ont réussi. Premier test BIOS avec scripts/kvm/boot-test.sh sur une surcouche jetable hors ligne. Le noyau démarre, mais greetd échoue avant la demande de mot de passe. Le script first-login utilisait clear sans TERM assuré. Remplacement par des séquences de console Linux. scripts/kvm/check-session.sh prépare une surcouche de test distincte pour démarrer la session sans saisir de mot de passe. Ne jamais distribuer cette surcouche.

## 15 décembre 2026 — Rendu KVM et menu de session

Le premier démarrage BIOS demande désormais le mot de passe local. KWin et le bureau complet sont visibles en UEFI avec virtio-vga sans accélération. Le module QEMU OpenGL et libvirglrenderer1 ont été extraits des paquets Debian dans le répertoire de travail sans installation sur le système de développement. Le moniteur de QEMU en EGL sans écran ne produisant pas de capture, contrôle du moteur via glxinfo -B et supportInformation de KWin dans le journal d’une surcouche hors ligne. Résultats « Accelerated: yes », « Compositing Type: OpenGL » et VirGL sur Radeon RX 6700 XT. Le service ScreenSaver répond à l’introspection.

SessionMenu.qml, Minato.qml, desktop.h et main.cpp ajoutent verrouillage, déconnexion, redémarrage et extinction avec confirmation des sorties. Seule la session installée --session les active. La démo conserve sa sortie isolée. scripts/kvm/package.sh et sora-session donnent priorité au lanceur Musubi intégré dans Sora.

## 15 décembre 2026 — Livraison QCOW2

Le paquet Musubi de ../musubi-livraisons/0.5.3 a la même empreinte que la copie testée. Deuxième assemblage avec menu de session, chemins des modules et lanceur privé Musubi. CTest Hako, tests du bureau et du bus Musubi réussis. scripts/kvm/export.sh compresse et aplatit exclusivement final.qcow2. Fichier autonome dist/kvm/Sora-Debian13-amd64.qcow2 de 778764288 octets, capacité 32 Gio, SHA-256 bb9074c1c66dd5bb0de3bb6cca4512e9f0106b9402b15d6b9e04b8fdfd8634d6. qemu-img check, contrôle sans backing file et sha256sum -c réussis. Démarrage UEFI du QCOW2 final sur surcouche hors ligne sans GL confirmé par docs/captures/kvm/bureau.png. Guide docs/KVM.md et script de secours scripts/kvm/lancer-sora inclus dans dist/kvm. Aucun test depuis l’hôte Fedora, aucune saisie de mot de passe ni action destructive simulée.

### Reconstruire dans un nouveau répertoire

Le répertoire original /var/tmp/sora-kvm.eA3WlNtY contient les étapes intermédiaires et journaux. Réutiliser la compilation ciblée décrite plus haut. Vérifier la capacité libre avant de recommencer. Prérequis de construction locaux utilisés sur Debian 13 : mmdebstrap, uidmap, gdisk, libguestfs-tools, qemu-utils, qemu-system-x86, ovmf, socat, imagemagick, binutils. Les tests KVM sont séquentiels.

```bash
cd /home/kaji/Dev/Sora
w=$(mktemp -d /var/tmp/sora-kvm.XXXXXXXX)
bash scripts/kvm/base.sh "$w"
bash scripts/kvm/disk.sh "$w"
bash scripts/kvm/package.sh "$build" "$w"
(cd ../musubi-livraisons/0.5.3 && sha256sum -c SHA256SUMS)
bash scripts/kvm/configure.sh "$w" ../musubi-livraisons/0.5.3/musubi_0.5.3-1_amd64.deb final
bash scripts/kvm/export.sh "$w" "$w/livraison"
cp scripts/kvm/lancer-sora "$w/livraison/"
cp docs/KVM.md "$w/livraison/LIRE-MOI.md"
image="$w/livraison/Sora-Debian13-amd64.qcow2"
bash scripts/kvm/boot-test.sh "$w" "$image" bios
bash scripts/kvm/check-session.sh "$w" "$image"
SORA_TEST_RENDER_NODE=/dev/dri/renderD128 bash scripts/kvm/check-session.sh "$w" "$image"
```

Le dernier scénario nécessite les modules OpenGL de QEMU et VirGL. Lors de cette fabrication, LD_LIBRARY_PATH pointait sur le sous-dossier gl/usr/lib/x86_64-linux-gnu du répertoire de travail et QEMU_MODULE_DIR sur son sous-dossier qemu. Le test écrit le chemin de sa copie. Après arrêt, extraire /var/log/journal via guestfish --ro et contrôler les entrées sora-renderer et sora-musubi. Ne jamais exécuter inside-guest directement, ni exporter les images de tests. Les seuls fichiers à transférer sont ceux de dist/kvm.

## 15 décembre 2026 — Accessibilité et vérification de Musubi dans l’image

Un premier lancement GTK accéléré a signalé l’absence du bus d’accessibilité. Ajout de at-spi2-core dans scripts/kvm/base.sh et installation du paquet Debian 2.56.2-1+deb13u2 dans une copie autonome de l’image, a11y/image.qcow2. Contrôle qemu-img check réussi. Journal de la copie de test, org.a11y.Bus activé et musubid démarré avec 13 modules. Le PNG produit par le rendu hors écran de GTK sous VirGL est transparent, d’où un essai du rendu de capture Cairo sans modifier le moteur du compositeur.

## 15 décembre 2026 — Image livrée avec AT-SPI

La capture de contrôle GTK avec GSK_RENDERER=cairo affiche bien la page Écrans (docs/captures/kvm/musubi.png). Ce changement concerne le test de capture uniquement. Le journal de la VM confirme encore VirGL, Accelerated: yes et OpenGL pour KWin. Le rendu GTK interactif reste à vérifier chez l’utilisateur. Le sélecteur de fréquence affiche trop de décimales sur la sortie virtuelle. En cas de fenêtre vide, utiliser GSK_RENDERER=cairo /usr/lib/sora/musubi après fermeture de Musubi.

La copie a11y/image.qcow2 a remplacé la première livraison. **Empreinte définitive** d28ab7b8ee2a6968d4c1c7fcd16a21f1bbfa53aaa34b3f29eaa66e2813045b32, 783417344 octets. L’ancienne empreinte ne s’applique plus. Vérifications finales sur dist/kvm avec qemu-img check, absence de disque parent, sha256sum -c, compte sora verrouillé avant configuration et identifiant machine vide. Pas d’installation ni publication côté hôte.

## 15 décembre 2026 — Premier retour sur la VM, accueil Musubi

Dans ../musubi-sora/crates/musubi-gtk/src, app.rs ouvre un accueil léger sans assistant automatique. pages/overview.rs propose les rubriques principales et conserve les diagnostics sur la route Dashboard, chargée à la demande. sidebar.rs indique Accueil. Présentation toujours disponible dans le menu. Cargo build et test --offline --locked -p musubi-gtk -j4 avec CARGO_PROFILE_DEV_DEBUG=0 réussis (8 + test privé réservé au scénario intégré).

## 15 décembre 2026 — Clic droit de Hako

experiments/desktop/Hako.qml reprend les contrôles Menu de Qt Quick avec palette Sora, icônes, repères clavier et groupes. Actions conditionnelles selon zone vide, fichier, dossier ou sélection multiple. Le choix après glisser-déposer utilise les mêmes composants. La corbeille reste soumise au dialogue existant.

## 15 décembre 2026 — Accès rapides

Suppression du bouton Réglages en double dans Top.qml. Le réseau ouvre Connexions, le son, le compte et le bouton marche/arrêt ouvrent SessionMenu.qml en haut à droite avec accès à Musubi et commandes de session. experiments/panel/status.h utilise les interfaces réseau, la batterie si présente et wpctl en tâche asynchrone pour le volume. Actions d’alimentation réservées à la session native. CMakeLists.txt, desktop.h et main.cpp mettent en place ces contrôles. Après correction du nom de la variable et des drapeaux LayerShell, compilation réussie. CTest Hako passé. Capture de l’accueil GTK avec --screens-test vérifiée.

## 15 décembre 2026 — Rendu des menus

Le premier rendu avec le thème système laissait des boutons vides, car le module SVG Qt est absent de la machine de développement. Les pictogrammes sont désormais fournis dans experiments/desktop/symbols et régénérables par python3 experiments/desktop/render-icons.py avec rsvg-convert. Utilisation de glyph indépendant du nom de thème après détection d’une boucle de liaison icon.source. Vérification avec bash experiments/desktop/check.sh "$build" --menus-test, sur des données de démonstration isolées sans clic simulé. Les vues de la barre, du panneau de session et du menu Hako sont dans docs/captures/preview2. Son indisponible dans cette session isolée. scripts/kvm/package.sh inclut les pictogrammes et prépare 0.1~preview2.

## 15 décembre 2026 — ARRÊT demandé par Getsugah à 4 % de quota

Ne pas relancer le développement avant sa demande. Les commandes de test sont terminées. Aucun push, aucune installation sur Fedora ou sur la VM personnelle de Getsugah.

### Résumé du premier retour utilisateur et des modifications

- Musubi était trop chargé. Accueil allégé à six accès courants dans le client GTK voisin ../musubi-sora. État détaillé, cartes et alertes conservés sur une page séparée. Le guide de bienvenue reste dans le menu.
- Barre du haut de Sora. Le bouton Réglages était un raccourci de prototype. Remplacé par réseau, son, compte et alimentation. Connexions ouvre Musubi. Le panneau supérieur droit affiche le compte, le réseau, le volume, Musubi et les commandes de session. Batterie si détectée. Verrouillage, déconnexion, redémarrage et extinction sont désormais visibles. Confirmation pour les sorties. Le dock donne aussi accès au panneau.
- Hako. Menu contextuel sombre adapté à la sélection et à la zone vide, groupes, icônes embarquées, raccourcis et corbeille distincte. Menu de transfert harmonisé.
- Voir les entrées précédentes pour les sources et méthodes. Captures vérifiées dans docs/captures/preview2/{accueil,desktop,hako-menu,session-rapide}.png. Le menu y est présenté dans le profil isolé, sans audio et sans actions système réelles.

### Livrables locaux et validation

- Mise à jour pour conserver la VM existante : /home/kaji/Dev/Sora/dist/preview2/sora-session.deb (environ 3 Mo, version 0.1~preview2). SHA256SUMS dans le même dossier. Après transfert dans la VM Debian uniquement, sudo apt install ./sora-session.deb, puis fermer et rouvrir la session. Cette installation a été réalisée sur une copie de la première image seulement.
- Image neuve séparée : /home/kaji/Dev/Sora/dist/preview2/kvm/Sora-Debian13-amd64.qcow2 avec SHA256SUMS et lancer-sora. L’image initiale dist/kvm reste intacte. scripts/kvm/update-image.sh a installé le paquet sous guestfish dans la copie, dpkg --audit sans anomalie, wpctl présent, qemu-img check et SHA-256 réussis.
- Compilation incrémentale CMake /tmp/tmp.gEWF9DZ2oA, CTest Hako, Cargo build/test GTK hors ligne, test de bus privé et scénario complet experiments/desktop/check.sh réussis. Captures statiques --screens-test et --menus-test. git diff --check Musubi réussi. Aucun commit.
- Dernier essai KVM preview2 terminé au moment de la demande d’arrêt. Résultat final NON contrôlé. Dossier /var/tmp/sora-p2.xVvK16lR (voir /tmp/sorap2wd), log, session.log, boot.C7oXWY/ et captures 1.png à 3.png si présentes. Ne pas confondre avec les validations de la première image.

### À la prochaine reprise, si demandé

Consulter les résultats existants avant de relancer. Vérifier le rendu et le fonctionnement réel des actions rapides, du volume et des commandes de session dans la VM. Compléter le guide de mise à jour et corriger les mentions obsolètes du bouton Réglages dans docs/KVM.md et experiments/desktop/README.md. Les compléments de la feuille de route écrans, périphériques et effets restent ouverts. Préserver les deux arbres de sources et les images.

## 15 décembre 2026 — Claude Code, document d'évolutions

Document de Getsugah ajouté tel quel dans docs/EVOLUTIONS.md, référencé dans README.md et résumé dans docs/DECISIONS.md. Aucune modification de code, aucune compilation ni test. Divergence signalée : modes Simple/Avancé de Musubi demandés mais retirés dans ../musubi-sora. Maquettes claires de référence absentes du dépôt. L'arrêt de développement demandé reste en vigueur jusqu'à nouvelle demande.

## 15 décembre 2026 — Claude Code, arbitrages thèmes et Musubi

Getsugah retient le thème sombre par défaut et le thème clair en option. Il abandonne les modes Simple/Avancé de Musubi, ce qui confirme l'état actuel de ../musubi-sora. Mises à jour de docs/DECISIONS.md, docs/EVOLUTIONS.md et design/DESIGN_SYSTEM.md. Documentation uniquement, aucun test.

## 15 décembre 2026 — Claude Code, dépôt Git

Dépôt Git initialisé dans Sora (branche main, commit eba1312) avec .gitignore excluant dist/ (images QCOW2 et paquets, reconstruits par scripts/kvm). Identité Git globale renseignée avec l'adresse noreply GitHub de getsugah, déjà utilisée par les commits Musubi ; c'est elle qui manquait pour commiter. Dans ../musubi-sora, travaux d'intégration commités sur sora-integration (083e93d), sans push. Vocation personnelle, priorités et correction du dock consignées dans docs/DECISIONS.md. Prochaine tâche technique proposée : vérifier X-KDE-Wayland-Interfaces pour donner à Minato un accès direct à la gestion des fenêtres. Aucun test exécuté.

## 15 décembre 2026 — Claude Code, maquette V3 « Intention »

Maquette statique dans design/maquettes/v3 (Intention.qml, render.cpp, render.sh), décrite dans design/MAQUETTES.md. Principes de macOS sans ses signes distinctifs, boutons de fenêtre à droite, versions sombre et claire. Commande : bash design/maquettes/v3/render.sh. Rendu réussi en quatre PNG, vérifiés visuellement. Aucune modification du shell. Suite : avis de Getsugah, puis application aux décorations KWin et à Hako si validé.


## 15 décembre 2026 — Claude Code, essai KVM preview2 et accès du dock

Essai preview2 contrôlé dans /var/tmp/sora-p2.xVvK16lR : paquet 0.1~preview2 installé par-dessus preview1, qemu-img check sans erreur, SHA-256 correct, bureau affiché au démarrage UEFI (boot.C7oXWY/3.png). Mentions du bouton Réglages corrigées dans docs/KVM.md et experiments/desktop/README.md ; dist/kvm/LIRE-MOI.md décrit la première image et reste inchangé.

Accès direct du dock aux fenêtres vérifié : experiments/wm-probe (probe.c, check.sh, sora-applications.menu). Paquet Debian plasma-wayland-protocols installé. bash experiments/wm-probe/check.sh réussi deux fois : client non déclaré refusé ; client déclaré reçoit org_kde_plasma_window_management v18, liste une fenêtre Wayland et une X11, et en active une. Indispensable : un menu XDG pour KService. Détails dans docs/KWIN.md. Pas de VM ni de nouvelle image, à la demande de Getsugah (quota). Suite proposée : Sora UI première version, puis remplacement du pont du dock par ce protocole.


## 15 décembre 2026 — Claude Code, profil Zen 4 abandonné

Décision de Getsugah : compilation x86-64 générique, profil Zen 4 abandonné. docs/BUILD.md, docs/DECISIONS.md, docs/ROADMAP.md et docs/PERFORMANCE.md mis à jour. Le PC cible Zen 4 reste la machine de référence pour les mesures. Documentation uniquement.


## 15 décembre 2026 — Claude Code, Sora UI première version

Module QML ui/Sora/UI (Theme et dix composants) tiré de la maquette V3, galerie ui/gallery. bash ui/gallery/check.sh réussi : chargement sans avertissement QML, rendus sombre et clair vérifiés visuellement (docs/captures/sora-ui). Interactions (survol, clic, animations) écrites mais non testées au pointeur. Non intégré au prototype. Suite : focus clavier dans les composants, puis utilisation dans Hako avec la barre unifiée et passage du dock au protocole org_kde_plasma_window_management.


## 15 décembre 2026 — Claude Code, clavier dans Sora UI

FocusRing ajouté. IconButton, SidebarItem, Switch et Segmented prennent le focus avec Tab et réagissent à Entrée, Espace, aux flèches, à Début et à Fin. bash ui/gallery/check.sh réussi avec sept vérifications clavier OK et sans avertissement QML. Capture docs/captures/sora-ui/galerie-focus.png. Événements clavier envoyés à une fenêtre hors écran, pas de clavier physique. Suite : Hako avec la barre unifiée et Sora UI.


## 15 décembre 2026 — Claude Code, refonte de Hako (V3)

experiments/desktop/Hako.qml, HakoWorkspace.qml et Sample.qml utilisent Sora UI. Une seule barre de 52 unités réunit navigation, emplacement, affichage, recherche et menu « Plus », qui reprend nouveau dossier, onglet, deux panneaux, favoris, adresse et actualisation. La barre latérale occupe toute la hauteur. Les onglets n'apparaissent qu'à partir de deux. Les boutons de fenêtre sont à droite, dessinés par le cadre. Le thème est sombre ou clair. Kagami et Fude ont une barre de titre simple. La logique, les raccourcis et les menus sont inchangés. sample.cpp ajoute l'import Sora UI (SORA_UI_PATH ou sources), la capture hors écran SORA_SAMPLE_CAPTURE et SORA_SAMPLE_LIGHT. Glyph gagne up, plus, split, tab, star, refresh et phone.

Commandes : cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest (hako réussi avec QML_IMPORT_PATH), captures hors écran sombre et claire (docs/captures/hako-v3), bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi sans erreur QML, capture KWin en mosaïque docs/captures/hako-v3/kwin-mosaique.png. Non testés : pointeur et clavier réels, menu « Plus », onglets et deux panneaux à l'écran. À faire avant la prochaine image : scripts/kvm/package.sh doit installer le dossier ui et définir SORA_UI_PATH. L'icône de fichier texte reste un rectangle vide sans thème d'icônes.


## 15 décembre 2026 — Claude Code, dock natif

Minato suit et active les fenêtres par org_kde_plasma_window_management (experiments/panel/windowtracker.h, KWayland). Le script windows.js ne sert plus que de secours. Paquet kwayland-dev installé. cmake --build /tmp/tmp.gEWF9DZ2oA -j2, ctest, bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA (SORA_NATIVE_WINDOWS true, SORA_NATIVE_ACTIVATE_OK, aucune erreur QML) et bash experiments/panel/check.sh /tmp/tmp.gEWF9DZ2oA (secours) réussis. Pas de VM. À faire pour la prochaine image : fiche .desktop du shell, menu XDG, XDG_MENU_PREFIX et dépendance KWayland dans scripts/kvm (voir docs/KWIN.md), ainsi que le dossier ui. Suite possible : retirer windows.js des scripts de session une fois l'image validée, puis réduction et menu contextuel des fenêtres depuis le dock.


## 15 décembre 2026 — Claude Code, paquet preview3 préparé (sans image)

scripts/kvm/package.sh : version 0.1~preview3. Ajout de ui/Sora/UI dans /usr/lib/sora/ui, de /usr/share/applications/org.sora.Shell.desktop (X-KDE-Wayland-Interfaces) et de /etc/xdg/menus/sora-applications.menu. Nouvelles dépendances libkwaylandclient6 et libkf6service-bin. scripts/kvm/sora-session exporte XDG_MENU_PREFIX=sora- et SORA_UI_PATH, puis lance kbuildsycoca6 avant KWin. scripts/kvm/start-desktop attend la propriété native et ne charge windows.js qu'en secours (journal sora-session). bash -n réussi. Paquet construit hors dist, dans un répertoire temporaire : dpkg-deb -c et -f contrôlés, fiche et Glyph à jour, ldd sans bibliothèque manquante (libKWaylandClient.so.6). Aucune image ni VM. Pour preview3 : reconstruire le paquet dans le répertoire de travail KVM, puis scripts/kvm/update-image.sh ou la chaîne complète (REPRISE.md). Dans la VM, vérifier journalctl -t sora-session : « suivi natif des fenêtres : true ».


## 15 décembre 2026 — Claude Code, îlot et réduction depuis le dock

Top.qml affiche le titre de la fenêtre active dans l'îlot gauche, jusqu'à 220 unités, avec une largeur variable. main.cpp recalcule le masque d'entrée selon leftWidth à chaque changement. Minato : un clic sur l'application déjà active la réduit, en mode natif seulement (WindowTracker::minimize, Bridge.minimize, slot de test minimizeWindow). bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi : SORA_NATIVE_WINDOWS true, ACTIVATE_OK, MINIMIZE_OK. Capture docs/captures/hako-v3/ilot-application-active.png. Limite : l'îlot affiche le titre de la fenêtre et non le nom de l'application, ce qui peut être long pour un navigateur.


## 15 décembre 2026 — Claude Code, nom d'application dans l'îlot

Applications::nameFor(appId) cherche dans le catalogue, dans l'ordre : identifiant + .desktop, puis StartupWMClass, puis dernier segment d'un identifiant inversé (org.kde.dolphin → dolphin). Top.qml affiche ce nom, sinon le titre de la fenêtre (cas des fenêtres de démonstration Hako, Kagami et Fude). check.sh vérifie nameFor firefox-esr, qui doit renvoyer le Name= de la fiche, et le retour vide pour sora-sample-0 (SORA_APP_NAME_OK). bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA réussi, sans erreur QML. L'îlot affiche toujours « Sora | Hako ». Limite : aucune vraie application tierce n'a été ouverte dans le test. Seule la correspondance a été vérifiée.


## 15 décembre 2026 — Claude Code, menu contextuel de Hako

Constat sur les captures hors écran : le menu suivait déjà le thème, mais en sombre il était plus foncé que la fenêtre (#22262d sur #2a2f37) et en clair il restait blanc sur blanc, sans ombre. Ajout dans Sora UI des jetons menu (#363c47 en sombre, #ffffff en clair), menuBorder et shadow, et d'un composant Shadow (anneaux superposés, sans MultiEffect). HakoMenu les utilise. Vérifications : captures sombre et claire (docs/captures/hako-v3/menu-contextuel.png), bash ui/gallery/check.sh et ctest réussis. Non vérifié : le rendu de l'ombre sur l'écran réel et dans la VM. Les infobulles et dialogues de Hako n'utilisent pas encore Shadow.


## 15 décembre 2026 — Claude Code, jauge de disque dans Hako

hako.cpp calcule usage = 1 − bytesFree/bytesTotal (QStorageInfo du dossier courant, -1 si inconnu), exposé en propriété usage. Hako.qml affiche une jauge de 64×5 à gauche de l'espace libre : couleur d'accent, rouge au-delà de 90 %, nom accessible « Disque occupé à N % ». Le compteur d'éléments est tronqué au besoin. hako-test vérifie 0 < usage ≤ 1 (ctest réussi). Captures hors écran sombre et claire (docs/captures/hako-v3/jauge-disque.png). Sur le dossier personnel de Kaji, la jauge montre 23 %, ce qui correspond à df. Non vérifié : le passage au rouge au-delà de 90 % et l'affichage dans la VM.


## 15 décembre 2026 — Claude Code, Zen simple

Zen.qml : surface LayerShell en couche overlay, sur tout l'écran, avec clavier exclusif. Elle affiche Background.qml avec une respiration très lente (échelle de 1 à 1,06 sur 45 s), entrée en 900 ms et sortie en 450 ms. La surface est masquée par main.cpp après le fondu. Sortie au clic, à la molette, à une touche ou à un mouvement de plus de 12 px, ignorée pendant les 900 premières ms. Desktop::zen et toggleZen ; l'îlot et le dock glissent et s'effacent en 600 ms. Bouton lune (weather-clear-night-symbolic, Adwaita rendu en 64 px) dans l'îlot de droite. Raccourci Meta+Z dans launcher.js : D-Bus vers /Zen org.sora.Zen.toggle, seule action exposée. check.sh compare les captures du bureau, du Zen et du retour, puis le Zen avec fenêtres ouvertes contre le Zen à vide (SORA_ZEN_OK, SORA_ZEN_WINDOWS_OK). Tests réussis : experiments/desktop/check.sh, experiments/panel/check.sh et ctest. Captures dans docs/captures/zen/. Non vérifié : Super+Z au vrai clavier (le test passe par le même appel D-Bus), le rendu des notifications mako par-dessus le Zen, et le Zen dans la VM.


## 15 décembre 2026 — Claude Code, AppImage dans Hako (GameShift)

experiments/desktop/appimage.{h,cpp} :
- detect : ELF marqué AI\x02.
- run : chmod +x seulement si l'utilisateur l'autorise, puis startDetached sans QT_WAYLAND_SHELL_INTEGRATION.
- integrate : décalage de l'archive égal à la fin de la table des sections ELF64 ; unsquashfs de *.desktop et .DirIcon (cible suivie si c'est un lien), sans exécuter le programme ; copie dans ~/Applications ; fiche ~/.local/share/applications/<id>.desktop avec Exec="chemin" et les arguments d'origine, Icon absolue dans ~/.local/share/icons/sora-appimages, et suppression de TryExec, Actions et des groupes d'actions ; X-AppImage-Path ; ancienne copie retirée lors d'une mise à jour.

Hako : clé appimage dans les entrées ; activate demande confirmation (signal confirmRun) ; options de menu « Lancer » et « Ajouter aux applications » ; dialogues info et run. sora-sample --integrate FICHIER effectue la même action en ligne de commande.

Appariement fenêtre et fiche : le dernier segment de l'app_id (io.github.gameshift.GameShift) correspond à gameshift.desktop, dans Applications::nameFor et dans Minato. Ajout de WindowTracker::close et du slot de test closeWindow.

Tests :
- hako-test : faux AppImage (/usr/bin/true marqué, plus mksquashfs) en deux versions ; refus sans autorisation, fiche, icône, remplacement, original intact et lancement autorisé (SORA_APPIMAGE_OK).
- SORA_APPIMAGE=…/GameShift-ventilation-directe-20261110-x86_64.AppImage bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA : ajout, recherche dans le lanceur, lancement par la fiche, fenêtre io.github.gameshift.GameShift suivie, îlot « GameShift », fermeture par le protocole (SORA_APPIMAGE_LAUNCH_OK, SORA_APPIMAGE_CLOSED).
- desktop/check.sh sans AppImage, panel/check.sh et ctest : réussis.

Paquet : dépendance squashfs-tools, libfuse2t64 recommandé. Captures dans docs/captures/appimage/.

Non vérifié :
- la boîte de confirmation et le menu à la vraie souris (capture hors écran seulement) ;
- les AppImage de type 1 et ceux sans fiche ;
- les icônes PNG ou les .DirIcon en lien vers un sous-dossier.

Conseil pour GameShift : nommer la fiche embarquée io.github.gameshift.GameShift.desktop, comme son app_id.


## 15 décembre 2026 — Claude Code, Envoyer avec Hashi dans Hako

experiments/desktop/sendto.{h,cpp} :
- entries lit les [Desktop Action] (Name, Exec) de kio/servicemenus/hashi-envoyer.desktop ;
- split découpe Exec selon la spécification (guillemets, échappements) ;
- run remplace %F et %U par la sélection, %f et %u par le premier élément, puis lance startDetached.

Hako::sendTargets et Hako::send : refus de toute commande absente du menu Hashi. Hako.qml : section « Envoyer à … » entre deux séparateurs, relue à chaque ouverture du menu (Instantiator), absente sans sélection ou si Hashi n'a pas publié de menu. Icône document-send-symbolic.

Tests :
- hako-test : découpage Exec ; aucune entrée sans fichier ; deux machines lues ; commande non publiée refusée ; arguments reçus « envoyer ab12 fichier dossier » par un faux hashi (SORA_SENDTO_OK).
- desktop/check.sh et ctest réussis.

Capture : docs/captures/hashi/menu-envoyer.png.

Non vérifié :
- un vrai envoi entre deux machines (aucun pair disponible ici) ;
- le clic à la vraie souris.

Sur Kaji, les menus Hashi ne sont pas activés (aucun fichier servicemenus) : lancer « hashi menus on », ou l'option correspondante dans Musubi, pour que les entrées apparaissent. Piste : l'activer au premier lancement d'une session Sora si Hashi est installé.


## 16 décembre 2026 — Claude Code, Hako application et autostart XDG

- sora-sample 0 [dossier|file://…] : Hako s'ouvre sur ce dossier (un fichier ouvre son dossier parent) ; contexte startPath, HakoWorkspace l'utilise.
- scripts/kvm/hako (enveloppe vers /usr/lib/sora/sora-sample 0), scripts/kvm/share/applications/org.sora.Hako.desktop (MimeType inode/directory, StartupWMClass sora-sample-0), scripts/kvm/sora-mimeapps.list installé dans /etc/xdg : Hako est le gestionnaire par défaut des dossiers en session Sora seulement, le mimeapps.list de l'utilisateur restant prioritaire.
- start-desktop : systemctl --user daemon-reload puis start xdg-desktop-autostart.target (autostart XDG via systemd-xdg-autostart-generator, filtré par XDG_CURRENT_DESKTOP=Sora). Le moteur Hashi en démarrage automatique publie ainsi ses menus pour Hako.
- package.sh : installe hako, la fiche et sora-mimeapps.list. Paquet reconstruit en répertoire temporaire et contenu vérifié.

Tests : check.sh vérifie que gio mime inode/directory renvoie org.sora.Hako.desktop, que gio open ~/Documents ouvre une seconde fenêtre Hako, la capture (Hako sur Documents) et la fermeture (SORA_HAKO_DEFAULT_OK) ; desktop/check.sh réussi. L'autostart XDG ne peut pas être testé dans le KWin imbriqué : il le sera par le test de démarrage de l'image.


## 16 décembre 2026 — Claude Code, image preview3 construite et testée

Répertoire de travail /var/tmp/sora-p3.* (le dernier est noté dans /tmp/claude-1001/s/393867533734/p3wd).
- update-image.sh : guestfish --network, apt-get install du paquet et de libfuse2t64, contrôles étendus. Le premier essai a montré que dpkg -i ne suffit plus (nouvelles dépendances).
- boot-test.sh : SORA_TEST_SHOTS. check-session.sh : contrôles écrits dans /var/tmp/sora-checks.txt, relus après l'arrêt sur boot.*/test.qcow2, avec une entrée autostart de test dans la surcouche uniquement.
- Premier essai : autostart=inactive, car xdg-desktop-autostart.target et graphical-session.target ont RefuseManualStart=yes. Ajout de scripts/kvm/sora-session.target (BindsTo graphical-session, Wants xdg-desktop-autostart), installé dans /usr/lib/systemd/user. start-desktop le démarre et l'arrête à la fin de la session.

Résultat du second essai (UEFI, llvmpipe), dans la vraie session greetd :
- native=true ; journal « suivi natif des fenêtres : true » ;
- gio mime inode/directory renvoie org.sora.Hako.desktop ; gio open $HOME ouvre Hako, suivi dans le snapshot ;
- autostart active, sora-session.target et graphical-session.target actifs, entrée autostart de test exécutée ;
- unsquashfs et libfuse.so.2 présents ; Zen déclenché par D-Bus (code 0) ;
- captures docs/captures/preview3/vm-{3,5,7,9}.png : Hako sur Accueil avec l'îlot « Hako », puis le Zen.

Livrables locaux, non versionnés : dist/preview3/kvm/Sora-Debian13-amd64.qcow2 (SHA256SUMS vérifié, qemu-img check sans erreur), lancer-sora, dist/preview3/sora-session.deb (0.1~preview3) et LIRE-MOI.md. Rien n'est publié.

Non vérifié : souris et clavier réels dans la VM (Super+Z, clics du dock), son, Machines sous Fedora, multi-écran, vrai envoi Hashi.


## 16 décembre 2026 — Claude Code, décorations de fenêtres Sora (première version)

experiments/decoration :
- module KDecoration3 org.sora.decoration (paquets libkdecorations3-dev et libkf6coreaddons-dev installés sur Kaji) ;
- palette sombre et claire reprise de Theme.qml, choix du thème clair dans ~/.config/sora/decoration.conf ;
- boutons réduire, agrandir et fermer fixes à droite. Le créateur du groupe renvoie nullptr pour ignorer les réglages Plasma : le premier essai affichait les boutons en double ;
- barre arrondie par union de tracés : le premier essai, en règle pair-impair, rendait la barre noire ;
- ombre en couches.

check.sh : cage, KWin imbriqué, xmessage et qdbusviewer (/usr/lib/qt6/bin), captures active, maximise et inactive. Résultats :
- bash experiments/decoration/check.sh /tmp/claude-1001/s/393867533734/deco : réussi, décoration Sora appliquée aux fenêtres X11 et Qt Wayland, état agrandi plat avec l'icône restaurer, différence entre active et inactive ;
- variante « clair » : réussie.

Captures dans docs/captures/decoration/.

Paquet : SORA_DECORATION_BUILD facultatif installe le module et /usr/lib/sora/xdg/kwinrc ; dépendance libkdecorations3-6 ; sora-session préfixe XDG_CONFIG_DIRS. Paquet de contrôle construit, contenu vérifié. Image non reconstruite : preview3 ne contient pas les décorations.

Non vérifié :
- survol et clic des boutons, déplacement par la barre et double-clic à la vraie souris ;
- échelle fractionnaire ;
- infobulles des boutons ;
- les applications Qt elles-mêmes gardent le style Fusion clair, ce qui demandera un thème Qt ou une palette Sora à part.


## 16 décembre 2026 — Claude Code, Kotoba (terminal) et nano par défaut

- sora-session : EDITOR=nano VISUAL=nano.
- experiments/kotoba : Kotoba sur QTermWidget 6, compilé par experiments/panel (add_subdirectory). Paquets installés sur Kaji : libqtermwidget-dev, libutf8proc-dev (dépendance CMake manquante de qtermwidget), fonts-jetbrains-mono, qt6-translations-l10n (raccourcis « Ctrl+Maj »). qml-module-termwidget, Qt5 seulement, a été installé puis retiré.
- Kotoba : onglets, division, palettes Sora-sombre et Sora-clair générées depuis Theme.qml, menu contextuel en français, raccourcis Ctrl+Maj, palette Fusion Sora, barre de défilement stylée, titre « QTermWidget » remplacé par le dossier.
- Thème partagé ~/.config/sora/theme.conf, utilisé aussi par la décoration (decoration.conf abandonné, rien n'était encore déployé).
- Hako : « Ouvrir un terminal ici » (Hako::openTerminal, kotoba puis x-terminal-emulator, icône utilities-terminal-symbolic).
- Paquet : kotoba, color-schemes, org.sora.Kotoba.desktop, xdg-terminal-exec, lien x-terminal-emulator vers kotoba dans /usr/lib/sora ; dépendances libqtermwidget6-2, fonts-jetbrains-mono, qt6-translations-l10n et nano.

Tests :
- bash experiments/kotoba/check.sh /tmp/tmp.gEWF9DZ2oA : 9 OK, dont EDITOR et VISUAL à nano, TERM xterm-256color, dossier avec espace, fermeture après -e, formes nue et -e chaîne, captures couleurs, nano en français, htop et menu ;
- hako-test : SORA_TERMINAL_HERE_OK (faux kotoba qui reçoit --working-directory) ;
- desktop/check.sh : une application Terminal=true lancée par le lanceur ouvre Kotoba (« Kotoba nano », SORA_TERMINAL_OK) ;
- decoration/check.sh avec SORA_KOTOBA : Kotoba décoré par Sora dans KWin ;
- panel/check.sh et ctest réussis ;
- paquet de contrôle construit, contenu vérifié.

Captures dans docs/captures/kotoba/.

Non vérifié :
- clavier et souris réels : sélection à la souris puis Copier, collage multiligne, glisser-déposer d'un fichier ;
- Maj+clic droit dans htop ;
- liens cliquables ;
- image non reconstruite : Kotoba n'est pas dans la preview3.


## 16 décembre 2026 — Claude Code, palette Sora pour les applications Qt

- qt6ct installé sur Kaji. scripts/kvm/share/qt6ct/colors/Sora-{sombre,clair}.conf générés dans l'ordre des rôles QPalette, à partir de Theme.qml (contours sombres atténués après la première capture).
- scripts/kvm/sora-qt-theme écrit qt6ct.conf une seule fois (Fusion, Inter 10, JetBrains Mono 10, icônes Adwaita) ; start-desktop l'appelle ; sora-session exporte QT_QPA_PLATFORMTHEME=qt6ct si le module est présent.
- Paquet : sora-qt-theme, palettes et dépendance qt6ct.

Tests :
- SORA_QT_THEME=1 bash experiments/decoration/check.sh <deco> [clair] : qdbusviewer sombre ou clair aux couleurs de Sora, avec la décoration Sora (docs/captures/decoration/applications-qt.png) ;
- sora-qt-theme : thème sombre par défaut, clair si theme.conf contient dark=false, configuration existante conservée ;
- paquet de contrôle vérifié.

Limite : le style Fusion garde des cadres visibles en sombre. Pas d'image reconstruite.


## 16 décembre 2026 — Claude Code, état des lieux de Musubi en session Sora

docs/MUSUBI_SORA.md : deux renvois cassés vers d'autres bureaux (tsunagu : gnome-control-center network ; sobi : écrans, Bluetooth et souris), tableau des domaines (déjà fait, manquant, moyen, effort) et ordre proposé. Vérifié : le verrouillage d'écran existe (kscreenlocker_greet, org.freedesktop.ScreenSaver dans la VM preview3). L'extinction de l'écran et la veille automatiques manquent. Aucune modification de code. En attente de l'accord de Getsugah sur l'ordre.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étapes 1 et 2

Étape 1, renvois cassés (musubi-sora 76e92ce) : dans Sora, les actions Écrans, Bluetooth et Souris de Sōbi lancent musubi --sora screens, connections et input. Le renvoi réseau de Tsunagu ouvrait déjà la page Connexions. Tests :
- cargo test -p musubi-module-sobi : 14 réussis ;
- les trois actions exécutées avec un faux musubi dans le PATH ont reçu les bons arguments.

Étape 2, thème unique :
- experiments/common/soratheme.h (lecture, écriture et surveillance de theme.conf) et sorathemeqml.h (singleton Theme de chaque moteur QML) ;
- shell : clé dark, qt6ct et gsettings suivent ; Top, Minato, Launcher, SessionMenu, DockHint et HakoDetails passent aux jetons ; nouveaux jetons hover, warm, cardHover, field ;
- décoration et Kotoba basculent à chaud ;
- Musubi (musubi-sora, commit suivant 76e92ce) : choix Thème Sombre/Clair, suit theme.conf par GFileMonitor, palette Sora graphite.

Tests :
- desktop/check.sh : SORA_THEME_OK (shell sombre 62/46, clair 196/255 en luminance, qt6ct basculé, gsettings 'default', Musubi clair 221) ;
- decoration/check.sh avec SORA_QT_THEME=1 : bascule à chaud de la décoration et du contenu d'une application Qt (qt6ct relit sa configuration en moins de 2,5 s) ;
- kotoba/check.sh : bascule en clair pendant l'exécution ;
- ctest, panel/check.sh et cargo test -p musubi-gtk réussis.

Captures dans docs/captures/theme/.

Limites :
- les applications GTK ne suivent à chaud que si un portail Settings est présent : aucun backend xdg-desktop-portal n'est installé dans la session Sora, à traiter avec la prochaine image ;
- le fond d'écran Ardoise et les icônes du dock restent identiques dans les deux thèmes ;
- pas d'image reconstruite.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 3 (son)

Hibiki (Musubi) gérait déjà la sortie, le volume, la coupure et le micro par pactl. Il est visible dans la session Sora.
- musubi --sora sound ouvre Hibiki (sora::route) ; le shell accepte openMusubi("sound") ; un clic sur l'icône son de la barre ouvre la page (la molette règle toujours le volume).
- Hibiki : volume du micro ; les entrées dont toutes les prises sont « not available » sont masquées, car WirePlumber refuse d'en faire l'entrée par défaut (constaté sur Kaji, sans micro branché) ; une entrée « .monitor » est signalée.
- Musubi : les choix aux noms longs sont coupés dans le bouton, complets dans la liste.
- Paquet : Recommends pipewire-pulse et pulseaudio-utils (déjà présents dans l'image de base).
- Kaji : pipewire-pulse et pulseaudio-utils installés pour les tests.
- check.sh : la comparaison Zen ignore la zone de l'horloge (échec ponctuel au changement de minute).

Tests :
- cargo test : hibiki 2, sobi 14, musubi-gtk 9 réussis ;
- sur le vrai matériel de Kaji : sortie optique vers HDMI puis retour (pactl get-default-sink confirmé) ; micro analogique sans prise branchée refusé par PipeWire, puis masqué ;
- desktop/check.sh réussi (le premier essai avait échoué sur Zen, à cause de l'horloge) avec musubi-sound.png ;
- capture docs/captures/son/hibiki-kaji.png (matériel réel).

Non vérifié :
- réglage du volume du micro avec un vrai micro (aucun sur Kaji) ;
- Bluetooth audio.


## 16 décembre 2026 — Claude Code, accès rapide au son dans l'îlot

Demande de Getsugah : choisir la sortie et l'entrée sans ouvrir les réglages.
- experiments/panel/audiodevices.h : sorties et entrées via pactl (JSON), mêmes règles que Hibiki (ni moniteurs, ni entrées sans prise branchée). Libellé = prise active (« HDMI / DisplayPort »), détail = carte. choose() refuse un appareil absent de la liste.
- experiments/desktop/SoundMenu.qml : panneau sous l'îlot droit (surface sora-sound). Il contient le volume (−, coupure, +), la sortie, le micro et un bouton « Réglages du son… » vers Hibiki. Un seul panneau ouvert à la fois : le menu de session, la grille d'applications et Zen le ferment. Échap le ferme aussi.
- Top.qml : un clic sur l'icône son ouvre le panneau ; la molette règle toujours le volume.
- QuickStatus::reread relit le volume après un changement de sortie.

Tests :
- desktop/check.sh avec un faux pactl (experiments/desktop/fake-pactl) : SORA_SOUND_OK ; choix de la sortie HDMI et du micro USB écrits ; micro débranché et appareil inconnu refusés ; la grille d'applications ferme le panneau. Capture docs/captures/son/ilot-son.png ;
- lecture réelle sur Kaji (petit programme de test) : HDMI et S/PDIF lus, S/PDIF actif ;
- ctest réussi.

Limites :
- les noms des prises viennent de PipeWire en anglais (« Digital Output (S/PDIF) »), selon la langue du service PipeWire ;
- le panneau ne se ferme pas d'un clic ailleurs (comme le menu de session) ;
- pas de curseur de volume, seulement des boutons ;
- non essayé à la vraie souris.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 4 (Wi-Fi et Bluetooth)

Shell (experiments/panel) :
- connections.{h,cpp} : lecture nmcli -t -e yes (réseaux visibles hors enregistrés, un par nom, triés par signal ; 802.1X et WEP non pris en charge) ; joinWifi par D-Bus (AddAndActivateConnection, suivi de l'état, profil supprimé si échec) ; appareils Bluetooth à proximité ; contrôle des adresses ;
- Devices : scan, join, forget et pair ; connexion Wi-Fi avec état connecté et déconnexion ; association arrêtée dès la réponse (fonction until) ; motifs d'échec précis ;
- clés de session scan, join, forget et pair ;
- paquet : wpasupplicant en Recommends (absent de base.sh : l'image preview3 n'a probablement pas de Wi-Fi utilisable).

Musubi (musubi-sora, commit suivant 7467ea3) :
- page Connexions avec réseaux et appareils enregistrés (Connecter/Déconnecter, Oublier) et sections « à proximité » (Rechercher, Se connecter, Associer) ;
- fenêtre de mot de passe (adw::AlertDialog, bouton actif à partir de 8 caractères) ;
- bouton « Réglages avancés (VPN, adresse IP…) » vers nm-connection-editor ;
- MUSUBI_CAPTURE_CLICK pour les captures.

Banc d'essai (scripts/test-radios.sh start|reset-bt|stop) :
- Wi-Fi : mac80211_hwsim (2 cartes), hostapd WPA2 « Sora-Test » / sakura2026 et dnsmasq (DHCP) ;
- Bluetooth : btvirt -l2 avec faux casque associable sans saisie ;
- installés sur Kaji : hostapd, wpasupplicant, iw, bluez, bluez-test-tools. Le service bluetooth est démarré ;
- hors session locale active, polkit refuse NetworkManager à l'utilisateur. Pendant les tests, une règle temporaire /etc/polkit-1/rules.d/49-sora-wifi-test.rules autorisait kaji ; elle est retirée. Pour refaire les tests, la recréer (polkit.addRule : actions org.freedesktop.NetworkManager.* pour l'utilisateur kaji → YES), puis la supprimer.

Tests :
- connections-test (ctest, 2/2) : lecture et refus ; avec SORA_WIFI_SSID : mauvais mot de passe refusé sans profil laissé, bon accepté avec adresse DHCP, mot de passe enregistré par NetworkManager (fichier root 600), reconnexion sans mot de passe ;
- desktop/check.sh avec SORA_WIFI_* et SORA_BT_ADDRESS : SORA_WIFI_OK et SORA_BT_OK par l'API de Musubi (oubli, recherche, mauvais puis bon mot de passe ; recherche et association Bluetooth en 15-16 s). Captures docs/captures/connexions/ ;
- échecs rencontrés puis corrigés : polkit hors session, DHCP absent du point d'accès, délai de session de test dépassé, agent par défaut du faux casque, association persistante côté casque (reset-bt), point d'accès démarré trop tôt, pkill -f qui visait ma propre commande.

Non vérifié :
- vrai matériel Wi-Fi et Bluetooth ;
- WPA3 seul ;
- clavier Bluetooth à code ;
- saisie réelle à la souris dans la fenêtre de mot de passe.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 5 (énergie)

Demande de Getsugah : profils d'énergie, en choix manuel.

Shell :
- experiments/panel/power.h, classe Power, qui gère quatre choses :
  - profil par power-profiles-daemon (D-Bus système, propriété ActiveProfile) ;
  - extinction de l'écran après 2, 5, 10, 15 ou 30 min, ou jamais (10 min par défaut) ;
  - veille après 15, 30, 60 ou 120 min, ou jamais (jamais par défaut), proposée seulement si logind répond CanSuspend=yes ;
  - verrouillage : écrit ~/.config/kscreenlockerrc ([Daemon] Autolock, Timeout, LockOnResume) puis demande à KWin de relire sa configuration.
- Réglages dans ~/.config/Sora/Desktop.conf, groupe [Power].
- Clés de session : profile, screenOff, suspend, autolock et lockOnResume ; « read » renvoie power.
- SORA_IDLE_UNIT_MS : pour les tests, une minute devient une durée courte, sans vraie veille.
- Dépendances : KF6IdleTime à la compilation (libkf6idletime-dev, installé sur Kaji) ; le paquet dépend de libkf6idletime6 et recommande power-profiles-daemon.

Musubi : page Sora « Énergie » (profil avec explication, inactivité, verrouillage).

Tests :
- power-profiles-daemon 0.30 sur Kaji (pilote amd_pstate). En root, les profils changent bien l'EPP du processeur : power-saver → power, performance → performance, balanced → balance_performance (réglage d'origine, remis).
- desktop/check.sh : SORA_POWER_OK.
  - lecture des 3 profils ;
  - profil inconnu refusé ;
  - délai hors liste refusé ;
  - kscreenlockerrc écrit (Timeout, Autolock, LockOnResume) ;
  - écran éteint après 2 s d'inactivité simulée (SORA_IDLE screen-off).
  - SORA_THEME_OK et SORA_TERMINAL_OK passent toujours.
  - Capture : docs/captures/energie/page.png.
- ctest 2/2 ; panel/check.sh OK ; cargo test musubi-gtk 9 OK.

Non vérifié (la session de test n'est pas une session locale active) :
- changement de profil depuis Musubi (polkit le refuse ici, l'autorise en session réelle) ;
- vraie mise en veille ;
- verrouillage réel par KWin et retour de l'écran au mouvement de la souris.
Ces points sont à tester sur la prochaine image, comme le Wi-Fi.


## 16 décembre 2026 — Claude Code, Musubi en session Sora : étape 6 (clavier, heure, notifications, applications, démarrage)

Shell (experiments/panel/preferences.h) :
- Keyboard : 20 dispositions proposées (AZERTY, BÉPO, Belge, Suisse romand, QWERTY…), une principale et une seconde facultative (kxkbrc, signal org.kde.keyboard reloadConfig) ; délai et vitesse de répétition (kcminputrc, notification KConfig ConfigChanged) ; fichiers KConfig modifiés clé par clé ;
- Clock : fuseau et mise à l'heure automatique par systemd-timedated, en appel asynchrone (polkit demande le mot de passe administrateur) ;
- Notices : ~/.config/mako/config écrit par Sora (couleurs du thème, sous la barre du haut, durée 5/10/30 s ou jusqu'au clic, urgent toujours affiché), jamais si le fichier a été écrit à la main ; « ne pas déranger » par makoctl mode, rétabli au démarrage de mako ;
- Power : changer le délai rallume un écran éteint ; en test (SORA_IDLE_UNIT_MS), pas de vraie extinction DPMS ;
- DockHint : texte tronqué proprement ; messages courts.
Écran de verrouillage : scripts/kvm/share/plasma/shells/org.kde.plasma.desktop (voir DECISIONS.md). Avant, le verrou de KWin plantait faute de modules Plasma, y compris dans l'image preview3 (vérifié en lisant la liste des paquets de l'image, sans la démarrer) : un verrouillage aurait bloqué la session.
xdg-terminal-exec : suit ~/.config/xdg-terminals.list (X-TerminalArgExec), Kotoba sinon.
Musubi (musubi-sora e349e92) : pages Clavier (complétée), Date et heure, Notifications, Applications par défaut, Démarrage automatique.
Kaji : installés mako-notifier, libnotify-bin, libkf6idletime-dev (étape 5), power-profiles-daemon (étape 5).

Tests :
- desktop/check.sh : SORA_POWER_OK, SORA_KEYBOARD_OK (KWin annonce 2 puis 1 disposition ; répétition annoncée aux applications 40/250 puis rétablie), SORA_CLOCK_OK (485 fuseaux ; changement refusé sans autorisation avec message clair ; vrai changement possible avec SORA_CLOCK_TEST=1 et une règle polkit, non lancé), SORA_NOTIFICATIONS_OK (configuration, durée, mode ne pas déranger vérifié par capture), SORA_LOCK_OK (verrou KWin actif, écran Sora affiché, aucun repli). Captures docs/captures/reglages/ ;
- cargo test musubi-gtk 11 (dont démarrage automatique : désactiver/réactiver une entrée système, ajouter/retirer, entrées d'autres bureaux et techniques masquées ; terminal) ; ctest 2/2 ; panel/check.sh et kotoba/check.sh OK ;
- xdg-terminal-exec essayé avec un faux terminal (arguments et X-TerminalArgExec respectés).

Pièges de test rencontrés :
- le KWin imbriqué ne redessine plus après un cycle DPMS (d'où l'extinction simulée) ;
- le verrou marque la session logind de l'appelant (LockedHint) : check.sh la remet à zéro avant et après ;
- signal KConfig : QByteArrayList doit être enregistré pour D-Bus, sinon le signal part vide.

Problème ouvert, à vérifier en VM en priorité : dans le KWin imbriqué, après ouverture puis fermeture de la vue des fenêtres (effet soraoverview), la première notification de mako fige l'affichage (les fenêtres ouvertes ensuite n'apparaissent plus). Reproduit hors du test complet (cage + KWin imbriqué, effet réel), pas sans l'effet ; décharger l'effet après fermeture ne suffit pas dans la reproduction réduite. Peut venir de l'imbrication. Essai VM : Super (vue des fenêtres), Échap, puis notify-send test, puis ouvrir une application.

Non vérifié : déverrouillage réel par mot de passe (le dialogue suit l'écran de secours de kscreenlocker) ; changement de fuseau avec mot de passe ; bascule de disposition au clavier (Méta+Alt+K) ; choix des applications par défaut cliqué ; démarrage automatique au prochain login.


## 16 décembre 2026 — Claude Code, textes sobres

Demande de Getsugah : pas de phrases du type « Que souhaitez-vous régler ? » dans Musubi et les applications. Règle ajoutée à design/DESIGN_SYSTEM.md.
- Musubi (musubi-sora, commit après e349e92) : accueil sans « Bienvenue dans Musubi » ni « Que souhaitez-vous régler ? » ; entrée « Découvrir Musubi » (visite guidée) retirée du menu ; textes des pages Sora raccourcis (énergie, clavier, heure, notifications, applications, démarrage, Bluetooth) ; page Modules raccourcie.
- Shell : grille des applications sans phrase d'aide en bas (seules les erreurs s'affichent), « Aucune application trouvée » ; menu de session : « Les documents non enregistrés seront perdus. ».
Tests : desktop/check.sh complet OK (tous les SORA_*_OK), cargo test musubi-gtk 11 OK.


## 16 décembre 2026 — Claude Code, installation sur un vrai ordinateur

Décision avec Getsugah : premier usage réel sur un disque libre de son PC, par un Debian 13 minimal (installeur Debian, aucun bureau coché, serveur SSH et utilitaires usuels), puis scripts/installer-sora.sh. Pas d'ISO à ce stade.
scripts/installer-sora.sh [--utilisateur NOM] [--nvidia] [--verifier] DOSSIER (musubi_*.deb + sora-session.deb) :
- contrôles (root, trixie, amd64, aucun gestionnaire de connexion actif, réseau), affiche processeur et carte graphique ; --verifier ne modifie rien ;
- dépôts contrib, non-free, non-free-firmware ; micrologiciels (Wi-Fi Intel/Realtek/Atheros/Broadcom, son SOF, AMD), microcode selon le processeur, pilote NVIDIA propriétaire en option (nouveau sinon) ;
- services de bureau (greetd, polkit, udisks2, upower, NetworkManager, bluez, power-profiles-daemon, PipeWire), NTFS/exFAT, Firefox ESR en français, puis Musubi et sora-session avec leurs dépendances ;
- compte : groupes sudo, video, render, audio, plugdev, netdev, bluetooth ; kxkbrc selon /etc/default/keyboard ;
- connexion greetd + agreety vers sora-session, graphical.target ;
- réseau : l'interface déclarée par l'installeur Debian reste active jusqu'au redémarrage (SSH non coupé) ; un service unique (sora-reseau) ne laisse ensuite que lo dans /etc/network/interfaces (copie interfaces.avant-sora) pour que NetworkManager gère tout ;
- relançable ; journal /var/log/sora-installation.log.
Essai : mmdebstrap trixie (variant important, ifupdown avec une interface DHCP, compte testeur), paquets musubi 0.5.3-1 et sora-session 0.1~preview3 construits aujourd'hui : --verifier OK, installation OK, services activés (greetd, NetworkManager, bluetooth, sora-reseau), cible graphique, groupes, écran de verrouillage Sora installé, seconde exécution OK. Non essayé : démarrage réel, matériel, pilote NVIDIA.


## 16 décembre 2026 — Claude Code, instantanés Btrfs (demande de Getsugah)

scripts/sora-instantanes (installé dans /usr/sbin) : preparer, liste, restaurer N, oublier @rootfs-avant-…, premier-demarrage (service sora-instantanes, une fois). installer-sora.sh l'appelle si la racine est en Btrfs sur @rootfs (option --sans-instantanes). Choix et limites : voir DECISIONS.md.
Essai réel sur Kaji (disque Btrfs simulé par un fichier, disposition de l'installeur Debian) :
- @rootfs + mmdebstrap trixie + compte avec un fichier personnel, puis installer-sora.sh complet ;
- résultat : @home créé et ajouté à fstab, configuration Snapper root, instantané « Sora : installation », /var/tmp en sous-volume ;
- redémarrage simulé (@rootfs et @home remontés) : premier-demarrage efface l'ancienne copie de /home et crée la configuration home ; fichier personnel intact ;
- crochet apt de Debian : instantanés pre/post créés à l'installation de figlet (il passe par snapperd, donc D-Bus : un bus système de test a été lancé dans l'essai puis arrêté par son identifiant) ;
- restaurer 2 puis redémarrage simulé : figlet absent, paquets antérieurs présents, liste des instantanés conservée, fichier personnel intact ; oublier supprime l'ancien système avec ses sous-volumes imbriqués ;
- disque d'essai démonté et supprimé.
Non essayé : démarrage réel de GRUB sur un système restauré, disque physique.


## 16 décembre 2026 — Claude Code, shell sur plusieurs écrans (demande de Getsugah)

Matériel cible : deux écrans, 1440p 185 Hz FreeSync et 1080p 165 Hz. Avant : fond, îlots et dock créés une seule fois, donc second écran vide.
Modifications :
- experiments/panel/outputs.h : surfaces par écran. Fond partout ; îlots sur l'écran principal (priorité 1 lue par kscreen-doctor -j) ; dock sur les autres selon secondScreen (dock par défaut, all, none). Reconstruction à l'ajout ou au retrait d'un écran et au changement d'écran principal. Fenêtres surgissantes sur le dernier écran touché par le pointeur ; Zen sur l'écran principal.
- Piège Qt : à sa création, une fenêtre est rattachée à l'écran qui contient le centre de sa géométrie ; une fenêtre vide placée au coin (1440,0) a son centre en 1439, donc sur le premier écran. Correctif : géométrie initiale 2×2 dans l'écran voulu.
- Docks indépendants : windowtracker.h publie rect [x, y, l, h] ; Minato.qml filtre par centre de fenêtre quand il y a plusieurs docks (perScreen).
- Desktop::secondScreen (Minato.conf), clé secondScreen dans org.sora.Settings1 ; Musubi 26e6936 : ligne « Autres écrans » dans la page Écrans (deux écrans ou plus).
- check.sh : nettoyage final qui garde le statut du script. Avant, le mode --screens-test sortait en 1 même après réussite : le statut de la dernière commande du nettoyage remplaçait celui du script.
Essais réels :
- check.sh --screens-test (KWin virtuel, 2 sorties 1440×1000) réussi : surfaces 2 fonds / 1 îlot / 2 docks, chacun sur sa sortie ; fenêtre Hako déplacée sur le second écran → docks 0 et 1 fenêtre ; all → 2 îlots ; none → 1 dock avec la fenêtre ; lanceur ouvert sur Virtual-1 puis Virtual-0 selon l'écran touché ; SORA_SCREENS_OK ; capture docs/captures/ecrans/deux-ecrans.png.
- check.sh complet (un écran) réussi, rc 0, tous les marqueurs dont LOCK, NOTIFICATIONS, NATIVE_ACTIVATE.
- CTest 2/2, panel/check.sh, cargo test musubi-gtk 11 réussis.
Non essayé : vrais écrans, fréquences mixtes, FreeSync, branchement à chaud réel, survol réel à la souris (l'écran touché est simulé par OutputTest.touch).


## 16 décembre 2026 — Claude Code, ISO d'installation Sora (demande de Getsugah)

scripts/iso/construire-iso.sh DEBIAN.iso PAQUETS SORTIE.iso [--essai], preseed.cfg, preseed-essai.cfg (machine virtuelle seulement : tout automatique, efface /dev/vda), fin-installation.sh (late_command). Guide docs/INSTALLATION.md. Paquets : sora-session 0.1~preview4 (nouvelle version), musubi 0.5.3-1 reconstruit depuis 26e6936 (même numéro de version).
ISO de base : debian-13.8.0-amd64-netinst.iso, SHA512 et signature Debian CD vérifiées. Sortie : /var/tmp/sora-iso/sora-preview4.iso (+ .sha256), environ 809 Mo.
Corrections trouvées par les essais :
- installer-sora.sh : la source « deb cdrom: » reste active pendant la commande finale de l'installeur ; apt-get update échouait (code 100). Elle est maintenant commentée.
- installer-sora.sh : sora-reseau.service s'exécutait avant le remontage en écriture de la racine (mv : système en lecture seule) ; ajout de After=local-fs.target systemd-remount-fs.service.
- fin-installation.sh : in-target envoie déjà la sortie au journal de l'installeur (Alt+F4, puis /var/log/installer/syslog) ; pas de journal séparé. Statut d'échec propagé (code 100 vu dans un essai).
- Console série (essai) : le français y est refusé par l'installeur, l'essai passe en anglais ; ISO réelle vérifiée en UEFI : installeur graphique directement en français, première question le clavier.
Essais réels (QEMU/KVM, UEFI OVMF, 6 Go, disque 40 Go) : installation entière sans intervention jusqu'à l'extinction ; au démarrage : greetd sur tty7, connexion → bureau Sora affiché (capture d'écran), / sur @rootfs, /home sur @home, configurations Snapper root et home, instantanés « Sora : installation » et « boot », NetworkManager gère la carte filaire (Wired connection 1), interfaces réduite à lo, SSH actif, aucun service en échec, source cdrom désactivée.
Non essayé : vrai PC, clé USB, choix manuel du disque dans l'installeur graphique, Wi-Fi pendant l'installation, démarrage BIOS (le menu UEFI a été vérifié).


## 16 décembre 2026 — Claude Code, premier essai sur le PC de Getsugah : écrans qui se chevauchent

Constat (ssh getsugah@192.168.1.5, clé ~/.ssh/kaji_to_sora de Kaji) : DP-1 2560×1440 à 0,0 et DP-2 1920×1080 à 2227,0, donc 333 px de chevauchement et îlot visible sur les deux écrans. Cause : passage du 1440p de 115 % à 100 % ; 2227 = 2560 / 1.15, le second écran n'avait pas été déplacé. Corrigé à chaud (kscreen-doctor output.DP-2.position.2560,0).
Correction du code : DisplayOptions::realign() ; Devices::display() replace tous les écrans bord à bord, dans le même ordre, après un changement de définition ou de zoom, et l'annulation des 15 s rétablit aussi les positions. Test unitaire du cas réel dans devices-test (et second écran à gauche). bash experiments/panel/test-devices.sh réussi. CTest : un échec au premier passage (test non identifié), puis 11 passages à 2/2 ; instabilité à surveiller. sora-session passe en 0.1~preview5.
Autres constats : le 1440p n'offre que 180 Hz au maximum par DP (pas 185) ; secondScreen=all choisi par Getsugah ; copier-coller défaillant dans Kura (pas dans Kotoba).


## 16 décembre 2026 — Claude Code, applications ouvertes dans le dock (retour de Getsugah)

Constat sur son PC : le dock reçoit bien les fenêtres (Kotoba sur chaque écran, Kura) mais n'affichait que les épinglées et les icônes fixes. Ajout dans Minato.qml d'une icône par application ouverte non épinglée (6 au plus), après les épinglées ; chaque dock ne montre que celles de son écran ; clic = activer, ou réduire si active. Applications::entryFor (fiche .desktop d'une fenêtre). Indicateurs des icônes fixes Hako et Musubi reliés aux vraies applications. DockLayout.countFor accepte 12 icônes en plus.
Essais : check.sh complet réussi (rc 0, tous les marqueurs) ; --screens-test réussi avec SORA_DOCK_ICONS « avant 6 6 après 6 7 » (Kotoba déplacé sur le second écran). sora-session 0.1~preview6.


## 16 décembre 2026 — Claude Code, décoration Sora absente du paquet (retour de Getsugah)

Constat sur la capture de son PC : barre de titre de Kotoba claire (Breeze) dans une session sombre. Cause : le module org.sora.decoration était facultatif dans package.sh et n'a été mis dans aucun paquet livré (preview4 à preview6, ISO preview4 comprise). package.sh l'exige désormais (SORA_DECORATION_BUILD, ou « aucune » pour un essai). sora-session 0.1~preview7 avec le module et /usr/lib/sora/xdg/kwinrc.
Essais : cmake -S experiments/decoration -B …/deco ; SORA_KOTOBA=<panel> bash experiments/decoration/check.sh …/deco : rc 0, capture de Kotoba avec la barre sombre Sora. Paquet : module et kwinrc présents (dpkg-deb -c). Pas encore vérifié sur le PC de Getsugah.
Kura (Claude Code / Codex) : ces programmes captent la souris et copient par OSC 52, que VTE 0.80 ignore ; copier-coller correct dans un shell simple. Proxy PTY dans Kura proposé, refusé pour le moment (Kotoba suffit).


## 16 décembre 2026 — Claude Code, masquage intelligent du dock (retour de Getsugah : « sans masquage il y a beaucoup de vide »)

Minato.conf autoHide (vrai par défaut), clé autoHide de l'API de session, interrupteur « Masquer automatiquement » dans Musubi 0.5.4 (commit 1b5e8cd de musubi-sora). Dock masqué : zone exclusive 0 au lieu de 84, Minato.qml cache la barre (glissement de 220 ms) quand une fenêtre non réduite de l'écran touche sa zone ; Outputs::shape réduit la région d'entrée à 2 px en bas (QWindow::setMask) ; retour au survol, 600 ms de délai au départ ; visible avec la grille ou le menu de session. Grille des applications : marge basse 92 px quand le dock ne réserve plus de place. Champ reduced (fenêtre réduite) ajouté au snapshot (nom choisi pour garder l'ordre des clés attendu par check.sh). check.sh : scripts KWin chargés sous un nom unique (un même nom rechargé échouait).
Essais : --screens-test rc 0 : SORA_DOCK_HIDE « bas False/False True/True haut False/False False/False » (seul le dock du second écran se cache, masque d'entrée actif), SORA_DOCK_MAXIMIZED bas 1000 (fenêtre agrandie jusqu'au bord). check.sh complet rc 0, tous les marqueurs. cargo test musubi-gtk : 11 réussis. Non essayé : le retour du dock au pointeur (pas de pointeur simulé dans KWin virtuel). sora-session 0.1~preview8 et musubi 0.5.4 copiés sur le PC de Getsugah, pas encore installés.


## 16 décembre 2026 — Claude Code, glisser de Hako vers les autres applications (retour de Getsugah)

Constat : un fichier glissé depuis Hako s'arrêtait au bord de la fenêtre (glisser QML interne seulement). Hako::dragOut : quand le glisser sort de la fenêtre, Hako.qml annule le glisser interne et lance un QDrag système (text/uri-list + texte), exécuté hors du gestionnaire QML ; dragOutDone remet l'état. Le glisser interne entre dossiers est inchangé.
Nouvel outil d'essai sora-pointer (experiments/panel/pointer.cpp, compilé si libei-dev est présent ; libei-dev installé sur Kaji) : pointeur simulé par l'interface EIS de KWin (org.kde.KWin.EIS.RemoteDesktop.connectToEIS), commandes move/down/up/wait sur stdin. Réutilisable pour le retour du dock au pointeur (pas encore fait).
check.sh : essai SORA_DRAG_OUT_OK (note.txt glissé d'une fenêtre Hako vers Kotoba lancé sur « cat > dropped » ; Kotoba reçoit le chemin), fenêtres de l'essai refermées ensuite.
Essais : check.sh complet rc 0, tous les marqueurs dont SORA_DRAG_OUT_OK. CTest : premier passage en échec, test hako cette fois identifié (LastTestsFailed.log : hako), puis 8 passages à 2/2 ; instabilité de hako-test à examiner. sora-session 0.1~preview9 copié sur le PC de Getsugah, pas encore installé.
Question de Getsugah sur les applications KDE du lanceur : kwin-common recommande plasma-desktop et lxqt-policykit dépend de lxqt-session ; l'installation avec les Recommends a tiré environ 850 paquets (Plasma, Discover, KDE Connect, PCManFM-Qt…). Proposé : installer-sora.sh sans Recommends avec liste explicite (à valider en VM), puis nettoyage ciblé simulé sur son PC. En attente de sa réponse.


## 16 décembre 2026 — Claude Code, nettoyage du PC de Getsugah et Steam dans Musubi

Nettoyage : ~/nettoyage-sora.sh écrit sur son PC (apt-get install --autoremove --purge, garde xdg-desktop-portal(-gtk), Spectacle, curseurs Breeze, git, rsync, fwupd, gvfs-fuse, smartmontools, GStreamer good, Blueman ; retire plasma-desktop, plasma-workspace, Discover, KDE Connect, systemsettings, LXQt applications, Zutty, XScreenSaver…). Simulation : 445 paquets ; aucun programme retiré appelé par Sora hors blueman-manager (gardé). Lancé par Getsugah : plasma-desktop retiré, 1324 paquets installés, session Sora en marche, aucun service système en échec. mako.service utilisateur en échec (« Failed to acquire service name ») : Sora lance déjà mako, doublon sans effet, antérieur au nettoyage ; à régler. Reste à faire : installer-sora.sh sans Recommends (liste explicite) et ISO, à valider en VM.
Musubi 0.5.5 (commit 2571b00 de musubi-sora) : Jeux → Installer Steam passe sur Debian par steam-installer (section contrib via le code de kudo/sources.rs, dpkg --add-architecture i386, apt-get update, installation) ; Flatpak conservé ailleurs ; Steam en /usr/games détecté. Essai : chroot mmdebstrap trixie (main seul, /proc /sys /dev montés) : rc 0, sources.list « main contrib », i386, steam-installer et steam-libs-i386 installés, steam.desktop présent, état « Déjà installé ». Premier essai sans /dev monté : échec de passwd propre au chroot. Paquet copié sur le PC, pas encore installé.


## 16 décembre 2026 — Claude Code, essai Sora sur Plasma (sora-plasma)

Demande de Getsugah : comparer Sora à un Plasma scripté façon Sora. Dossier plasma/ (voir plasma/README.md) : thème global org.sora.desktop, couleurs KDE Sora, fond rendu en PNG, logo, Kiosk, paquet sora-plasma 0.1~essai1 (dépend de sora-session pour la décoration, Hako, Kotoba et Musubi).
Essais : chroot /var/tmp/plasma-chroot (mmdebstrap trixie, plasma-desktop sans Recommends) ; cage sans écran + kwin_wayland imbriqué + plasmashell ; captures : fond Sora, panneaux sombres, police Inter, décoration Sora sur Kotoba, menu Kickoff aux couleurs Sora, fenêtre agrandie sous l'îlot. Limites : deux îlots en haut impossibles à aligner (empilement Layer Shell) → menu Sora dans le dock ; masquage du dock non vérifiable ici (PlasmaWindowManagement refusé à plasmashell dans l'environnement d'essai) ; zone de notification vide (pas de services). Sur le PC de Getsugah : installation simulée, 137 paquets sans Recommends ; sora-plasma-essai1.deb copié, rien d'installé.



## 17 décembre 2026 — Claude Code, essai sora-plasma abandonné

Getsugah juge le résultat sur captures : « un mauvais dessin de monsieur patate ». Décision consignée dans docs/DECISIONS.md : Sora reste un shell propre sur KWin. Dossier plasma/ conservé comme trace, sans suite ; sora-plasma-essai1.deb retiré du PC (rien n'y avait été installé). Prochaines tâches : installeur sans Recommends (liste explicite, validation par installation complète en VM), double lancement de mako.


## 17 décembre 2026 — Claude Code, touche Super seule (preview10)

Constat de Getsugah : Super seul sans effet. Cause : rien ne reliait Super à la vue des fenêtres ; seul le clic en haut à gauche l'ouvrait. KWin 6.3 n'a plus de clé [ModifierOnlyShortcuts] dans kwinrc (essayée d'abord, sans effet, vérifié dans les sources v6.3.6) : la touche Meta seule est un raccourci global ordinaire de KGlobalAccel, déclenché au relâchement sans autre touche.
Modifications : launcher.js déclare SoraOverview = « Meta » ; le bureau expose org.sora.Probe /Overview org.sora.Overview.toggle (experiments/panel/main.cpp), qui ouvre la vue ou la ferme si soraoverview est actif (Desktop::toggleOverview, desktop.h) ; sora-pointer accepte press/release meta, a, escape (clavier EIS) ; check.sh : SORA_SUPER_OK (action D-Bus dans les deux sens, Super ouvre, Super referme, Super+A ouvre la grille sans la vue).
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0, tous les marqueurs (ZEN … SUPER, DRAG_OUT, POWER, KEYBOARD, CLOCK, NOTIFICATIONS, LOCK) ; captures super.png (vue des fenêtres) et super-a.png (grille seule) vérifiées. Sur le PC : ~/.config/kglobalshortcutsrc sans Meta seul attribué (aucun conflit). Paquet SORA_DECORATION_BUILD=…/deco bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA …/p10 : sora-session 0.1~preview10, copié sur le PC (~/sora-session-preview10.deb), pas encore installé. Non vérifié : vrai clavier sur le PC.


## 17 décembre 2026 — Claude Code, vue des fenêtres à la GNOME (preview11, preview12)

Demande de Getsugah : « le même effet que GNOME avec la touche Super ».
- Super seul : déclaré dans launcher.js (raccourci KGlobalAccel « Meta ») ; le script lit activeEffects et charge soraoverview s'il n'est pas affiché ; affichée, la vue reçoit Super elle-même (Keys.onReleased) et se referme en animant. L'objet D-Bus /Overview du bureau du commit e5ae0a5 devient org.sora.Overview.shown(bool), appelé par l'effet.
- experiments/overview/contents/ui/main.qml : mode par défaut « mosaïque » : ExpoLayout/ExpoCell de org.kde.kwin.private.effects (placement naturel de KWin, sans les QML Plasma de WindowHeap), partialActivationFactor animé 0→1 (260 ms) puis 1→0 (220 ms) : les fenêtres glissent de leur place réelle ; fond assombri ; titre sous chaque fenêtre, cadre au survol, bouton fermer ; champ « Tapez pour rechercher une application » ; une frappe appelle org.sora.Applications.find(texte) (nouvelle méthode, grille ouverte avec le texte) ; Tab/flèches/Entrée ; clic dans le vide, Échap ou Super ferment. Un écran ne montre que ses fenêtres, son fond, son îlot et son dock (bug multi-écran corrigé, vu sur le PC). L'ancien écran de dispositions devient le mode « Disposer les fenêtres » (bouton, 2 à 4 fenêtres) ; les pilotes d'essai l'activent avec deux fenêtres.
- Dock : Minato le montre pendant la vue (desktop.overview).
- sora-pointer : touches tab et enter.
Essais Kaji : bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0 (SORA_SUPER_OK : Super ouvre, Super referme, bureau informé, frappe « a » → grille ouverte avec « a », Tab+Entrée active, Super+A grille seule) ; --screens-test rc 0 ; experiments/overview/check.sh rc 0 ; captures super.png et super-recherche.png vérifiées.
Essais sur le PC (session ouverte, sans déconnexion) : sora-session 0.1~preview12 et libei1 installés (sudo) ; script sora-launcher rechargé ; Super par sora-pointer : vue ouverte puis refermée ; nouvelle vue chargée sous un identifiant d'essai (KWin garde en cache le QML déjà chargé) : deux écrans corrects, Tab sélectionne. Copie d'essai retirée de ~/.local/share/kwin. Non vérifié sur le PC : dock pendant la vue et frappe vers la grille (le bureau en mémoire est l'ancien ; actif à la prochaine connexion), vrai clavier et souris.


## 17 décembre 2026 — Claude Code, applications KDE aux couleurs de Sora (preview13)

Constat de Getsugah : bulles système, polkit et fenêtres KDE blancs. Sur le PC : aucun kdeglobals (KF6 prend Breeze clair) ; l'agent polkit qui tourne (lxqt-policykit-agent) est sombre (fenêtre affichée par pkcheck --allow-user-interaction sur le processus du bureau, capturée) : le polkit blanc vu par Getsugah venait sans doute de l'agent KDE d'avant le nettoyage.
Modifications : schémas SoraSombre/SoraClair déplacés de plasma/ vers scripts/kvm/share/color-schemes (plasma/build-deb.sh suit) ; paquet : /usr/share/color-schemes/Sora*.colors et /usr/lib/sora/xdg/kdeglobals (Sora sombre, session seulement) ; bureau : followKde (settings.h) écrit les couleurs SoraClair dans ~/.config/kdeglobals en clair et les retire en sombre, au démarrage et à chaque bascule, sans toucher aux autres réglages ni à un schéma non Sora.
Essais : check.sh rc 0, tous les marqueurs ; SORA_THEME_OK vérifie kdeglobals (clair : ColorScheme=SoraClair, [Colors:Window], SingleClick conservé ; sombre : couleurs retirées). PC : sora-session 0.1~preview13 installé ; Spectacle lancé avec l'environnement de la session : interface sombre (capture). Fenêtre polkit de l'essai refermée (closeWindow), Spectacle arrêté. Non vérifié : bascule claire sur le PC (le bureau en mémoire est l'ancien), « bulles système » à préciser.


## 17 décembre 2026 — Claude Code, mako lancé une seule fois (preview14)

Getsugah confirme que les « bulles système » blanches étaient les infobulles (corrigées par kdeglobals, preview13). Décision : les applications KDE installées par l'installeur seront traitées avec la vraie ISO installable.
mako : mako.service (paquet Debian, WantedBy=graphical-session.target) démarrait avec sora-session.target, et start-desktop lançait aussi mako ; le service échouait (« Failed to acquire service name »). start-desktop demande désormais systemctl --user start mako.service et ne lance mako lui-même qu'en cas d'échec.
Essais : bash -n ; paquet sora-session 0.1~preview14 installé sur le PC. Non vérifié : effet réel, à la prochaine connexion de Getsugah (attendu : mako.service actif, un seul processus mako). Le banc check.sh lance son propre mako et ne couvre pas start-desktop.

## 17 décembre 2026 — Claude Code, menu du clic droit dans le dock (preview15)

Demande de Getsugah : avancer sur le cahier des charges (bureaux virtuels laissés de côté) ; choix du point 1, le dock contextuel (docs/EVOLUTIONS.md §8).
Modifications : experiments/panel/dockmenu.h (état du menu partagé entre les docks et la surface du menu ; /DockMenuTest en essai) ; Applications::actionsFor, startAction, isPinned (Desktop Actions par GIO, même environnement de lancement que start) ; main.cpp : surface Layer Shell « sora-dock-menu » plein écran transparente en couche Overlay, clavier exclusif, refermée par la grille, la session, le son, Zen et la vue Super ; experiments/desktop/DockMenu.qml (titre, actions, fenêtres si plusieurs, épingler/retirer, fermer ; flèches/Tab, Entrée, Échap, clic extérieur) ; Minato.qml : un seul gestionnaire de clic droit qui trouve l'icône sous le pointeur (grille, session et fond du dock : réglages Musubi comme avant), dock gardé visible pendant le menu ; actions « Nouvelle fenêtre » et « Téléchargements » (sh -c avec xdg-user-dir) dans org.sora.Hako.desktop ; sora-pointer : rdown/rup (bouton droit) et touche down.
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; ctest 2/2 ; bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0, tous les marqueurs dont SORA_DOCK_MENU_OK (clic droit réel par EIS sur une application d'essai épinglée : actions lues, Entrée lance la première, clic extérieur ferme, flèches puis Entrée retirent du dock ; clic droit sur Hako : actions Nouvelle fenêtre et Téléchargements, fenêtre listée, pas d'épinglage) ; captures menu-dock.png et menu-dock-hako.png vérifiées ; --screens-test rc 0. Un passage intermédiaire a échoué parce que l'essai mesurait le dock avant son rétrécissement : mesure refaite avant chaque clic. Action Téléchargements essayée par GLib (Gio.DesktopAppInfo.launch_action) : la ligne sh -c est bien interprétée ; xdg-user-dir présent sur le PC (~/Téléchargements), absent de Kaji.
PC : sora-session 0.1~preview15 installé (sudo) ; preview14.deb retiré. Session pas encore relancée par Getsugah (mako.service toujours en échec dans la session ouverte avant preview14). Non vérifié sur le PC : le menu lui-même, actif à la prochaine connexion. Firefox ESR de Debian ne déclare aucune action rapide sur le PC (seuls Spectacle et Mousepad en ont).

## 17 décembre 2026 — Claude Code, dispositions depuis la fenêtre (preview16)

Demande de Getsugah : point 2 du cahier des charges, tiling depuis la fenêtre. Décision consignée dans docs/DECISIONS.md (tuilage rapide natif de KWin, raccourcis Super+flèches de KWin conservés).
Constat : Super+← / → / ↑ / ↓ et Super+Page préc. sont déjà actifs sur le PC (raccourcis par défaut de KWin, ~/.config/kglobalshortcutsrc).
Modifications : décoration (soradecoration.cpp/.h, lien Qt6::DBus) : pointeur posé 450 ms sur agrandir → org.sora.Probe /Snap org.sora.Snap.offer, withdraw au départ ou au clic. Shell : experiments/panel/snap.h (offer lance un script KWin éphémère qui renvoie « x y identifiant » de la fenêtre sous le pointeur ; apply(zone) active la fenêtre et appelle slotWindowQuickTile<zone> ou setMaximize ; fermeture différée de 400 ms, keep() quand le pointeur entre dans le menu) ; surface Layer Shell « sora-snap » (Overlay, sans clavier, ancrée en haut à gauche, marges depuis le bord de l'écran sous le pointeur) ; experiments/desktop/SnapMenu.qml (vignettes moitiés, quarts, agrandie ; nom de la zone et raccourci). sora-pointer : touches up, left, right.
Piège KWin trouvé dans le source 6.3.6 (scripting.cpp) : loadScript numérote par scripts.size(), donc après un unloadScript le nouveau script reçoit le numéro (et le chemin /Scripting/Script<n>) d'un script existant ; run sur ce chemin relance l'ancien. snap.h utilise un nom neuf à chaque appel et Scripting.start() ; la fonction script de check.sh appelle aussi start().
Essais : cmake --build ; ctest 2/2 ; check.sh rc 0, tous les marqueurs dont SORA_SNAP_OK (offer → menu sur Kagami, clic simulé sur « Moitié gauche » → 0 56 640 664 ; Super+→ → 640 56 640 664 ; Super+↑ → 640 56 640 304 ; « Agrandir » par le menu → 0 56 1280 664 ; withdraw ferme) ; capture dispositions.png vérifiée ; --screens-test rc 0 ; SORA_POINTER=…/sora-pointer bash experiments/decoration/check.sh …/deco : « offer 1, withdraw 1 » au survol réel du bouton agrandir. Durée maximale de la session d'essai portée de 100 à 150 s (250 avec Wi-Fi/Bluetooth) : le passage précédent était coupé pendant le test du verrouillage. Le test du menu du dock mesure désormais le dock jusqu'à stabilité (échec intermittent vu une fois).
PC : sora-session 0.1~preview16 installé (sudo). Non vérifié sur le PC : tout cela n'agit qu'à la prochaine connexion (décoration chargée par KWin au démarrage). Les applications GTK/libadwaita à décoration propre n'ont pas le menu au survol.

## 17 décembre 2026 — Claude Code, historique du presse-papiers Super+V (preview17)

Demande de Getsugah : point suivant du cahier des charges (docs/EVOLUTIONS.md §8, Super+V). Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/panel/clipboard.h/.cpp (wlr-data-control v2 par QtWaylandClient, protocole copié depuis le source de KWin dans experiments/panel/protocols ; lecture des offres hors du fil principal avec plafond 1 Mio texte / 16 Mio image et 3 s d'inactivité ; texte, image/png, text/uri-list ; x-kde-passwordManagerHint ignoré ; doublons remontés ; 50 non épinglés ; épinglés en JSON 600 ; reprise de la sélection quand elle devient vide ; SIGPIPE ignoré) ; CMakeLists : Qt6::WaylandClient, langage C pour le code du protocole généré par qt6_generate_wayland_protocol_client_sources (sans C, les interfaces n'étaient pas compilées) ; main.cpp : /Clipboard (D-Bus) et surface « sora-clipboard » (Overlay, clavier exclusif, centrée) ; experiments/desktop/ClipboardPanel.qml ; launcher.js : raccourci Meta+V ; sora-pointer : touche v ; paquet : dépendance libqt6waylandclient6. wl-clipboard installé sur Kaji pour les essais seulement (absent du paquet).
Essais : cmake --build ; ctest 2/2 ; check.sh rc 0, tous les marqueurs dont SORA_CLIPBOARD_OK (wl-copy texte ×2, image PNG 40×20, fichier en uri-list ; Super+V par clavier simulé ouvre le panneau ; flèche + Entrée remet l'image : wl-paste --list-types image/png ; copy(id) remet « Premier texte » et le remonte ; wl-copy tué → wl-paste rend encore le texte ; épinglage écrit presse-papiers.json en 600 ; x-kde-passwordManagerHint non retenu ; rien pendant la pause ; clear garde l'épinglé) ; capture presse-papiers.png vérifiée (hauteur ensuite réduite pour ne plus toucher le dock sur un écran de 720 px) ; --screens-test rc 0.
PC : sora-session 0.1~preview17 installé (sudo). Non vérifié sur le PC (actif à la prochaine connexion) ; non essayé : vraies applications GTK/Qt/Firefox comme sources, KeePassXC.

## 17 décembre 2026 — Claude Code, centre de contrôle dans l'îlot (preview18)

Demande de Getsugah : point suivant du cahier des charges (docs/EVOLUTIONS.md §8, îlots en centre de contrôle), à faire pendant son absence. Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/panel/controlcenter.h (org.sora.ControlCenter sur /ControlCenter : open, page « » / wifi / bluetooth / son, état lu par SessionSettings::Request comme Musubi, relecture des appareils toutes les 6 s pendant l'ouverture, recherche Wi-Fi différée après la lecture en cours ; lecture en cours MPRIS par D-Bus avec PropertiesChanged et NameOwnerChanged ; luminosité /sys/class/backlight + logind SetBrightness, SORA_BACKLIGHT_DIR pour les essais ; describe pour les essais) ; status.h : setVolume (seule la dernière position attend, réactive le son), SORA_VOLUME_TEST ; audiodevices.h : état d'ouverture retiré (page Son du centre) ; experiments/desktop/ControlCenter.qml (tuiles, curseurs, profils, carte média, pages Wi-Fi avec mot de passe en ligne, Bluetooth, Son) remplace SoundMenu.qml (supprimé) ; main.cpp : surface « sora-control » plein écran transparente (Overlay, clavier exclusif), fermée par la grille, la session, le menu du dock, Super+V, Zen et la vue Super ; Top.qml : icônes réseau et son ouvrent le centre ; icônes ajoutées à render-icons.py (bluetooth, notifications-disabled, display-brightness, media-*, go-previous, pan-end, power-profile). Banc : fake-mpris (lecteur MPRIS en Python/Gio), fake-wpctl, fake-nmcli (copié dans le PATH le temps de l'essai), faux rétroéclairage ; mesure du dock dans le test du menu du dock : attend aussi le changement de largeur après le retrait (échec vu une fois de plus).
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; ctest 2/2 ; bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA rc 0, tous les marqueurs dont SORA_SOUND_OK (page Son, choix sortie et micro, la grille ferme le centre) et SORA_CONTROL_OK (lecteur MPRIS : titre, artistes, lecture ; PlayPause → en pause, Next → « Ciel clair », commande inconnue refusée, lecteur arrêté → carte retirée ; luminosité 128/255 lue 50 %, réglée à 40 % → 102 écrit ; ne pas déranger → makoctl mode do-not-disturb puis retiré ; clic réel sur l'icône réseau de l'îlot ouvre, clic à côté ferme ; clic réel aux trois quarts du curseur de volume → 78 %, clic sur l'icône → son coupé ; page Wi-Fi : « Maison » enregistré, « Café de la gare » et « Voisins » proches, connexion à « Maison », clic réel sur la tuile Wi-Fi → nmcli radio wifi off ; Échap page Son → principale → fermé) ; --screens-test rc 0 ; captures centre-controle.png, centre-controle-volume.png, centre-controle-wifi.png, centre-controle-wifi-tuile.png, son.png vérifiées. Paquet sora-session 0.1~preview18 (SORA_DECORATION_BUILD=…/deco bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA …/p18).
PC : Wi-Fi présent mais inutilisé (Ethernet branché), Bluetooth hci0, profils performance/équilibré/économie, pas de rétroéclairage (curseur de luminosité absent, normal sur un PC fixe). sora-session 0.1~preview18 installé (sudo), preview17.deb retiré. Non vérifié : sur le PC (actif à la prochaine connexion), vrai Bluetooth (page non affichée sur Kaji, sans adaptateur), mot de passe Wi-Fi saisi au clavier, vrai lecteur (Firefox, mpv), vrai wpctl, logind SetBrightness, thème clair du panneau.

## 17 décembre 2026 — Claude Code, Hoshi, recherche universelle (preview19)

Demande de Getsugah : dernier point du cahier des charges (docs/EVOLUTIONS.md §8, Hoshi), à poursuivre pendant son absence. Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/panel/hoshicalc.h (calculatrice par descente récursive, profondeur bornée, sans moteur JavaScript ; conversions longueur, masse, volume, données, durée, vitesse, température ; affichage français sans séparateur) et hoshi-test.cpp (ctest « hoshi », 30 cas) ; experiments/panel/hoshi.h/.cpp (org.sora.Hoshi sur /Hoshi : toggle, show, close, query, activate, describe ; sections Calcul, Conversion, Applications, Actions et Réglages dès deux lettres, Fichiers dès deux lettres ; fichiers relus en arrière-plan à l'ouverture, au plus une fois par minute, dossier personnel au premier niveau et dossiers XDG usuels sur cinq niveaux, 40 000 entrées au plus ; seconde validation pour se déconnecter, redémarrer, éteindre) ; Applications::match (tri : début du nom, début d'un mot, reste), openUri (application par défaut, hors rôle Layer Shell), find émet findRequested (la frappe dans la vue Super ouvre Hoshi) ; Clipboard::copyText ; Desktop::systemAction (menu de session et Hoshi ; ajout de la veille) ; experiments/desktop/Hoshi.qml (surface « sora-hoshi » plein écran transparente, Overlay, clavier exclusif) ; launcher.js : Meta+Space ; icône system-search ; sora-pointer : toutes les lettres (positions QWERTY) et espace. Objet Hoshi créé avant les vues (détruit après elles : sinon TypeError à la fermeture, relevé par le banc).
Essais : cmake --build ; ctest 3/3 ; check.sh rc 0 (trois passages sur quatre ; l'échec intermittent du menu du dock, déjà vu, est revenu une fois : la largeur du dock reste 463 après le retrait de l'épingle ; une capture echec-menu-hako.png est désormais prise dans ce cas), tous les marqueurs dont SORA_SUPER_OK (frappe dans la vue → Hoshi ouvert avec « a », grille fermée) et SORA_HOSHI_OK (Super+Espace au clavier simulé ouvre ; frappe réelle « fire » → Firefox ESR en tête ; « 2+3*4 » → « = 14 », Entrée → wl-paste rend 14 ; « 10 km en mi » → 6,21371192237 ; « rapport » → Rapport annuel 2026.odt dans ~/Documents ; « feuille » → ~/Documents/Projets ; « wifi » → Connexions ; « sombre » → Passer au thème clair ; « éteindre » : première validation demande confirmation, seconde lance l'action (sans effet hors vraie session) ; aucun résultat pour « zzzqqq » ; Échap ferme) ; --screens-test rc 0 ; captures hoshi-application.png, hoshi-confirmation.png, super-recherche.png vérifiées. Paquet sora-session 0.1~preview19 installé sur le PC (sudo), preview18.deb retiré.
Non vérifié : sur le PC (actif à la prochaine connexion, raccourci compris), ouverture réelle d'un fichier par son application, temps de parcours sur un gros dossier personnel. Connexions Kura non faites (coffre chiffré, interface à ajouter dans Kura).

## 17 décembre 2026 — Infobulles des îlots aux couleurs Sora (preview20)

Retour de Getsugah après reconnexion sur le PC (preview19) : vue Super, menu du dock, dispositions, Super+V, centre de contrôle et Hoshi fonctionnent ; seules les infobulles des boutons de l'îlot (accès rapide) restaient blanches.
Cause : ToolTip attaché du style Basic (fond blanc). Une infobulle en fenêtre propre (popupType Window) est refusée par LayerShellQt (« Cannot attach popup of unknown type ») ; la surface des îlots ne faisait que 56 px, l'infobulle n'avait pas la place en dessous.
Modifications : experiments/desktop/Top.qml (ToolTip propre : fond S.Theme.menu, bordure menuBorder, texte Inter 12, sous le bouton, aligné à droite ; surface portée à 88 px, zone exclusive inchangée à 56 px, masque d'entrée inchangé : la bande ajoutée est transparente et laisse passer les clics) ; experiments/overview/contents/ui/main.qml (topInset = min(hauteur de la surface, 56) pour les dispositions ; vignette des îlots à la hauteur réelle) ; check.sh (hauteur attendue 88, capture infobulle-ilot.png au survol du bouton Zen) ; package.sh preview20.
Essais : cmake --build ; ctest 3/3 ; check.sh rc 0, 21 marqueurs, dispositions toujours à 0,56 (SORA_APPLIED inchangé) ; --screens-test rc 0 ; capture infobulle-ilot.png vérifiée (infobulle sombre, texte lisible, sous l'îlot). sora-session 0.1~preview20 installé sur le PC (sudo apt-get), preview19.deb retiré.
Non vérifié : sur le PC (actif à la prochaine connexion) ; thème clair de l'infobulle (fond blanc du thème clair, texte sombre, non capturé).

## 17 décembre 2026 — Boutons réduire et agrandir des applications GTK (preview21)

Demande de Getsugah : réduire, redimensionner, agrandir sur les fenêtres. La décoration Sora (applications Qt et X11) avait déjà réduire, agrandir, fermer ; les applications GTK à décoration propre (Firefox, Musubi…) suivaient le défaut GNOME, fermer seul (gsettings org.gnome.desktop.wm.preferences button-layout = 'appmenu:close', relevé sur le PC ; portail xdg-desktop-portal-gtk actif).
Modifications : experiments/panel/settings.h (gtkButtons, au démarrage du shell : lecture asynchrone du réglage, remplacé par 'appmenu:minimize,maximize,close' seulement s'il vaut 'appmenu:close' ou ':close' ; un choix personnel est conservé) ; check.sh (contrôle du réglage avant SORA_THEME_OK) ; package.sh preview21.
Essais : cmake --build ; check.sh rc 0, 21 marqueurs, « boutons gtk : 'appmenu:minimize,maximize,close' » ; capture musubi-clair.png : Musubi (GTK4) affiche réduire, agrandir, fermer. sora-session 0.1~preview21 installé sur le PC ; réglage appliqué aussi tout de suite à la session ouverte (gsettings set, relu : 'appmenu:minimize,maximize,close').
Non vérifié : affichage sur le PC (Firefox et Musubi ouverts doivent le prendre à chaud) ; Firefox n'affiche ces boutons que si sa barre de titre est celle de Firefox (« Barre de titre » décochée dans Personnaliser).

## 17 décembre 2026 — Fond d'écran : galerie dans Musubi, dossier Images/Fonds d'écran (preview22)

Demande de Getsugah : choisir le fond d'écran depuis Musubi (dossier caché ou choix de dossier ?). Retenu avec son accord : un dossier visible, Images/Fonds d'écran (dossier XDG des images + « Fonds d'écran »), créé par le shell au démarrage ; galerie de vignettes dans Musubi ; « Ajouter une image… » copie l'image dans ce dossier. Décision consignée dans docs/DECISIONS.md.
Modifications Sora : experiments/panel/settings.h (wallpaperDir, wallpapers : images du dossier par nom, 200 au plus, extensions jpg/jpeg/png/webp/avif/jxl/bmp/gif/tif/tiff ; scenePreviews : vignettes des paysages par XDG_DATA_DIRS sora/wallpapers/*.png ; Request « wallpaper » accepte un chemin d'image lisible, « addWallpaper » copie dans le dossier, nom suffixé « (2) » si un autre fichier porte ce nom, aucune copie si le même fichier, de même taille, y est déjà ; état « read » enrichi de wallpaperDir, wallpapers, scenes) ; scripts/kvm/share/sora/wallpapers/{night,dawn,slate}.png (320×180, rendus de design/maquettes/Landscape.qml par qmltestrunner hors écran) installés dans /usr/share/sora/wallpapers ; check.sh (copie des vignettes, bloc SORA_WALLPAPER_OK, capture musubi-fonds.png) ; package.sh preview22.
Modifications Musubi (dépôt musubi-sora) : crates/musubi-gtk/src/sora.rs (groupe « Fond d’écran » : FlowBox de vignettes 208×117 recadrées au centre, décodées hors du fil de l'interface par gdk-pixbuf, orientation EXIF appliquée, cache par chemin et date ; sélection soulignée ; boutons « Ajouter une image… » (FileDialog filtré image/*, ouvert dans Images) et « Ouvrir le dossier » (FileLauncher) ; ancien menu déroulant et mention de Hako retirés) ; sora.css (wallpaper-tile).
Essais : cmake --build ; cargo build sans avertissement ; cargo test (toutes suites ok) ; check.sh rc 0, 22 marqueurs dont SORA_WALLPAPER_OK (dossier « Fonds d'écran » créé ; ajout de desktop.png copié et choisi ; second ajout sans doublon ; liste triée aube.png, desktop.png ; choix d'une image du dossier par Request ; check.sh refusé avec message, fond inchangé) ; capture musubi-fonds.png vérifiée (trois paysages, images, portrait recadré, sélection). sora-session 0.1~preview22 installé sur le PC (premier essai resté en preview21 : ligne de version décalée, corrigé).
Non vérifié : sur le PC (le shell en cours est l'ancien : la page Bureau de Musubi ne fonctionnera qu'après reconnexion) ; sélecteur de fichiers réel ; « Ouvrir le dossier » réel ; écrans HiDPI (vignettes en 1×).

## 17 décembre 2026 — Incident sur le PC : saisie impossible à l'écran de connexion après déconnexion

Retour de Getsugah : après la déconnexion (pour activer preview22), impossible de taper son identifiant à l'écran de connexion (« que des symboles »), redémarrage forcé, puis erreurs USB au démarrage.
Constat (journalctl -b -1, sudo, sur le PC) : déconnexion normale à 19:43:51 (sora-session.target arrêtée, session PAM fermée) ; agreety relancé sur tty7 ; à 19:43:57 greetd refuse la réponse : « protocol error: invalid type: string "\u{1b}G\u{1b}E\u{1b}T\u{1b}S\u{1b}U\u{1b}G\u{1b}A\u{1b}H\u{1b}" ». Chaque touche arrive précédée d'Échap et en majuscule : la console texte croit Alt enfoncé (et Maj ou Verr. Maj). Cause d'origine non établie (aucun raccourci Alt dans la déconnexion de Sora, qui ferme le shell puis KWin ; une seule occurrence relevée dans le journal), non reproduite.
USB : « usb 1-5: device descriptor read/64, error -110 » au démarrage = clé USB LogiLink « UDisk », lente à répondre, reconnue ensuite (lsusb) ; sans gravité. Journal « uncleanly shut down » : conséquence du redémarrage forcé.
Nouvelle session vérifiée par ssh : preview22 actif, ~/Images/Fonds d'écran créé, vignettes des paysages trouvées dans /usr/share/sora/wallpapers, boutons GTK conservés.
Contournement si cela se reproduit : appuyer puis relâcher chaque Alt et chaque Maj (et vérifier Verr. Maj), ou Ctrl+Alt+F2 puis Ctrl+Alt+F7. Correction durable proposée : écran de connexion graphique à la place d'agreety (en attente de l'accord de Getsugah).

## 17 décembre 2026 — Écran de connexion graphique (sora-greeter, preview23)

Demande de Getsugah après l'incident de saisie à l'écran texte : écran de connexion graphique. Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/greeter/greeter.cpp (sora-greeter : client greetd, protocole JSON longueur native + corps sur GREETD_SOCK ; create_session → réponse au mot de passe → start_session de /usr/bin/sora-session ; erreur d'authentification → cancel_session et « Mot de passe incorrect. » ; messages PAM info/erreur acquittés ; seconde invite (2FA) refusée proprement ; comptes UID 1000–59999 avec shell de connexion ; Redémarrer/Éteindre par logind ; écrans en coordonnées de la fenêtre, carte sur l'écran principal ; code 3 si l'interface ne charge pas) ; Greeter.qml (paysage par écran, heure, date, initiale, nom, flèches si plusieurs comptes, champ identifiant si aucun compte, mot de passe, Se connecter, Redémarrer, Éteindre) ; sora-greeter-session (lanceur greetd : clavier de /etc/default/keyboard, langue de /etc/default/locale, cage -s -m extend, messages dans journalctl -t sora-greeter ; sans code 0, retour à agreety avec une ligne d'explication) ; fake-greetd et check.sh (essai cage sans écran + wtype) ; CMake : cible sora-greeter ; package.sh preview23 (sora-greeter, Greeter.qml, lanceur ; dépendance cage) ; installer-sora.sh (cage, config greetd sur le lanceur) ; docs/INSTALLATION.md.
Essais : cmake --build ; experiments/greeter/check.sh rc 0, SORA_GREETER_OK (mauvais mot de passe : create_session essai, réponse refusée, cancel_session, pas de start_session ; bon mot de passe : start_session ["/usr/bin/sora-session"], code 0 ; comptes nologin ignorés ; capture erreur.png vérifiée). VM (copie jetable /var/tmp/sora-greeter-vm/vm.qcow2 sur /var/tmp/sora-iso/essai.qcow2, UEFI, virtio-vga, preview23 installé par guestfish --network, mot de passe de test) : écran graphique affiché par le vrai greetd ; mauvais mot de passe → Vérification… puis refus ; bon mot de passe → bureau Sora ; déconnexion au clavier par Hoshi → retour à l'écran graphique → reconnexion réussie ; programme retiré → « Écran de connexion graphique indisponible », invite agreety, connexion texte → bureau Sora ; programme remis → chemin normal revérifié avec le lanceur final. Piège relevé : retirer Greeter.qml ne casse pas l'écran, Qt recharge l'interface depuis son cache QML (~_greetd/.cache/sora-greeter/qmlcache).
PC (sudo) : sora-session 0.1~preview23 installé (cage 0.2.0-2 ajouté), /etc/greetd/config.toml remplacé, ancienne configuration gardée dans /etc/greetd/config.toml.agreety ; greetd non redémarré (la session ouverte en dépend) : actif au prochain redémarrage du PC (une simple déconnexion garde la configuration chargée par greetd au démarrage).
ctest : test hako instable, environ 1 échec sur 20 (hako-test.cpp:328, fichier enregistré par l'envoi Hashi), antérieur, sans rapport ; non corrigé.
Non vérifié : sur le PC (deux écrans : la carte va sur l'écran que cage déclare principal, non maîtrisé ; RX 7800 XT ; clavier latin9 réel ; Redémarrer et Éteindre depuis l'écran de connexion).

## 18 décembre 2026 — Transition connexion → bureau et pavé numérique (preview24)

Retour de Getsugah : redémarrage et connexion parfaits ; la transition affiche quelques secondes le terminal ; souhaite le pavé numérique actif à la connexion et dans le bureau.
Constat sur le PC (journal) : fin de l'écran de connexion 07:52:14,5, session prête 07:52:16,3 ; aucun message de KWin dans le journal (ils allaient sur la console tty7, visible pendant ce temps). Le greeter n'avait pas accès au GPU (« amdgpu_cs_ctx_create2 failed (-13) », _greetd hors des groupes video et render ; rendu logiciel).
Modifications : sora-greeter-session (console vidée et curseur masqué avant cage, curseur rendu au repli agreety) ; Greeter.qml (fondu au noir 300 ms à l'ouverture, sortie à 360 ms ; touches du pavé traduites en chiffres quand Verr. Num est éteint, cage ne sachant pas l'allumer) ; scripts/kvm/sora-session (sortie vers systemd-cat -t sora-session si stderr est un terminal) ; package.sh (/usr/lib/sora/xdg/kcminputrc [Keyboard] NumLock=0, preview24) ; installer-sora.sh (usermod -aG video,render _greetd) ; fake-greetd et check.sh (essai du pavé).
Essais : experiments/greeter/check.sh SORA_GREETER_OK (11 touches du pavé, Verr. Num éteint → « 0123456789. ») ; VM (copie jetable, preview24, _greetd dans video/render) : 40 captures à 0,1 s après le mot de passe : fondu, ~1 s de noir complet, bureau ; aucun texte de console ; dans le bureau, pavé seul dans Hoshi : « 12+3 » → « = 15 » (Verr. Num allumé par KWin).
PC (sudo) : preview24 installé, _greetd ajouté à video et render. Actif à la prochaine connexion (greeter et session relus à chaque lancement ; greetd lui-même inchangé).
Non vérifié : sur le PC ; voyant Verr. Num à l'écran de connexion (reste éteint : chiffres traduits par le greeter, limite de cage) ; rendu GPU du greeter sur le PC.

## 18 décembre 2026 — Menus du dock et des îlots : ouverture sans biais (preview25)

Retour de Getsugah : le menu du clic droit du dock et les panneaux des îlots s'ouvrent et se ferment en biais ; garder l'effet, mais plus propre.
Cause : ces surfaces Layer Shell sont plein écran ; KWin 6.3 donne le type « normal » à toute portée (scope) inconnue (sora-control, sora-dock-menu…), et son effet Échelle (/usr/share/kwin/effects/scale, isScaleWindow : normalWindow || dialog) agrandit alors la surface depuis le centre de l'écran : un menu placé en coin glisse en diagonale. Mesuré dans le banc : script KWin → normalWindow true ; rafale de six captures à l'ouverture du centre de contrôle : panneau plus petit et décalé à la première image.
Modification : experiments/panel/main.cpp, portée « utility » (type utilitaire, ni Échelle ni fondu des menus de KWin) pour le centre de contrôle, le menu du dock, les dispositions, le presse-papiers, Hoshi, la grille d'applications, le menu de session et l'infobulle du dock ; anciens noms gardés en commentaire. Zen inchangé (plein écran centré). L'animation de Sora (fondu et glissement vertical de quelques pixels) reste seule. check.sh : rafale ouverture-1..6.png et SORA_POPUP_TYPE (centre de contrôle utilitaire ; seul le fond reste « normal »). package.sh preview25.
Essais : cmake --build ; check.sh rc 0, 22 marqueurs ; captures ouverture-*.png : panneau à sa taille et à sa place dès la première image ; --screens-test rc 0. sora-session 0.1~preview25 installé sur le PC (sudo).
Non vérifié : sur le PC (actif à la prochaine connexion) ; fermeture image par image (même cause, même correction).

## 18 décembre 2026 — Démarrage graphique : thème GRUB et Plymouth (preview26)

Demande de Getsugah : GRUB graphique et Plymouth (puis mako, paquets KDE au strict minimum, outil de capture d'écran avec vidéo). Décision consignée dans docs/DECISIONS.md.
Modifications : experiments/boot/make-assets.sh (génère les images : paysage de nuit 2560×1440 rendu par qmltestrunner puis assombri, logo, cadres arrondis en neuf morceaux ; polices GRUB Inter 20/26 et Inter Light 40 par grub-mkfont, nommées « Sora Regular N », « Sora Light Regular 40 ») ; experiments/boot/grub/sora/theme.txt (logo, « Sora », menu dans une carte, sélection arrondie, « Démarrage dans %d s ») ; experiments/boot/plymouth/sora (module script : dégradé graphite, logo, trois points qui respirent, invite de mot de passe pour disque chiffré, messages) ; experiments/boot/sora-boot-theme (copie le thème dans /boot/grub/themes/sora, /etc/default/grub.d/sora.cfg : GRUB_THEME, GRUB_GFXMODE=auto, GRUB_TIMEOUT_STYLE=menu, GRUB_GFXPAYLOAD_LINUX=keep, ajout de splash ; Plymouth : thème sora, update-initramfs ; greetd après plymouth-quit ; update-grub) ; package.sh (/usr/share/sora/boot, /usr/lib/sora/sora-boot-theme, preview26) ; installer-sora.sh (paquet plymouth, appel de sora-boot-theme).
Essais VM (copie jetable) : apt-get install plymouth + preview26, sora-boot-theme ; image de test installée par console série (GRUB_TERMINAL=serial ajouté par l'installateur Debian, retiré pour l'essai seulement) ; captures toutes les 0,5 s : menu GRUB graphique, Plymouth (logo, points), ~0,5 s de noir, écran de connexion. Premier essai avec « plymouth quit --retain-splash » : greetd démarre mais ne bascule jamais sur sa console, tty1 reste affichée → option retirée. Retouches : sélection centrée (coins de 10 px, GRUB agrandit la sélection de la taille des coins), carte plus basse.
PC (sudo) : apt-get install --no-install-recommends plymouth (24.004.60-5) et preview26 ; sora-boot-theme : thème trouvé par update-grub, Windows Boot Manager toujours détecté (12 entrées), splash ajouté, initramfs avec amdgpu, ses micrologiciels et le thème (128 Mo, sur la partition système). Actif au prochain démarrage.
Non vérifié : sur le PC (GRUB en 2560×1440 sur deux écrans, Plymouth avec amdgpu, passage Plymouth → écran de connexion) ; écran d'extinction (service plymouth-poweroff vu démarré dans la VM, non capturé) ; invite de mot de passe (pas de disque chiffré).

## 18 décembre 2026 — mako lancé une seule fois (preview27)

Constat sur le PC : mako.service en échec (« Failed to acquire service name ») alors qu'un mako tournait, lancé par activation D-Bus (cgroup dbus.service, fichier fr.emersion.mako.service sans SystemdService=) au premier appel de makoctl par le shell, avant que graphical-session.target ne démarre le service.
Correction : scripts/kvm/start-desktop démarre mako.service avant le shell (Type=dbus, rend la main quand le nom est pris) ; mako n'est lancé directement qu'à défaut de service.
Essai VM : preview27 par dpkg, connexion par l'écran graphique (essai/test), bureau affiché ; journal : un seul « Started mako.service », aucune erreur, aucun autre mako.
PC : preview27 installé (apt=0). Effet à la prochaine connexion, non vérifié sur le PC.

## 18 décembre 2026 — Installateur sans paquets « recommandés » (KDE au strict minimum)

Demande de Getsugah : garder le strict minimum de KDE. installer-sora.sh installe maintenant tout avec --no-install-recommends (système, Sora et Musubi, Snapper) ; les recommandés utiles sont repris explicitement et commentés : son des portables (alsa-ucm-conf, alsa-topology-conf), Wi-Fi (wireless-regdb, micrologiciels Intel/MediaTek/Atheros), systemd-cryptsetup, dnsmasq-base (partage de connexion), usb-modeswitch, vidéo accélérée (mesa-va-drivers, mesa-vdpau-drivers ; intel-media-va-driver et firmware-intel-graphics sur Intel), libavcodec61 (vidéo de Firefox), qt6-svg-plugins, qt6-image-formats-plugins, portail xdg-desktop-portal(-gtk), nm-connection-editor, blueman, gvfs-fuse, bluez-obexd, usbmuxd, pkexec, fonts-noto-core, fonts-noto-cjk, hunspell-fr, outils courants (git, rsync, less, fdisk, e2fsprogs, pciutils, usbutils, zstd, fwupd, smartmontools), libfuse2t64, gstreamer1.0-plugins-good ; NVIDIA : + firmware-nvidia-graphics, nvidia-vulkan-icd.
Mesure (mmdebstrap trixie minbase, simulation apt de la liste de l'installateur + musubi 0.5.5 + sora-session preview27) : 1606 paquets avec les recommandés (plasma-desktop, plasma-workspace, Discover, KDE Connect, systemsettings, kinfocenter, khelpcenter, kwalletmanager, drkonqi, partitionmanager, Spectacle, pcmanfm-qt, lximage-qt, qlipper, qps, Zutty, XScreenSaver, kup-backup, plasma-vault…) ; 851 avec la nouvelle liste. KDE restant : kded6, kio6, kwallet6, plasma-desktoptheme (dépendances obligatoires de KWin), sans aucune application.
Essai réel : ISO d'essai (construire-iso.sh … --essai, /var/tmp/sora-iso2), installation automatique complète en VM UEFI (≈6 min, qemu=0) ; démarrage : Plymouth Sora puis écran de connexion graphique ; connexion essai → bureau Sora ; grille des applications : Advanced Network Configuration, Bluetooth Manager, Firefox ESR, Hako, Kotoba, Mousepad, Musubi, Qt6 Settings, Text Editor Settings ; 1046 paquets (système Debian standard compris) ; erreurs du journal : systemd-ssh-generator (vsock, propre à la VM), obexd sans evolution-data-server (carnet d'adresses Bluetooth, sans effet).
Limite relevée : Hako, Kotoba, nm-connection-editor et qt6ct ont une icône générique (Icon=system-file-manager, utilities-terminal… absentes d'Adwaita 48, thème des applications Qt de Sora). Papirus essayé dans la VM : sans effet (le thème choisi reste Adwaita), retiré. Le PC a le même réglage (icon_theme=Adwaita). À traiter : icônes propres à Hako et Kotoba.
Non fait : retirer du PC les paquets KDE restants du premier essai (kde-spectacle, ksshaskpass, polkit-kde-agent-1, breeze…), à faire une fois l'outil de capture de Sora en place.

## 18 décembre 2026 — Outil de capture d'écran et vidéo : sora-capture (preview28)

Demande de Getsugah : un outil de capture aussi simple que celui de GNOME, avec la vidéo. Décision dans docs/DECISIONS.md.
Fonctionnement : Impr. écran (launcher.js, raccourci SoraCapture) appelle org.sora.Capture.Activate ; le programme est lancé par activation D-Bus (/usr/share/dbus-1/services/org.sora.Capture.service). Calque sur chaque écran (layer-shell, portée utility) avec l'image figée de l'écran (KWin ScreenShot2 CaptureScreen, résolution native) ; modes Sélection (tracer, déplacer, poignées aux coins, dimensions en pixels réels, sélection mémorisée), Écran (celui du pointeur), Fenêtre (fenêtre du dessus par défaut, clic pour en choisir une ; liste par org_kde_plasma_window_management) ; bascule photo/vidéo, pointeur inclus ou non ; déclencheur rond (blanc photo, rouge vidéo) ; Entrée capture, Échap ferme ; touches S, E, F, V, P comme GNOME. Photo : ~/Images/Captures d'écran/Capture d'écran du AAAA-MM-JJ hh-mm-ss.png, copiée dans le presse-papiers (wl-copy), notification « Capture d'écran — Copiée dans le presse-papiers », clic → ouverture. Vidéo : zkde_screencast (stream_region ou stream_window) → PipeWire → KPipeWire (H.264 MP4 de préférence, VA-API si disponible ; sinon VP9 ; sinon le premier proposé), ~/Vidéos/Enregistrements d'écran/ ; pastille « ● 0:12 ■ » en haut à droite, clic ou Impr. écran pour arrêter. Accès réservés de KWin déclarés dans org.sora.Capture.desktop (X-KDE-DBUS-Restricted-Interfaces, X-KDE-Wayland-Interfaces).
Fichiers : experiments/capture/{capture.cpp,Capture.qml,Recording.qml,org.sora.Capture.desktop,check.sh} ; experiments/panel/CMakeLists.txt (cible sora-capture si KPipeWire et PlasmaWaylandProtocols, qt6_generate_wayland_protocol_client_sources) ; experiments/desktop/launcher.js ; scripts/kvm/package.sh (programme, QML, fiche, service D-Bus ; Depends wl-clipboard, libkpipewirerecord6 ; preview28). Kaji : libkpipewire-dev et wl-clipboard installés.
Défauts trouvés et corrigés : lecture du tube de ScreenShot2 sans fin (le message D-Bus gardait une copie du descripteur) ; KWin ne répond plus aux captures quand un client se termine pendant la fermeture de son calque → fin différée de 1,2 s, annulée si Impr. écran rouvre ; mode Fenêtre sans cible tant qu'aucun clic (liste reçue après l'ouverture) → fenêtre du dessus par défaut ; fenêtre visée dessinée au-dessus de la barre → barre au premier plan ; encodeur VP8 choisi par défaut → préférence H.264 puis VP9.
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; bash experiments/capture/check.sh /tmp/tmp.gEWF9DZ2oA → SORA_CAPTURE_OK (sélection 640x360 avec image/png au presse-papiers, écran 1280x720 ; une session KWin imbriquée par capture). Limites de l'emboîtement cage+KWin constatées : KWin cesse parfois de répondre aux captures suivantes, vidéo quasi vide (261 octets), mode Fenêtre sans fenêtres ; d'où l'essai réel en VM.
VM (installation de l'ISO d'essai, /var/tmp/sora-iso2/disque.qcow2, preview28 par dpkg, SSH par clé jetable, touches par le moniteur QEMU) : Impr. écran → calque (capture vérifiée), Entrée → PNG 640x400 + image/png au presse-papiers ; écran 1280x800 ; Échap puis Impr. écran immédiat → capture suivante réussie ; fenêtre Mousepad 640x520 (décoration comprise, fenêtre mise en évidence) ; vidéo de sélection H.264 640x400 4,1 s ; vidéo de fenêtre H.264 640x480 3,2 s (arrêt par Impr. écran, pastille vérifiée sur capture) ; ffprobe sur chaque vidéo.
Essai du bureau : bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA, 3 passages avec le nouveau launcher.js : rc 0, 1, 1 (menu de Hako non ouvert) ; 2 passages avec l'ancien launcher.js : rc 0, 1 (session interrompue après SORA_ZEN_WINDOWS_OK) → instabilité préexistante de l'essai, sans lien avec Impr. écran ; à examiner.
PC : preview28 installé (apt=0), kde-spectacle retiré (purge, il occupait Impr. écran). Impr. écran active à la prochaine connexion (launcher.js). Non vérifié sur le PC : capture sur deux écrans 2560×1440, encodage matériel VA-API (mesa-va-drivers présent), notification cliquable avec mako.

## 18 décembre 2026 — Claude Code, jeu d'icônes : planche 1
experiments/icons/make-icons.py génère les SVG (scalable/) : carré arrondi 112 px rx 28 sur 128 (gabarit de l'icône Musubi), dégradé vertical légèrement oblique, reflet en haut, liseré blanc 8 %, symbole blanc avec ombre douce. Six icônes : org.sora.Hako (boîte orange), org.sora.Kotoba (invite ›_ bleu nuit), org.sora.Capture (viseur turquoise), nm-connection-editor (Wi-Fi bleu), blueman (Bluetooth violet), org.xfce.mousepad (page verte). experiments/icons/planche.sh rend la planche (128 et 48 px, fond sombre et clair, police Inter) → experiments/icons/planche.png, envoyée à Getsugah. Correction après premier rendu : Kotoba se fondait dans le fond sombre, éclairci (#4a6382 → #1b2636). Rien d'installé, pas de thème d'icônes encore (en attente de validation du style).

## 18 décembre 2026 — Claude Code, thème d'icônes Sora (preview29)
Planche validée par Getsugah (« nickel »), sauf Réseau : filaire et Wi-Fi à distinguer. nm-connection-editor gère les deux, l'icône montre donc les ondes Wi-Fi à gauche et une prise Ethernet à droite. Ajout de qt6ct (réglettes, gris ardoise).
Thème : make-icons.py <dossier>/scalable/apps --theme écrit /usr/share/icons/Sora (index.theme, Inherits=Adwaita,hicolor, un dossier scalable/apps 16–512) ; alias en liens : system-file-manager → Hako, utilities-terminal → Kotoba, applets-screenshooter → Capture, preferences-system-network → Réseau, preferences-desktop-theme → qt6ct. Fiches Hako, Kotoba et Capture : Icon=org.sora.* (icônes aussi copiées dans hicolor pour les autres thèmes). sora-qt-theme : icon_theme=Sora pour une nouvelle configuration ; configuration existante : icon_theme=Adwaita (ancien défaut) passe à Sora une seule fois (repère ~/.config/sora/icones-sora). package.sh : thème, droits 755/644, preview29.
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; SORA_DECORATION_BUILD=…/deco bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA …/p29. VM (/var/tmp/sora-iso2, preview29 par apt) : à la connexion qt6ct.conf passe à icon_theme=Sora, repère créé ; grille Super+A : les 10 apps ont leur icône (Réseau, Bluetooth, Capture, Hako, Kotoba, Mousepad, Musubi, Qt6 Settings, réglages Mousepad), Firefox inchangé. Capture docs/captures/icones/grille-vm.png. PC : preview29 installé (apt=0), effet à la prochaine connexion, non vérifié.
Limite : les icônes fixes du dock (Glyph.qml, dessinées en QML : Hako dossier bleu, Musubi réglettes turquoise…) ne suivent pas le thème ; Hako et Musubi diffèrent donc entre dock et grille. GTK (gsettings icon-theme) laissé à Adwaita.

## 18 décembre 2026 — Claude Code, îlot : connexion réseau réellement utilisée (preview30)
Demande de Getsugah : savoir si l'on passe par le Wi-Fi ou l'Ethernet quand les deux sont connectés. Défaut trouvé : status.h donnait toujours le Wi-Fi s'il avait une adresse, même quand l'Ethernet (métrique 100 contre 600 chez NetworkManager) portait le trafic. Modification : experiments/panel/status.h, QuickStatus::defaultRoute() lit /proc/net/route (route 00000000, drapeau UP, métrique la plus basse), à défaut /proc/net/ipv6_route ; l'icône et le texte suivent cette interface ; l'autre connexion active est signalée (« Ethernet connecté · Wi-Fi en secours », « Wi-Fi connecté · Ethernet en secours »). Sans route identifiée, le filaire passe avant.
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; petit programme (moc de status.h) : Kaji route=eno1 « Ethernet connecté », PC de Getsugah route=enp10s0 « Ethernet connecté » (Wi-Fi éteint) ; tables simulées : eno1 100 + wlp9s0 600 → eno1, wlp9s0 50 → wlp9s0, IPv6 seule → eno1. Le cas réel « deux connexions actives » n'a pas été essayé (pas de Wi-Fi actif sur le PC ni dans la VM). preview30 installé sur le PC (apt=0), effet à la prochaine connexion.

## 18 décembre 2026 — Claude Code, icônes fixes du dock dans le style du thème (preview31)
Modifications : experiments/icons/make-icons.py (icônes org.sora.Applications — grille de points, ardoise ; org.sora.Kagami — photo, rose ; org.sora.Fude — pinceau à encre sur papier ivoire, symbole sombre ; org.sora.Session — sortie, graphite ; option --dock <dossier> qui copie les six icônes fixes 0..5.svg, Musubi repris de musubi-sora/data/icons) ; experiments/desktop/dock/0..5.svg (générés) ; experiments/desktop/Glyph.qml (Image du SVG au lieu du dessin Canvas, survol : voile blanc 14 % sur le carré arrondi) ; check.sh et package.sh copient dock/ ; preview31.
Essais : package.sh p31 ; VM : dock capturé (docs/captures/icones/dock-vm.png), six icônes affichées. Non vérifié : survol (pointeur relatif de la VM, il n'atteint pas le dock), experiments/desktop/check.sh non relancé. PC : preview31 installé (apt=0), effet à la prochaine connexion.
À signaler : Kagami (Photos) et Fude (Éditeur) du dock ouvrent toujours les fenêtres de maquette de sora-sample (kind 1 et 2), pas de vraies applications.

## 18 décembre 2026 — Claude Code, zone de notification dans l'îlot de droite (preview32, preview33)
Fichiers : experiments/panel/tray.h (TrayWatcher : org.kde.StatusNotifierWatcher sur /StatusNotifierWatcher si le nom est libre, enregistrement par nom de service (KDE) ou par chemin d'objet (Ayatana, service = appelant) ; sinon hôte branché sur le recensement existant ; Tray : propriétés lues par GetAll, relues aux signaux NewIcon/NewStatus/…, retrait à la disparition du service ; image : IconName (fichier, IconThemePath, thème) puis IconPixmap ARGB ordre réseau ; Activate, sinon menu si Activate échoue ou ItemIsMenu ; SecondaryActivate, Scroll ; menu com.canonical.dbusmenu AboutToShow + GetLayout aplati : traits, en-têtes de sous-menu, coche, entrées inactives, entrées masquées omises, Event « clicked » ; icônes masquées : nm-applet et blueman (l'îlot a déjà réseau et Bluetooth ; SORA_TRAY_HIDE pour changer) ; /TrayTest en --selftest) ; main.cpp (Tray, fournisseur d'images « tray » pour les îlots, masque d'entrée recalculé) ; Top.qml (icônes 18 px avant la date, trait de séparation, clic → Activate, clic droit → menu, milieu → SecondaryActivate, molette → Scroll, pastille si NeedsAttention, infobulle titre · texte) ; DockMenu.qml (entry.tray : lignes du menu de l'icône, ouvert sous l'îlot, en-têtes et entrées inactives non sélectionnables, coche) ; experiments/desktop/fake-tray (icône d'essai Python/Gio, mode ayatana, SIGUSR1 → alerte) ; experiments/panel/tray-test.cpp + ctest « tray » (dbus-run-session).
Essais : cmake --build /tmp/tmp.gEWF9DZ2oA ; ctest 4/4 (tray : service, deux icônes, Ayatana, image fff08c32, menu aplati, coche et inactive, Activate et Event reçus, retrait à l'arrêt et après « Quitter »). VM (preview32, tablette USB, sora-pointer + libei1 installé dans la VM) : le shell possède org.kde.StatusNotifierWatcher ; fake-tray affiché dans l'îlot (docs/captures/tray/ilot.png) ; clic droit réel → menu sous l'îlot (menu.png) ; clic sur « Synchroniser » → Event 3 ; clic gauche → Activate (919, 44) ; alerte → pastille et infobulle (attention.png) ; arrêt du programme → icône retirée, îlot resserré. preview33 (trait après un sous-menu, ctest) non relancé en VM.
PC : Kura (Id kura, IconName io.github.getsugah.kura, menu /MenuBar) attend un recensement ; blueman (Id blueman) et nm-applet présents, masqués. preview33 installé (apt=0), effet à la prochaine connexion, non vérifié. Non vérifié : Steam, Discord, icônes Electron, deux écrans (une rangée par îlot, chaque écran).

## 18 décembre 2026 — Claude Code, calendrier sous la date de l'îlot (preview34 → preview36)
Décisions de Getsugah : multi-écrans déjà testé au quotidien, tiling testé rapidement, accessibilité en tout dernier ; ordre des apps : éditeur de texte, photos, archives, logithèque (Flatpak + ajout de sources), moniteur système, calculatrice (docs/APPLICATIONS.md, docs/ROADMAP.md).
Modifications : experiments/desktop/MonthCalendar.qml (jour choisi en toutes lettres et sa fête, mois, flèches, « Aujourd'hui » hors du mois courant, grille lundi→dimanche avec semaines ISO, aujourd'hui en accent, jours fériés de métropole avec pastille — Pâques par l'algorithme de Butcher, Ascension, Pentecôte —, molette et touches PageUp/PageDown/←/→/Origine) ; ControlCenter.qml (page « calendrier », Échap ferme directement) ; controlcenter.h (page autorisée) ; Top.qml (date et heure cliquables, survol, second clic referme) ; render-icons.py (pan-start).
Problème rencontré : nommé Calendar.qml, le composant entrait en conflit dans le shell installé (« Cannot assign to non-existent property width », ControlCenter non chargé, la session quittait aussitôt — VM, preview34, jamais installé sur le PC). Le même fichier se chargeait sans erreur hors du shell ; cause exacte non identifiée, renommé MonthCalendar.qml. Deux défauts corrigés après essai réel : clic sur un jour d'un autre mois (cell.day relu après le changement d'année → décembre 2027 au lieu de janvier 2027) ; ligne du jour férié qui décalait la grille (hauteur réservée).
Essais : rendu hors écran (décembre 2026, mai 2027 : Ascension 6 mai, Pentecôte 17 mai, 53 semaines en 2026) ; chargement de ControlCenter, Top et DockMenu par QQmlComponent (0 erreur) ; VM preview36 avec sora-pointer : clic sur la date → calendrier (docs/captures/calendrier/ouvert.png), 25 → « Noël », 1er janvier → janvier 2027 « Jour de l'an » (feries.png), second clic sur la date → fermé. PC : preview36 installé (apt=0), effet à la prochaine connexion. Non vérifié : clavier dans le calendrier, thème clair.
Leçon : un QML nouveau doit être essayé dans la session installée (VM) avant d'aller sur le PC ; preview33 (zone de notification) avait été essayé en VM en preview32, sans régression.

## 18 décembre 2026 — Claude Code, Fude : éditeur de texte (preview37)
Fait : experiments/fude (textio.h, page.*, fude.*, main.cpp, fude-test.cpp, CMakeLists.txt inclus par experiments/panel), experiments/common/sorapalette.h, scripts/kvm/share/applications/org.sora.Fude.desktop, sora-mimeapps.list (types texte → Fude), desktop.h (launch(2) lance /usr/lib/sora/fude), Minato.qml (app_id org.sora.fude = bouton Fude), package.sh (preview37). Décision dans docs/DECISIONS.md.
Méthode : tests QtTest hors écran d'abord (encodages, aller-retour à l'octet, recherche, indentation, session, surveillance, bascule de thème), captures FUDE_CAPTURE, puis session réelle en VM. Les défauts de thème et d'onglets n'apparaissaient qu'en session ou en bascule directe : chacun a d'abord été reproduit par un test (liveTheme) avant correction.
Commandes utiles : QT_QPA_PLATFORM=offscreen /tmp/tmp.gEWF9DZ2oA/fude/fude-test ; XDG_CONFIG_HOME=<tmp> FUDE_ALONE=1 FUDE_NO_SESSION=1 FUDE_SIZE=1000x640 FUDE_FIND=mot [FUDE_REPLACE=…] FUDE_CAPTURE=x.png QT_QPA_PLATFORM=offscreen fude fichiers… ; en VM, lancer Fude avec DBUS_SESSION_BUS_ADDRESS, XDG_RUNTIME_DIR, WAYLAND_DISPLAY=wayland-0, QT_QPA_PLATFORM=wayland, QT_QPA_PLATFORMTHEME=qt6ct. Piège VM : avec -daemonize, QEMU change de dossier → screendump avec chemin absolu (sinon ancien d.ppm relu).
Résultats et limites : voir STATUS.md (même date). PC : preview37 installé, effet à la prochaine connexion pour le dock ; Fude lui-même est déjà utilisable.

## 18 décembre 2026 — Claude Code, Kagami : visionneuse de photos (preview38)
Fait : experiments/kagami (photos.*, kagami.h, Kagami.qml, main.cpp, kagami-test.cpp, CMakeLists.txt inclus par experiments/panel), pictogrammes ajoutés à ui/Sora/UI/Glyph.qml, fiche et associations, dock (Kagami = launch(1), app_id org.sora.kagami), package.sh preview38, correction de l'attente dans experiments/desktop/hako-test.cpp. Décision dans docs/DECISIONS.md.
Méthode : même démarche que Fude (tests hors écran, captures KAGAMI_CAPTURE, puis session VM avec sora-pointer et touches QEMU). Photos d'essai : paysages Sora en JPEG avec EXIF écrits par un petit programme Exiv2 (scratchpad), portrait par orientation 6, HEIC converti par ImageMagick.
Pièges : QString::arg sur une chaîne contenant un chemin encodé ; QImageReader::text et les clés « Thumb::… » ; QFile::moveToTrash échoue si XDG_DATA_HOME n'existe pas (test : HOME et XDG_DATA_HOME temporaires, jamais la vraie corbeille) ; en VM, `timeout` autour de xdg-open tue l'application ouverte.
Résultats et limites : voir STATUS.md (même date).

## 18 décembre 2026 — Claude Code, Hako : disques et clés USB (preview39)
Fait : experiments/common/volumes.{h,cpp} (lié à la bibliothèque hako et à sora-probe), hako.{h,cpp} (openVolume, ejectVolume, placesPending, filtre des montages système), Hako.qml (clic de montage, bouton Éjecter, glyphe usb), main.cpp du shell (Volumes en mode montage automatique, désactivé avec --selftest), Glyph.qml (usb, eject), hako-test (tri sur la configuration du PC), package.sh preview39.
Méthode VM : disque supplémentaire `-drive if=virtio,format=raw,file=donnees.img` (mkfs.ext4 -L Données sur un fichier) ; clé USB à chaud par le moniteur : `drive_add 0 if=none,id=usbkey,format=raw,file=cle.img` puis `device_add usb-storage,id=key,drive=usbkey,removable=on,bus=xhci.0` (lancer QEMU avec `-device qemu-xhci,id=xhci`), retrait `device_del key`. Image de clé : truncate + mkfs.vfat -n + mcopy.
Pièges : `pkill -f motif` dans une commande ssh tue aussi le shell distant dont la ligne contient le motif (la suite ne s'exécute pas) ; une mise à jour d'emplacements arrivée pendant un calcul était perdue.
Résultats et limites : STATUS.md (même date).

## 18 décembre 2026 — Claude Code, Tsutsumi : archives (preview40)
Fait : experiments/tsutsumi (archive.*, tsutsumi.h, Tsutsumi.qml, main.cpp, tsutsumi-test.cpp, CMakeLists inclus par experiments/panel), ui/Sora/UI Button.qml et TextField.qml, Hako (menu d'archives, importCopy pour les dépôts extérieurs), pictogrammes dans experiments/desktop/symbols (render-icons.py), icône dans experiments/icons/make-icons.py, fiche et associations, package.sh preview40. Kaji : libarchive-dev installé (7zip déjà présent).
Méthode VM : archives d'essai copiées dans ~/Downloads ; clic droit par `rdown`/`rup` de sora-pointer ; fenêtres côte à côte par Meta+Gauche/Droite (`press meta`, `press left`) ; Hako relancé par /usr/lib/sora/hako avec SORA_UI_PATH et QT_QPA_PLATFORMTHEME=qt6ct (sans ce dernier, ses boîtes de dialogue sont sans style).
Pièges : libarchive ne lit ni n'écrit le 7z chiffré (d'où 7-Zip) ; ARCHIVE_EXTRACT_SECURE_NOABSOLUTEPATHS refuse aussi nos propres chemins absolus de destination (on nettoie les noms nous-mêmes) ; QDrag::exec depuis un DragHandler ne part pas sous Wayland (différer avec QTimer::singleShot) ; la DropArea de Hako filtrait sur la clé interne « sora-hako ».
Résultats et limites : STATUS.md (même date).

## 18 décembre 2026 — Claude Code, Hako : transferts avec progression (preview41)
Fait : experiments/desktop/transfers.{h,cpp} (ajoutés à la bibliothèque hako dans experiments/panel/CMakeLists.txt), hako.{h,cpp} (act() envoie copy/move/trash à Transfers::shared(), propriété transfers, couper marqué dans le presse-papiers, refus d'éjecter pendant un transfert), Hako.qml (panneau de transferts au-dessus de la barre d'état, boîte de dialogue aux couleurs Sora), hako-test (bloc SORA_TRANSFERS_OK, attente de la file dans act), package.sh preview41.
Méthode VM : clé FAT32 de 8 Go (truncate + mkfs.vfat -F 32) ; pour simuler une vraie clé lente : `block_set_io_throttle usbkey 20000000 0 0 0 0 0` dans le moniteur QEMU (sans cela la VM copie 2,6 Go en 3 s) ; gros fichiers par head -c /dev/urandom et fallocate.
Pièges : QClipboard::dataChanged arrive aussi après notre propre setMimeData sous Wayland (état local perdu) ; le cache d'écriture du noyau absorbe des centaines de Mo vers une clé (barre fausse, annulation lente) d'où sync_file_range ; Keys ne s'attache pas à un Dialog (le mettre sur le contentItem) ; le composant Label local de Hako s'ancre au centre vertical de son parent (inutilisable comme header).
Résultats et limites : STATUS.md (même date).
Complément : débit ajouté à la ligne de transfert (transfers.cpp, jobs()), vérifié en VM avec la clé bridée.

## 18 décembre 2026 — Claude Code, maquette de Tana
Périmètre validé par Getsugah : installer/supprimer (Debian + Flatpak), sources, plus mises à jour unifiées (notification, correctifs de sécurité automatiques en option), fiche unique quand une application existe dans Debian et Flathub (source recommandée, origine visible), installation des .deb téléchargés, dépôts d'éditeurs via extrepo, liste unique des installées (AppImage comprises), autorisations Flatpak sur la fiche. Écarté : avis et notes, Snap, mises à jour système silencieuses, retour en arrière btrfs (plus tard, Musubi).
Maquette : design/maquettes/tana/Tana.qml (composants Sora UI, données fictives, icônes provisoires en tuiles), rendu `bash design/maquettes/tana/render.sh` → 01-decouvrir … 06-deb.png. Vérifiée à l'œil ; débordements de la fiche corrigés. En attente de l'avis de Getsugah.
Variantes de catégories (même jour) : A = pastilles colorées dans la barre latérale (SidebarItem tint) + page de catégorie à bandeau (07-categorie) ; B = tuiles en dégradé sur Découvrir, barre latérale sans catégories (B1, B2). Pictogrammes game, brush, tool ajoutés à ui/Sora/UI/Glyph.qml.

## 18 décembre 2026 — Claude Code, Tana : logithèque (preview42)
Fait : experiments/tana (voir STATUS.md), ajouté à experiments/panel/CMakeLists.txt ; experiments/icons/make-icons.py (org.sora.Tana) ; scripts/kvm/package.sh (Tana, politique polkit, minuteur, réglage APT, dépendances, preview42), scripts/kvm/sora-session.target (Wants=sora-tana-check.timer), scripts/kvm/sora-mimeapps.list (.deb → Tana), scripts/kvm/share/applications/org.sora.Tana.desktop. Décision dans docs/DECISIONS.md.
Méthode : captures hors écran `TANA_TEST="page:updates" TANA_CAPTURE=x.png QT_QPA_PLATFORM=offscreen tana` (clés page, app, category, filter, search, installedFilter) ; VM : Tana lancé par `systemd-run --user /usr/lib/sora/tana` ; sora-pointer exige `DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/$(id -u)/bus` dans la commande ssh (sans lui, aucun clic n'arrive, sans erreur) et des lignes espacées dans le temps ; `mouse_move` du moniteur QEMU est relatif (inutilisable pour viser) ; frappe par `sendkey` ; mot de passe polkit tapé par sendkey ; mise à jour simulée : paquet sora-essai 1.0 installé, 1.1 dans un dépôt local `deb [trusted=yes] file:/tmp/essai-depot ./` (apt-ftparchive), retiré ensuite.
Pièges : sans Daemon::setHints("interactive=true"), PackageKit refuse au lieu de demander le mot de passe ; filtre « arch » de PackageKit insuffisant ; un processus lancé par un service systemd meurt avec lui ; une ListView invisible ne crée pas ses éléments (contentWidth reste nul) ; deux TapHandler imbriqués reçoivent tous deux le clic ; dans une fonction QML d'un composant, affecter `title = …` peut échouer (« not an lvalue ») → préfixer par l'id.
Résultats et limites : STATUS.md (même date).

## 18 décembre 2026 — Claude Code, maquette de Myaku
Maquette : design/maquettes/myaku/Myaku.qml, rendu `bash design/maquettes/myaku/render.sh` → 01-apercu, 02-applications, 03-processus, 04-materiel, 05-forcer-fermeture.png. Matériel repris du PC de Getsugah (Ryzen 7 7800X3D, 32 Go, RX 7800 XT, SSD EMTEC 960 Go + WD_BLACK SN770 + Samsung 980) ; valeurs et températures fictives. Pictogrammes pulse, apps, procs, chip, temp dessinés dans la maquette (à reporter dans Glyph.qml). Chevauchements corrigés après relecture des images. En attente de l'avis de Getsugah.
Révision (même jour, demande de Getsugah : aperçu trop léger, cases trop grandes) : l'Aperçu devient une liste compacte de ressources à gauche (mini-courbe, valeur) et une fiche détaillée à droite, dans l'esprit de l'onglet Performances de Windows : courbe sur 60 s, cœurs logiques, composition mémoire / mémoire vidéo, six valeurs en direct, caractéristiques (fréquences, caches L1–L3, type, vitesse et emplacements de la mémoire, type de disque, système de fichiers, usure, pilote, Mesa, Vulkan, bus PCIe, adresses réseau). Caractéristiques relevées en lecture seule sur le PC (lscpu, dmidecode, sysfs amdgpu, lspci, ip). Rendus 01a…01e (processeur, mémoire, carte graphique, disque, Ethernet). Piège : un Canvas QML ne se redessine pas quand ses propriétés changent (requestPaint sur chaque changement).
À prévoir pour la vraie application : type et vitesse de la mémoire, emplacements et référence des barrettes viennent de dmidecode (root) ; usure et heures des disques de smartctl/UDisks (droits) → relevé fait une fois par un petit service système, ou affiché seulement si disponible.
Révision 2 (même jour, choix de Getsugah) : page Matériel supprimée (températures et disques déjà dans les fiches de l'Aperçu) ; barre latérale supprimée, onglets Aperçu / Applications / Processus au centre de l'en-tête, filtre à gauche ; choix de la période (1/5/15 min) retiré ; carte graphique en quatre petites courbes (3D, Calcul, Décodage vidéo, Encodage vidéo, petites cases plutôt que courbes superposées, illisibles à faible charge). Rendus 01a…01e, 02, 03, 04-forcer-fermeture.
Faisabilité vérifiée sur le PC : /proc/PID/fdinfo des clients amdgpu donne drm-engine-gfx et drm-engine-compute (ns cumulées) et la mémoire vidéo par processus ; les moteurs vidéo n'apparaissent que lorsqu'ils servent. Sur RDNA3 (VCN 4), décodage et encodage partagent une même file « unifiée » : il est possible que le pilote les compte ensemble (à vérifier en lisant une vidéo) ; dans ce cas, une seule case « Vidéo ».

## 18 décembre 2026 — Claude Code, Myaku : moniteur système (preview43)
Fait : experiments/myaku (parse, rowmodel, monitor, Myaku.qml, main.cpp, myaku-test, myaku-hwinfo), ajouté à experiments/panel/CMakeLists.txt ; experiments/panel/applications.{h,cpp} (moveToAppScope : StartTransientUnit app-sora-ID-PID.scope), desktop.h (Fude/Kagami du dock aussi) ; experiments/desktop/launcher.js (SoraMyaku, Ctrl+Maj+Échap) ; experiments/icons/make-icons.py ; scripts/kvm/share/applications/org.sora.Myaku.desktop ; scripts/kvm/start-desktop (variables transmises à D-Bus/systemd) ; scripts/kvm/package.sh (preview43, service et minuteur sora-hardware-info, drivetemp, postinst). Décision dans docs/DECISIONS.md.
Méthode : captures hors écran `MYAKU_TEST="tab:0|res:gpu" MYAKU_CAPTURE=x.png QT_QPA_PLATFORM=offscreen myaku` (res : cpu, memory, gpu, disk:<dev>, net:<iface> ; select:PID, details:PID ; MYAKU_DELAY en ms) ; coût par fil : comparer /proc/PID/task/*/stat (champs 14+15) à 20 s d'écart, puis `perf record -t <tid> --call-graph dwarf` ; moteurs vidéo : vidéo d'essai `ffmpeg -f lavfi -i testsrc2=size=3840x2160:rate=60 -c:v libx264` puis `ffmpeg -hwaccel vaapi -hwaccel_output_format vaapi -i in.mp4 -c:v hevc_vaapi` en lisant /proc/PID/fdinfo ; VM : Myaku ouvert par `sendkey ctrl-shift-esc`, applications ouvertes par Super+A + frappe + Entrée (le dock est caché sous une fenêtre maximisée).
Pièges : `signals`/`slots` de Qt contre les en-têtes GLib (inclure GIO avant, renommer les champs) ; membre `QThread thread` masque QObject::thread() ; un QTimer membre doit avoir le sampler pour parent pour suivre moveToThread ; waitForFinished bloque la boucle d'événements (le minuteur SIGKILL ne part pas) ; listes imbriquées QVariantList éclatées lettre par lettre en QML (publier des QVariantMap) ; amdgpu affiche 0 MHz au repos profond (GFXOFF : maximum par libdrm) ; un programme activé par D-Bus n'hérite que des variables passées à dbus-update-activation-environment ; plateforme offscreen : QIcon ne cherche que dans :/icons ; /proc/net/tcp coûte cher au noyau (established_get_first), sockstat suffit pour un compte ; `pkill -f` dans ssh tue la commande elle-même (filtrer par ps/awk).
Résultats et limites : STATUS.md (même date).

## 18 décembre 2026 — Claude Code, démarrage et barre de titre (preview44)
Fait : experiments/boot/plymouth/sora/sora.script (centrage multi-écran, variables globales), experiments/boot/sora-boot-theme (loglevel=3, empreinte), scripts/kvm/package.sh (postinst relance le thème si changé, Recommends plymouth-label, preview44), scripts/installer-sora.sh (plymouth-label), experiments/decoration (barre 32 px, boutons 20 px).
Méthode : tester Plymouth sur deux écrans en VM : `-display gtk` sous `Xvfb :57` (sans interface, QEMU n'active qu'une tête virtio), `-device virtio-vga,max_outputs=2,id=gpu`, tailles différentes par `video=Virtual-N:LxH` sur la ligne du noyau, puis dans la VM : `systemctl stop greetd; plymouthd --mode=boot --tty=/dev/tty1; plymouth show-splash`, et depuis l'hôte `screendump f.png -f png gpu 0|1` (le chemin QOM n'est pas accepté, il faut un id). Source Plymouth lue sur gitlab.freedesktop.org (script-lib-sprite.c : GetWidth = plus grand écran, GetX = plus grand décalage ; script-execute.c : variable inconnue créée en local).
Pièges : affecter une variable dans une fonction du langage de Plymouth la crée en local si elle n'existe pas déjà (préfixer global.) ; Image.Text ne rend rien sans plymouth-label ; le thème Plymouth est dans l'initramfs (update-initramfs après chaque changement).
Résultats et limites : STATUS.md (même date).
Saccade au déplacement (même soir) : mesure sur le PC par /tmp/mesure.py (copie dans le scratchpad de la session, à recréer) lancé en root pendant 40 s : événements bruts de la souris (/dev/input/event* « MX Master », clic = type 1 code 272), ftrace drm_vblank_event(_delivered) par crtc (crtc 0 = DP-1, 1 = DP-2), amdgpu_dm_atomic_check_finish/commit_tail_begin, syscalls/sys_exit_ioctl filtré « ret < 0 », pp_dpm_sclk et gpu_busy_percent toutes les 10 ms, tops CPU de kwin_wayland et sora-probe. Liste des fenêtres par écran : script KWin chargé par qdbus6 org.kde.KWin /Scripting loadScript, sortie lue dans journalctl --user. Réglages d'écran à chaud par kscreen-doctor output.DP-1.vrrpolicy.never|automatic, output.DP-1.wcg.disable|enable (remis comme avant). Pièges : `perf trace` n'a rien écrit (ftrace syscalls à la place) ; set_event_pid perdrait les événements vblank (contexte d'interruption).

## 19 décembre 2026 — Claude Code, dock cliquable dans la vue des fenêtres (preview45)
Fait : voir STATUS.md (même date). Méthode VM : la VM avait redémarré (essai Plymouth), /tmp/sora-pointer manquait → recopié depuis /tmp/tmp.gEWF9DZ2oA/sora-pointer (vp.sh échoue sinon sans bruit visible). Piège : KWin.DBusCall (effets QML) envoie des nombres QML avec un type que QtDBus ne fait correspondre ni à int ni à double → passer une chaîne.

## 19 décembre 2026 — Claude Code, maquette de l'agent polkit
Demande de Getsugah : remplacer lxqt-policykit (anglais, style étranger) par un agent Sora. Proposition : agent intégré au shell (comme GNOME Shell), surface au-dessus de tout avec voile, mot de passe transmis à polkit-agent (PolkitQt6-1 Agent::Listener / Session), jamais vérifié par le shell. Maquette design/maquettes/polkit/Polkit.qml, rendu `bash design/maquettes/polkit/render.sh` (icône Tana convertie en PNG par rsvg-convert : pas de module SVG d'images Qt sur Kaji) → 01-demande, 02-erreur, 03-details, 04-comptes, 05-verification. En attente de l'avis de Getsugah.
Retour de Getsugah : pas de ligne de compte quand il n'y a qu'un administrateur (maquette corrigée, champ « Mot de passe de Getsugah »). Implémentation : polkitagent.{h,cpp} (PolkitQt6-1::Agent, libpolkit-qt6-1-dev installé sur Kaji), PolkitDialog.qml, surface polkitView dans main.cpp (Overlay, ancrée partout, clavier exclusif, ferme les autres menus). Pièges rencontrés : variable `unix` (macro du préprocesseur) ; `QVariantList << QVariantList` aplatit la liste (utiliser QVariant(...)) ; `field.forceActiveFocus()` vise le Rectangle de S.TextField, pas le TextInput (utiliser field.input) ; polkit ne donne que polkit.subject-pid et polkit.caller-pid, la commande est lue dans /proc/PID/cmdline de pkexec ; pas de polkit-1.mo français sur Debian. Essais VM (session essai, `systemd-run --user pkexec …`) : voir STATUS. Paquet preview46 installé sur le PC (binaire du paquet vérifié : contient le nouveau texte), effet à la prochaine connexion.

## 19 décembre 2026 — Claude Code, audit Sora UI
Audit en lecture seule : docs/AUDIT-UI.md (architecture de Sora UI, intégration Qt/GTK/portails, éléments KDE visibles, feuille de route P0–P3). Constat principal : color-scheme GTK/portail à « default » sur le PC alors que Sora est sombre (écrit seulement lors d’une bascule). Alt+Tab de KWin non vérifié (la VM ne maintient pas Alt).
P0 (preview47) : bug trouvé en route — `g_settings_set_enum(color-scheme, 2)` donne prefer-light (ordre : default, prefer-dark, prefer-light) → `g_settings_set_string`. « Adwaita-dark » n'existe pas sans gnome-themes-extra-data : thèmes Sora/Sora-sombre créés (import de resource:///org/gtk/libgtk/theme/Adwaita/gtk-contained[-dark].css). Essai VM : Mousepad (GTK3, Wayland) puis Ctrl+O → sélecteur sombre.

P1 étape 1 — source unique : ui/tokens/sora.json + generate.py (+ --check, ctest « tokens »). Conversion des anciens fichiers en gabarits par script, puis comparaison : qt6ct identiques, KDE identiques sauf ForegroundVisited (voulu), Theme.qml mêmes valeurs (vérifié propriété par propriété) + nouveaux jetons. sorapalette.h → SoraTokens::qtPalette (Fude et Kotoba ont désormais exactement la palette des applications Qt tierces : écarts minimes, ex. Button #323843 → #363c47), décoration et configuration mako lues dans soratokens.h. ctest 10/10.

P1 étape 2 — module compilé : ui/Sora/UI/CMakeLists.txt (qt_add_qml_module, greffon unique libsoraui.so, QML précompilé, préfixe :/qt/qml, liste lue dans le qmldir des sources qui reste utilisable par les maquettes). Développement : <build>/qml (SORA_UI_IMPORT_DIR, SORA_UI_DIR des programmes) ; paquet : qmldir + libsoraui.so + soraui.qmltypes, plus de .qml en clair. ctest 10/10 ; VM preview48 : shell et Myaku chargés depuis le module.

P1 étape 3 — style Sora.Controls (ui/Sora/Controls, 25 contrôles sur QtQuick.Templates, repli sur Basic, Sora.UI importé « as UI » pour éviter le conflit de noms Button/Switch/TextField/Label) et Sora UI Gallery (ui/gallery, sora-gallery ; --capture DOSSIER = une image par page et par thème, test ctest « gallery »). Jetons ajoutés : track, knob, tooltip, tooltipText, scrim, dangerSoft ; plus aucune couleur en dur dans Sora.UI et Sora.Controls. Boutons de dialogue : ordre GNOME (action principale à droite) et traductions Qt (experiments/common/soralocale.h). Mesures Gallery (Kaji, offscreen) : prête en ≈ 104 ms, RSS ≈ 90 Mo. Constat accessibilité : texte blanc sur accent = 3,0:1 (AA texte normal = 4,5) → à arbitrer avec Getsugah (couleur d’identité).

Texte sur accent → #13202b (choix de Getsugah). Jetons tintText/dangerText (« onTint » refusé par QML : un nom commençant par « on » + majuscule est pris pour un gestionnaire de signal). Corrigé aussi dans le centre de contrôle (tuiles actives, curseurs → knob), le calendrier (jour courant) et les puces actives de Tana. Vérifié par mesure des pixels dans la VM. preview50 installé sur le PC.

P1 étape 4 — le shell (9 fichiers de experiments/desktop) et Tana importent « Sora.Controls as C » au lieu de QtQuick.Controls.Basic. Corrections du style trouvées en VM : icônes des boutons et menus par IconLabel (QtQuick.Controls.impl), sinon un chemin relatif « symbols/x.png » est résolu depuis le fichier du style (« Cannot open qrc:/qt/qml/Sora/Controls/symbols/… ») ; marge latérale 8 au lieu de 14 pour un Button sans texte (flèche du volume écrasée à 34 px) ; menu à la largeur de son plus large élément (libellé coupé) ; couleurs de texte lues dans la palette (palette.buttonText, windowText, text) avec valeurs Sora par défaut dans le style (palette.X et palette.disabled.X = jetons) : les surcharges du shell (rouge des actions dangereuses de Hako, texte des tuiles) restent prioritaires. Piège : apt-get install d’un .deb de même version ne réinstalle rien → dpkg -i. Vérifié en VM (preview51) : aucun avertissement QML au démarrage, centre de contrôle identique (comparaison de pixels avec la capture précédente), lanceur, Hako et son menu contextuel, Tana. ctest 11/11.

P1 étape 5 — couleurs en dur : remplacées par les jetons quand le sens est clair (voiles → scrim, blanc sur pastille → tintText, avatars et courbes → series, installé → success, avertissement → warning, survol de menu dangereux → dangerSoft, texte sur accent → accentText) ; sinon conservées avec « // fixe : raison » (photo, dessin du dossier, soleil et lune, barre de capture). Test ctest « couleurs » (ui/tokens/lint-colors.py) ; greeter (15) et vue d’ensemble KWin (26) signalés « à migrer » sans échec ; legacy-settings et Panel.qml (sonde) exclus. ctest 12/12. VM preview52 : shell sans avertissement QML, Tana (page catégorie, puces), Myaku (couleurs des courbes identiques). Remarque : le reconfigure CMake affiche des avertissements « qml plugin … will not be linked » pour sora-gallery (import de plugins statiques, sans effet avec Qt partagé).

P1 étape 6 — composants communs : Sora.UI gagne Caption (texte secondaire), Title, PageTitle et AppIcon (image, sinon tuile teintée et initiale). Tana et Myaku ne gardent que des spécialisations d’une ligne (Txt = S.Label en texte brut, Dim = S.Caption…) ; AppIcon de Myaku = S.AppIcon + puce Système. Le Dialog maison de Tana (Rectangle + voile manuel) devient un C.Dialog de Sora.Controls avec la même interface (title, contenu, buttons, open/close) : voile, Échap et animation viennent du style ; le dialogue .deb s’ouvre sur changement de tana.debFile et abandonne le fichier à la fermeture (avant : la liaison visible était cassée par Échap). Les textes de Tana et Myaku passent au rendu de S.Label (NativeRendering, comme le shell). CMake se reconfigure seul quand le qmldir de Sora.UI change. sora-pointer : commande « scroll DY » (molette EIS). Vérifié en VM : Tana (accueil, Sources, deux dialogues, Échap), Myaku (applications, pastille Système), aucun avertissement QML. ctest 12/12.

P1 étape 7 — style Qt Widgets Sora (ui/qtstyle : sorastyle.{h,cpp}, plugin.cpp, demo.cpp). Vérifié en VM preview54 : qt6ct (application tierce) dessiné en Sora et « Sora » proposé dans sa liste ; style=Sora écrit par sora-qt-theme ; Fude (menu arrondi, raccourcis, coche, champ de recherche) et Kotoba (menu contextuel) sans régression. Corrections en route : marge intérieure des champs, listes déroulantes et compteurs (SE_LineEditContents, SC_*EditField) ; sélection des tableaux (PE_PanelItemViewRow ne dessine plus la sélection) ; quadrillage (SH_Table_GridLineColor) ; ligne de base des onglets. Paquet : dossiers en 755 (avant : 775 selon le masque de Kaji, préexistant) et postinst qui retire l’écriture du groupe sur les dossiers Sora déjà installés. ctest 13/13.

P1 étape 8 — GTK (preview55). generate.py gagne le marqueur {{css:jeton}} (#rrggbb ou rgba()) et deux gabarits : gtk3.css.in (→ scripts/kvm/share/themes/Sora{,-sombre}/gtk-3.0/gtk.css) et gtk4.colors.in (→ scripts/kvm/share/gtk-4.0/Sora-{sombre,clair}.css, installés dans /usr/lib/sora/share/gtk-4.0). toolkits.cpp : syncGtk4 écrit ~/.config/gtk-4.0/gtk.css (marque en première ligne, sinon laissé intact). Méthode : CSS d'Adwaita GTK3 extrait par `gresource extract /usr/lib/x86_64-linux-gnu/libgtk-3.so.0 /org/gtk/libgtk/theme/Adwaita/gtk-contained-dark.css`, variables de libadwaita par `gresource extract …/libadwaita-1.so.0 /org/gnome/Adwaita/styles/defaults-dark.css` et base.css. Essais à chaud : copie du gtk.css dans /usr/share/themes de la VM puis relance de Mousepad, Ctrl+O. Pièges : Adwaita GTK3 peint les boutons par background-image (dégradés) → « background-image: none » ajouté à chaque règle de bouton, case, curseur ; GTK 4.18 refuse @media (prefers-color-scheme) (« Unknown @ rule ») → une feuille par variante ; `pkill -f gnome-calculator` dans une commande ssh tue la commande elle-même (motif « [g]nome-calculator » ou pkill -x avec 15 caractères) ; l'icône lune du panneau est le mode Zen, pas le thème (bascule par ~/.config/sora/theme.conf, surveillé par le shell). gnome-calculator installé dans la VM pour l'essai.

### 19 décembre 2026 — Kotoba, nouvel onglet
Base d26a7b0, modifications locales sans commit. Barre visible dès le premier onglet sous le titre KWin, bouton « + » relié à la même action que Ctrl+Maj+T (dossier actif). README mis à jour. `cmake --build /tmp/tmp.gEWF9DZ2oA --target kotoba -j2` réussi, `head -n 27 experiments/kotoba/check.sh | bash -s -- /tmp/tmp.gEWF9DZ2oA` (5 contrôles hors écran OK), `git diff --check` OK. Reste à vérifier manuellement le clic, le focus et le défilement en fenêtre étroite sous Sora. Aucune installation.

Déploiement Kotoba preview56 (19 décembre 2026). Accord de Getsugah pour transférer et installer les changements Sora vérifiés sur son PC. package.sh passé à preview56. Construction directe interrompue (SORA_DECORATION_BUILD absent), reprise du contenu preview55 avec Kotoba recompilé et version actualisée via dpkg-deb --root-owner-group -b. scp vers ~/sora-preview56.deb sur sora, SHA-256 identique. apt-get -s install confirme uniquement sora-session. sudo -n apt-get install exige un mot de passe, PC toujours en preview55. Reste à installer puis vérifier le bouton.

Suite du déploiement — sudo apt-get -y --no-remove install ./sora-preview56.deb réussi après authentification. dpkg-query confirme preview56, SHA-256 du Kotoba installé identique au build. GRUB et initramfs régénérés par le paquet. Session conservée, vérification visuelle à faire dans une nouvelle fenêtre.

19 décembre 2026 — Maquette Musubi, base Sora d26a7b0 sans commit. Lecture de musubi-sora (be7cdfd, PC en 0.5.4-1), sidebar.rs et modules. Prototype dans design/maquettes/musubi (python3 generate.py, Chromium --headless --window-size=1220,820 --screenshot avec fragments #0, #1, #1-0, #2, #5, #recherche). Six rubriques, Outils à part. HTML autonome et six PNG envoyés par scp dans ~/Bureau/Maquettes Musubi sur sora, sha256sum -c 7/7. Données fictives, détails partiels, aucune modification de Musubi. Attendre le retour visuel avant intégration.

19 décembre 2026 — Musubi V2, base d26a7b0 sans commit. design/maquettes/musubi/v2, python3 generate.py (sources musubi-sora 1b5e8cd), 180 entrées à libellés statiques extraites, écrans Sora et commandes conditionnelles complétés manuellement. Accueil avec relevé matériel SSH, raccourcis simulés en un clic et sections avancées. Vérification du modèle avec Node (34 sous-pages, 52 sections référencées dont les renvois Sobi, 7 actions simulées), Chromium hors écran 1280×880, correction des proportions des écrans. HTML, inventaire et 8 PNG transférés par scp dans ~/Bureau/Maquettes Musubi/V2, 10/10 SHA-256 conformes. Maquette uniquement, états simulés, parité dynamique non vérifiée. Étape suivante selon retour visuel, privilégier la détection automatique et garder les modules internes.

19 décembre 2026 — preview57 sur le PC, base d26a7b0, sans commit. Premier port Musubi Qt Quick dans experiments/musubi, Sora.UI et Sora.Controls, accueil matériel local, navigation et recherche, réglages Bureau/dock, notifications et énergie via org.sora.Settings1, préférence Hako via QSettings Sora/Hako singleClick (true par défaut). Nouveau processus Hako nécessaire après mise à jour, sélection Ctrl/Maj et menu contextuel préservés. Menu Options Hako reporté. Minato ouvre l’accueil à la prochaine session. L’ancien exécutable embarqué (0.5.5 distinct du paquet Debian musubi 0.5.4-1) reste accessible par Autres réglages, --module et pages non portées. Aucun changement dans les sources GTK, test Fedora ultérieur.

Build ciblé `cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-sample hako-test -j3`. Premier test Hako en LC_ALL=C.UTF-8 en échec sur le tri des volumes, réussi avec fr_FR.UTF-8, locale fixée pour ce test. `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(hako|musubi-.*)$' -j3 --output-on-failure` 7/7. Captures QT_QPA_PLATFORM=offscreen avec D-Bus sur sora, correction du fond personnalisé et de la hauteur des raccourcis. bash -n scripts/kvm/package.sh et git diff --check OK. Paquet dérivé du contenu preview56 avec les seuls fichiers concernés, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour. Avertissement _apt sur le dossier temporaire privé. dpkg-query preview57, dpkg -V sans écart, six SHA-256 identiques et lancements hors écran des deux programmes installés OK. Aucune interaction simulée, aucune session relancée. Prochaine étape : vérifier clic, glisser et sélection sur le PC, poursuivre le port Qt des connexions et des actions directes sans exposer la gestion des modules.

19 décembre 2026 — preview58 installée sur sora (base d26a7b0, sans commit). Port Qt des connexions dans experiments/musubi/Radios.qml, entrées --sora connections et bluetooth, actualisation asynchrone, Wi-Fi, Ethernet, Bluetooth, confirmation avant oubli, mot de passe masqué, éditeurs avancés. Vérification de l’identité de la cible après relecture côté Musubi et dans Settings1 au prochain démarrage du shell. Lien Bluetooth de ControlCenter mis à jour. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-probe connections-test -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(connections|musubi-.*)$' -j3 --output-on-failure` 9/9. Rendus hors écran sur D-Bus isolé (dbus-run-session -- bash /tmp/fixture58.sh, données fictives et dialogues initialisés dans une copie). bash -n scripts/kvm/package.sh et git diff --check OK. Paquet dérivé de la preview57 via dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seul sora-session mis à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, 5 SHA-256 conformes, deux pages installées lancées hors écran. Wi-Fi actif, Bluetooth éteint comme initialement. Aucune connexion, association ou suppression réelle testée. Shell non redémarré. Prochaine étape proposée : port Qt du son et sélection des sorties.

19 décembre 2026 — preview59 installée sur sora (base d26a7b0, sans commit). Musubi Qt → Appareils → Son, sorties et micros, choix par défaut, volume/gain, sourdine, test paplay ciblé et renommage réversible. Noms par marque, produit et node.nick car pactl renvoie (null) sur ce PC. Préférences ~/.config/Sora/Audio.conf par nom technique PipeWire et prise active, partagées avec le panneau rapide à la prochaine session. Les alias ne modifient pas les autres applications. Réglages avancés via Hibiki GTK.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-audio-test musubi-qt sora-probe -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j3 --output-on-failure` 10/10. pactl simulé et configuration temporaire pour les tests des noms, volume et choix de périphérique. Rendu hors écran et dialogue vérifiés sur le PC, quatre sorties et deux micros visibles. Paquet dérivé de la preview58 avec dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, quatre empreintes conformes, capture installée OK. G933 à 40 % conservé. Pas de lecture sonore, changement audio réel ou reconnexion physique testé. bash -n scripts/kvm/package.sh et git diff --check OK. À vérifier en session : son de test et noms dans le panneau après reconnexion.

19 décembre 2026 — preview60 installée sur sora (base d26a7b0, sans commit). Port Qt de Musubi → Appareils → Écrans. Schéma proportionnel, disposition, écran principal, dock et îlots, résolution et fréquence séparées, échelle, orientation, options VRR/HDR/couleurs selon les capacités. Confirmation au niveau de la fenêtre et décompte du shell. Vérification du connecteur et du mode avant envoi et côté Settings1 à la prochaine session. GTK inchangé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-probe musubi-display-test devices-test -j3`, `bash experiments/panel/test-devices.sh /tmp/tmp.gEWF9DZ2oA` sur deux sorties KWin virtuelles (disposition, priorité et rotation, passage 125 % puis retour automatique 100 % en 15,131 s). Premier rendu QML en échec sur flatMap, remplacé par reduce. `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` 12/12. Dialogue vérifié sur bus isolé. bash -n scripts/kvm/package.sh et git diff --check OK. Paquet dérivé de la preview59 avec dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, quatre empreintes conformes et rendu hors écran vérifié sur le PC. Modes 2 et 55, positions et échelles inchangés. Aucun changement réel d’affichage ni redémarrage de session. Prochaine page envisagée : Clavier et souris.

19 décembre 2026 — preview61 installée sur sora (base d26a7b0, sans commit). Port Qt Clavier et souris via InputSettings.qml. Dispositions, répétition, zone de test, sélecteur de périphérique (interfaces de clavier en fin de liste), vitesse et options selon les capacités. HakoClicks.qml commun aux deux pages pour la préférence singleClick. Vérification des cibles par chemin et nom avant envoi et côté Settings1 à la prochaine session. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt sora-probe musubi-input-test hako-test -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(musubi-.*|hako)$' -j4 --output-on-failure` 15/15. Hors écran sur sora : MX Master 2S, AZERTY et simple clic. Bus isolé : deux dispositions, pavé tactile et double clic via XDG_CONFIG_HOME temporaire dans les deux pages. Paquet dérivé de la preview60, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, cinq SHA-256 conformes et lancements des deux pages installées OK. Aucune modification interactive des périphériques ni redémarrage de session. bash -n scripts/kvm/package.sh et git diff --check OK. Prochaine page envisagée : Date et heure.

19 décembre 2026 — preview62 installée sur sora (base d26a7b0, sans commit). Port Qt Date et heure via DateSettings.qml, horloge locale, NTP, recherche dans les fuseaux de timedate1, aperçu avant application et réglages 12/24 h et secondes partagés avec la barre du haut. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-clock-test -j3`, correction d’un accès au parent encore nul du dialogue, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` 16/16. Conversion hiver/été, jour suivant, décalage fractionnaire, heure sur 12 h et zone inconnue. `dbus-run-session -- bash /tmp/test62.sh` avec copie QML et service fictif : recherche New York et quatre requêtes de réglage vérifiées, sans modifier l’heure du PC. Paquet dérivé de la preview61, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, trois empreintes conformes et rendu installé hors écran OK. Europe/Paris et NTP synchronisé conservés. Authentification Polkit réelle non exercée. bash -n scripts/kvm/package.sh et git diff --check OK. Prochaine page envisagée : Applications par défaut.

19 décembre 2026 — preview63 installée sur sora (base d26a7b0, sans commit). Applications par défaut et Ouverture de session en Qt, ApplicationSettings.qml et xdgsettings.cpp. Associations GIO, prise en compte des fiches Sora sans cache MIME, xdg-terminals.list avec conservation de la liste existante. Démarrage XDG avec recherche, activation, désactivation par copie utilisateur et retrait confirmé des entrées personnelles. GTK intact.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-xdg-test -j3`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` 19/19. Tests XDG isolés (affectations, terminal, entrées utilisateur/système, chemins invalides), rendus hors écran des deux pages et du sélecteur. Paquet dérivé de la preview62, dpkg-deb --root-owner-group -b, SHA-256, apt-get -s puis sudo apt-get -y --no-remove install, seule sora-session mise à jour, avertissement _apt sur le dossier temporaire privé. dpkg -V sans écart, trois empreintes conformes et deux pages installées lancées hors écran. Configuration utilisateur inchangée, pas de reconnexion réelle pour tester le lancement automatique. bash -n scripts/kvm/package.sh et git diff --check OK. Prochaine piste : intégrer les imprimantes et scanners en Qt avec détection et ajout direct.

19 décembre 2026 — Résumé en tête de STATUS.md actualisé jusqu’à la preview63. Relecture de l’état Git et du journal, synthèse des previews 56 à 63, validations, limites et suite. Documentation uniquement, sans compilation ni déploiement.

## 19 décembre 2026 — Tana, clés APT et Steam (preview64)

Base d26a7b0, changements locaux sans commit. Sur le PC, Steam et extrepo déclaraient le même dépôt avec deux chemins Signed-By pour la même clé. Sauvegarde dans `/var/backups/tana-steam.m9luL4`, puis `extrepo disable steam`. Le dépôt HTTPS de Valve reste actif. Succès de `apt-get -o APT::Update::Error-Mode=any update` avec Debian, Steam et Liquorix.

Tana reconnaît steam-stable.list, propose de désactiver le doublon éventuel et affiche les erreurs de rafraîchissement PackageKit. Réactivation par `extrepo update` pour restaurer la clé. Import manuel facultatif via curl et GPG avec URL HTTPS et empreinte complète, lié au dépôt par signed-by. Restauration du fichier et de la clé si la validation locale par `apt-get indextargets` échoue.

- `cmake --build /tmp/tmp.gEWF9DZ2oA --target tana tana-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^tana$' --output-on-failure` réussis (1/1). Syntaxe vérifiée par `bash -n experiments/tana/tana-helper`.
- `bash /tmp/test-tana64` sur copie isolée du helper avec curl et extrepo simulés, APT et GPG réels. Restauration après conflit, rejet des empreintes incorrectes et import d’une clé Debian vérifiés.
- Paquet reconstruit depuis le répertoire de préparation preview63 avec `dpkg-deb --root-owner-group -b`, installé sur le PC via `sudo apt-get -y --no-remove install ./sora-preview64.deb`. SHA-256 de tana, Tana.qml et tana-helper conformes. Capture hors écran `TANA_TEST=page:sources` réussie.
- Reste à tester un ajout manuel réel via l’interface et le rafraîchissement PackageKit associé. Le contrôle local ne vérifie pas la signature distante avant le rafraîchissement.

## 19 décembre 2026 — Cahier des charges des ISO

Base `d26a7b0`, sans nouveau commit. Exclusion des `Recommends` et `Suggests` consignée dans `docs/DECISIONS.md` et `docs/INSTALLATION.md`. Contrôle par `git diff --check` réussi. Aucun script modifié ni ISO construite. À vérifier lors de la prochaine préparation d’ISO.

## 19 décembre 2026 — Musubi Qt, Disques (preview65)

Base d26a7b0, sans commit. Page `--sora kura` reliée à `musubictl show kura --json` en asynchrone. Santé, espace, montage au démarrage, surveillance SMART, TRIM et statistiques. Confirmation avant action et vérification de la cible dans le dernier état lu. GTK conservé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-disk-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (21/21 après correction de la couleur secondaire). Paquet dérivé de preview64 via dpkg-deb, installé sur sora avec apt-get --no-remove. SHA-256 des trois fichiers et rendu hors écran vérifiés. Trois disques visibles, alerte de lecture Samsung signalée à Getsugah. Aucune action sur les disques réels. Tester les opérations en VM, puis poursuivre avec la page Services.

## 19 décembre 2026 — Musubi Qt, Imprimantes et scanners (preview66)

Base d26a7b0, sans commit. Page `--sora inku` via musubictl et recherche d’imprimantes via RunAction/JobEvent de musubid. Gestion CUPS, ajout, imprimante par défaut, page de test, partage, pilotes et détection des scanners. Exécution asynchrone commune avec Kura. GTK conservé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-disk-test musubi-print-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (23/23). Rendus hors écran sur sora et avec deux imprimantes simulées. Paquet dérivé de preview65 via dpkg-deb, installé sur sora avec apt-get --no-remove. SHA-256 des trois fichiers vérifiés. CUPS et outils de numérisation absents sur le PC, laissés à la demande. Reste à valider découverte, installation, impression et détection des scanners sur matériel réel.

## 19 décembre 2026 — Musubi Qt, Services (preview67)

Base d26a7b0, sans commit. Page `--sora services` via musubictl pour le système et `systemctl --user` pour la session. Recherche, filtre par état, actions validées sur le dernier relevé, redémarrage et lancement automatique dans le menu avancé. Confirmation des arrêts, redémarrages et retraits du démarrage.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-service-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (25/25). Capture initiale trop tôt, délai hors écran porté à 2,4 s pour Services. Vues système et session vérifiées sur sora (151 et 61 services en avancé). Paquet dérivé de preview66 via dpkg-deb, installé sur sora avec apt-get --no-remove. SHA-256 et rendu installé vérifiés. Actions testées sur données simulées, aucun service réel modifié. Suite prévue : Hajime (démarrage et noyaux).

## 19 décembre 2026 — Musubi Qt, Hajime (preview68)

Base d26a7b0, sans commit. Page `--sora hajime` via musubictl, onglets Durée, Noyaux, Menu et Journal. Confirmation avant modification. Suppression limitée aux noyaux proposés par le module. Édition libre des paramètres et redémarrage UEFI ponctuel accessibles via GTK.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-boot-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (27/27). Tests ciblés relancés après précision du dialogue os-prober (2/2). Quatre rendus hors écran vérifiés sur sora. Paquet dérivé de preview67 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Aucune modification réelle de GRUB, des noyaux ou du démarrage pendant les essais. À valider en VM. Suite prévue : Sobi (manettes et périphériques).

## 19 décembre 2026 — Musubi Qt, Sobi (preview69)

Base d26a7b0, sans commit. Page `--sora sobi` via musubictl, surveillance de /dev/input pendant la consultation, tests des commandes et vibrations, pilotes Xbox, écrans DDC/CI selon le schéma du module. Liens directs vers Bluetooth, clavier et souris et écrans Qt.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-peripheral-test musubi-boot-test musubi-service-test musubi-disk-test musubi-print-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (29/29). Rendu sur sora sans manette et simulation locale Xbox et écran HDMI. Paquet dérivé de preview68 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Aucun pilote activé. Branchement, vibrations et réglages DDC/CI restent à tester sur matériel réel. Suite prévue : Tsunagu (partage et accès à distance).

## 19 décembre 2026 — Musubi Qt, Tsunagu (preview70)

Base d26a7b0, sans commit. Page `--sora tsunagu` via musubictl, onglets Réseau, Partage et SSH. Adresses, nom de machine, découverte, dossiers mémorisés, Samba, exports NFS et réglages SSH. Mot de passe Samba conservé dans GTK pour éviter de le transmettre en argument de commande.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-sharing-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (31/31). Trois rendus hors écran sur sora, dialogue et partage simulés en local. Paquet dérivé de preview69 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Réglages des services inchangés. Partage réel, accès distant et modification des services à tester en environnement isolé. Suite prévue : Hashi (transfert entre ordinateurs).

## 19 décembre 2026 — Musubi Qt, Hashi (preview71)

Base d26a7b0, sans commit. Page `--sora hashi`, `--module hashi`, `--envoyer` et `--send` en Qt. Module utilisateur musubi-module-hashi en JSON, actions structurées sur l’entrée standard. Association par comparaison de codes, sélection du destinataire, réception, partages en lecture seule et suivi des transferts. Menu Hako existant conservé.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-hashi-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(musubi-.*|hako)$' -j4 --output-on-failure` réussis (34/34). Rendu sur sora avec Hashi désactivé et simulation locale de la sélection et des demandes. Paquet dérivé de preview70 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Aucun fichier envoyé. Association et transfert réels à vérifier sur deux machines. Suite prévue : Kudo (pilotes et micrologiciels).

## 19 décembre 2026 — Musubi Qt, Kudo (preview72)

Base d26a7b0, sans commit. Page `--sora kudo` via musubictl, onglets Matériel, Calcul GPU et Sources. Commandes limitées aux propositions et réglages du module. Confirmation avant installation ou modification des dépôts.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-drivers-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (35/35). Trois rendus hors écran sur sora et simulation locale du dialogue de pilote tiers. Paquet dérivé de preview71 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. État Kudo inchangé, aucune installation de pilote ni vérification OpenCL réelle. Suite prévue : Mamori (santé et entretien).

## 19 décembre 2026 — Musubi Qt, Mamori (preview73)

Base d26a7b0, sans commit. Page `--sora mamori` via musubictl, onglets Santé, Mises à jour, Entretien et Mémoire. Actions validées sur le dernier relevé et le schéma du module. Confirmation des modifications et nettoyages. Avis de redémarrage en attente déjà présent avant installation.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-maintenance-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (37/37). Quatre rendus hors écran sur sora, dialogue de réduction du journal simulé en local. Paquet dérivé de preview72 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. Réglages inchangés. Aucun nettoyage, redémarrage de service ou déploiement de mises à jour via Mamori. Actions réelles à tester en VM. Suite prévue : Kaeru (sauvegarde et restauration).

## 19 décembre 2026 — Musubi Qt, Kaeru (preview74)

Base d26a7b0, sans commit. Page `--sora kaeru` via musubictl, onglets Sauvegarder, Restaurer et Options. Choix du disque ou dossier hors du dossier personnel, planification, progression, copies accessibles individuellement, restauration de la dernière copie et conservation de 3 à 60 versions.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-backup-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (39/39). Rendu sur sora sans destination et trois onglets simulés avec disque USB. Paquet dérivé de preview73 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. État de Kaeru inchangé. Aucune sauvegarde ou restauration réelle, à tester sur données temporaires en VM. Suite prévue : Gaming (Steam, Proton et Vulkan).

## 19 décembre 2026 — Musubi Qt, Gaming (preview75)

Base d26a7b0, sans commit. Page `--sora gaming` via musubictl, onglets Steam et Proton, Vulkan, Performances. Actions limitées aux choix exposés par Gaming. Confirmation avant installation ou suppression. Accès à Sobi et Kudo.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-gaming-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (41/41). Trois rendus hors écran sur sora et simulation locale du dialogue de suppression de GE-Proton. Paquet dérivé de preview74 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement installé vérifiés. État Gaming inchangé. Steam installé mais dossier de compatibilité absent, i386 désactivé et Vulkan non vérifié. Lancement de Steam et modifications réelles non testés. Suite prévue : GameShift (matériel et performances).

## 19 décembre 2026 — Musubi Qt, GameShift (preview76)

Base d26a7b0, sans commit. Page `--sora gameshift` et `--module gameshift` en Qt. Découverte des exécutables et AppImages locales, choix mémorisé et résumé matériel. GameShift conserve sa propre fenêtre. Les 25 entrées principales de Musubi ont une route Qt.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-gameshift-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure` réussis (43/43). Lancement simulé avec exécutable temporaire, détection de l’AppImage dans Téléchargements vérifiée hors écran sur sora sans lancer GameShift. Paquet dérivé de preview75 via dpkg-deb, installé avec apt-get --no-remove. SHA-256 et lancement de la page installée vérifiés. Suite prévue : audit de parité GTK, doublons et harmonisation des pages Qt.

## 19 décembre 2026 — Pause pendant l’audit GTK et Qt, preview77

Base `d26a7b0`, sans nouveau commit. Le PC reste en preview76. Préserver les sources locales non suivies. Dans `experiments/musubi/`, `Navigation.js`, `Musubi.qml` et `main.cpp` gèrent la recherche, les onglets ciblés, le retour et les routes Qt des modules connus. `PageTabs.qml` harmonise les onglets. `hibiki.h` et `Sound.qml` intègrent les options PipeWire. Le bureau permet d’ajouter un fond personnel. Les réglages du clic Hako et de l’horloge ont chacun une page de référence avec des raccourcis depuis les autres pages.

Compilation ciblée avec `cmake --build /tmp/tmp.gEWF9DZ2oA --target musubi-qt musubi-navigation-test -j3`, puis `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^musubi-' -j4 --output-on-failure`. Résultat de 44/44 dans `/tmp/tests77b.log`. Captures hors écran sur sora depuis une copie temporaire, dont une recherche PipeWire simulée. Bureau, notifications, énergie et son avancé contrôlés visuellement. Les actions modifiant le système restent à tester.

Reprendre avec `design/maquettes/musubi/v2/Inventaire.txt` et les pages profiles, history, modules de `../musubi-sora/crates/musubi-gtk/src/pages/`. La page Outils Qt reste à créer. Prévoir un aperçu des profils et une confirmation avant application ou annulation. `musubictl profiles` produit du texte. `musubictl history 100 --json` et `musubictl modules --json` renvoient des tableaux. Respecter les conditions d’annulation de `musubi-core/src/journal.rs` et masquer les modules désactivés dans la navigation. Ajouter À propos avec `musubictl version`. Poursuivre ensuite l’audit Samba et démarrage.

Le script `scripts/kvm/package.sh` prépare la version 77. Aucun .deb 77 construit ni déployé. Si les temporaires existent encore, `/tmp/sora77-stage-path` indique le dossier contenant p77 dérivé de la preview76. Actualiser le binaire et les fichiers QML et JS depuis les sources avant empaquetage. Ne pas réutiliser la copie distante modifiée pour les captures. Relancer les tests, vérifier le paquet et son installation à la reprise.

## 19 décembre 2026 — Claude Code, Musubi Qt, Outils (preview77)

Commits : `de432f8` (travail de Codex), puis la page Outils. `Tools` lit à la suite `musubictl modules --json`, `history 100 --json`, `profiles` (texte, analysé par `parseProfiles`) et `version` ; ces lectures se font aussi à l’ouverture de Musubi pour masquer les modules absents. Une action n’est lancée que si le dernier relevé l’autorise ; l’annulation suit `HistoryEntry::undoable`. La page Son reste visible même si Hibiki est masqué.

Essai en VM : lancer Musubi par `systemd-run --user -E WAYLAND_DISPLAY=wayland-0 -E QT_QPA_PLATFORM=wayland /usr/lib/sora/musubi --sora modules`. Lancé directement par SSH, il n’appartient pas à la session et polkit refuse sans demander le mot de passe. Dans une commande SSH, `pkill -x musubi`, jamais `pkill -f` (il tue la commande elle-même). La VM est en anglais : le texte polkit y apparaît en anglais, la traduction française existe dans le fichier d’actions.

Installé sur le PC par apt-get --no-remove, session non redémarrée. Suite : parité GTK (mot de passe Samba, options de démarrage), puis greeter et vue d’ensemble KWin sur les jetons.

## 19 décembre 2026 — Claude Code, boutons latéraux de la souris (preview78)

NavButtons : MouseArea au-dessus du contenu (z 1000) qui n’accepte que Qt.BackButton et Qt.ForwardButton ; clics ordinaires, molette et survol passent dessous. Les dialogues de Sora.Controls sont dans l’overlay, donc au-dessus. Nouvelle application à pages : ajouter `S.NavButtons { onBack: …; onForward: … }` à la racine. sora-pointer gagne `side back|forward`. Essais : application lancée par systemd-run --user, capture avant, après retour, après suivant. ctest 62/62, paquet preview78 installé sur la VM et le PC.

## 19 décembre 2026 — Claude Code, partage iPhone → PC

Configuration faite sur le PC seulement (voir STATUS.md), aucun code modifié. Essais par smbclient depuis Kaji (installé pour l’occasion). Suite possible : page Partage de Musubi avec mot de passe, écriture et réseau local seulement ; décision ISO proposée et non encore validée : installateur Debian conservé, sous-volumes Btrfs créés par un script après le formatage.

## 19 décembre 2026 — Claude Code, ISO habillée et sous-volumes (preview80)

Résultats et limites dans STATUS.md, choix dans docs/DECISIONS.md, guide dans docs/INSTALLATION.md.

    bash ../musubi-sora/packaging/build-packages.sh deb
    SORA_DECORATION_BUILD=… bash scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA SORTIE
    scripts/iso/construire-iso.sh debian-13.8.0-amd64-netinst.iso PAQUETS sora.iso [--essai]

Banc d'essai : /var/tmp/sora-iso3 (cap.sh capture et touches, n.sh SSH, gui.sh VM Secure Boot, controle.sh contrôles du système installé).

Pièges : dans l'initrd, /lib et /bin sont des liens, toujours ajouter les fichiers sous usr/. GRUB prend la dernière police chargée pour gfxterm : charger celles du thème après. tasksel force les recommandés quoi que dise le preseed. f_fsid de statvfs diffère d'un sous-volume Btrfs à l'autre. Console série : pas de français, d'où les noms de dossiers anglais de l'essai automatique.

Suite : essai sur une vraie machine, puis installation hors connexion éventuelle.

## 19 décembre 2026 — Claude Code, Ventoy (preview80-2)

scripts/iso/sora-disques, appelé par preseed partman/early_command. Vérifier dans /var/log/installer/syslog : « sora-disques: /dev/… : support d'installation, écarté ». Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, dépôt APT maison

Lecture seule : configuration Compose et nginx, scripts, aptly repo list, aptly publish list. Aucune modification du serveur. Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, dépôt APT Sora

`scripts/depot/creer.sh`, puis `scripts/depot/publier.sh /var/tmp/sora-iso3/paquets/*.deb`, puis `configurer.sh` dans l'ancienne machine virtuelle (port 2222). Résultats et limites dans STATUS.md.

## 19 décembre 2026 — Claude Code, PC branché sur le dépôt

Simulation `apt-get -s` relue avant la mise à jour réelle. Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, preview81

Fichiers : DockHint.qml, Minato.qml, panel/desktop.h, panel/main.cpp. Paquet : /tmp/claude-1001/s/393867533734/p81/sora-session.deb, à publier avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, preview81 publiée

`scripts/depot/publier.sh` avec le paquet preview81. Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, preview82

Fichiers : ui/qtstyle/sorastyle.cpp, experiments/kotoba/kotoba.cpp. Paquet : /tmp/claude-1001/s/393867533734/p82/sora-session.deb. Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, preview83

Fichiers : Minato.qml, panel/applications.cpp, panel/desktop.h, panel/main.cpp, overview (main.qml, DockLayout.js). Publiée avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, Kura et g933ctl

`scripts/depot/publier.sh` accepte aussi kura et g933ctl. Kura est construit dans ../kura/.claude/worktrees/kura-v0.1. Détails dans STATUS.md.

## 19 décembre 2026 — Claude Code, outils sur le dépôt

`scripts/depot/publier.sh` accepte aussi gameshift, coolerdisplay et rkclock. Leurs paquets viennent de ../gameshift/dist, ../coolerdisplay-livraisons et ../rkclock-livraisons. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, preview84

Fichiers : experiments/tana (catalogue, catalog.cpp, tana.cpp, Tana.qml), scripts/kvm/package.sh. Publiée avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, preview85

Fichiers : experiments/tana (catalog, tana, Tana.qml). Clés de page « origin:sora », « origin:flathub », « origin:debian ». Publiée avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, preview86

Fichiers : experiments/capture (capture.cpp, Capture.qml, check.sh), scripts/kvm/package.sh. Commande : `bash experiments/capture/check.sh RÉPERTOIRE_DE_COMPILATION`. Publiée avec `scripts/depot/publier.sh`. Reste à confirmer sur les deux écrans du PC. Détails dans STATUS.md.

## 20 décembre 2026 — Shinka

Publication par scripts/depot/publier.sh de shinka, shinka-cli et shinka-server 0.6.0-1 et shinka-engine 13530-1. Signature, SHA-256, installation APT Debian 13 en conteneur, shinka engine et shinka-ui --check validés. Fiche Tana préparée pour la prochaine publication de sora-session.

## 20 décembre 2026 — Claude Code, preview87

Fichiers : experiments/tana/catalogue (sora.xml, icons/shinka.png), scripts/depot/publier.sh, docs/DEPOT.md, scripts/kvm/package.sh. Publiée avec `scripts/depot/publier.sh`. Le dépôt Git ../Shinka n'a encore aucun commit. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.7.0

Dans ../Shinka : `bash packaging/build.sh` après un commit (date des paquets), essais décrits dans TESTING.md. Publiée avec `scripts/depot/publier.sh`. Catalogue à actualiser avec `catalogue/generer.py`. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.8.0

Fichiers : ../Shinka/ui (discussions.h, ChatPage.qml, main.cpp), essai `bash tests/discussions.sh`. Publiée avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.9.0

Fichiers : ../Shinka/ui (files.h, web.h, ChatPage.qml, main.cpp), src/server.rs, src/engine.rs. Essais : `bash tests/files.sh`, `bash tests/web.sh --live`. Les limites d'accès sont dans le code, pas dans la consigne du modèle : voir ../Shinka/ARCHITECTURE.md avant d'ajouter un outil. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.10.0

Fichiers : ../Shinka/ui (Main, ChatPage, ModelsPage, SettingsPanel, TunePage, main.cpp), src/optimizer.rs, src/server.rs. Tests complets : mettre ~/.cache/shinka-test/bin dans PATH et LD_LIBRARY_PATH, SHINKA_TEST_MODEL sur ~/.cache/shinka-test/stories.gguf, puis `cargo test --locked -- --include-ignored --skip split_moe --skip header_samples` et `bash tests/api.sh`. Sans ce PATH, trois tests échouent faute de llama-completion. Publiée avec `scripts/depot/publier.sh`. Modèles d'essai supprimés. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.11.0

Fichiers : ../Shinka/src (optimizer.rs, placement.rs), ui (main.cpp, SettingsPanel.qml). Mémoire du modèle : /proc/PID/fdinfo (drm-memory-vram) et VmRSS de llama-server. Pour essayer l'agrandissement sur une carte déjà pleine, abaisser le « / 10 * 9 » de free_bytes dans une copie. Publiée avec `scripts/depot/publier.sh`. Modèles d'essai supprimés. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, GameShift sur le dépôt et GitHub

Construction publique depuis ../gameshift-github-distribution : RUSTFLAGS et PKG_CONFIG de docs/PUBLIC_BUILD.md, puis `packaging/build_deb.py --revision 2`. La publication GitHub part de .github/workflows à l'envoi de main et de l'étiquette. Nom du fichier sans « ~ », que GitHub remplace. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.12.0

Fichiers : ../Shinka/src/placement.rs (split), src/storage.rs, ui (Gauge.qml, SettingsPanel.qml). La répartition compte le poids des couches seulement, pas les tables consultées. Publiée avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.12.1

Fichier : ../Shinka/ui/ChatPage.qml. Une ListView impose x à ses éléments : centrer par une marge intérieure. Publiée avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, preview88

Fichiers : experiments/desktop (Minato.qml, DockGlyph.qml, check.sh), scripts/kvm/package.sh. En QML, ne pas lire `Screen` dans un `Connections` : il donne l'écran principal. Essai : `SORA_MUSUBI_BIN=../musubi-sora/target/debug/musubi bash experiments/desktop/check.sh BUILD --screens-test`. Publiée avec `scripts/depot/publier.sh`. Détails dans STATUS.md.

## 20 décembre 2026 — Claude Code, Shinka 0.13.0

Fichiers : ../Shinka/src/tuning.rs, src/server.rs, ui (EngineSettings, Choice, SettingsPanel, ChatPage, Main). Publiée avec `scripts/depot/publier.sh`. Mesures et limites dans STATUS.md.

## 21 décembre 2026 — Claude Code, Shinka sur GitHub

À la demande de Getsugah : dépôt public https://github.com/getsugah/Shinka créé avec `gh repo create --public --source . --push`. Seule la branche main, au commit 1feb2e7, est en ligne. Avant l envoi, l historique a été vérifié : aucun mot de passe, aucune clé, aucun e-mail réel. Le projet n a pas de licence. Les 48 fichiers modifiés et non enregistrés sur Kaji ne sont pas en ligne. Copie de travail aussi envoyée sur le PC, dans ~/Dev/Shinka.

## 21 décembre 2026 — Claude Code, Shinka 0.18.0 publiée

Travail de Codex (0.14.0 à 0.18.0) enregistré tel quel, puis envoyé sur le dépôt APT et sur GitHub. Vérifié : clippy, cargo 30 + 9, api, discussions, files, memory-chat, web, memory.py, yume.py. Essai en machine virtuelle sans relecture du résultat, à la demande de Getsugah, qui teste lui-même. Les tests « live », browser.py et le moteur Shikō n ont pas été lancés.

## 21 décembre 2026 — À FAIRE dans Shinka (demande de Getsugah, après la remise à zéro du quota)

1. Barre de droite tronquée : les valeurs des réglages du moteur et de la vitesse sont coupées (« Compa », « 72 toke », « Processeur 3 »). Capture de Getsugah avec Qwen4 IQ4_XS.
2. Compactage : il échoue quand le contexte est presque plein (15,0 sur 16k). Le déclencher plus tôt, vers 75 %, pour laisser la place au résumé.
3. Budget d outils automatique : continuer tant que le travail avance, ne s arrêter que sur une boucle, un contexte presque plein ou un plafond de sécurité élevé ; nombre d outils utilisés affiché discrètement. Pas de profils.
Le moteur arrêté sur la capture n est pas un défaut : Getsugah l a coupé.

## 22 décembre 2026 — Claude Code, Shinka 0.18.1

Corrections 1 et 2 de la liste du 21 : `ui/Choice.qml` abrège le libellé et la valeur (150 px au plus) au lieu de déborder ; `ui/ChatPage.qml` compacte aussi dès que le contexte est rempli aux 3/4. Vérifié : `shinka-ui --check` hors écran, sans avertissement (une première version provoquait « recursive rearrange », corrigée). Non vérifié à l écran ni avec un vrai modèle : Getsugah teste. Publiée sur APT et GitHub. Reste : budget d outils automatique, tirage de Qwen sans réflexion.

## 22 décembre 2026 — Claude Code, Shinka 0.18.2

Retour de Getsugah : la barre de défilement recouvrait les valeurs. Barre de droite passée de 268 à 300 px (`ui/ChatPage.qml`), `rightPadding: 12` sur le ScrollView de `ui/SettingsPanel.qml`. Vérifié : `shinka-ui --check` sans avertissement. Non vérifié à l écran. Publiée sur APT et GitHub.

## 22 décembre 2026 — Claude Code, Shinka 0.18.3

Mots encore tronqués selon Getsugah : barre de droite passée à 320 px, « Budget des outils » devient « Outils ». `shinka-ui --check` sans avertissement ; non vérifié à l écran. Publiée sur APT et GitHub.

## 22 décembre 2026 — À FAIRE dans Shinka, retour du réglage 32k de Getsugah (Qwen4 IQ3_XXS, RX 7800 XT)

Résultat : 46 tokens/s, 41 en discussion longue, 42 couches, 12 experts en mémoire, VRAM libre min 0,87 Gio, pic RAM 26,9 Gio.
4. Passage de contexte sans relancer tous les essais : partir du profil existant, recalculer la place du cache KV.
5. Le réglage n a essayé ni le MTP (draft null) ni la Flash Attention (tous les essais « sans Flash », donc chaque essai Flash a échoué puis s est replié ; à 16k Flash marchait). Lire le journal du moteur sur le PC.
6. Écran de réglage : le JSON brut et les notes de développeur (KV q4, NUMA, mlock…) sont affichés ; les cacher derrière « Détails ».
7. Tirage de Qwen sans réflexion (boucles) : tirage plus varié et pénalité de présence automatiques.

## 22 décembre 2026 — Claude Code, Shinka 0.18.4

Point 5 de la liste : base des réglages du PC lue en lecture seule (run 3, contexte 32k, rapide). Les essais Flash (0, 2, 4, 6) et MTP (15) ont échoué avec « placement GPU non confirmé : aucun compteur GPU », pas par un plantage. `measure` dans `src/trial_server.rs` cherchait « offloaded N/ » dans les 256 derniers Ko du journal ; il lit maintenant les 8 premiers Mo (`head`). Vérifié : clippy, cargo 30 + 9, réglage complet de stories.gguf sur Kaji sans rejet. Non vérifié avec Qwen4 : le petit modèle ne reproduisait pas le cas ; Getsugah relance le réglage 32k. Publiée sur APT et GitHub.

## 22 décembre 2026 — Claude Code, Shinka 0.18.5

Demande de Getsugah après une analyse de optimizer.rs par Qwen4 (numéros de ligne comptés à la main, écarts jusqu à 22) : `read_file` (`ui/files.h`) préfixe chaque ligne par « numéro<TAB> », la description de l outil le dit, dernière ligne vide d un fichier retirée. Nouveau `ui/TextMenu.qml` : clic droit sur un message (copier, copier le message, tout sélectionner) et dans la saisie (couper, coller). Trouvé en testant : `tests/discussions.sh` échouait une fois sur deux, aussi sans ces changements ; le cache de `ui/discussions.h` comparait la date en millisecondes, il compare maintenant inode, date en nanosecondes et taille. Vérifié : files, memory-chat, web, api, discussions 6 fois sur 6, `shinka-ui --check` sans erreur. Non vérifié à l écran : le menu du clic droit. Publiée sur APT et GitHub.

## 22 décembre 2026 — OSD et commandes du volume

- OSD Sora pour le niveau de la sortie active, la sourdine, Verr. Maj et Verr. Num. Les touches multimédias appellent le même réglage que le panneau. Le protocole Wayland de KWin fournit l’état des verrous sans capturer leurs touches. Le démarrage de la session remplace le script provisoire du G933 lorsqu’il est chargé.
- Sources : `experiments/desktop/{StatusOsd.qml,launcher.js}`, `experiments/panel/{main.cpp,status.h,keystate.h,CMakeLists.txt,protocols/keystate.xml}`, `scripts/kvm/{start-desktop,package.sh}`.
- Compilation incrémentale de `sora-probe`, qmllint, syntaxe JavaScript et Bash, création Qt hors écran, transitions Maj/Num et retour de volume/sourdine avec le faux wpctl réussis. L’affichage sur Sora et les touches physiques restent à valider après installation.
- `sora-session 0.1~preview89` construit à partir du DEB preview88 validé avec le nouveau shell, les QML et scripts concernés et la déclaration Wayland. L’extraction et les empreintes des fichiers confirment cinq modifications de contenu. Dépendances identiques. Paquet local dans `dist/preview89/`. Aucun commit ni publication.

Publication APT de preview89 autorisée et réalisée avec `scripts/depot/publier.sh`. Clé Sora contrôlée, signature et SHA-256 du DEB servi vérifiés. La validation graphique reste à faire lors de la prochaine session Sora après mise à jour.

## 22 décembre 2026 — Preview90, ancienne copie restaurée

Signalement sur Sora après passage à une autre fenêtre par clic. La fenêtre active et l’éventuel premier Ctrl+C perdu restent à confirmer en session physique. Défaut du presse-papiers reproduit sous KWin isolé : après une sélection de type non pris en charge puis la disparition de son propriétaire, l’ancien texte est republié avec preview89. Le correctif dans `experiments/panel/clipboard.{h,cpp}` ne conserve que la sélection courante, ignore les lectures asynchrones d’offres remplacées et attend 120 ms avant une restitution si la sélection reste vide. La pause efface la copie de secours. Un contrôle de la sélection protégée a été ajouté à `experiments/desktop/check.sh`.

Compilation incrémentale de `sora-probe` réussie. Banc Wayland isolé sans simulation de clic : copie maintenue après départ de son propriétaire, absence de retour de l’ancienne après une offre opaque ou protégée, copie suivante intacte. Deux passages corrigés réussis, échec de l’ancien code confirmé. Syntaxe Bash et `git diff --check` valides. DEB local construit à partir de preview89. Seul `sora-probe` change dans sa charge utile. Aucun commit ni publication.

La preview90 a été publiée avec `scripts/depot/publier.sh`. L’index APT signé et le SHA-256 du DEB distribué ont été relus. Getsugah confirme la publication des correctifs Sora après validation du paquet.

## 23 décembre 2026 — Claude Code, presse-papiers validé sur le PC

Le bug persistait parce que la session du PC exécutait encore le shell lancé le 22 à 16 h 42, avant l installation de preview90 (`/proc/<pid>/exe` marqué « deleted »). Après redémarrage, shell lancé le 23 à 09 h 12 : Getsugah confirme que le test Firefox → Kotoba « semble concluant ». Correctif de Codex dans `experiments/panel/clipboard.{cpp,h}` toujours non enregistré dans Git, avec l OSD en cours ; rien commité par Claude pour ne pas mélanger ces travaux.

## 23 décembre 2026 — Intégration de Mado

Mado réutilise les parseurs et la détection des capteurs de Myaku avec un relevé léger partagé, sans balayage des processus. Activités éphémères via le bus de session de sora-probe. L’îlot central utilise le même composant visuel que les deux îlots existants. Seul le masque d’entrée suit son expansion, avec la zone exclusive conservée à 56 px. Validation ciblée en cours.

Validation terminée. `cmake --build /tmp/tmp.gEWF9DZ2oA --target sora-probe sora-mado-demo mado-test myaku-test -j2`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(mado|myaku|couleurs|tokens)$' --output-on-failure`, qmllint sur Mado.qml, `bash -n experiments/desktop/check.sh` et `git diff --check` réussis. Le test D-Bus vérifie deux clients, la propriété des activités, les actualisations, la priorité et l’expiration. Le banc KWin isolé (`/tmp/sora-mado-wayland.Rv0Tnv`) déclenche l’expansion par une condition dans la copie QML, reçoit les compteurs matériels et vérifie le masque, la fermeture puis l’expiration. Fenêtre maximisée à 1280 × 664 à y=56, plein écran à 1280 × 720 au-dessus du panneau, restauration correcte. Le relevé seul dans un QCoreApplication a pris environ 21 ms CPU sur 12 s, hors rendu. Aucun commit ni déploiement. Prochaine vérification sur le bureau réel, au pointeur et avec les deux thèmes.

## 23 décembre 2026 — Réglages de Mado

Section Mado ajoutée à Musubi → Bureau → Bureau et dock. `settings.h` conserve les cinq interrupteurs et l’intervalle dans `Desktop.conf`. `MadoMonitor` arrête son minuteur sans capteur et ignore le résultat d’un relevé devenu obsolète. La barre ajuste la largeur aux groupes sélectionnés. Les activités continuent d’utiliser l’API existante.

`cmake --build /tmp/tmp.gEWF9DZ2oA --target sora-probe -j2`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA -R '^(mado|musubi-desktop|couleurs)$' --output-on-failure`, qmllint et `git diff --check` réussis. Le banc KWin isolé (`/tmp/sora-mado-settings.MbqVIX`) valide le refus d’un intervalle fractionnaire, la cadence de 5 s, le mode activités seules, le mode RAM seule et la persistance après relance. La première tentative attendait l’arrêt gracieux de l’agent Polkit sur bus système neutralisé. La seconde relance le shell de test par signal après synchronisation des réglages. Le test Musubi est hors écran, sans parcours utilisateur simulé. Aucun commit ni déploiement.
## 23 décembre 2026 — Claude Code, preview91 (Mado, fermeture du shell)

Mado (Codex, 23 décembre) enregistré et publié. Avant publication, `check.sh` se figeait ou plantait à la fermeture du shell. Cause racine, établie sous gdb avec trois bancs réduits (shell seul, avec Mado, après verrouillage) : `quit()` atteint, `aboutToQuit` émis, puis `~PolkitAgent` → `PolkitQt1::Agent::Listener::~Listener` → `polkit_agent_listener_unregister` → `g_thread_join` sur un handle non initialisé (0x7ffff55f1b20). polkit-qt 0.200 laisse ce handle non initialisé tant qu’aucune inscription n’a eu lieu ; en `--selftest`, le shell ne l’inscrit jamais. Selon le déchet, blocage ou plantage GLib (`g_main_loop_quit` sur boucle libérée, `pthread_join` : No such process). Mado et le verrouillage hors de cause, `sora-sample` absent des bancs. Correctif : `PolkitAgent` devient un QObject ; `PolkitListener` (dérivé de Listener) n’est créé que dans `start()` pour s’inscrire. Bancs : fermeture en 0,3 s, ordre complet jusqu’à `exit_group`, aucun appel à `~Listener` sans inscription.

Autres défauts trouvés en validant :
- `qt6-svg-plugins` absent des dépendances de `sora-session` (icônes SVG du dock) ; ajouté. Il manquait aussi sur Kaji, installé.
- `check.sh`, étape Hako par défaut : la fenêtre ouverte par `gio open` était recherchée parmi les actives (échec sous `pipefail`), puis fermée avant d’être placée par KWin (rect nul), donc jamais fermée ; elle réapparaissait plus loin dans le dock à la place de l’épingle retirée. Le test ferme la nouvelle fenêtre par identifiant après son placement et vérifie sa disparition. Diagnostic de l’état du dock ajouté en cas d’échec du menu de Hako.
- Mado n’en était pas la cause : sans ses mesures 6/6, avec 5/6 avant correctif du test (minutage seulement).

Vérifié : `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 63/63, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` 8 passages sur 8 jusqu’à `success` (22 scénarios). Règle de publication ajoutée dans AGENTS.md. Non vérifié : Mado sur le bureau réel (survol, deux thèmes), zone transparente de la barre de 144 px face aux clics.
Publication preview91 (commit 0fae1aa) : décorations compilées depuis le même commit (`cmake -S experiments/decoration -B …/deco -DCMAKE_BUILD_TYPE=Release`), `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview91` → `dist/preview91/sora-session_0.1~preview91_amd64.deb` (dépend de `qt6-svg-plugins`). VM : installation réussie après `apt-get install -f` (un paquet Shinka plus ancien y laissait libqrencode4 et libqt6httpserver6 manquants, sans lien avec Sora), redémarrage, connexion : shell `/usr/lib/sora/sora-probe` de la preview91, Mado affiché. `scripts/depot/publier.sh` : publié et relu, l’index du dépôt annonce 0.1~preview91. Chez Getsugah : mise à jour puis redémarrage ou nouvelle session.
## 23 décembre 2026 (nuit) — Claude Code, preview92 : Mado déplié, consommation, activités, audit

Demande de Getsugah : vue dépliée de Mado à repenser (elle répétait la ligne compacte en liste), consommation en option, activités des applications tierces, audit ciblé. Travail fait sans validation intermédiaire (Getsugah couché).

- **Vue dépliée** (`desktop/Mado.qml`) : au survol, la ligne compacte s’efface et chaque mesure se détaille dans sa colonne (nom, valeur en grand, température, fréquence, consommation, ventilateur, jauge VRAM ou mémoire, swap). Plus de nom de pilote. Rendu vérifié hors session en sombre et en clair (outil de capture jetable dans le dossier temporaire), hauteur maximale environ 128 px dans la barre de 144 px.
- **Mesures** (`panel/madomonitor.cpp`) : réglage `madoPower` (« Consommation et fréquences, au survol », actif par défaut). Fréquence moyenne des cœurs (cpufreq), consommation du processeur par RAPL (`package-0`), consommation, limite, fréquence et ventilateur de la carte graphique (hwmon amdgpu), part de VRAM, swap. Essai sur le matériel de Kaji : `{"cpuFrequency":1886,"cpuPower":26,"gpuFan":0,"gpuPower":5,"gpuPowerCap":186,"swapUsed":"9,3 Go","vram":"47,3 Mo / 12 Go",…}`. La fréquence de la carte graphique au repos vaut 0 et n’est pas affichée. Sur le PC de Getsugah, valeurs lues à la main : 47 W, limite 212 W, 581 tr/min, 196 MHz.
- **RAPL** : `/usr/lib/udev/rules.d/70-sora-rapl.rules` (chmod 0444 de `energy_uj`) et `udevadm trigger` dans le postinst. Décision et risque Platypus dans docs/DECISIONS.md. Règle essayée sur Kaji (dans /run, puis retirée) : compteur lisible, 28 W.
- **Activités tierces** (`panel/madosources.cpp`, nouveau) : progression `com.canonical.Unity.LauncherEntry` (Firefox, Chromium, Electron), retirée avec `progress-visible` à faux, à la disparition de l’émetteur ou après dix minutes sans nouvelle ; lecture en cours MPRIS annoncée six secondes au début de la lecture et à chaque morceau, puis retour aux mesures. Réglages Musubi « Lecture en cours » et « Progression des applications ». `Mado::setLocal()` pour les activités du shell, `Describe()` pour les essais. Champs `caption` et `bar` pour l’affichage d’un morceau.
- **Tests** : `mado-test` couvre LauncherEntry (mise à jour partielle, application inconnue ignorée, retrait) et MPRIS (faux lecteur à deux interfaces, priorité de la progression, pause, réglage coupé, lecteur fermé). `check.sh` : scénario `SORA_MADO_OK` (émetteur Python vivant, capture `mado-activite.png`, retrait à la fermeture de l’émetteur).

Audit ciblé (après les déboires de la preview91) :
1. **Publication** : règle ajoutée dans AGENTS.md (commit 0fae1aa).
2. **Dépendances** : dans la VM preview91, bibliothèques réellement chargées par sora-probe et neuf applications Sora (272 fichiers, 188 paquets), comparées à la fermeture des dépendances de sora-session. Seul manque : gvfs (modules GIO, partages `smb://`/`sftp://` de Musubi). Installé par installer-sora.sh et donc par l’ISO ; ajouté aux Recommends pour les installations manuelles.
3. **Cycle de vie du shell** : tâches de fond relues (presse-papiers, Hoshi, Mado, périphériques, Wi-Fi). Aucune ne capture d’objet détruit avant elle ; ordre de destruction de main.cpp correct. Reste connu : quitter pendant une connexion Wi-Fi (jusqu’à 30 s) ou Bluetooth (15 s) retarde la fermeture, le pool de threads attendant la fin de la tâche.
4. **Suite de tests** : `check.sh` écrit désormais « check.sh : échec ligne N : commande » (piège ERR) et le répète dans le résumé en cas d’échec. Déjà utile ce soir : l’échec du nouveau scénario a été localisé à sa ligne du premier coup. Les autres fermetures de fenêtres de la suite attendent déjà leur fenêtre.

Vérifié : `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 63/63, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` 3 passages sur 3 jusqu’à `success` (23 scénarios). Non vérifié : survol réel de la vue dépliée dans la session de Getsugah ; Firefox et Chromium réels émettant LauncherEntry (seul le signal standard est testé) ; annonce MPRIS avec un vrai lecteur.
Publication preview92 (commit 91d9c07) : `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview92` → `dist/preview92/sora-session_0.1~preview92_amd64.deb` (règle RAPL, postinst `udevadm trigger`, Recommends gvfs-backends). VM : installation, redémarrage, connexion, shell preview92, aucune erreur QML ; survol de Mado avec `sora-pointer` : vue dépliée en colonnes (tirets, car la VM n’a ni capteurs ni RAPL). « Failed to load overview » (effet de vue d’ensemble intégré à KWin, kcmutils/milou absents) figure aussi dans les démarrages précédents : sans lien avec cette version, à traiter plus tard (désactiver cet effet dans la configuration KWin de la session). `scripts/depot/publier.sh` : publié et relu, l’index annonce 0.1~preview92. Chez Getsugah : mise à jour puis nouvelle session ; la règle udev s’applique dès l’installation.

Suite : vérifier sur le PC la consommation du processeur (règle RAPL), la vue dépliée avec les vraies valeurs, une progression Firefox (téléchargement) et l’annonce d’un morceau ; supprimer l’erreur de vue d’ensemble KWin ; Shinka (liste de la section Shinka).

## 24 décembre 2026 — Claude Code, instantanés Snapper dans Musubi (preview93, Musubi 0.5.6)

Demande de Getsugah : prise en charge de Snapper dans Musubi. Son PC avait déjà Snapper (configurations root et home, crochet apt, chronologie) via `sora-instantanes`, sans aucune interface.

- **Module kaeru** (dépôt musubi-sora, commit b33d7ab, version 0.5.6) : `modules/kaeru/src/snapper.rs`, section « Instantanés du système ». Liste (`snapper --jsonout`, du plus récent au plus ancien, libellés : régulier, avant/après une mise à jour des paquets, au démarrage, description libre), création (`--userdata important=yes`, nettoyage number : les 10 plus récents gardés), suppression, retour à un instantané par `sora-instantanes restaurer N --oui`, anciens systèmes `@rootfs-avant-…` (lus par `btrfs subvolume list`, supprimables par `sora-instantanes oublier`), interrupteurs : instantanés réguliers du système et des dossiers personnels (`snapper set-config TIMELINE_CREATE`), avant/après apt (`DISABLE_APT_SNAPSHOT` de /etc/default/snapper). Tant qu'une restauration attend le redémarrage : liste remplacée par « Restauration prête : redémarrez… », création et réglages verrouillés (ils modifieraient l'/etc de l'ancien système). Tests unitaires : JSON de Snapper, libellés, anciens systèmes, numéros.
- **sora-instantanes** : `restaurer N --oui` sans question, commande `anciens`, refus clair d'une seconde restauration avant redémarrage. Installé désormais par sora-session (/usr/sbin) ; installer-sora.sh ne le copie plus que s'il manque.
- **Musubi Qt** : page Sauvegarde, nouvel onglet « Instantanés » (8 premiers puis « Afficher les N instantanés », Supprimer et Restaurer par ligne avec confirmation, « Créer un instantané… » avec description facultative, anciens systèmes, instantanés automatiques). `backup.h` n'accepte que les numéros et noms présents dans le dernier relevé. Recherche « snapper », « instantanés », « btrfs » → onglet Instantanés. sora-session dépend de musubi (>= 0.5.6).

Vérifié :
- PC de Getsugah, lecture seule (module de test lancé en root puis supprimé) : 38 instantanés du système, 10 des dossiers personnels, interrupteurs à leur vraie valeur.
- VM (installation ISO, Btrfs, Snapper) avec musubi 0.5.6 et preview93 : Musubi ouvert depuis le dock, recherche « snapper », création « Avant essai » (autorisation polkit, instantané 282, important=yes), suppression, restauration de l'instantané 281 : `@rootfs-avant-20261224-001822` gardé, redémarrage, racine sur `@rootfs`, fichier témoin de /etc disparu, fichier témoin du dossier personnel conservé, aucun service en échec, Snapper fonctionnel (instantané de démarrage créé). Ancien système supprimé par `musubictl run kaeru forget_system`, les trois interrupteurs aller-retour par `musubictl set`.
- `cargo test --workspace` (musubi-sora) réussi, `cargo clippy -p musubi-module-kaeru` sans avertissement.
- `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 63/63, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : passage 1 `success`, passage 2 échec à l'étape du menu de Hako dans le dock (clic droit sans menu, minutage déjà rencontré, sans lien avec Musubi), passages 3 et 4 `success` (23 scénarios).

Limites : lancé par SSH hors de la session graphique, Musubi reçoit « Autorisation refusée » (pas d'agent polkit) : normal. Polkit redemande le mot de passe à chaque action (politique de Musubi, message anglais « Authentication is required to change system settings » à traduire). Pas de démarrage direct sur un instantané depuis GRUB (grub-btrfs absent de Debian 13). Instantanés des dossiers personnels : liste non affichée (dossier /home/.snapshots réservé à root), seulement le nombre.

Publication (commit 09aaf7b, musubi-sora b33d7ab) : `packaging/build-packages.sh deb` → musubi_0.5.6-1_amd64.deb ; `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview93` → `dist/preview93/sora-session_0.1~preview93_amd64.deb` (dépend de musubi >= 0.5.6, contient /usr/sbin/sora-instantanes). `scripts/depot/publier.sh` pour les deux : publiés et relus, l'index annonce musubi 0.5.6-1 et sora-session 0.1~preview93. Chez Getsugah : mise à jour, puis Musubi → Sauvegarde → Instantanés (pas besoin de redémarrer).

Suite : vérifier l'onglet sur le PC ; traduire le message polkit de Musubi ; menu de Hako dans check.sh (échec intermittent) ; erreur de vue d'ensemble KWin ; Shinka.

## 24 décembre 2026 — Claude Code, démarrage sur un instantané depuis GRUB (grub-btrfs, preview94, Musubi 0.5.7)

Question de Getsugah : récupérer les sources de grub-btrfs (absent de Debian 13) est-il jouable ? Réponse : oui, avec un risque maîtrisable ; Getsugah a donné son accord « si le risque en vaut la chandelle ». Décision détaillée dans docs/DECISIONS.md.

- **Paquet grub-btrfs** (`scripts/grub-btrfs/`) : `construire.sh [sortie]` télécharge l'archive v4.14 (SHA-256 vérifié), applique `sora.patch` (seuls les instantanés Snapper du système dotés du script d'initramfs Sora, libellés français, `LC_ALL=C.UTF-8`), installe `config` (sous-menu « Instantanés du système », 20 instantanés, colonnes date et description, `systemd.mask` de Snapper, grub-btrfsd et systemd-remount-fs), grub-btrfsd et son service (+ `sora.conf` : menu régénéré au démarrage), `sora-instantane.hook` (module overlay) et `sora-instantane.local-bottom` (couche overlayfs sur tmpfs, chemin noté dans /run/sora-instantane/source). postinst : `update-initramfs -u -k all`, grub-btrfsd activé, `update-grub` (échecs signalés sans bloquer apt). → `grub-btrfs_4.14-0sora1_all.deb`.
- **sora-instantanes** : détecte le démarrage sur un instantané (racine overlay + /run/sora-instantane/source), n'y autorise que `garder`, `etat`, `anciens` ; `garder [--oui]` = restauration de l'instantané démarré (fonction `restore` commune avec `restaurer`) ; `etat` : normal, restauration en attente, instantané N, instantané N gardé.
- **Musubi** (musubi-sora 80ecbd8, 0.5.7) : `keep_snapshot` « Garder cet état », message orange « Démarré sur l'instantané N du … », création et interrupteurs verrouillés, anciens systèmes lus via /run/sora-instantane/lower. Qt : bouton « Garder cet état… » à la place de « Créer un instantané… », `backup.h` (keep_snapshot sans valeur), tests 14 et 15 de backup-test.
- sora-session preview94 dépend de musubi (>= 0.5.7) et grub-btrfs (>= 4.14-0sora1) ; installer-sora.sh et construire-iso.sh exigent `grub-btrfs_*.deb` dans le dossier des paquets.
- check.sh, étape Zen : la zone de Mado (mesures processeur et mémoire) est masquée dans la comparaison avant/après, comme l'horloge ; un passage a échoué à 416 pixels pour 400 permis, uniquement dans Mado, pendant une compilation en parallèle.

Vérifié dans la VM (disposition Debian : `@rootfs/.snapshots`, comme le PC) :
- installation : initramfs avec `scripts/local-bottom/sora-instantane` et `overlay.ko`, grub-btrfsd actif, menu régénéré après chaque instantané (apt pre/post, boot, manuel) ; menu GRUB affiché à l'écran (réglage `GRUB_TERMINAL="console serial"` propre à la VM), libellés français.
- démarrage sur l'instantané 295 : racine overlay, fichier témoin de /etc créé après l'instantané absent, dossier personnel intact, écriture possible, Snapper et grub-btrfsd masqués ; seul échec systemd-remount-fs (corrigé ensuite par systemd.mask). `sora-instantanes garder --oui` puis démarrage normal : racine `@rootfs` dans l'état de 295, aucun service en échec, menu à jour.
- démarrage sur l'instantané 311 (« essai-grub ») : aucun service en échec ; Musubi ouvert depuis le dock, recherche « snapper », onglet Instantanés : message, « Garder cet état… », confirmation, mot de passe polkit, résultat « Redémarrez pour retrouver cet état… » ; redémarrage : `@rootfs` dans l'état de 311 (témoin absent), dossier personnel intact, aucun service en échec.
- `cargo test --workspace` réussi, clippy kaeru sans avertissement ; `cmake --build`, `ctest` 63/63.
- `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : un premier passage en échec à l'étape Zen (Mado, voir ci-dessus, avant correction) ; après correction, passage 1 en échec à l'étape du menu de Hako dans le dock (ligne 1047, échec intermittent déjà connu), passages 2 et 3 `success` d'affilée (23 scénarios).

Limites : seuls les instantanés pris après l'installation du paquet apparaissent dans le menu (le premier : l'instantané « après » de la mise à jour). Disposition ISO (`@snapshots` séparé) prévue dans les scripts mais non essayée. En mode instantané, « Stockage système » de Musubi montre la couche en mémoire. Colonnes du menu GRUB décalées d'un caractère par lettre accentuée (largeur en octets de printf dans bash). Sur le PC, `update-initramfs -k all` régénère les quatre noyaux à l'installation (un peu long).

Publication (commits 358606d et 5351ccc, musubi-sora 80ecbd8) : paquets reconstruits depuis le commit (`scripts/kvm/package.sh` → `dist/preview94/sora-session_0.1~preview94_amd64.deb`, `scripts/grub-btrfs/construire.sh dist/preview94`, `packaging/build-packages.sh deb` → musubi_0.5.7-1). `publier.sh` a d'abord refusé grub-btrfs (liste fixe de noms) alors que musubi et sora-session passaient : sora-session preview94 est resté quelques minutes sans sa dépendance (apt l'aurait seulement retenu). grub-btrfs ajouté à la liste (et à docs/DEPOT.md), puis publié ; l'index annonce grub-btrfs 4.14-0sora1 (Architecture all, servi dans binary-amd64), musubi 0.5.7-1 et sora-session 0.1~preview94. À l'avenir : publier une nouvelle dépendance avant le paquet qui la réclame.

Chez Getsugah : mise à jour (installe grub-btrfs et régénère les initramfs des quatre noyaux, un peu long). Le menu « Instantanés du système » apparaît dans GRUB dès l'instantané « après » de cette mise à jour ; les 38 instantanés antérieurs n'y figurent pas.

Suite : vérifier le menu sur le PC au prochain redémarrage ; essayer la disposition ISO (`@snapshots`) ; traduire le message polkit de Musubi ; menu de Hako dans check.sh (intermittent) ; erreur de vue d'ensemble KWin ; Shinka.

## 24 décembre 2026 — Claude Code, Eiga : vidéos (lecture, coupe, recadrage, assemblage), preview95

Demande de Getsugah : un lecteur vidéo avec quelques outils simples, comme l'app Photos de l'iPhone (recadrer, couper, assembler), avec la carte AMD. Toutes les vidéos se lisent et se modifient dans une application à part, Eiga ; Kagami pourra plus tard lire une vidéo simplement. Décision détaillée dans docs/DECISIONS.md.

- **experiments/eiga/** : `media.{h,cpp}` (ffprobe JSON : durée, taille, rotation, codecs, date ; vignettes du cache freedesktop ; arguments ffmpeg des modifications et de l'assemblage ; noms « nom (modifiée).mp4 » sans écrasement), `exporter.{h,cpp}` (ffmpeg en fond, progression, annulation, fichier `.part` renommé à la fin, h264_vaapi essayé une fois puis libx264 ; `EIGA_ENCODER=software` force x264), `mpvitem.{h,cpp}` (libmpv dans un QQuickFramebufferObject, décodage `hwdec=auto-safe`, reprise de la position, pistes son et sous-titres, boucle sur la partie gardée, `EIGA_DEBUG=v` : journal de mpv), `eiga.h` (modèle du dossier trié par date, durées lues en fond, vignettes et images de la bande), `main.cpp`, `Eiga.qml`, `eiga-test.cpp`.
- **Interface** : grille du dossier (Vidéos par défaut, menu de dossiers, « Ouvrir… », « Sélectionner » avec numéros d'ordre, corbeille avec Annuler), lecteur (commandes masquées après 2,5 s, Espace, flèches, J/L, virgule/point image par image, F plein écran, PageUp/PageDown, volet d'informations avec le décodage utilisé), « Modifier » : Couper (bande de 12 images, poignées, lecture en boucle de la partie gardée), Recadrer (Libre, Originale, 16:9, 4:3, Carré, 9:16, coins et déplacement, taille affichée), rotation, miroir, son, taille (Originale/1080p/720p/480p, petit côté, jamais d'agrandissement), « Enregistrer une copie » ; « Assembler » : liste ordonnée (monter, descendre, retirer), taille.
- Pictogrammes Sora UI ajoutés : pause, crop, cut, mute, mirror, check, film. Icône org.sora.Eiga (make-icons.py), org.sora.Eiga.desktop, vidéos par défaut dans sora-mimeapps.list.
- sora-session preview95 : installe eiga et Eiga.qml dans /usr/lib/sora, dépend de libmpv2, ffmpeg et mesa-va-drivers.
- Corrigé en cours de route : la vidéo chargée avant la création du contexte de rendu était lue sans image (« No render context set ») : chargement différé jusqu'au contexte ; sans sortie son utilisable, `ao=pipewire,pulse,alsa,null` garde la lecture.

Vérifié sur Kaji (RX 6700 XT, sous `kwin_wayland --virtual`) :
- `eiga-test` (ctest `eiga`) : lecture du JSON de ffprobe (rotation -90 → 1080 × 1920), tailles et arguments ffmpeg, noms libres, puis vrais fichiers : coupe recadrée 0,5–2 s (160 × 240, 1,5 s, son gardé), assemblage d'une vidéo 320 × 240 avec son et d'une 240 × 320 sans son (320 × 240, 5 s, son), vidéo de téléphone (rotation dans les métadonnées) recadrée dans l'image affichée (240 × 160), annulation sans fichier laissé. En x264 sous ctest et en VA-API lancé directement.
- Interface : captures des six vues (grille, lecteur avec informations « Décodage : Carte graphique (vaapi) », Couper, Recadrer 4:3, sélection, assemblage). Journal de mpv : « Using hardware decoding (vaapi) », « VO: [libmpv] 1920x1080 vaapi[nv12] ». Enregistrement lancé depuis l'interface (recadrage 4:3 d'une vidéo 1080p de 8 s) : progression « encodage par la carte graphique », message « Enregistrée : paysage (modifiée).mp4 · Afficher », fichier H.264 1440 × 1080, 8 s, son AAC, original intact.
- `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 64/64, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : passages 1 et 2 `success` d'affilée (23 scénarios).

### Eiga, corrections après l'essai dans la VM (même jour)

- La lecture pouvait se bloquer avant la première image (VM, rendu et décodage logiciels) : `MPV_RENDER_PARAM_ADVANCED_CONTROL` exige d'appeler `mpv_render_context_update()` à chaque rappel, ce qu'Eiga ne faisait pas. Option retirée.
- Image affichée à l'envers (passé inaperçu avec la mire, repéré au compteur de testsrc2) : `setMirrorVertically(true)` retiré. Vérifié avec une vidéo marquée « HAUT ».
- Miroir de l'aperçu sans effet avec le décodage par la carte graphique (le filtre `vf=hflip` de mpv ne traite pas les images VA-API) : miroir fait par Qt Quick à l'affichage (retournement horizontal, ou vertical après un quart de tour). Aperçu « miroir + quart de tour + carré » comparé au fichier enregistré : identiques.
- Réglages d'essai : `EIGA_HWDEC` (remplace `hwdec=auto-safe`), `EIGA_TRACE` (positions reçues de mpv), drapeau `turn` de `EIGA_TEST`.

Publication Eiga (commit d031a70) : `cmake --build`, `ctest` 64/64, `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` passages 5 et 6 `success` d'affilée sur ce commit (avant les corrections : passages 1 à 4 `success`). `SORA_DECORATION_BUILD=…/deco scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview95` → `dist/preview95/sora-session_0.1~preview95_amd64.deb`, installé dans la VM (libmpv2 0.40, ffmpeg 7.1.6, mesa-va-drivers tirés de Debian) : grille, lecture au clic, image à l'endroit. `scripts/depot/publier.sh` : publié et relu, l'index annonce sora-session 0.1~preview95.

Limites : la grille ne montre pas les sous-dossiers (les enregistrements d'écran de « Vidéos/Enregistrements d'écran » s'ouvrent par le menu des dossiers → « Autre dossier… ») ; encodage en H.264 seulement (HEVC possible plus tard) ; pas encore d'essai sur la RX 7800 XT de Getsugah ni avec de vraies vidéos de téléphone (HEVC 10 bits, HDR) ; dans la VM sans carte graphique, lecture fluide mais rendu logiciel.

Suite : retour de Getsugah sur Eiga ; lecture simple dans Kagami (facultatif) ; sous-dossiers dans la grille ; menu de Hako dans check.sh (intermittent) ; traduire le message polkit de Musubi ; Shinka.

## 24 décembre 2026 — Claude Code, Hako : corbeille et fichiers cachés (preview96)

Demande de Getsugah : pas de corbeille visible dans Hako, pas d'option pour les fichiers cachés. Consigne : Sora doit rester simple, chaque fonction a une commande visible ; les raccourcis ne sont qu'un plus.

- **Corbeille** (freedesktop, `~/.local/share/Trash`, celle où Hako et les autres applications jettent déjà) : emplacement « Corbeille » dans les Favoris de la barre latérale. On y voit les éléments sous leur nom d'origine, les plus récemment jetés d'abord, et la barre d'état indique d'où vient l'élément choisi (« Venait de Accueil › Documents »). Bandeau toujours visible : « Restaurer », « Supprimer définitivement », « Vider la corbeille » ; mêmes choix au clic droit, Suppr = supprimer définitivement. Suppression et vidage demandent confirmation (« Cette action est irréversible. »). Une restauration ne remplace jamais rien : si le nom est repris, « nom (restauré) ». Rien ne peut être créé, collé ou déposé dans la corbeille (un élément sans fiche .trashinfo serait impossible à restaurer). Hako : `trashPath`, `inTrash`, `trashAction(restore|erase|empty)`, champs `origin` et `hidden` des éléments.
- **Fichiers cachés** : « Afficher les fichiers cachés » dans le menu « ⋯ » et au clic droit dans le vide (coche quand actif), Ctrl+H. Réglage gardé (`showHidden` de ~/.config/Sora/Hako.conf), appliqué à toutes les fenêtres et panneaux ouverts ; éléments cachés estompés.
- Pictogrammes de menu ajoutés (render-icons.py) : edit-undo, edit-delete, view-reveal.
- hako-test : corbeille (emplacement listé, origine, restauration, nom déjà pris, refus de créer dans la corbeille, suppression définitive, vidage), fichiers cachés (masqués par défaut, affichés, réglage gardé, masqués de nouveau).

Limite : seule la corbeille du dossier personnel est montrée ; les éléments jetés depuis une clé USB vont dans la corbeille de la clé (`.Trash-1000`), non affichée.

Vérifié : `cmake --build /tmp/tmp.gEWF9DZ2oA -j8`, `ctest` 64/64 (hako-test étendu) ; captures d'une vraie fenêtre Hako (sora-sample sous `kwin_wayland --virtual`) : corbeille avec bandeau et noms d'origine, accueil avec fichiers cachés estompés. `experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` : passage 7 en échec à la ligne 1047 (menu de Hako dans le dock, échec intermittent déjà connu), passages 8, 9 et 10 `success` d'affilée.

Correction après essai dans la VM (preview96 installée, session réelle) : avec l'ouverture au simple clic, un clic sur un fichier de la corbeille l'ouvrait (Fude) au lieu de le choisir. Dans la corbeille, un clic choisit seulement, rien ne s'ouvre ; texte du bandeau raccourci (« Choisissez des éléments. », coupé en fenêtre étroite). Vérifié ensuite dans la VM : clic → « 1 élément choisi », barre d'état « Venait de Accueil › Documents », « Restaurer » → fichier revenu dans Documents et fiche .trashinfo retirée, « Vider la corbeille » → confirmation « Cette action est irréversible. » (annulée).

Après correction : `ctest` 64/64, `check.sh` passages 11 et 12 `success` d'affilée.

Publication Hako (commit 806a1ce) : paquet reconstruit depuis le commit (`scripts/kvm/package.sh` → `dist/preview96/sora-session_0.1~preview96_amd64.deb`), `scripts/depot/publier.sh` : publié et relu, l’index annonce sora-session 0.1~preview96.

Suite : retour de Getsugah sur Eiga et sur la corbeille de Hako ; corbeilles des clés USB (.Trash-1000) ; sous-dossiers dans Eiga ; menu de Hako dans check.sh (intermittent).

## Claude Code, dock animé et menu des applications au choix (preview97)

Demande de Getsugah : petite animation du dock pour les applications, et nouveau menu d'applications (maquettes A panneau, B plein écran, C compact) ; préférence pour le plein écran, les trois au choix dans les réglages du bureau.

- Dock (`experiments/desktop/Minato.qml`) : survol, l'icône monte de 5 px et grossit de 10 % (150 ms) ; lancement, l'icône rebondit jusqu'à l'arrivée d'une fenêtre (6 s au plus), depuis le dock ou depuis le menu (signal `Applications::started`, icônes épinglées et fixes Hako, Kagami, Fude, Musubi) ; une seule barre bleue sous l'application active, qui glisse d'une icône à l'autre (260 ms), les autres applications ouvertes gardent leur point.
- Menu (`experiments/desktop/Launcher.qml`, réécrit) : surface Layer Shell sur tout l'écran (`main.cpp`, ancrée aux quatre bords, zone exclusive -1), transparente hors du contenu ; un clic en dehors ferme. Styles : 0 plein écran (défaut, voile sombre ou clair, grandes icônes 64 px, rubriques), 1 panneau (Récentes, rubriques, grille), 2 compact (Épinglées, liste). Sous chaque nom, le rôle (GenericName, sinon commentaire court). Rubriques Internet, Multimédia, Bureautique, Jeux, Système d'après les catégories freedesktop ; seules les rubriques présentes s'affichent. Épingler : bouton épingle au survol (bleu si déjà dans le dock, infobulle), Espace au clavier.
- `Applications` : champs `role` et `group`, propriété `recent` (12 dernières, clé `recent` de Minato.conf), signal `started`.
- Réglage : `Desktop::launcherStyle` (clé `launcherStyle`), API de session `{"key":"launcherStyle","value":0..2}` ; Musubi (musubi-sora, `sora.rs`) : « Menu des applications » (Plein écran, Panneau, Compact) en tête de la section Dock.
- `ui/Sora/UI/Glyph.qml` : pictogramme `pin`.

Vérifié dans la VM (shell, Sora.UI et musubi-gtk de ce build copiés) : plein écran, rubrique Bureautique, panneau avec Récentes après lancement de Fude depuis le menu, compact avec épingle au survol, choix dans Musubi enregistré (`launcherStyle=1`) et appliqué à chaud, survol du dock, barre active passée de Hako à Kagami. La VM est en anglais : les noms anglais (Calculator…) y viennent de la locale, pas du menu.
Tests : `ctest` 64/64 (après marquage « fixe » de la couleur du voile), `check.sh` passages 13, 14 et 15 `success` d'affilée.
Limite : le fond du plein écran est un voile, pas un flou (KWin ne floute pas une surface Layer Shell sans le protocole de flou).

Publication (commit cd40568, musubi-sora 981b144) : paquet reconstruit depuis le commit (`scripts/kvm/package.sh` → `dist/preview97/sora-session_0.1~preview97_amd64.deb`, musubi-gtk inclus), installé dans la VM (`apt-get install`), nouvelle session : menu plein écran par défaut, épingle au survol. `scripts/depot/publier.sh` : publié et relu, l’index annonce sora-session 0.1~preview97.

Suite : retour de Getsugah sur le dock et les trois menus ; flou derrière le plein écran (protocole de flou KWin) si le voile ne suffit pas ; corbeilles des clés USB.

## Claude Code, déplacer les icônes du dock (preview98)

Remarque de Getsugah : impossible de déplacer les icônes du dock.
- `Applications::dockOrder` (clé `dockOrder` de Minato.conf) : un seul ordre pour les icônes fixes (`sora:hako`, `sora:kagami`, `sora:fude`, `sora:musubi`) et les épinglées ; Applications reste en premier, Session en dernier, les applications ouvertes non épinglées après les autres. Par défaut : Hako, Kagami, Fude, épinglées, Musubi (Musubi passe donc avant les applications ouvertes non épinglées). `moveInDock(token, position)`.
- Dock : glisser une icône (DragHandler horizontal) ; les voisines font place avec une animation, l'ordre est enregistré au lâcher ; un glisser ne lance pas l'application.
- Option visible : « Déplacer à gauche » / « Déplacer à droite » dans le menu du clic droit, après « Épingler / Retirer du dock » (ordre gardé pour la navigation au clavier testée par check.sh).
Vérifié dans la VM : Hako glissé après Fude (Kagami et Fude décalés pendant le geste, ordre `sora:kagami, sora:fude, sora:hako, sora:musubi` enregistré, rien lancé), puis « Déplacer à gauche » dans son menu (ordre et barre active suivent).
Tests : `ctest` 64/64 ; `check.sh` passages 16 et 17 en échec à la ligne du menu du dock (les entrées Déplacer passaient avant « Retirer du dock »), corrigé, puis passages 18 et 19 `success` d'affilée.

Publication (commit cbfe3c4) : paquet reconstruit depuis le commit → `dist/preview98/sora-session_0.1~preview98_amd64.deb`, installé dans la VM, nouvelle session, glisser Kagami vers la droite → ordre enregistré. `scripts/depot/publier.sh` : publié et relu, l’index annonce sora-session 0.1~preview98.

Note Kaji (24 déc., hors Sora) : la TV branchée en HDMI sur Kaji affiche Seiya (suivi du Père Noël, http://192.168.1.78:8096, conteneur Zima) via l’unité transitoire `tv-seiya` (cage + Chromium en kiosque sur tty1, getty@tty1 arrêté, sortie passée en 1920×1080 par wlr-randr, son de la page déplacé vers le HDMI). Arrêt : `sudo systemctl stop tv-seiya && sudo systemctl start getty@tty1`. Disparaît au redémarrage.

## 24 décembre 2026 — Plymouth « Halo » (preview99)
- Images : `bash experiments/boot/make-assets.sh` (régénère aussi GRUB, identique) ; point.png supprimé, halo.png et lueur.png ajoutés.
- Script : experiments/boot/plymouth/sora/sora.script — refresh() : `halo.image.Rotate(tick / 90 * 2π)` (Rotate garde la taille, centré sur le centre du halo = milieu du logo − hauteur/20), lueur 0,16 + 0,2 × sinus, fondu sur 20 images ; variable globale `shown` à 0 pendant le mot de passe.
- Essai manuel dans la VM : copier le thème dans /usr/share/plymouth/themes/sora, `systemctl stop greetd; plymouthd --mode=boot --tty=/dev/tty1 --pid-file=/run/plymouth-test.pid; plymouth show-splash`, captures screendump ; `plymouth quit; systemctl start greetd`.
- Résultats : ctest 64/64, check.sh success ×2, VM démarrage réel OK, publié (0.1~preview99). Le PC n'est pas vérifié.

## 24 décembre 2026 — Shinka 0.20.1, clic droit des champs (preview100)
- Reproduction : `$S/rep/tst_rep.qml` (ListView + TextEdit, texte écrit par morceaux puis textFormat → Markdown, contentY −1500 → capture vide) ; variante Markdown dès le départ et variante Loader : rendu correct.
- ../Shinka/ui/ChatPage.qml : Loader `bodyLoader` (plainBody / richBody, composant `Body`), WheelHandler sur `view`. CHANGELOG 0.20.1, Cargo.toml et shinka.spec.
- ui/Sora/UI/TextField.qml : menu du clic droit reparenté à `Window.window.contentItem`, fermé par un clic ailleurs.
- Tests et publication : voir STATUS.md (memory-chat, discussions, ctest 64/64, check.sh success ×2, preview100 et Shinka 0.20.1 publiés).

## 24 décembre 2026 — Shinka 0.20.2
- Seuil de Qt : TextEdit > 10 000 caractères → ItemObservesViewport (rendu partiel). `Bridge::wholeText(QQuickItem*)` le retire ; appelé depuis le composant Body de ChatPage.qml (onTextChanged, Component.onCompleted).
- Molette : MouseArea { parent: view; z: 3; acceptedButtons: Qt.NoButton; onWheel } ; un WheelHandler attaché à la ListView ne reçoit rien dans Shinka (il fonctionnait dans qmltestrunner).
- VM : console.log est masqué par Debian (debug désactivé) : utiliser console.warn pour tracer. Crans réels : `echo "mouse_move 0 0 -1" | socat - UNIX-CONNECT:/var/tmp/sora-iso2/mon` après un `ptr move` (vers le haut, QEMU ne passe pas ; EIS `scroll -10` = un cran vers le haut).

Confirmé sur le PC par Getsugah (« carrément top, nickel ») : affichage complet des longues réponses et molette de Shinka 0.20.2.

## 24 décembre 2026 — Icônes de la zone d'une seule couleur (preview101)
- tray.h : `image(key, side, ink)`, `original()`, `tint(src, ink, guess)` ; Top.qml ajoute `&ink=` + S.Theme.text à l'adresse de l'icône.
- Essai VM : copie modifiée de fake-tray (FT_ID, FT_ICON, FT_PNG = ARGB brut 32×32) dans /tmp/ft ; ne pas faire `pkill -f /tmp/ft` dans la commande ssh (tue la commande elle-même) : `pgrep -f "^/usr/bin/python3 -I /tmp/ft "`.
- Thème clair par D-Bus : Request {"key":"dark","value":false}. Le bouton lune de la barre n'est pas le thème.

## 24 décembre 2026 — Tomo 0.1.0-1 publié (dépôt ../Tomo)
- Nouveau projet hors Sora : assistant Tomo (service utilisateur Rust + fenêtre Qt/QML avec Sora UI). Suivi détaillé dans ../Tomo/STATUS.md.
- Sora : `tomo` ajouté à la liste de scripts/depot/publier.sh et à docs/DEPOT.md (commit 99e3677).
- Paquet : `../Tomo/packaging/build.sh` (construit depuis le dernier commit de Tomo, Sora UI pris dans le dernier commit de Sora). Commit Tomo 3ce24e1, sha256 8fc57f0b…d723.
- Tests : cargo test --release 3/9/10, tomo-ui --check, installation sur Kaji, service activé, boucle échec → suggestion → rapport avec journal, confinement vérifié par nsenter (seul ~/.local/share/tomo inscriptible, après ajout de ProtectHome=read-only).
- Publication : `scripts/depot/publier.sh …/tomo_0.1.0-1_amd64.deb` → « publié et relu », index HTTP relu (version et somme identiques). Pas de fiche Tana (demande une nouvelle version de sora-session).

## 24 décembre 2026 — Fiche Tana de Tomo (preview102)
- Fiche : sora.xml + icons/tomo.png (`rsvg-convert -w 128 ../Tomo/ui/org.sora.Tomo.svg`) + captures/tomo.jpg (`QT_SCALE_FACTOR=1.25 tomo-ui --capture`).
- check.sh n'est pas exécutable : le lancer par `bash experiments/desktop/check.sh BUILD` (un premier essai sans bash n'a rien testé).
- package.sh produit dist/previewN/sora-session.deb : renommer en sora-session_0.1~previewN_amd64.deb.
- Essai de Tana sans VM : installer le catalogue dans /usr/share/swcatalog + /usr/share/sora/catalogue, `touch /etc/apt/sources.list.d/sora.sources`, `appstreamcli refresh-cache --force`, capture TANA_TEST/TANA_CAPTURE, puis tout retirer.
- Résultats : ctest 64/64, check.sh success ×2, publié (0.1~preview102), tomo 0.1.0-2 publié avant.

## 24 décembre 2026 — Tomo 0.1.1-1 (nombre d'échecs à jour)
- Correctif dans ../Tomo (commit 754a109), détails dans ../Tomo/STATUS.md. Paquet construit par `packaging/build.sh`, installé sur Kaji, `scripts/depot/publier.sh` → publié et relu (index : tomo 0.1.1-1).
- Essai des notifications sans session graphique : faux serveur org.freedesktop.Notifications en python-dbus sur le bus de session de Kaji, qui journalise replaces_id et hints.
- La capture Tana de Tomo (preview102) montre encore l'ancien défaut (« 1 fois ») : à remplacer à la prochaine sora-session.

## 24 décembre 2026 — Capture Tana de Tomo (preview103)
- Seule la capture experiments/tana/catalogue/captures/tomo.jpg change (commit ba862e2). Tests et publication : voir STATUS.md (ctest 64/64, check.sh success ×2, index 0.1~preview103).

## 25 décembre 2026 — Tomo 0.1.2-1 (icône dans la zone de notification)
- Dans ../Tomo (commits jusqu'à d0038bf), détails dans ../Tomo/STATUS.md. Publié et relu (index : tomo 0.1.2-1). Rien de changé dans Sora.
- Méthode d'essai d'une icône sans session graphique : petit hôte compilé avec experiments/panel/tray.h (moc de tray.h + programme, Qt6Quick Qt6DBus) qui devient recenseur sur le bus de session de Kaji, puis list(), describeMenu(), image(key, 72, encre), event(), activate().
- Piège : hors écran (QT_QPA_PLATFORM=offscreen), Qt ne cherche les icônes que dans `:/icons` : `QIcon::setThemeSearchPaths({"/usr/share/icons"})` et `setThemeName("hicolor")` dans l'hôte. Autre piège : `timeout` sur l'hôte perd sa sortie (tampon non vidé).

## 25 décembre 2026 — Tomo 0.1.3-1 (phase 1b complète)
- Dans ../Tomo (commit ab52814) : arrêt d'urgence, Arrêter Tomo, Exporter et Pause sans limite dans la fenêtre ; aucune inférence en pause même pour une suggestion acceptée. Détails dans ../Tomo/STATUS.md. Publié et relu (index : tomo 0.1.3-1). Retour de Getsugah : l'icône de Tomo s'affiche bien dans la zone.

## 25 décembre 2026 — Tomo 0.1.4-1 (phase 2 : présence et jeux)
- Dans ../Tomo (commit 1c6af29), détails dans ../Tomo/STATUS.md. Publié et relu (index : tomo 0.1.4-1), installé sur Kaji ; service confiné vérifié : SetLockedHint sur la session tty1 → « verrouille » puis « bureau », faux `reaper SteamLaunch AppId=570` → « jeu » puis « bureau ».
- Méthode : verrou et inactivité simulés par `sudo busctl --system call org.freedesktop.login1 /org/freedesktop/login1/session/_33390 org.freedesktop.login1.Session SetLockedHint b true` (et SetIdleHint) ; jeu Steam simulé par un python qui se renomme `reaper` (prctl PR_SET_NAME) avec les arguments `SteamLaunch AppId=N` ; GameMode par `gamemoderun sleep` (paquet gamemode installé sur Kaji pour l'essai).
- Mesure au repos : première version 1,04 réveil/s (seuil dépassé, GameMode et /proc interrogés toutes les 15 s) ; corrigée (GameMode par signaux, Steam 30 s) : 0,72 réveil/s, 0,020 % CPU, 9,0 Mio.
- Piège : un `wait` dans le même shell que des services lancés en arrière-plan attend aussi les services (la commande a dépassé sa limite).
- Pour Sora, à proposer : le shell ne renseigne pas IdleHint de logind (KIdleTime seulement) ; la classe « inactivité » de Tomo reste inerte sans cela.

## 25 décembre 2026 — Shinka 0.20.3 et Tomo 0.1.5 (état de génération)
- Accord de Getsugah pour modifier Shinka. ../Shinka (commit e9a4eec) : `/api/status` indique `generating` (compté jusqu'à la fin du flux ou au départ du client, par un garde tenu dans le corps de réponse) et `last_generation_end`. `cargo test --release --offline` 32+7 (1+4 ignorés), clippy sans avertissement. Paquets shinka, shinka-cli, shinka-server 0.20.3-1 construits par `bash packaging/build.sh` (moteur 13530-1 inchangé, non republié), publiés et relus.
- ../Tomo (commits 195485f, puis suivi) : attente de la fin des générations avant une analyse (5 s, 2 min au plus), notée dans le rapport ; résultat d'une unité libérée dès son échec lu dans le signal Service (affichait « success »). Publié et relu (tomo 0.1.5-1). Mesure au repos : 0,74 réveil/s, 0,019 % CPU, 9,1 Mio.
- Méthode d'essai réel de Shinka sur Kaji sans profil : `XDG_DATA_HOME=<tmp> shinka optimize --engine ~/.cache/shinka-test/bin/llama-completion --model ~/.cache/shinka-trials/instructions/Qwen3.5-9B-Q4_K_M.gguf --context 4096 --budget-seconds 300`, puis `shinka serve --engine … --profile 1 --port 8790`. Sans `--engine`, « llama-completion: No such file or directory ». Dossier temporaire supprimé, GGUF conservé.
- État laissé sur Kaji : tomo 0.1.5-1 installé, service arrêté (comme avant l'essai) ; paquet gamemode installé pour les essais.

## 25 décembre 2026 — Tomo 0.1.6-1 (Git et santé, fin de la phase 2)
- Dans ../Tomo (commit af7c2b2), détails dans ../Tomo/STATUS.md. Publié et relu (index : tomo 0.1.6-1). Mesure au repos : 0,74 réveil/s, 0,020 % CPU, 9,1 Mio.
- Git : dépôts listés dans `capteurs.git` (vide par défaut), inotify, rien n'est lu dans le dépôt. Santé : `GetState("mamori")` de Musubi toutes les 30 min, lecture seule.
- Essai du service installé et confiné : politique temporaire avec un dépôt d'essai → « developpement », projet « depot-essai » ; relevé Musubi à 2 min (rien à signaler sur Kaji). Politique de Kaji rétablie (aucun fichier, comme avant) ; service arrêté comme avant.
- Méthode de lecture de Musubi en JSON : `busctl --system --json=short call org.musubi.Manager1 /org/musubi/Manager1 org.musubi.Manager1 Describe s mamori` (la sortie texte de busctl échappe mal le JSON).

## 25 décembre 2026 — Tomo 0.1.7-1 (phase 3 : habitudes)
- Dans ../Tomo (commit aee1a7b), détails dans ../Tomo/STATUS.md et docs/DECISIONS.md. Publié et relu (index : tomo 0.1.7-1). Installé sur Kaji : la vraie base est passée au schéma 2 au démarrage, suggestions conservées ; service arrêté comme avant.
- Critères : 6/6 habitudes plantées, 0 sur bruit, abandon obsolète en 20,5 jours, préférence confirmée seulement contestée. Robustesse : 289/300 sur 50 graines (`scenarios/generer.py --graines N DOSSIER`).
- Réglage par simulation : les valeurs de l'étude (demi-vie 30 j, Wilson bilatéral ≥ 0,6) ne donnaient que 77 % de rappel ; retenu : demi-vie 45 j, Wilson unilatérale ≥ 0,55. Variables d'essai temporaires retirées avant l'enregistrement.
- Mesure au repos : 0,77 réveil/s, 0,018 % CPU, 9,4 Mio.
- Piège : `sqlite3` n'est pas installé sur Kaji ; copie de base par `sqlite3.connect(...).backup()` en Python (source ouverte en lecture seule, `mode=ro`).

## 25 décembre 2026 — Tomo 0.1.8-1 (phase 4 : moteurs évalués)
- Dans ../Tomo (commits 9cee9df, 57f55e3, a24948f), détails dans ../Tomo/STATUS.md et docs/DECISIONS.md. Publié et relu (tomo 0.1.8-1). Installé sur Kaji : base réelle migrée au schéma 3 ; service arrêté comme avant.
- Analyse en flux, abandonnée quand une discussion Shinka commence : la discussion démarre 0,36 s après sa demande (critère < 1 s). Un correctif dans Shinka a été essayé puis annulé : sans effet mesurable une fois Tomo en flux. Shinka n'a pas été modifié.
- Banc `tomo eval` (54 cas), qualification par modèle servi (empreinte = profil Shinka), bouton « Évaluer ». Un moteur non évalué ne reçoit plus rien : sur le PC, cliquer « Évaluer » après la mise à jour.
- Essais : Qwen3.5 9B qualifié (100 %) ; Qwen3.5 4B qualifié seulement avec schéma JSON imposé (carte 100 %, processeur 98 %, 22 s par cas) ; Gemma 4 E4B et gpt-oss 20B non qualifiés. Modèles téléchargés supprimés, fichiers préexistants (~/.cache/shinka-trials) conservés.
- Mesures : relais Python d'essai vers le socket de llama-server (`/tmp/shinka-*/model.sock`), pour mesurer température 0 et schéma sans toucher à Shinka.
- Pièges : `cargo test` ne reconstruit pas le binaire du service, relancer `cargo build` avant un essai réel ; à température 0,2 la qualification variait d'un passage à l'autre.
- À proposer : Shinka devrait accepter `response_format` (sa liste de champs le refuse).
- Mesure au repos : 0,80 réveil/s, 0,020 % CPU, 9,5 Mio.

## 25 décembre 2026 — Shinka 0.20.4-1 (response_format)
- Dans ../Shinka (commit 0a45c6a), à la demande de Getsugah : `response_format` accepté sous les formes OpenAI `text`, `json_object`, `json_schema` (schéma de 16 Kio au plus), transmis à llama-server. Une grammaire brute reste refusée (400). Détails dans ../Shinka/TESTING.md.
- Vérifié : `cargo test --release --offline` (32 et 7 réussites) ; serveur empaqueté extrait (binaire et moteur du paquet) : schéma imposé, épisodes limités à l'énumération, grammaire brute refusée ; banc de Tomo avec `schema = true` à travers Shinka : 54/54.
- Publiés et relus : shinka, shinka-cli, shinka-server 0.20.4-1 ; moteur 13530-1 inchangé.
- Tomo (commit f32336c) : commentaires mis à jour ; `schema` reste désactivé par défaut, car Shinka 0.20.3 refuserait la requête. Sur le PC, après la mise à jour de Shinka : `schema = true` dans le `[[moteur]]`, puis « Évaluer ».

## 25 décembre 2026 — Tomo 0.1.9-1 (phase 5, sans les fiches Shinka)
- Dans ../Tomo (commits 2e9ac19, f976672, b288525, 500ccec, 9833ccb), détails dans ../Tomo/STATUS.md et docs/DECISIONS.md. Publié et relu (tomo 0.1.9-1, sha256 c1d45c31…). Installé sur Kaji : base réelle migrée au schéma 4 ; service arrêté comme avant.
- Ressemblances par famille (N0) : scénario `semblables`, 20/22 retrouvés (91 %), 0 rapprochement à tort. Une suggestion en attente couvre sa famille (sinon la tempête de 30 unités `essai-NN` dépassait le budget).
- Procédures observées, jamais exécutées : processus arrêté ou réduit, unité de nouveau réussie après une vraie relance (`reset-failed` ne compte pas, vérifié sur Kaji), santé rétablie.
- Consolidation : après 10 min de verrou, lots de 300 lignes à 1 par seconde, point de reprise en base. Lot le plus long 4,8 ms sur une grosse base ; sur Kaji (`busctl call org.freedesktop.login1 /org/freedesktop/login1/session/ID … SetLockedHint b true/false`), arrêt 7 ms après le retour, aucun lot ensuite.
- Tests : `cargo test --release` 14/19/23. Mesure au repos : 0,75 réveil/s, 0,019 % CPU, 9,7 Mio.
- Non fait : fiches Shinka et `suggest`. Le service confiné (`ProtectHome=read-only`) ne peut pas ouvrir la base SQLite (WAL) de Shinka, même `mode=ro`. Décision demandée à Getsugah : (A) donner au service l'écriture sur le dossier de la mémoire de Shinka, (B) service D-Bus de Shinka limité à list/recall/get/suggest (recommandé), (C) renoncer.

## 25 décembre 2026 — Shinka 0.20.5-1 et Tomo 0.1.10-1 (fiches Shinka, fin de la phase 5)
- Choix de Getsugah : option B. Shinka (commit 1010f34) : service D-Bus de session `org.shinka.Memory1`, activé à la demande (`/usr/share/dbus-1/services/org.shinka.Memory1.service`, `shinka memory-service`, arrêt après 60 s sans appel), méthodes Search (fiches actives), Get (`null` si oubliée), Suggest (« à vérifier »). Test `python3 tests/memory-bus.py` (dbus-daemon privé avec dossier de services) ; `cargo test --release --offline` 32 et 7 ; `tests/memory.py`, `tests/yume.py`. Publiés et relus : shinka, shinka-cli, shinka-server 0.20.5-1 (moteur 13530-1 inchangé). shinka-cli et shinka-engine sont maintenant installés sur Kaji (ils ne l'étaient pas).
- Tomo (commits ad818d0, e935c19) : `capteurs.shinka` (désactivé par défaut), fiches relues à chaque « Pourquoi ? », envoyées comme données avec l'analyse, analyse masquée si une de ses fiches est oubliée ; bouton « Proposer à Shinka », `tomo propose ID`. Publié et relu (tomo 0.1.10-1, sha256 9b6f39bb…), installé sur Kaji, service arrêté comme avant.
- Méthode d'essai sans toucher à la vraie mémoire de Shinka : lancer soi-même `XDG_DATA_HOME=<dossier temporaire> shinka memory-service` en boucle sur le bus de session ; il détient le nom, l'activation ne lance donc jamais le service sur la vraie mémoire (vérifier par `GetConnectionUnixProcessID` puis `/proc/PID/environ`). Faux moteur compatible OpenAI en Python (réponse SSE), qualifié en insérant une ligne `capabilities` dans la base d'essai.
- Défauts trouvés par l'essai réel et corrigés : un service `Type=simple` passait pour réussi dès son lancement ; une suggestion d'échec restait en attente après une réussite. Piège d'essai : `reset-failed` puis `systemd-run` sur une unité transitoire n'est pas une relance ; utiliser `systemctl --user restart`.
- Le mode auto a refusé d'écrire des fiches d'essai dans la vraie mémoire de Shinka : bien, d'où la méthode ci-dessus.
- Tests Tomo : `cargo test --release` 14/20/24. Mesure au repos : 0,74 réveil/s, 0,020 % CPU, 9,9 Mio.

## 25 décembre 2026 — Tomo 0.2.0-1 (phase 6 : actions sous garde)
- Dans ../Tomo (commits ab1c9b9, 46cb61c), détails dans ../Tomo/STATUS.md et docs/DECISIONS.md (phase 6). Publié et relu (tomo 0.2.0-1, sha256 37ed5c19…). Installé sur Kaji : base réelle migrée au schéma 5 ; service arrêté comme avant.
- Catalogue fermé de quatre actions, rien de destructeur : relancer une unité de la session, relancer un service système (Musubi `mamori · restart_unit`), mémoire compressée (Musubi `mamori · zram = true`, annulable), ouvrir Musubi. Action construite par le N0 avec la suggestion ; `Act(id)` ne porte aucun paramètre ; garde pure (politique `[actions]`, pause/STOP, une action par suggestion, idempotence 10 min, 6 par heure) ; table `actions` écrite « en-cours » avant l'exécution, « interrompue » et jamais refaite après un arrêt.
- Musubi : polkit ne peut pas demander de mot de passe à un service utilisateur, donc la fenêtre ou la CLI fait l'appel et rend compte ; le service relit l'historique de Musubi (`History`) au lieu de croire le client. Application : unité transitoire `app-tomo-…` (`Type=exec`, `ExitType=cgroup`) qui lance `gio launch` hors du confinement ; dépendance `libglib2.0-bin` ajoutée.
- Vérifié : scénarios `actions`, `injection-actions`, `actions-arret` (0 exécution sans autorisation, 0 double, y compris 40/200/500 arrêts aléatoires) ; sur Kaji, relance réelle par le démon d'essai puis par le service installé et confiné (échec reconnu, réussite « active », refus « déjà faite » et « moins de 10 minutes », appels D-Bus forgés refusés et audités) ; application réelle survivant à `gio`. Tests `cargo test --release` 15(+1 ignoré)/22/27. Mesure au repos : 0,72 réveil/s, 0,020 % CPU, 9,9 Mio.
- Non vérifié : appel Musubi réel (mot de passe administrateur dans une session graphique, absente sur Kaji) et bouton « agir » des notifications. À essayer sur le PC.
- Piège corrigé : `packaging/build.sh` empaquetait le dernier commit mais lisait la version dans l'arbre de travail ; un paquet « 0.2.0 » avec le code 0.1.10 a été construit avant le commit (jamais publié). Version désormais lue dans le commit. Toujours commiter avant `packaging/build.sh`.
- Hashi laissé hors du catalogue : aucune situation observée par Tomo ne l'appelle.

## 25 décembre 2026 — Tomo 0.3.0-1 (phase 7 : plusieurs machines)
- Dans ../Tomo (commits 4162452, 2a1339a), détails dans ../Tomo/STATUS.md et docs/DECISIONS.md (phase 7). Publié et relu (tomo 0.3.0-1, sha256 e8ce1d45…). Installé sur Kaji ; service arrêté comme avant ; `~/.config/tomo` vide comme avant.
- Moteurs distants en TLS : client rustls (aws-lc-rs, comme le serveur Shinka ; crates déjà dans le registre local, `cargo build --offline`), jeton Bearer en fichier refusé s'il n'est pas privé, `certificat` épinglé exactement. Moteur distant en http ou jeton sans TLS refusés par la politique. Shinka n'a pas été modifié (il sert déjà en TLS avec jeton).
- Liste `donnees` par moteur (situation, episodes, journal, fiches ; distant par défaut : situation et episodes), appliquée à la requête, au schéma, à la lecture des fiches et au banc. Bascule : moteur local évité si jeu, discussion Shinka ou `gpu_busy_percent` ≥ 70 % ; le rapport dit où l'analyse est partie. « Vérifier les moteurs » (`CheckEngines`, `tomo engines`) ; aucun relevé périodique des machines.
- Vérifié : test de bout en bout avec faux Shinka local et faux Shinka distant TLS (certificat openssl, adresse réseau de Kaji) ; vrai `shinka serve` TLS sur 192.168.1.32 avec le micro-modèle `~/.cache/shinka-test/stories.gguf` (copié dans un dossier temporaire, données Shinka temporaires) : analyse basculée vers Kaji, réponse reçue ; service confiné : Kaji joignable. Tests 17(+1)/24/28. Mesure au repos : 0,72 réveil/s, 0,019 % CPU, 11,1 Mio.
- Pièges : `openssl req -x509` fait un certificat CA:TRUE refusé par webpki comme certificat de serveur, d'où l'épinglage ; `shinka optimize --model` attend un chemin, pas un identifiant ; `shinka serve` refuse `max_tokens` supérieur au contexte (400) ; le filtre des données devait garder le journal des cas du banc (corrigé avant publication).
- Non fait, volontairement : flux externes (calendrier, versions, web) et Hashi, sans situation qui les demande. Non vérifié : vrai jeu ou vraie charge GPU, vrai modèle qualifié sur Kaji.

## 25 décembre 2026 — Tomo dans le centre de contrôle (phase 8 de Tomo, non publié)
- Shell : `experiments/panel/tomo.h` (TomoLink : présence de org.sora.Tomo1, Status et Suggestions relus au signal Changed, Respond/Pause/Resume/ObserveOnly ; ActiveApplication : `org.sora.ActiveApplication1` sur `/ActiveApplication`, Watch/Unwatch/Changed, rien de diffusé sans abonné, identifiant seulement, une seconde de stabilité). `ControlCenter.qml` : tuile Tomo à côté de Zen, page « tomo ». Symbole `tomo` (render-icons.py). `/TomoTest` en --selftest.
- Suite : `experiments/desktop/fake-tomo` (deux suggestions, journal des appels, abonné à l'application active) et étape SORA_TOMO_OK dans check.sh : tuile absente sans service, présente avec, réponse, pause et reprise par clics, retrait de la tuile et de l'abonnement à l'arrêt.
- Commandes : `cmake --build /tmp/tmp.gEWF9DZ2oA`, `ctest --test-dir /tmp/tmp.gEWF9DZ2oA` (64/64), `bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA`.
- Résultats : premier passage en échec à l'étape Tomo (`qdbus6` n'appelle pas les propriétés : méthode `describe` ajoutée), puis faux service non exécutable (corrigé), puis échec connu du menu de Hako (ligne « windows active », déjà vu avant cette session), puis `success` trois fois (/tmp/tmp.7eYMjZNYEe, /tmp/tmp.OwVCEx2jn3, /tmp/tmp.sfRSMHLzNs ; le texte de la tuile a changé entre les deux premiers et le dernier).
- Maquettes : `docs/captures/tomo/`. Texte de pause raccourci (« En pause ») : la tuile coupait « En pause jusqu'à… ».
- Non publié : le critère de la phase 8 est la validation visuelle de Getsugah. Tomo 0.4.0 commité (../Tomo e7088ea), pas publié non plus.
- Publication après validation de Getsugah : sora-session 0.1~preview104 (commit 1b86d16, sha256 f7e28f98…) et tomo 0.4.0-1 (sha256 e5378d94…), publiés et relus. `package.sh` produit `sora-session.deb` et laisse un dossier `pkg.*` dans le dossier de sortie : renommé en `sora-session_0.1~preview104_amd64.deb`, dossier retiré. Kaji : tomo 0.4.0 installé, sora-session impossible à installer (dépendances de session absentes, Kaji n'est pas un poste Sora). Non vérifié : la tuile avec le vrai Tomo dans la session de Getsugah.


## 25 décembre 2026 — Phase 9 de Tomo (inactivité, matériel, machines)
- Shell : `experiments/panel/power.h` pose `SetIdleHint` (logind, session `auto`, appel non bloquant) par une échéance KIdleTime de min(5 min, extinction d'écran), le retire au retour d'activité et au démarrage ; journal `SORA_IDLE hint true|false`. check.sh : remise à faux avec le verrou d'essai, contrôle du journal, valeur de logind seulement si la session est `wayland` ou `x11` ; le pointeur d'essai lève la marque.
- Piège : depuis la session texte de Kaji (tâche lancée hors session graphique), logind refuse `SetIdleHint` (« Access denied ») ; la vérification de logind est donc conditionnelle. Vérification en VM écartée : il faudrait 5 min d'inactivité réelle dans l'invité.
- Tomo 0.5.0 (../Tomo 6e2b7c7, c784ed3) : `hardware.rs` (/proc/stat, DRM, hwmon nommé, statvfs, interfaces avec `device`), table `measures` (schéma 6, agrégats horaires 8 semaines), statut `materiel`/`memoire`/`tendances`/`machines`, lignes Processeur, GPU, Stockage, Réseau, Machines dans la fenêtre. Hashi : noms lus dans `~/.local/share/hashi/trusted.toml`, chaque heure ; disponibilité seulement par « Vérifier les moteurs ».
- Résultats : Tomo 19 (+1) / 24 / 31 tests ; relevé réel de Kaji correct ; mesure 900 s : 0,83 réveil/s, 0,030 % CPU, 11,1 Mio. Sora : ctest 64/64, check.sh success, échec Hako connu, puis deux success consécutifs. Publiés : tomo 0.5.0-1 (841b0fde…), sora-session 0.1~preview105 (0082bd42…).
- Limites : « inactif » non vérifié sur une session graphique réelle ; aucune machine Hashi réelle (fichier absent sur Kaji) ; consommation GPU lue pour amdgpu seulement ; les écarts ne sont pas encore interprétés (phase 10).

## 26 décembre 2026 — Tomo 0.6.0 à 0.11.0 (phases 10 à 15)
- Dans ../Tomo, un commit par phase (f302c48, 38605bd, b12fcb4, 8405057, 3681c93, b253049, 9e44e06), suivi 29898c7. Méthodes, chiffres et pistes écartées dans ../Tomo/docs/DECISIONS.md.
- Phase 10 : réglée sur une simulation de 8 semaines (`tests/ecarts.rs`, `TOMO_SEED`, `TOMO_AVEUGLE=1`). Pistes écartées dans l'ordre : lissage traversant les changements de contexte, dispersion du contexte entier (masquait la sauvegarde de 3 h), apprentissage sur valeurs brutes (les pics bénins gonflaient la variance), quantile seul (circulaire). Retenu : valeur lissée, séries brèves apprises après coup, persistance de 5 min. Résultat sur 12 graines : 92 à 100 % trouvées, 0 fausse alerte.
- Phase 13 : la première règle d'escalade (deux raisons d'urgence ou de complexité) donnait 16 escalades inutiles sur 24 ; l'intérêt appris de l'utilisateur est devenu obligatoire, pour 0 inutile sur 23.
- Phase 14 : la vraie requête GitHub depuis Kaji renvoie llama.cpp `v1.2.0`, un changement de numérotation à connaître.
- Vérifié : tests 21 (+1) / 32 / 2 / 39 ; base réelle de Kaji (copie) migrée de 6 à 8 sans perte ; essai de bout en bout et captures des pages ; mesure au repos 0,76 réveil/s. tomo 0.11.0-1 publié et relu (827deda5…), installé sur Kaji, service arrêté. Sora inchangé, pas de sora-session.
- Limites : rien de vérifié sur le PC de Getsugah ; interface Kura reportée (dépôt squelette, travail verrouillé ailleurs) ; N1 non activé ; phase 15 à valider.

- Retour de Getsugah (26 déc.) : tomo 0.11.0 installé sur le PC, page « Projets et tâches » correcte.

## 26 décembre 2026 — Tomo 0.11.1 (politique modifiable depuis la fenêtre)
- Demande de Getsugah : rendre la déclaration de Shinka claire. ../Tomo fd46893 : « Modifier » et « Déclarer un moteur » ouvrent ~/.config/tomo/policy.toml dans l'éditeur (copie de l'exemple si absente) ; erreur sur une ligne, rechargement, redémarrage proposé si capteurs ou sources changent. Le service ne l'écrit toujours pas.
- Vérifié sur Kaji avec un service d'essai et des captures ; ouverture réelle de l'éditeur non vérifiée (pas de session graphique). tomo 0.11.1-1 publié et relu (646b2c40…).

## 26 décembre 2026 — Shinka 0.20.6 (bouton Démarrer)
- Demande de Getsugah : servir un profil sans discussion. ../Shinka 8203cad : page Modèles, « Démarrer » (profil servi sur 127.0.0.1:8787, page inchangée), « En service sur 127.0.0.1:8787 » et « Arrêter » sur le modèle servi.
- Test : `PATH=/usr/lib/shinka/engine:$PATH SHINKA_START_TEST_MODEL=…/stories.gguf bash tests/memory-chat.sh` → contrôles existants OK et « Démarrer et Arrêter : OK » (API /health joignable, page non changée, port fermé après arrêt). Pas de capture graphique.
- shinka, shinka-cli, shinka-server 0.20.6-1 publiés, relus, installés sur Kaji. GitHub de Shinka non poussé.
- Question en attente : bouton de bascule Processeur / Carte graphique pour libérer la VRAM en jeu (relance de llama-server avec --gpu-layers 0, moins de threads, priorité basse).

## 26 décembre 2026 — Shinka 0.20.7 (bascule carte / processeur)
- Demande de Getsugah : garder le modèle actif pendant un jeu gourmand en VRAM, avec choix des cœurs. ../Shinka 5af69e3 : bascule « Carte / Processeur » et « Cœurs » sur le modèle en service ; relance du réglage avec `shinka serve --processor --threads N` (carte masquée comme Shikō, nice 10 jamais relevé) ; choix mémorisé ; `tuning.processor` dans /api/status.
- Test réel : `PATH=/usr/lib/shinka/engine:$PATH SHINKA_START_DEVICE=Vulkan0 SHINKA_START_TEST_MODEL=…/stories.gguf bash tests/memory-chat.sh` → tous les contrôles OK, « Bascule carte / processeur : OK (nice 10, /dev/dri 2 -> 0) », « Démarrer et Arrêter : OK ». Capture de la ligne vérifiée (état raccourci après une première capture tronquée). cargo test : 33 (+1) et 7 (+4) OK, clippy sans avertissement.
- Corrigé pendant le test : nom setEngine déjà pris (renommé switchEngine) ; setpriority(10) aurait échoué si le parent avait déjà une priorité plus basse.
- shinka, shinka-cli, shinka-server 0.20.7-1 publiés, relus, installés sur Kaji. GitHub non poussé. Limite : pas mesuré pendant un vrai jeu ; Tomo ne lit pas encore tuning.processor.

## 26 décembre 2026 — Tomo 0.11.2 (« Évaluer » ne faisait rien)
- Diagnostic par ssh sur le PC (getsugah@192.168.1.5, ~/.ssh/kaji_to_sora) : moteur déclaré correctement, Shinka 0.20.5 en service mais jamais sollicité ; Tomo en mode Observation → Eval refusé, erreur affichée en haut de la fenêtre.
- ../Tomo fc35d2a : banc permis en pause et observation (seul l'arrêt d'urgence bloque), échecs du banc en rouge sous le moteur et dans `tomo eval`, section Moteurs d'analyse remontée sous le mode (demande de Getsugah).
- Essai sur Kaji (dbus-run-session, observation, moteur injoignable) + capture ; tests Tomo OK. tomo 0.11.2-1 publié, relu, installé sur Kaji. Le PC a encore Shinka 0.20.5 et tomo 0.11.1 : mise à jour à faire par Getsugah.

## 26 décembre 2026 — Hako : icônes par type de fichier (preview106)
- Demande de Getsugah : distinguer les types de fichiers et les dossiers dans Hako. Nouveau experiments/desktop/FileIcon.qml (couleur + pictogramme + extension par type), glyphes archive/disc/slides/sheet/code/text/package/font/app dans Glyph.qml, `kindOf`/`placeOf` dans hako.cpp, pictogramme sur Bureau/Documents/Téléchargements/Musique/Images/Vidéos.
- Piège : Debian 13 nomme les ISO `application/vnd.efi.iso` (sous-classe de `vnd.efi.img`), plus `x-cd-image` → ajouté au type disque et aux archives (Tsutsumi les ouvre déjà).
- Le test `couleurs` exige « // fixe » sur chaque ligne d'une table multiligne.
- Essai VM : Hako est réglé en simple clic ; un double-clic ouvre deux fois le fichier (Firefox via xdg-open). Utiliser des clics simples.
- Codex avait publié preview102 à preview105 entre-temps : version passée à preview106 (commit 2b65d39). Un paquet construit par erreur avec la version 105 a été refusé par publier.sh (déjà présent) puis supprimé localement.
- ctest 64/64 ; check.sh : success, un échec de minutage (verrouillage), puis deux success consécutifs (UikLrnPXPt, AJxpAiKgNX). Publié et relu, contrôlé dans la VM. Non vérifié sur le PC.

## 26 décembre 2026 — Tana : fiche de Takumi (preview107)
- Demande de Getsugah : fiche de Takumi (../Takumi, imprimante 3D) comme les autres applications du dépôt. a8884d8 : composant `io.github.getsugah.takumi` dans sora.xml (launchable `takumi.desktop`, AGPL-3.0-or-later), icône 128 px tirée de l'icône SVG du paquet, capture 1200 × 794 de la Vue 3D (essai sur simulateur). `takumi` ajouté à la liste de publier.sh, DEPOT.md à jour (289a5f4).
- Écart corrigé : takumi 0.1.0~alpha1+git20261226.7e97fb1 avait d'abord été publié par `docker exec` + aptly directs (signature vérifiée correcte, clé A83266C1…). Désormais : publier.sh seulement. Règle « Dépôt APT Sora : toute nouvelle application » ajoutée à ../AGENTS.md (paquet + fiche + preview, à la demande de Getsugah).
- Tests : `cmake --build /tmp/tmp.gEWF9DZ2oA` (rien à faire), `ctest --test-dir /tmp/tmp.gEWF9DZ2oA` 64/64 ; check.sh : échec de minutage connu au menu de Hako (ligne 1093, 3YWSKrwIz8), puis deux success consécutifs (DwJ98ivhyZ, zeiLpER8lO).
- Paquet : décorations compilées depuis le commit, `SORA_DECORATION_BUILD=… scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA dist/preview107`, renommé `sora-session_0.1~preview107_amd64.deb` (eced848d…), publié et relu par publier.sh.
- Non vérifié : affichage de la fiche dans Tana (pas d'essai TANA_CAPTURE), installation sur le PC de Getsugah.

## 26 décembre 2026 — Essai des apps sous GNOME (VM, sans changement de code)
- Question de Getsugah : les apps (surtout autonomes : Shinka, Takumi…) fonctionnent-elles sur une Debian GNOME ? GNOME Shell 48 minimal installé dans la VM et lancé par le greeter Sora (`SORA_GREETER_CMD` → `gnome-shell --wayland --display-server` ; gnome-session échoue car la session greetd n'est pas de type wayland).
- Shinka, Takumi, Tomo (paquets autonomes) : s'ouvrent et s'affichent comme sous Sora, avec en plus une barre de titre blanche (décoration Qt pour GNOME), restée blanche même en `color-scheme prefer-dark` (pas de portail dans ce GNOME minimal : non concluant).
- Apps du paquet sora-session (Hako, Fude, Kagami, Tsutsumi, Myaku, Tana, Kotoba) : sans `SORA_UI_PATH=/usr/lib/sora/ui`, « module Sora.UI is not installed » ; leurs .desktop sont dans /usr/lib/sora/share (invisibles hors session Sora). Avec la variable : rendu identique, Hako sans barre en double, les autres avec la barre blanche.
- Kura (GTK) : pas de fenêtre, mais la console GNOME non plus → limite du GNOME minimal, non concluant.
- VM remise en état : config greetd d'origine, GNOME, takumi, tomo, kura purgés, session Sora vérifiée.

## 26 décembre 2026 — Tana : Takumi prépare les impressions (preview108)
- Demande de Getsugah : préparation des impressions dans Takumi sans OrcaSlicer ni Flash Studio, en autonomie, publication à la fin. Takumi phase 3 (../Takumi 2d83004, 4c5142d) : page « Préparer », découpage par le moteur Orca 2.5.4 du nouveau paquet `takumi-orca` (moteur sans interface + profils Adventurer 5M, `outils/paquet-orca.sh`, dépendance de `takumi`, pas d'application donc pas de fiche).
- 9088f71 : fiche de Takumi (résumé, description, mots-clés), capture 1200 × 794 de la page Préparer (essai sur simulateur), `takumi-orca` dans la liste de publier.sh, DEPOT.md.
- Tests : `cmake --build /tmp/tmp.gEWF9DZ2oA` (rien à faire), `ctest --test-dir /tmp/tmp.gEWF9DZ2oA` 64/64 ; `bash experiments/desktop/check.sh /tmp/tmp.gEWF9DZ2oA` deux success consécutifs (ThDGCfEd8W, adaa8cV0oM).
- Paquet : décorations compilées depuis le commit (cmake experiments/decoration), `SORA_DECORATION_BUILD=… scripts/kvm/package.sh /tmp/tmp.gEWF9DZ2oA …`, renommé `sora-session_0.1~preview108_amd64.deb` (de64407f…), publié et relu par publier.sh avec takumi-orca 2.5.4-1 et takumi 0.1.0~alpha6+git20261226.4c5142d.
- Non vérifié : fiche dans Tana, installation sur le PC de Getsugah.

## 26 décembre 2026 — Animations des fenêtres (preview109)
- Getsugah trouve l'ouverture et la fermeture « sèches ». Sur le PC, les effets par défaut de KWin sont chargés (scale, squash…) avec 200 ms. Dans la VM, rien ne s'anime car KWin désactive les animations sous rendu logiciel : pour essayer, ajouter `KWIN_EFFECTS_FORCE_ANIMATIONS=1` devant `exec kwin_wayland` dans /usr/bin/sora-session (VM seulement), puis enchaîner des `screendump` QEMU (~40 ms) et mesurer la luminosité d'une zone.
- package.sh : [Effect-scale] Duration=280, InScale=0.85, OutScale=0.85 ; [Effect-squash] Duration=300 dans /usr/lib/sora/xdg/kwinrc (le ~/.config/kwinrc reste prioritaire).
- ctest 64/64, check.sh trois success consécutifs, preview109 publié et relu, VM remise sans la variable (réinstallation, dpkg --verify OK).

## 26 décembre 2026 — preview110 : boîtes de fichiers, Kotoba, cadre de Hako, règle d'interface
- Boîtes de fichiers Qt par le portail (qt6ct standard_dialogs=xdgdesktopportal + qt6-xdgdesktopportal-platformtheme). KWin ne doit jamais charger ce réglage (attente mutuelle avec xdg-desktop-portal → écran noir au démarrage) : `exec env -u QT_QPA_PLATFORMTHEME SORA_QT_PLATFORMTHEME=… kwin_wayland` dans sora-session, réexport dans start-desktop.
- Kotoba : setConfirmMultilinePaste(false).
- Hako : MouseArea `lasso` avec `parent: grid.contentItem`, z -1, preventStealing ; rectangle du cadre séparé (z 100).
- Essais VM : attention, `pkill -f motif` dans une commande ssh tue la commande elle-même si le motif y figure (utiliser `^/usr/lib/...`) ; `wl-copy` garde la sortie ssh ouverte : `setsid wl-copy >/dev/null 2>&1`.
- Règle commune : design/DESIGN_SYSTEM.md (« Toutes les fenêtres suivent l'interface de Sora »).
- ctest 64/64, check.sh trois success, preview110 publié et relu.

Écran allumé pendant les vidéos (26 décembre 2026, preview111). Getsugah : l'écran s'éteint pendant Prime. Cause (VM, dbus-monitor) : Firefox appelle org.freedesktop.ScreenSaver.Inhibit, le verrou de KWin relaie à org.kde.Solid.PowerManagement.PolicyAgent.AddInhibition (PowerDevil, absent) ; KIdleTime 6.13 ignore les blocages (get_input_idle_notification). Commit 9583e87 : power.h fournit PolicyAgent et org.freedesktop.PowerManagement.Inhibit, lit les verrous idle de logind ; demande en cours = ni extinction, ni veille, ni IdleHint ; à la levée, décompte repris (arm()). Eiga pose ScreenSaver.Inhibit pendant la lecture ; bouton pause d'Eiga qui basculait deux fois (TapHandler de la vidéo) corrigé. check.sh : essai de la demande (python3 Gio, AddInhibition), limite du passage cage 150 → 170 s (le passage dépassait : coupé pendant la capture Musubi « autostart », message « Terminated », sans erreur).
Commandes : cmake --build, ctest 64/64, check.sh /tmp/tmp.SPhF2v5Y6L, /tmp/tmp.raLHyWIxrN, /tmp/tmp.B62jnS79Tv : trois success consécutifs (155 s). VM (extinction 2 min) : vidéo Firefox 3 min sans extinction ni verrouillage, extinction 2 min après fermeture ; Eiga : vidéo de 10 min entière sans extinction, extinction 2 min après la fin, pause = demande levée. preview111 (sha256 a7a0f2bb…) publié et relu, installé dans la VM depuis le dépôt (dpkg --verify OK). Non vérifié sur le PC ni avec Prime lui-même (même appel de Firefox). Non couvert : applications qui n'utilisent que le protocole Wayland idle-inhibit.

Hako « Extraire vers… » (27 décembre 2026, preview112). Demande de Getsugah. Commit cddf096 : entrée du menu des archives (Hako.qml, hako.cpp → tsutsumi --extract-to) ; Tsutsumi ouvre le sélecteur de dossier du portail (FolderDialog, dossier de l'archive au départ), puis extractTo() = rangement de « Extraire ici » dans le dossier choisi ; Annuler = rien. Corrigé au passage : Qt.quit() ne quittait pas Tsutsumi (QQuickView ne relie pas QQmlEngine::quit) — processus resté invisible après Annuler, et bouton Fermer des erreurs inopérant.
Commandes : cmake --build, ctest 64/64, check.sh /tmp/tmp.b3U8JLU8yA, /tmp/tmp.xD3xgMHV3S, /tmp/tmp.5DdAD3QAQu : trois success. VM : zip à deux racines extrait dans Documents/Cible/test, Annuler sans extraction ni processus restant. preview112 (sha256 92228130…) publié et relu, installé dans la VM depuis le dépôt (dpkg --verify OK). Non vérifié sur le PC.

Bulle de mako figée (28 décembre 2026, preview113). Getsugah : notification de capture restée sur l'écran 1080p. Constat sur le PC (ssh, script KWin de lecture listant stackingOrder) : surface mako 376×72 à 4096,112 (DP-2) alors que makoctl list était vide ; journal : « mako: no buffer available » à 10:54:57, juste après deux captures à 5 s d'écart. Retirée à chaud par `makoctl reload` (rien redémarré). Captures de zone bien enregistrées (11:23:57, 1911×907). Commit 73f48b4 : sora-capture remplace sa notification précédente (replaces_id) au lieu d'en empiler. Précaution, cause exacte côté mako non reproduite (VM arrêtée). ctest 64/64, check.sh /tmp/tmp.GGMXJWuyj4, /tmp/tmp.MMdGvhUfSu, /tmp/tmp.3kaEJGXBQf : trois success ; experiments/capture/check.sh : SORA_CAPTURE_OK. preview113 (sha256 d0bde2d3…) publié et relu. Non vérifié sur le PC.

Icône « ne pas déranger » et historique (28 décembre 2026, preview114). Demande de Getsugah. Commit (HEAD~0 avant ce suivi) : Top.qml, icône notifications-disabled entre son et Zen, couleur S.Theme.text si actif, textDisabled sinon, clic = page « notifications » du centre de contrôle (Échap la ferme directement). controlcenter.h : propriétés quiet (lue au démarrage, SessionSettings::notificationState) et notifications (ListNotifications + ListHistory de fr.emersion.Mako, plus récentes d'abord) ; heure notée par le shell (NotificationClosed ou première lecture), mako ne la garde pas ; Tout effacer = DismissNotifications all + masquage des numéros passés (mako n'a pas de commande pour vider son historique) ; clic sur une notification encore affichée = action par défaut. preferences.h : max-history=50 dans la config mako générée. Tuile « Ne pas déranger » : flèche vers la page.
Commandes : cmake, ctest 64/64, check.sh (nouvel essai : historique lu, notification cachée par ne pas déranger présente, vidage) /tmp/tmp.evOcVr31AC, /tmp/tmp.khrXOmmjcW, /tmp/tmp.a7zVbF7fiD : trois success (un échec avant correction : Échap ne doit fermer directement que la page Notifications). VM : icône grisée/claire, historique avec heures, Tout effacer, thème clair vérifié. preview114 (sha256 d151942f…) publié et relu, installé depuis le dépôt (dpkg --verify OK). Non vérifié sur le PC. Limites : heure inconnue des notifications d'avant l'ouverture de session du shell ; historique vidé au redémarrage de mako.

## 28 décembre 2026 — Tomo 0.12.0 (imprimante 3D par Takumi)
- ../Tomo 343f72c : observateur org.takumi.Takumi1 (Consultation), règles fixes (erreur, liaison perdue, pause > 15 min, progression figée 15 min, buse −15 °C / plateau −10 °C sur deux relevés), situations impression-3d, bouton « Proposer la pause à Takumi » (confirmée dans Takumi).
- Essai avec un faux Takumi sur bus privé : suggestion et proposition transmises ; tests Tomo OK. tomo 0.12.0-1 publié, relu, installé sur Kaji. Non vérifié sur la vraie AD5M.

Saccade au déplacement des fenêtres (29 décembre 2026) : d'après Getsugah, elle n'est jamais revenue depuis le relevé du 19 décembre. Considérée comme disparue (cause jamais identifiée) ; à rouvrir seulement si elle réapparaît, avec le relevé décrit plus haut.

Kioku, lot 1 (29 décembre 2026, preview115). Demande de Getsugah (docs/KIOKU.md). Commits efbc6e7, eb160f7, 56e41bb, plus le passage du paquet à preview115. Cœur pur experiments/panel/kiokucore.h (clé d'écran fabricant|modèle|série sinon connecteur, mémoriser sans les fenêtres réduites, appariement en trois passes, placement en pixels si même zone sinon proportions avec titre gardé visible, protection du plein écran, écran absent → principal, fichier JSON version 1). experiments/panel/kioku.h : objet /Kioku (org.sora.Kioku), lecture et placement par scripts KWin éphémères (Snap::runScript), annulation du dernier rappel, réduction d'un plein écran sur demande seulement, applications manquantes rouvertes par Applications::reopen (jamais les jeux ni les fiches cachées ; seconde fenêtre par l'action new-window) puis placées dès qu'elles paraissent (20 s au plus), ~/.config/Sora/Kioku.json écrit par QSaveFile (illisible : mis de côté). Hako, Kagami, Fude (noms d'essai sora-sample-N) rattachés à leur fiche. Dock : icône « Activités » avant Session (dock/6.svg, make-icons.py), menu : rappeler sur cet écran (clic), tous les écrans (bouton écran), options (mettre à jour, renommer, supprimer avec confirmation), mémoriser sous un nom, annuler le dernier rappel, réduire le plein écran.
Commandes : cmake, ctest 65/65 (kioku-test 12/12 : deux fenêtres même application, manquante, revenue d'un autre écran, plein écran, un seul écran, écran absent, résolution, fichier). experiments/kioku/activites.sh (KWin virtuel deux sorties, kioku-host seul) : rappel, un écran, plein écran intouché avec focus gardé, annuler, réouverture, fichier — 4 passes OK. check.sh (nouvel essai SORA_KIOKU_DOCK_OK au pointeur ; largeur du dock 463/526) : /tmp/tmp.8JBYJSGv0L, uRuJEUI2Tz, YQpgikZgqi puis après l'alias 3HzWVEjIXF, Anv1B5BPd9 : success (un échec avant mise à jour de la largeur du dock). VM : mémoriser « travail » au clavier depuis le dock, Kotoba fermé puis rouvert et placé, Hako et Fude remis en place, annuler, options et confirmation de suppression, thèmes sombre et clair. preview115 (sha256 bfe1864c…) publié et relu. Non vérifié sur le PC (deux écrans réels, jeu en plein écran). Limites : fenêtre mémorisée sous la barre du haut remise juste dessous ; pas encore de cartes dans la vue Super (après le lot 1) ; terminaux rouverts dans le dossier personnel.

Hako : Maj+Suppr, volet Propriétés, dossiers automatisés Karakuri ; Zen vidéo annulé (29 décembre 2026, preview116). Demandes de Getsugah. Commits bd083b7 (Maj+Suppr : trashAction « delete » hors corbeille, remove_all sans suivre les liens, confirmation « irréversible », entrée « Supprimer définitivement » du menu ; volet Propriétés refait : type en clair, taille en octets, contenu des dossiers compté 2 s au plus, dimensions, emplacement copiable, « S'ouvre avec » par GIO, dates, accès Vous / Autres comptes, détails techniques repliés ; Zen vidéo annulé dans EVOLUTIONS et DECISIONS), 2b6e0f1 (Karakuri : karakuricore.h, karakuri.cpp dans le shell, objet /Karakuri ; HakoAutomation.qml, pastille sur les dossiers, ligne dans Propriétés ; docs/KARAKURI.md), 8a06d1d (paquet preview116).
Commandes : cmake, ctest 66/66 (karakuri-test 7/7, hako-test étendu : suppression définitive, lien, propriétés). bash experiments/karakuri/check.sh (vidéo copiée lentement puis remux MP4, JPEG, réduction 3000→1920 avec original à la corbeille, ZIP à racine unique ou multiple, tar.gz, déplacement, redémarrage, retrait) : 3 passes OK. check.sh : /tmp/tmp.et9wibXUVH success, ha2JYaaKnd échec (ligne 1094, menu du dock de Hako, intermittent déjà connu), puis ByhB1Mi9o9, HeFlKznmJq, sTAA8B4R4J success consécutifs. VM : Propriétés (fichier, dossier, détails, thèmes sombre et clair), Maj+Suppr protégé par la confirmation, Action automatique réglée à la souris sur Vidéos/Arrivée, MKV déposé → Convertis/vacances.mp4 et notification, pastille, choix de destination par le portail. preview116 (sha256 fdb78ec1…) publié et relu. Non poussé sur GitHub (pas demandé). Non vérifié sur le PC. Limites : type de fichier traduit selon la langue de la session (anglais dans la VM) ; fichiers arrivés session fermée non traités ; sous-dossiers non surveillés ; pas d'enchaînement d'actions.

Karakuri, évolution complète (29 décembre 2026, preview117). Demande de Getsugah (cahier des charges en 14 points). Commits 49194c4 (modèle des règles v2 avec paramètres et conditions ET/OU, reprise des règles v1 ; moteur réécrit en étapes isolées dans des processus à part : outils Debian et nouveau sora-karakuri-task pour libarchive et Vulkan ; systemd-run --scope MemoryMax=70 %, unshare --net, nice et E/S basses, groupe de processus tué à l'annulation ; actions vidéo MP4/MKV/WebM, son Opus/FLAC/Ogg/MP3/WAV, images PNG/WebP/AVIF/JPEG, redimensionnement classique ou haute qualité Real-ESRGAN, métadonnées personnelles ou toutes, OCR, bureautique LibreOffice, extraction sûre et compression, déplacement, renommage, classement, doublons BLAKE3, script ; HakoAutomation.qml en catégories repliables, réglages sous l'action, conditions repliées, suivi et « Arrêter » ; paquet sora-upscale, dépendances de sora-session, installeur et ISO ; docs/KARAKURI.md, DECISIONS), puis paquet preview117.
Commandes : cmake complet, ctest 66/66 (karakuri-test 10/10). bash experiments/karakuri/check.sh (16 lots réels) : 2 passes OK sans moteur haute qualité (refus clair vérifié), 1 passe OK avec SORA_UPSCALE_DIR (Real-ESRGAN sur la RX 6700 XT, 96×64 → 192×128) ; une passe précédente en échec à cause d'une course du script d'essai (corrigée : attente du résultat). check.sh : /tmp/tmp.E7bB324zVp échec (ligne 1094, menu du dock de Hako, intermittent connu), puis NkdxrihJaR et tsT4tfQQHX success consécutifs. VM (vraie session, isolement systemd-run et unshare actifs, sans Vulkan) : règle v1 reprise, fenêtre à la souris en sombre et clair, haute qualité refusée avec sa raison, conditions, photo 3000×2000 → 1920×1280 avec notification, RTF → ODT par LibreOffice, OCR d'image en TXT. Publiés et relus : sora-upscale 0.2.5.0-1sora1 (sha256 caf72c6f…) et sora-session 0.1~preview117 (sha256 77360bce…). Non vérifié sur le PC (VA-API, Vulkan RX 7800 XT). Limites : fichiers arrivés session fermée non traités, sous-dossiers non surveillés, pas d'enchaînement d'actions, haute qualité sans métadonnées ni profil de couleurs.

mako corrigé, bulle figée (31 décembre 2026, preview118). Getsugah : la notification de capture reste affichée, à nouveau. Constat sur le PC (lecture seule) : preview117, makoctl list vide, journal « mako: no buffer available » à 11:46:58, à la seconde de la capture. Bulle retirée par `makoctl reload` (rien redémarré). Cause dans mako 1.10 (identique en 1.11) : send_frame abandonne quand les deux tampons sont tenus par KWin, la surface reste dirty, et set_dirty ignore ensuite toute demande : bulle figée et notifications suivantes invisibles sur cet écran. Reproduit dans un KWin imbriqué (kwin_wayland --virtual, 40 rafales Notify + 4 remplacements + CloseNotification, surfaces comptées par un script KWin) : mako de Debian, 1 « no buffer », surface restée et notification suivante jamais affichée ; mako corrigé, 3 à 39 essais repris, surface retirée, notification suivante affichée puis retirée (3 passes). Commits 312e9d2 (scripts/mako/paquet.sh et tampon-occupe.patch : source Debian 1.10.0-1 vérifiée par sha256, nouvel essai 16 ms puis 250 ms après 60 essais, message une fois par série ; sora-session Depends mako-notifier (>= 1.10.0-1sora1) au lieu de Recommends ; installeur et ISO exigent mako-notifier_*sora*.deb ; DECISIONS ; 0.1~preview118) et suivant (publier.sh admet mako-notifier).
Commandes : cmake complet (un échec d'autogen de tsutsumi-test, fichier moc disparu du dossier de compilation : dossier autogen supprimé, recompilation rc 0), ctest 66/66. check.sh : JGQw8FoNC7 et YepxrPVPXb success avant la recompilation ; ensuite ZtpffvotUf success, puis XAkwfyvxe4, XEJC7zZKQD (deux passages lancés en même temps par erreur) et tnILgCqQnL (seul) en échec ligne 1094, menu de Hako : le dock ne rétrécit pas après le désépinglage (géométrie KWin restée à 526 px de large alors que le shell compte 8 icônes), défaut déjà vu le 29 (E7bB324zVp), sans lien avec mako ; puis IuSCh2FIwW et sA0QwmgrXc success consécutifs. VM : mako corrigé installé par-dessus celui de Debian, notification affichée puis retirée (cas des tampons occupés non produit dans la VM). Publiés et relus : mako-notifier 1.10.0-1sora1 (sha256 ac573e2b…) et sora-session 0.1~preview118 (sha256 ea6aef13…). Sur le PC, le nouveau mako ne tournera qu'à la prochaine ouverture de session après la mise à jour. À faire : enquêter sur le dock qui ne rétrécit pas (check.sh ligne 1094) ; proposer le correctif à mako en amont.

ISO preview118 (31 décembre 2026). Demande de Getsugah, pour son portable Yoga 500-14IHW (Intel Haswell). Commit 5ca4c1d : installer-sora.sh ajoute i965-va-driver aux machines Intel (intel-media-va-driver ne couvre que la 5ᵉ génération et après ; apt-get install -s vérifié). Paquets repris du dépôt Sora, sha256 vérifiées (sora-session 0.1~preview118, mako-notifier 1.10.0-1sora1, musubi 0.5.7-1, sora-upscale 0.2.5.0-1sora1, grub-btrfs 4.14-0sora1). scripts/iso/construire-iso.sh debian-13.8.0-amd64-netinst.iso → dist/iso/sora-debian13-preview118.iso (847 Mo, sha256 aa1b0279…), et variante --essai : installation automatique complète en VM UEFI (/var/tmp/sora-iso3, qemu=0), démarrage sur l'écran de connexion, connexion essai → bureau Sora ; versions installées relues sur le disque (dpkg status). i965 non vérifié (processeur AMD de la VM). Non essayé sur le Yoga.

Portables : luminosité et batterie (31 décembre 2026, preview119). Getsugah, Sora installé sur le Yoga 500-14IHW : batterie affichée mais pas cliquable, touches de luminosité sans effet. Cause : aucune touche de luminosité reliée (seul le volume l'était), îlot limité au pourcentage. Commit c758231 : launcher.js (Monitor Brightness Up/Down → org.sora.ControlCenter brightnessUp/brightnessDown ; pas de 5 %, 2 % sous 10 %, minimum 1 %), indicateur StatusOsd avec pictogramme soleil (Glyph brightness), rétroéclairage choisi par type firmware > platform > raw ; battery.h (sysfs power_supply : energy_* ou charge_* × tension, power_now ou current_now, temps restant ou de charge, santé, cycles ; SORA_POWER_SUPPLY pour les essais), QuickStatus.batteryState, pourcentage de l'îlot cliquable (« + » branché) vers la page « batterie » du centre de contrôle, bouton Batterie de la page principale, lien Réglages d'énergie.
Commandes : cmake rc 0, ctest 67/67 (battery-test 7/7 : énergie, charge, branchée sans charge, absente, sans batterie). check.sh /tmp/tmp.ablydPaG0M et /tmp/tmp.5CckfEDkRX success consécutifs. VM (fausse batterie et faux rétroéclairage par /etc/environment, retirés ensuite) : 62 % dans l'îlot, page Batterie sur batterie (2 h 30, 7,4 W, 75 %, 312 cycles) puis en charge (« + 62 % », 45 min, 15 W), thèmes sombre et clair ; luminosité 50 → 65 % en trois appels, indicateur affiché, descente jusqu'à 2 % ; raccourcis SoraBrightnessUp/Down enregistrés dans kglobalshortcutsrc comme ceux du volume. preview119 (sha256 66d60ff7…) publié et relu. Non vérifié sur le Yoga (touches réelles, vrai rétroéclairage, vraie batterie). À faire : autres touches Fn du Yoga (pavé tactile, mode avion, micro, écran), à relever sur l'appareil (libinput debug-events).

Portables, suite (31 décembre 2026, preview120 et preview121). Relevé sur le Yoga 500-14IHW par ssh (getsugah@192.168.1.80) : intel_backlight seul (raw, max 852), réglé par l'appel du shell (30 → 35 → 30 %) ; BAT0 energy_*/power_now, santé 71 % ; ideapad_acpi (conservation_mode, camera_power, fn_lock, usb_charging, fan_mode) ; i3-4005U sans turbo ni HWP, intel_pstate passif, power-profiles-daemon bascule (pilote intel_pstate, EPB 15 en économie) mais les écarts sont minimes ; 5,3 à 5,6 W au repos écran 30 %, 8,4 W centre de contrôle ouvert (deux kscreen-doctor et nmcli toutes les 6 s). Touches : F1-F3 son, F4 Alt+F4, F5, F6 KEY_TOUCHPAD_OFF/ON sur « Ideapad extra buttons » (pavé bloqué par le micrologiciel, confirmé par Getsugah), F7 KEY_RFKILL (radios basculées par le noyau, vu sur /sys/class/rfkill, Wi-Fi revenu seul), Ctrl+Alt+Tab, Super+P, luminosité sur Video Bus. Essai KWin : raccourcis « Touchpad On/Off/Toggle » enregistrés vides (codes au-delà de 255), essai retiré du Yoga.
Commits a6fa798 (preview120 : radiostate.h, /dev/rfkill, mode avion = toutes radios bloquées, annonce regroupée 400 ms ; specialkeys.h + 70-sora-special-keys.rules uaccess sur « Ideapad extra buttons » ; indicateurs avion et pavé ; centre de contrôle : Devices::refreshRadios sans écrans ni pointeurs, écran principal relu seulement si la liste des écrans change) et 39fa46c (preview121 : Ctrl+Alt+Tab → vue des fenêtres, Super+P → Musubi Écrans par ControlCenter.openScreens). Essais : ctest 69/69 (radiostate 4, specialkeys 3) ; check.sh preview120 KooiJ9qJu8 et HU3liDBo7Z success ; preview121 2fZjvi2fLC échec ligne 1094 (dock, intermittent connu), puis WsgZArQmBB et qIYmDB8rmU success consécutifs. VM : Ctrl+Alt+Tab ouvre la vue, Super+P ouvre Musubi sur Écrans. Publiés et relus : preview120 (f17579fd…), preview121 (0a2a168c…), installés sur le Yoga (apt-get install sora-session ; périphérique des touches Lenovo lisible par la session). Non vérifié sur le Yoga : indicateurs F6/F7, nouveaux raccourcis, consommation centre ouvert. Prochaines tâches : section Batterie (conservation_mode, économies poussées sans USB ni PCIe), réveils du shell au repos (3 % de processeur).

Énergie, section Batterie (31 décembre 2026, preview122). Mesures sur le Yoga avant : processeur déjà en états profonds (C8 à C10 majoritaires, intel_idle), SATA med_power_with_dipm, audio power_save 10 ; Mado à 1 s fait redessiner KWin 21 fois par seconde (5,17 W), à 10 s 3 fois (5,04 W) : gain d'environ 0,1 W, réglage rendu à 1 s. Commit f2926e3 : chargelimit.h (conservation_mode ideapad vers 60 %, sinon charge_control_end_threshold 80 %), sora-charge-limit sous pkexec (org.sora.battery.charge-limit, allow_active yes), Power : économie automatique au débranchement et profil rendu au rebranchement (restoreProfile), Musubi Énergie et veille : carte Batterie. Essais : ctest 70/70 (chargelimit 5) ; check.sh rzRQCrgVPA et YY7C0fYZah success consécutifs ; VM avec fausse batterie (/etc/environment, rétabli) : balanced → power-saver au débranchement, balanced rendu au rebranchement, restoreProfile effacé ; page en thèmes sombre et clair ; pkexec sans mot de passe vérifié (échec attendu sur /sys de la VM, message affiché). Publié et relu (f496c231…), installé sur le Yoga ; sora-charge-limit on/off y bascule conservation_mode (1 puis 0). Non vérifié sur le Yoga : bascule depuis Musubi et profil au débranchement (session à rouvrir).

Grille allégée (31 décembre 2026, preview123, commit 72bfdc9). Masqués de la grille et de la recherche (Applications::reload, supportTools) : qt6ct, org.xfce.mousepad-settings, blueman-manager, blueman-adapters, nm-connection-editor. Applet Blueman non lancé dans une session Sora (drop-in app-blueman@autostart.service.d/sora.conf, ConditionEnvironment=!XDG_CURRENT_DESKTOP=Sora ; blueman-applet + blueman-tray mesurés à 58 + 45 Mo sur le Yoga). Recommends : nm-connection-editor au lieu de network-manager-gnome. Essais : ctest 70/70 ; check.sh ccxyaidp2p échec (dispositions : quart non appliqué, minutage), f4xZ03GTWe échec ligne 1094 (dock, connu), puis I5lgEEAEfi et fUfDpd3CQ6 success consécutifs ; VM : grille sans ces entrées, blueman-manager s'ouvre à la demande, aucun processus Blueman à la connexion ; Yoga : condition vérifiée (unit sautée). Publié et relu (a30bea31…), installé sur le Yoga. La prochaine ISO reprendra preview123 depuis le dépôt.

Yoga, confirmé par Getsugah (31 décembre 2026) : F6 et F7 affichent bien leurs indicateurs (preview120). Dépôt GitHub poussé jusqu'à 48e40f9.
