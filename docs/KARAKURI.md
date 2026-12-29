# Karakuri — dossiers automatisés

Demandes de Getsugah (29 décembre 2026) : première version (preview116), puis évolution complète (preview117). Un vrai dossier déclenche une action quand un fichier y arrive. Ce ne sont pas des dossiers virtuels. Principe : la complexité appartient au moteur, jamais à l'interface.

## Usage

Dans Hako, menu du clic droit sur un dossier (ou menu « … » du dossier ouvert) : **Action automatique…**. Les actions sont rangées en catégories repliables. L'action choisie déploie ses réglages essentiels, puis « Conditions (facultatif) », replié. Sans condition, tous les fichiers compatibles sont traités. Un dossier automatisé porte une pastille, et ses Propriétés indiquent l'action. Si un traitement est en cours dans le dossier, la fenêtre l'affiche avec un bouton « Arrêter ». « Arrêter l'action » retire la règle.

| Catégorie | Action | Réglages visibles | Moteur |
| --- | --- | --- | --- |
| Vidéo et audio | Convertir les vidéos | MP4, MKV, WebM (VP9 ou AV1) | FFmpeg : copie des flux compatibles, sinon VA-API, puis logiciel (x264, libvpx-vp9, SVT-AV1) |
| | Extraire ou convertir le son | Opus, FLAC, Ogg Vorbis, MP3, WAV ; qualité standard ou élevée pour les formats avec perte | FFmpeg, copie si le son est déjà au bon format |
| Images et photos | Convertir les images | PNG, WebP, AVIF, JPEG | libvips ; transparence gardée (JPEG : fond blanc, annoncé) |
| | Redimensionner les images | Classique : dimensions maximales (proportions, agrandissement facultatif) ou échelle ; haute qualité : ×2 ou ×4 ; format inchangé ou autre | libvips (Lanczos) ; Real-ESRGAN ncnn Vulkan |
| | Retirer les métadonnées | Données personnelles (GPS, numéros de série, auteur) ou tout | exiftool, sans réencodage ; orientation et profil de couleurs gardés |
| Documents | Reconnaître le texte (OCR) | Français, anglais, les deux ; PDF avec texte ou TXT ; redresser les pages | ocrmypdf et Tesseract ; pages qui ont déjà du texte non retraitées |
| | Convertir les documents | Textes : PDF, ODT, DOCX, TXT, HTML ; tableurs : PDF, ODS, XLSX, CSV ; présentations : PDF, ODP, PPTX | LibreOffice sans interface, profil à part, macros désactivées |
| Archives | Extraire les archives | Toujours un dossier au nom de l'archive, ou seulement si plusieurs éléments | libarchive (sora-karakuri-task) |
| | Compresser | TAR.ZST, TAR.GZ, ZIP, 7Z ; une archive par fichier ou dossier ajouté | libarchive |
| Organisation | Déplacer | Destination | copie vérifiée sur un autre disque |
| | Renommer | Préfixe, suffixe, date (modification ou arrivée), numéro ; exemple affiché | — |
| | Classer | Type, extension, année, mois | — |
| | Détecter les doublons | Signaler ou déplacer dans « Doublons » | taille puis BLAKE3 (b3sum) ; jamais de suppression |
| Personnalisé | Lancer un script | Script choisi, confirmation explicite | chemin en premier argument, sans shell ; journal `~/.local/state/sora/karakuri.log` |

Conditions (par action) : extension, nom, taille, date de modification, et selon l'action résolution, durée, codec. Toutes vraies, ou au moins une. Opérateurs et unités adaptés (Ko/Mo/Go, jours/semaines/mois, secondes/minutes/heures, codecs courants à choisir).

## Moteur et sécurité

- Exécuté par le shell Sora (objet `/Karakuri` de `org.sora.Probe`, `experiments/panel/karakuri.cpp`, partie pure `karakuricore.h`) : fonctionne Hako fermé, aucun démon de plus.
- Chaque traitement est un processus à part (outil externe ou `sora-karakuri-task`) : un fichier piégé ne peut pas faire tomber le shell. Groupe de processus à part (l'annulation arrête aussi les enfants), priorité basse (nice 10, E/S au plus bas), mémoire limitée à 70 % (`systemd-run --user --scope`), sans réseau (`unshare --net`) sauf pour les scripts. Délais : 6 h pour la vidéo, 1 h pour l'OCR, 10 min pour LibreOffice, 30 min sinon.
- Seuls les fichiers arrivés **après** la mise en place de la règle sont traités. Un fichier est pris quand sa taille et sa date n'ont plus changé depuis 3 s (pour un dossier : tout son contenu). Les fichiers cachés et temporaires (`.part`, `.crdownload`…) sont ignorés.
- Un traitement à la fois (donc une seule image en haute qualité à la fois). Progression dans l'îlot du haut (Mado, sans le modifier ; rien n'est affiché sans lui), notification à la fin, toujours en cas d'échec.
- Résultat écrit dans un dossier de travail caché, puis renommé : jamais de fichier à moitié écrit, jamais d'écrasement (« nom (2) »). En cas d'échec ou d'annulation, le dossier de travail est supprimé.
- Originaux gardés par défaut ; sinon mis à la corbeille, seulement après réussite.
- Pas de boucle : sous-dossiers non surveillés (résultats, classement, doublons) ; dans le même dossier, les résultats produits sont ignorés ; un format déjà au format demandé n'est pas repris ; « Déplacer » refuse une destination dans le dossier lui-même.
- Archives : chemins absolus et « .. » refusés, liens qui sortent du dossier ignorés, fichiers spéciaux ignorés, droits setuid retirés, rien d'écrasé ; arrêt au-delà de la place libre moins 512 Mio, au-delà de 200 fois la taille de l'archive (si plus de 1 Gio) ou de 500 000 éléments ; archive protégée par mot de passe signalée.
- Haute qualité : exige une carte graphique Vulkan matérielle (rendu logiciel exclu, vérifié par `sora-karakuri-task vulkan`) ; sinon la raison est affichée et l'enregistrement refusé, jamais de repli silencieux. Image de plus de 100 mégapixels en sortie refusée. ×2 : agrandissement ×4 du modèle puis réduction Lanczos.
- Chemins avec espaces, accents et caractères spéciaux : arguments séparés, toujours absolus (jamais pris pour une option), jamais de shell.
- Stockage : `~/.config/Sora/Karakuri.json` (version 2 ; la version 1 est relue et ses règles reprises sous leur nouveau nom) ; QSaveFile ; fichier illisible mis de côté.

## Dépendances et licences

`sora-session` dépend de : ffmpeg, libvips-tools, libheif-plugin-aomenc (AVIF), libheif-plugin-x265 (HEIC), libimage-exiftool-perl, tesseract-ocr avec fra, eng et osd, ocrmypdf, poppler-utils, LibreOffice Writer, Calc et Impress (variantes `-nogui`, ou les versions complètes si elles sont déjà installées), b3sum, libarchive, sora-upscale. Tous de Debian 13, sauf sora-upscale. Le poids ajouté (OCR, LibreOffice) est accepté par Getsugah.

`sora-upscale` (`scripts/upscale/paquet.sh`) : Real-ESRGAN ncnn Vulkan 0.2.5.0, binaire officiel de son auteur (somme SHA-256 vérifiée), et le modèle généraliste `realesrgan-x4plus`, inchangés. Licences : moteur MIT, Real-ESRGAN et ses modèles BSD-3-Clause, ncnn BSD-3-Clause ; redistribution permise, textes dans `/usr/share/doc/sora-upscale/copyright`. Pas l'application Electron Upscayl ; pas de ROCm, CUDA, LLM ni serveur. L'installeur et l'ISO prennent `sora-upscale_*.deb` dans le dossier des paquets.

## Limites

- Un fichier arrivé pendant que la session est fermée n'est pas traité ; sous-dossiers non surveillés.
- Pas d'enchaînement d'actions (convertir puis déplacer).
- Haute qualité : métadonnées et profil de couleurs non conservés (le modèle travaille en sRGB).
- Vidéo matérielle (VA-API) non vérifiée sur le PC de Getsugah ; repli logiciel vérifié.
- Les fenêtres de choix de dossier ou de script sont celles du portail (comme « Extraire vers… »).

## Essais

`karakuri-test` (ctest) : filtres, paramètres, conditions ET/OU, noms, organisation, dossiers, commandes, fichier et reprise de la version 1. `bash experiments/karakuri/check.sh <build>` (avec `SORA_UPSCALE_DIR=…` pour la haute qualité) : 16 lots réels avec de petits fichiers fabriqués sur place (vidéo copiée lentement, MKV, WebM, son, images et transparence, arrivée simultanée, conflits de noms, redimensionnement, haute qualité, métadonnées, OCR d'image et de PDF, PDF déjà textuel, bureautique, archives piégées, compression, conditions, renommage, classement, doublons, script, annulation, échec, redémarrage).

## Avancement (évolution preview117)

- [x] Modèle des règles (paramètres, conditions, reprise de la version 1) et essais unitaires
- [x] `sora-karakuri-task` (extraction sûre, compression, détection Vulkan)
- [x] Moteur : étapes isolées, sondage, conditions, toutes les actions, annulation, délais
- [x] Interface : catégories, réglages, conditions, suivi et arrêt
- [x] `sora-upscale`, dépendances de `sora-session`, installeur et ISO
- [x] Essais réels sur la machine de développement et dans la VM (vraie session, isolement actif)
