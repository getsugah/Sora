#include "photos.h"
#include <exiv2/exiv2.hpp>
#include <QCollator>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QImageWriter>
#include <QLocale>
#include <QMutex>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>

namespace Photos {

const QStringList &suffixes() {
    static const QStringList list = [] {
        QStringList out;
        for (const QByteArray &format : QImageReader::supportedImageFormats()) out << QString::fromLatin1(format).toLower();
        // Formats lisibles mais sans intérêt pour des photos (curseurs, icônes, documents de dessin).
        for (const char *skip : {"ani", "cur", "ico", "icns", "xbm", "xpm", "eps", "epsf", "epsi", "kra", "ora", "xcf",
                                 "pdd", "psd", "psb", "psdt", "pic", "sct", "pbm", "pgm", "ppm", "wbmp", "rgb", "rgba",
                                 "bw", "sgi", "sun", "ras", "im1", "im8", "im24", "im32", "pxr", "pfm", "phm"})
            out.removeAll(QString::fromLatin1(skip));
        return out;
    }();
    return list;
}

bool isImage(const QString &path) {
    return suffixes().contains(QFileInfo(path).suffix().toLower());
}

namespace {
QMutex exivLock;  // Exiv2 n'est pas garanti sûr entre fils d'exécution pour l'écriture

QString exifText(const Exiv2::ExifData &exif, const char *key) {
    const auto it = exif.findKey(Exiv2::ExifKey(key));
    if (it == exif.end()) return {};
    return QString::fromStdString(it->toString()).trimmed();
}

QString rational(const Exiv2::ExifData &exif, const char *key, double *value) {
    const auto it = exif.findKey(Exiv2::ExifKey(key));
    if (it == exif.end() || it->count() == 0) return {};
    const auto r = it->toRational();
    if (r.second == 0) return {};
    *value = double(r.first) / r.second;
    return QStringLiteral("ok");
}

QString number(double v, int decimals) {
    return QLocale().toString(v, 'f', decimals).remove(QRegularExpression(QStringLiteral("[,.]0+$")));
}
}

Metadata readMetadata(const QString &path) {
    Metadata m;
    QMutexLocker lock(&exivLock);
    try {
        auto image = Exiv2::ImageFactory::open(QFile::encodeName(path).toStdString());
        image->readMetadata();
        const auto &exif = image->exifData();
        if (exif.empty()) return m;
        QString date = exifText(exif, "Exif.Photo.DateTimeOriginal");
        if (date.isEmpty()) date = exifText(exif, "Exif.Image.DateTime");
        m.taken = QDateTime::fromString(date, QStringLiteral("yyyy:MM:dd HH:mm:ss"));
        const QString make = exifText(exif, "Exif.Image.Make"), model = exifText(exif, "Exif.Image.Model");
        // « Canon Canon EOS 80D » → « Canon EOS 80D »
        m.camera = model.startsWith(make.section(' ', 0, 0), Qt::CaseInsensitive) || make.isEmpty() ? model
                                                                                                  : make + ' ' + model;
        m.lens = exifText(exif, "Exif.Photo.LensModel");
        double v = 0;
        if (!rational(exif, "Exif.Photo.ExposureTime", &v).isEmpty() && v > 0)
            m.exposure = v >= 1 ? number(v, 1) + QStringLiteral(" s") : QStringLiteral("1/%1 s").arg(qRound(1 / v));
        if (!rational(exif, "Exif.Photo.FNumber", &v).isEmpty() && v > 0) m.aperture = QStringLiteral("f/") + number(v, 1);
        if (!rational(exif, "Exif.Photo.FocalLength", &v).isEmpty() && v > 0) m.focal = number(v, 0) + QStringLiteral(" mm");
        const QString iso = exifText(exif, "Exif.Photo.ISOSpeedRatings");
        if (!iso.isEmpty()) m.iso = QStringLiteral("ISO ") + iso.section(' ', 0, 0);
        const QString orientation = exifText(exif, "Exif.Image.Orientation");
        if (!orientation.isEmpty()) m.orientation = qBound(1, orientation.toInt(), 8);
    } catch (const Exiv2::Error &) {
        // Fichier sans métadonnées lisibles : rien à afficher.
    }
    return m;
}

int composeOrientation(int orientation, bool clockwise) {
    // Tables EXIF : affichage = rotation ∘ orientation existante (miroirs compris).
    static const int cw[9] = {0, 6, 7, 8, 5, 2, 3, 4, 1};
    static const int ccw[9] = {0, 8, 5, 6, 7, 4, 1, 2, 3};
    orientation = qBound(1, orientation, 8);
    return clockwise ? cw[orientation] : ccw[orientation];
}

QString rotate(const QString &path, bool clockwise) {
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (!QFileInfo(path).isWritable()) return QStringLiteral("Modification non autorisée.");
    if (suffix == "jpg" || suffix == "jpeg" || suffix == "jfif" || suffix == "tif" || suffix == "tiff") {
        QMutexLocker lock(&exivLock);
        try {
            auto image = Exiv2::ImageFactory::open(QFile::encodeName(path).toStdString());
            image->readMetadata();
            auto &exif = image->exifData();
            int current = 1;
            const auto it = exif.findKey(Exiv2::ExifKey("Exif.Image.Orientation"));
            if (it != exif.end()) current = qBound(1, int(it->toInt64()), 8);
            exif["Exif.Image.Orientation"] = uint16_t(composeOrientation(current, clockwise));
            image->writeMetadata();
            return {};
        } catch (const Exiv2::Error &e) {
            return QString::fromStdString(e.what());
        }
    }
    if (suffix == "png" || suffix == "bmp" || suffix == "qoi") {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QImage image = reader.read();
        if (image.isNull()) return reader.errorString();
        QSaveFile out(path);
        if (!out.open(QIODevice::WriteOnly)) return QStringLiteral("Modification non autorisée.");
        QImageWriter writer(&out, suffix.toLatin1());
        if (!writer.write(image.transformed(QTransform().rotate(clockwise ? 90 : -90))) || !out.commit())
            return writer.errorString();
        return {};
    }
    return QStringLiteral("Rotation impossible pour le format %1.").arg(suffix.toUpper());
}

QString thumbnailPath(const QString &file, int size) {
    const QString folder = size <= 128 ? "normal" : size <= 256 ? "large" : size <= 512 ? "x-large" : "xx-large";
    const QByteArray uri = QUrl::fromLocalFile(QFileInfo(file).absoluteFilePath()).toEncoded();
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/thumbnails/" + folder + '/' +
           QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex() + ".png";
}

QImage thumbnail(const QString &file, int size) {
    const QFileInfo info(file);
    const int edge = size <= 128 ? 128 : size <= 256 ? 256 : size <= 512 ? 512 : 1024;
    const QString cached = thumbnailPath(file, edge);
    const QString mtime = QString::number(info.lastModified().toSecsSinceEpoch());
    const QByteArray uri = QUrl::fromLocalFile(info.absoluteFilePath()).toEncoded();
    {
        // Texte lu sur l'image : QImageReader::text() coupe les clés au « : » (Thumb::MTime introuvable).
        const QImage image(cached, "png");
        if (!image.isNull() && image.text("Thumb::MTime") == mtime && image.text("Thumb::URI").toUtf8() == uri) return image;
    }
    QImageReader reader(file);
    reader.setAutoTransform(true);
    // Taille stockée (avant orientation) : la réduction s'applique avant la rotation.
    const QSize original = reader.size();
    // Lecteurs JPEG : décodage directement à petite taille (rapide sur les grandes photos).
    if (original.isValid() && (original.width() > edge || original.height() > edge))
        reader.setScaledSize(original.scaled(edge, edge, Qt::KeepAspectRatio));
    QImage image = reader.read();
    if (image.isNull()) return {};
    if (image.width() > edge || image.height() > edge) image = image.scaled(edge, edge, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    // Écriture atomique dans le cache, droits 0600 (norme freedesktop).
    QDir().mkpath(QFileInfo(cached).absolutePath());
    QImage stored = image.convertToFormat(image.hasAlphaChannel() ? QImage::Format_ARGB32 : QImage::Format_RGB32);
    stored.setText("Thumb::URI", QString::fromUtf8(uri));
    stored.setText("Thumb::MTime", mtime);
    stored.setText("Thumb::Size", QString::number(info.size()));
    stored.setText("Software", "Kagami");
    QSaveFile out(cached);
    if (out.open(QIODevice::WriteOnly) && stored.save(&out, "png")) {
        out.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        out.commit();
    }
    return image;
}

QString trash(const QString &path) {
    QFile file(path);
    if (!file.moveToTrash()) return {};
    return file.fileName();  // après moveToTrash, nom du fichier dans la corbeille
}

bool untrash(const QString &trashed, const QString &original) {
    if (QFileInfo::exists(original) || !QFile::rename(trashed, original)) return false;
    // Fiche .trashinfo correspondante : Trash/files/NOM → Trash/info/NOM.trashinfo
    const QFileInfo info(trashed);
    QFile::remove(info.dir().absoluteFilePath("../info/" + info.fileName() + ".trashinfo"));
    return true;
}

QImage load(const QString &path, const QSize &fit, QSize *original) {
    QImageReader reader(path);
    reader.setAutoTransform(true);
    reader.setAllocationLimit(2048);  // Mo : photos jusqu'à ~500 Mpx
    QSize size = reader.size();
    if (size.isValid() && (reader.transformation() & QImageIOHandler::TransformationRotate90)) size.transpose();
    if (original) *original = size;
    if (fit.isValid() && size.isValid() && (size.width() > fit.width() || size.height() > fit.height())) {
        QSize target = size.scaled(fit, Qt::KeepAspectRatio);
        if (reader.transformation() & QImageIOHandler::TransformationRotate90) target.transpose();
        reader.setScaledSize(target);
    }
    return reader.read();
}

// ---------------------------------------------------------------------------

PhotoModel::PhotoModel(QObject *parent) : QAbstractListModel(parent) {
    settle.setSingleShot(true);
    settle.setInterval(400);
    connect(&watcher, &QFileSystemWatcher::directoryChanged, this, [this] { settle.start(); });
    connect(&settle, &QTimer::timeout, this, [this] { rescan(); emit changedOnDisk(); });
}

int PhotoModel::rowCount(const QModelIndex &parent) const { return parent.isValid() ? 0 : items.size(); }

QVariant PhotoModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= items.size()) return {};
    const Item &item = items[index.row()];
    switch (role) {
    case PathRole: return item.path;
    case Qt::DisplayRole:
    case NameRole: return item.name;
    case SizeRole: return item.size;
    case ModifiedRole: return item.modified;
    case RevisionRole: return item.revision;
    }
    return {};
}

QHash<int, QByteArray> PhotoModel::roleNames() const {
    return {{PathRole, "path"}, {NameRole, "name"}, {SizeRole, "size"}, {ModifiedRole, "modified"}, {RevisionRole, "revision"}};
}

PhotoModel::Item PhotoModel::describe(const QString &path) {
    const QFileInfo info(path);
    return {info.absoluteFilePath(), info.fileName(), info.size(), info.lastModified(), 0};
}

void PhotoModel::sortItems() {
    if (m_sort == QLatin1String("date")) {
        std::stable_sort(items.begin(), items.end(), [](const Item &a, const Item &b) { return a.modified > b.modified; });
    } else {
        QCollator collator;
        collator.setNumericMode(true);
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        std::stable_sort(items.begin(), items.end(), [&](const Item &a, const Item &b) { return collator.compare(a.name, b.name) < 0; });
    }
}

void PhotoModel::setSort(const QString &sort) {
    if (sort == m_sort || (sort != "name" && sort != "date")) return;
    beginResetModel();
    m_sort = sort;
    sortItems();
    endResetModel();
    emit sortChanged();
}

void PhotoModel::setPaths(const QStringList &paths) {
    beginResetModel();
    items.clear();
    for (const QString &p : paths)
        if (QFileInfo(p).isFile() && isImage(p)) items << describe(p);
    sortItems();
    endResetModel();
    emit countChanged();
}

void PhotoModel::setFolder(const QString &folder) {
    if (!watcher.directories().isEmpty()) watcher.removePaths(watcher.directories());
    m_folder = QFileInfo(folder).absoluteFilePath();
    emit folderChanged();
    rescan();
    if (QFileInfo(m_folder).isDir()) watcher.addPath(m_folder);
}

void PhotoModel::rescan() {
    if (m_folder.isEmpty()) return;
    QStringList paths;
    const auto entries = QDir(m_folder).entryInfoList(QDir::Files | QDir::Readable);
    for (const QFileInfo &info : entries)
        if (isImage(info.fileName())) paths << info.absoluteFilePath();
    // Révisions conservées pour les fichiers déjà connus (pas de rechargement inutile).
    QHash<QString, int> revisions;
    for (const Item &item : std::as_const(items)) revisions[item.path] = item.revision;
    QHash<QString, QDateTime> stamps;
    for (const Item &item : std::as_const(items)) stamps[item.path] = item.modified;
    setPaths(paths);
    for (Item &item : items) {
        item.revision = revisions.value(item.path);
        if (stamps.contains(item.path) && stamps[item.path] != item.modified) ++item.revision;
    }
}

int PhotoModel::indexOf(const QString &path) const {
    const QString absolute = QFileInfo(path).absoluteFilePath();
    for (int i = 0; i < items.size(); ++i) if (items[i].path == absolute) return i;
    return -1;
}

QString PhotoModel::path(int row) const { return row >= 0 && row < items.size() ? items[row].path : QString(); }

void PhotoModel::touch(const QString &path) {
    const int row = indexOf(path);
    if (row < 0) return;
    const Item fresh = describe(path);
    items[row].size = fresh.size;
    items[row].modified = fresh.modified;
    ++items[row].revision;
    emit dataChanged(index(row), index(row));
}

void PhotoModel::forget(const QString &path) {
    const int row = indexOf(path);
    if (row < 0) return;
    beginRemoveRows({}, row, row);
    items.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

void PhotoModel::reinsert(const QString &path) {
    if (indexOf(path) >= 0 || !QFileInfo(path).isFile()) return;
    QList<Item> copy = items;
    copy << describe(path);
    beginResetModel();
    items = copy;
    sortItems();
    endResetModel();
    emit countChanged();
}

}
