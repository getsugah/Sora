#pragma once
// Cœur de Tsutsumi, sans interface : lire, extraire et créer des archives.
// Deux moteurs, paquets Debian : libarchive (ZIP, tar et ses compressions, RAR en lecture,
// ISO, deb, cab, cpio, fichiers compressés seuls) et 7-Zip (7z, dont le chiffrement que
// libarchive ne gère pas). Extraction sûre : aucun chemin absolu ni « .. », rien n'est écrasé
// (nom libre « nom (2) »), et une extraction annulée ou en échec ne laisse rien derrière elle.
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <atomic>
#include <functional>

namespace Archive {

struct Entry {
    QString path;        // chemin dans l'archive, sans « / » final
    qint64 size = 0;
    QDateTime modified;
    bool dir = false;
    bool encrypted = false;
};

struct Listing {
    QList<Entry> entries;   // dossiers implicites ajoutés
    QString error;
    bool needsPassword = false;
    qint64 total = 0;       // taille décompressée
};

struct Result {
    QString error;
    bool needsPassword = false;
    bool cancelled = false;
    QStringList created;    // éléments créés au premier niveau de la destination
};

struct Control {
    std::function<void(qint64 done, qint64 total)> progress;
    std::atomic_bool *cancel = nullptr;
    bool cancelled() const { return cancel && cancel->load(); }
};

bool isArchive(const QString &path);
QStringList suffixes();
// « photos.tar.gz » → « photos » ; « notes.txt.gz » → « notes.txt ».
QString baseName(const QString &archive);
// Nom libre dans un dossier : « nom », sinon « nom (2) », « nom (3) »…
QString freeName(const QString &folder, const QString &name);
QString sevenZip();   // programme 7-Zip, vide s'il manque

Listing list(const QString &archive, const QString &password = {});

// Extrait les entrées choisies (vide : tout). Chaque entrée est écrite sous destination avec
// son chemin privé du préfixe strip (dossier affiché dans l'archive) ; le premier niveau prend
// un nom libre s'il existe déjà.
Result extract(const QString &archive, const QString &destination, const QStringList &selection,
               const QString &strip, const QString &password, const Control &control = {});

// « Extraire ici » : un seul dossier racine → ce dossier à côté de l'archive ; sinon (ou si
// intoFolder) un dossier au nom de l'archive. Jamais d'éparpillement ni d'écrasement.
// destination vide : le dossier de l'archive.
Result extractHere(const QString &archive, const QString &password, bool intoFolder,
                   const Control &control = {}, const QString &destination = {});

// Formats : zip, 7z, tar.xz, tar.zst, tar.gz. Mot de passe : zip (AES-256) et 7z (AES-256,
// noms chiffrés). Écrit dans un fichier temporaire renommé à la fin.
QStringList formats();
Result create(const QStringList &files, const QString &output, const QString &format,
              const QString &password, const Control &control = {});

}
