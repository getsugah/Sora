# Accessoires natifs — après le shell

Noms et bibliothèques proposés, à valider au moment du développement.

Ordre de priorité fixé par Getsugah (18 décembre 2026) : Fude (éditeur de texte), Kagami (photos), Tsutsumi (archives), Tana (logithèque, avec Flatpak et ajout de sources), Myaku (moniteur système), Kazu (calculatrice), puis le reste. Koyomi est pour l'instant remplacé par le calendrier du centre de contrôle (clic sur la date).

| Application | Fonction | Fondation envisagée |
|---|---|---|
| Hako 箱 | Fichiers | Qt6/QML, Rust, UDisks2, XDG, miniatures |
| Kagami 鏡 | Photos | Qt Quick, greffons d'images Qt/KDE, Exiv2 ; visionneuse dans experiments/kagami (preview38), photothèque ensuite |
| Eiga 映画 | Vidéos | experiments/eiga (preview95) : lecture libmpv (décodage VA-API, reprise, pistes son et sous-titres), modification façon « Photos » (couper, recadrer, tourner, miroir, taille, son) enregistrée en copie, assemblage ; ffmpeg h264_vaapi, repli x264 |
| Oto 音 | Audio | Qt Multimedia/FFmpeg, TagLib, MPRIS |
| Tegami 手紙 | Mail | Rust IMAP/SMTP/MIME, SQLite FTS5, OAuth2, Secret Service |
| Fude 筆 | Texte simple | Qt Widgets + KSyntaxHighlighting, première version dans experiments/fude (preview37) |
| Kotoba 言葉 | Terminal | QTermWidget 6 (moteur de QTerminal, issu de Konsole), première version dans experiments/kotoba |
| Myaku 脈 | Moniteur système | procfs/sysfs, fdinfo DRM, C++/Qt ; experiments/myaku (preview43) |
| Kazu 数 | Calculatrice | Rust/Qt |
| Koyomi 暦 | Calendrier | CalDAV si nécessaire |
| Tsutsumi 包み | Archives | libarchive et 7-Zip ; experiments/tsutsumi (preview40), menu de Hako |
| Utsushi 写し | Capture | KWin/portails XDG |
| Kami 紙 | PDF | Poppler Qt6 |
| Tana 棚 | Applications | PackageKit (Debian), libflatpak (Flathub), AppStream, extrepo ; experiments/tana (preview42) |
| Musubi 結び | Administration | Projet existant indépendant |

Hako : sidebar favoris/périphériques/réseau, dossiers bleus, grille/liste, onglets, chemin éditable, panneau détails facultatif, espace libre, opérations asynchrones annulables, aperçu Espace, terminal ici, SMB/NFS/SFTP et Hashi selon support. Recherche sans indexation permanente imposée.

Tegami : trois panneaux, comptes multiples, boîte unifiée, recherche locale, pièces jointes. HTML isolé, JavaScript désactivé, images distantes bloquées par défaut ; moteur de rendu à évaluer (Qt WebEngine est une possibilité, pas une obligation). Aucun navigateur ou suite bureautique maison. Pas de gestionnaire autonome de notes, polices ou mots de passe prévu ; Secret Service reste une infrastructure utile.

## Hako — volet Propriétés

Repris le 29 décembre 2026 (type en clair, taille ou contenu, dimensions, emplacement copiable, application qui ouvre, dates, accès en clair, détails techniques repliés). Principes d'origine ci-dessous.

Le volet d'origine était jugé trop succinct. Appliquer les principes de prise en main de design/DESIGN_SYSTEM.md. Pistes à valider lors de la reprise du volet.

- Afficher le type en langage courant, la taille, l’emplacement copiable, les dates disponibles et l’application qui ouvre le fichier.
- Adapter les informations au contenu, par exemple les dimensions d’une image ou le nombre d’éléments d’un dossier.
- Expliquer qui peut lire ou modifier l’élément. Garder les codes de permissions Unix et le type MIME dans les détails techniques.
