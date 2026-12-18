# Tsutsumi 包 — archives

- `tsutsumi [ARCHIVE]` : parcourir une archive (double-clic : dossier ou ouverture du fichier avec l'application par défaut, copie dans `~/.cache/sora/tsutsumi`), extraire tout ou la sélection, glisser vers Hako.
- `tsutsumi --extract-here ARCHIVE` / `--extract-folder ARCHIVE` / `--compress FICHIERS…` : utilisés par le clic droit de Hako ; fenêtre seulement si l'opération dure, ou pour un mot de passe ou une erreur.

Cœur sans interface : archive.h/.cpp. libarchive (ZIP, tar.*, RAR en lecture, ISO, deb, cab, cpio, fichiers compressés seuls) et 7-Zip pour le 7z (chiffrement compris). Extraction : jamais de chemin absolu ni de « .. », liens symboliques sûrs, droits spéciaux retirés, rien n'écrasé (« nom (2) »), rien ne reste d'une extraction annulée ou en échec. « Extraire ici » : un seul élément à la racine est posé tel quel, sinon un dossier au nom de l'archive.

Création : ZIP (mot de passe AES-256), 7z (AES-256, noms masqués), tar.xz ; tar.zst et tar.gz dans le cœur.

Essais : `QT_QPA_PLATFORM=offscreen tsutsumi-test` ; capture : `TSUTSUMI_TEST=enter,select TSUTSUMI_CAPTURE=x.png QT_QPA_PLATFORM=offscreen tsutsumi a.zip`.
