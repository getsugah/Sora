#pragma once
// Kagami : socle sans interface, pensé pour servir aussi la future photothèque.
// - PhotoModel : liste de photos indépendante de sa provenance (dossier aujourd'hui,
//   index de la photothèque plus tard : setPaths suffit).
// - Thumbnails : miniatures au format freedesktop (~/.cache/thumbnails), partagées avec
//   les autres applications et réutilisables par une grille de milliers d'images.
// - Metadata : EXIF par Exiv2 (date de prise de vue, appareil, réglages, orientation).
#include <QAbstractListModel>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QImage>
#include <QTimer>
#include <QVariantMap>

namespace Photos {

// Extensions lisibles par les greffons Qt installés (JPEG, PNG, WebP, HEIC, AVIF, RAW…).
const QStringList &suffixes();
bool isImage(const QString &path);

struct Metadata {
    QDateTime taken;          // date de prise de vue (EXIF), invalide si absente
    QString camera, lens;
    QString exposure, aperture, iso, focal;
    int orientation = 1;      // EXIF 1..8
};
Metadata readMetadata(const QString &path);

// Rotation d'un quart de tour. JPEG/TIFF : balise d'orientation modifiée, pixels intacts.
// PNG, BMP, QOI : pixels réécrits (formats sans perte). Autres formats : refusé.
// Retourne un message d'erreur, vide en cas de succès.
QString rotate(const QString &path, bool clockwise);
int composeOrientation(int orientation, bool clockwise);

// Miniatures freedesktop : chemin du cache, lecture si à jour, sinon création.
QString thumbnailPath(const QString &file, int size);
QImage thumbnail(const QString &file, int size);

// Corbeille freedesktop, avec retour en arrière.
QString trash(const QString &path);                    // chemin dans la corbeille, vide si échec
bool untrash(const QString &trashed, const QString &original);

// Image affichée : orientation EXIF appliquée, réduite si une taille est demandée.
QImage load(const QString &path, const QSize &fit = {}, QSize *original = nullptr);

class PhotoModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QString folder READ folder NOTIFY folderChanged)
    Q_PROPERTY(QString sort READ sort WRITE setSort NOTIFY sortChanged)
public:
    enum Roles { PathRole = Qt::UserRole + 1, NameRole, SizeRole, ModifiedRole, RevisionRole };
    explicit PhotoModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString folder() const { return m_folder; }
    QString sort() const { return m_sort; }
    void setSort(const QString &sort);     // "name" (ordre naturel) ou "date" (récent d'abord)

    Q_INVOKABLE void setFolder(const QString &folder);
    Q_INVOKABLE void setPaths(const QStringList &paths);   // source quelconque (future photothèque)
    Q_INVOKABLE int indexOf(const QString &path) const;
    Q_INVOKABLE QString path(int row) const;
    Q_INVOKABLE void touch(const QString &path);         // image modifiée : nouvelle révision
    Q_INVOKABLE void forget(const QString &path);        // retirée (corbeille)
    Q_INVOKABLE void reinsert(const QString &path);      // remise (annulation)

signals:
    void countChanged();
    void folderChanged();
    void sortChanged();
    void changedOnDisk();

private:
    struct Item { QString path, name; qint64 size = 0; QDateTime modified; int revision = 0; };
    static Item describe(const QString &path);
    void sortItems();
    void rescan();
    QList<Item> items;
    QString m_folder, m_sort = QStringLiteral("name");
    QFileSystemWatcher watcher;
    QTimer settle;
};

}
