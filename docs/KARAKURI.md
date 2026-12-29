# Karakuri — dossiers automatisés

Demande de Getsugah (29 décembre 2026), d'après docs/EVOLUTIONS.md §7. Un vrai dossier déclenche une action quand un fichier y arrive. Ce ne sont pas des dossiers virtuels.

## Usage

Dans Hako, menu du clic droit sur un dossier (ou menu « … » du dossier ouvert) : **Action automatique…**. On choisit une action, où mettre le résultat, si les originaux sont gardés et si une notification est affichée. Un dossier automatisé porte une petite pastille, et ses Propriétés indiquent l'action. « Arrêter l'action » retire la règle.

Actions de la version 1 :

| Action | Fichiers | Résultat |
| --- | --- | --- |
| Convertir les vidéos en MP4 | MKV, AVI, MOV, WebM… | copie des flux si possible, sinon H.264 matériel (VA-API) puis logiciel |
| Extraire le son des vidéos | vidéos, MP4 compris | MP3 |
| Convertir les images en JPEG | HEIC, PNG, WebP, AVIF, TIFF, BMP | JPEG (orientation appliquée) |
| Réduire les photos | images | JPEG, 1920 px au plus grand côté |
| Retirer les métadonnées des photos | JPEG, PNG, WebP | même format, sans EXIF ni lieu |
| Extraire les archives | ZIP, 7z, RAR, TAR | une racine unique sortie telle quelle, sinon dossier au nom de l'archive |
| Déplacer vers un autre dossier | tous | déplacé (copie vérifiée puis retrait sur un autre disque) |

## Règles de fonctionnement

- Exécuté par le shell Sora (objet `/Karakuri` de `org.sora.Probe`, `experiments/panel/karakuri.cpp`) : fonctionne Hako fermé, aucun démon de plus.
- Seuls les fichiers arrivés **après** la mise en place de la règle sont traités ; ceux déjà présents, jamais. Un fichier arrivé pendant que la session est fermée n'est pas traité.
- Un fichier est pris quand sa taille et sa date n'ont plus changé depuis 3 s. Les fichiers cachés et temporaires (`.part`, `.crdownload`…) sont ignorés.
- Un fichier à la fois. Progression dans l'îlot du haut, notification à la fin (une seule bulle remplacée), toujours en cas d'échec.
- Résultat écrit sous un nom caché puis renommé : jamais de fichier à moitié écrit. Aucun écrasement (« nom (2) »).
- Originaux gardés par défaut ; sinon mis à la corbeille, seulement après réussite.
- Pas de boucle : le sous-dossier de résultat n'est pas surveillé ; dans le même dossier, les résultats produits sont ignorés. « Déplacer » refuse une destination dans le dossier lui-même.
- Stockage : `~/.config/Sora/Karakuri.json` (version 1, QSaveFile ; illisible : mis de côté).

## Limites et suites possibles

- Pas d'enchaînement d'actions (convertir puis déplacer), pas de scripts personnalisés, pas d'envoi Hashi ni de PDF : à ajouter si l'usage le demande.
- Sous-dossiers non surveillés.
- Les fenêtres de choix de dossier sont celles du portail (comme « Extraire vers… »).

## Essais

`karakuri-test` (ctest) : filtres, noms, dossiers de résultat, commandes, fichier. `bash experiments/karakuri/check.sh <build>` : vraie vidéo copiée lentement, images, réduction avec corbeille, archives ZIP et TAR, déplacement, redémarrage et retrait d'une règle.
