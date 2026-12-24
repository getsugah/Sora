#pragma once
// Eiga 映画 — pont entre le socle (media.h, exporter.h) et l'interface QML.
#include "media.h"
#include <QAbstractListModel>
#include <QCollator>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QLocale>
#include <QMimeDatabase>
#include <QPointer>
#include <QQuickAsyncImageProvider>
#include <QRunnable>
#include <QThreadPool>
#include <QTimer>
#include <QUrl>

// image://thumb/<chemin encodé> : vignette ; image://frame/<chemin encodé>?<secondes> : image
// de la bande de coupe. Lecture hors du fil principal.
class FrameResponse : public QQuickImageResponse, public QRunnable {
public:
    FrameResponse(const QString &id, bool thumb) : id(id), thumb(thumb) { setAutoDelete(false); }
    QQuickTextureFactory *textureFactory() const override { return QQuickTextureFactory::textureFactoryForImage(image); }
    QString errorString() const override { return image.isNull() ? QStringLiteral("Image illisible") : QString(); }
    void run() override {
        const QString path = QUrl::fromPercentEncoding(id.section('?', 0, 0).toUtf8());
        image = thumb ? Media::thumbnail(path, 256) : Media::frame(path, id.section('?', 1).toDouble(), 160);
        emit finished();
    }
private:
    QString id;
    bool thumb;
    QImage image;
};

class FrameProvider : public QQuickAsyncImageProvider {
public:
    explicit FrameProvider(bool thumb) : thumb(thumb) { pool.setMaxThreadCount(qMax(2, QThread::idealThreadCount() / 2)); }
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &) override {
        auto *response = new FrameResponse(id, thumb);
        pool.start(response);
        return response;
    }
private:
    bool thumb;
    QThreadPool pool;
};

// Vidéos d'un dossier, les plus récentes d'abord ; durées lues en arrière-plan.
class VideoModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QString folder READ folder NOTIFY folderChanged)
    // Change à chaque liste ou durée nouvelle : les liaisons QML qui appellent duration() s'y réfèrent.
    Q_PROPERTY(int revision MEMBER m_revision NOTIFY revisionChanged)
public:
    enum Roles { PathRole = Qt::UserRole + 1, NameRole, DurationRole, ModifiedRole };
    explicit VideoModel(QObject *parent = nullptr) : QAbstractListModel(parent) {
        settle.setSingleShot(true);
        settle.setInterval(500);
        connect(&watcher, &QFileSystemWatcher::directoryChanged, this, [this] { settle.start(); });
        connect(&settle, &QTimer::timeout, this, [this] { rescan(); });
        pool.setMaxThreadCount(2);
    }
    ~VideoModel() override { pool.clear(); pool.waitForDone(); }
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : items.size(); }
    QVariant data(const QModelIndex &index, int role) const override {
        if (!index.isValid() || index.row() >= items.size()) return {};
        const Item &item = items[index.row()];
        switch (role) {
        case PathRole: return item.path;
        case Qt::DisplayRole:
        case NameRole: return item.name;
        case DurationRole: return item.duration;
        case ModifiedRole: return item.modified;
        }
        return {};
    }
    QHash<int, QByteArray> roleNames() const override {
        return {{PathRole, "path"}, {NameRole, "name"}, {DurationRole, "duration"}, {ModifiedRole, "modified"}};
    }
    QString folder() const { return m_folder; }
    Q_INVOKABLE void setFolder(const QString &folder) {
        if (!watcher.directories().isEmpty()) watcher.removePaths(watcher.directories());
        m_folder = QFileInfo(folder).absoluteFilePath();
        emit folderChanged();
        rescan();
        if (QFileInfo(m_folder).isDir()) watcher.addPath(m_folder);
    }
    Q_INVOKABLE int indexOf(const QString &path) const {
        const QString absolute = QFileInfo(path).absoluteFilePath();
        for (int i = 0; i < items.size(); ++i) if (items[i].path == absolute) return i;
        return -1;
    }
    Q_INVOKABLE QString path(int row) const { return row >= 0 && row < items.size() ? items[row].path : QString(); }
    Q_INVOKABLE double duration(int row) const { return row >= 0 && row < items.size() ? items[row].duration : 0; }
    Q_INVOKABLE void rescan() {
        if (m_folder.isEmpty()) return;
        QHash<QString, double> known;
        for (const Item &item : std::as_const(items)) known[item.path + '|' + QString::number(item.modified.toSecsSinceEpoch())] = item.duration;
        QList<Item> next;
        for (const QFileInfo &info : QDir(m_folder).entryInfoList(QDir::Files | QDir::Readable))
            if (Media::isVideo(info.fileName())) {
                Item item{info.absoluteFilePath(), info.fileName(), info.lastModified(), 0};
                item.duration = known.value(item.path + '|' + QString::number(item.modified.toSecsSinceEpoch()));
                next << item;
            }
        std::stable_sort(next.begin(), next.end(), [](const Item &a, const Item &b) { return a.modified > b.modified; });
        beginResetModel();
        items = next;
        endResetModel();
        emit countChanged();
        ++m_revision;
        emit revisionChanged();
        ++generation;
        for (const Item &item : std::as_const(items)) {
            if (item.duration > 0) continue;
            const QString path = item.path;
            const int gen = generation;
            QPointer<VideoModel> self(this);
            pool.start([self, path, gen] {
                const double d = Media::probe(path).duration;
                QMetaObject::invokeMethod(qApp, [self, path, gen, d] {
                    if (!self || self->generation != gen) return;
                    const int row = self->indexOf(path);
                    if (row < 0) return;
                    self->items[row].duration = d;
                    emit self->dataChanged(self->index(row), self->index(row), {DurationRole});
                    ++self->m_revision;
                    emit self->revisionChanged();
                });
            });
        }
    }
signals:
    void countChanged();
    void folderChanged();
    void revisionChanged();
private:
    int m_revision = 0;
    struct Item { QString path, name; QDateTime modified; double duration = 0; };
    QList<Item> items;
    QString m_folder;
    QFileSystemWatcher watcher;
    QTimer settle;
    QThreadPool pool;
    int generation = 0;
};

class Eiga : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    Q_INVOKABLE QString thumb(const QString &path) const {
        return QStringLiteral("image://thumb/") + QString::fromUtf8(QUrl::toPercentEncoding(path));
    }
    Q_INVOKABLE QString frame(const QString &path, double seconds) const {
        return QStringLiteral("image://frame/") + QString::fromUtf8(QUrl::toPercentEncoding(path)) + '?' + QString::number(seconds, 'f', 2);
    }
    Q_INVOKABLE QString time(double seconds) const { return Media::durationLabel(seconds); }
    Q_INVOKABLE QVariantMap probe(const QString &path) const {
        const Media::Probe p = Media::probe(path);
        const QSize d = p.display();
        return {{"ok", p.ok}, {"duration", p.duration}, {"width", d.width()}, {"height", d.height()}, {"fps", p.fps}, {"audio", p.audio}};
    }
    Q_INVOKABLE QVariantList details(const QString &path) const {
        QVariantList rows;
        const QFileInfo info(path);
        if (!info.exists()) return rows;
        auto add = [&rows](const QString &label, const QString &value) {
            if (!value.isEmpty()) rows << QVariantMap{{"label", label}, {"value", value}};
        };
        const QLocale fr(QLocale::French, QLocale::France);
        const Media::Probe p = Media::probe(path);
        if (p.created.isValid()) add("Enregistrée", capital(fr.toString(p.created, "dddd d MMMM yyyy 'à' HH:mm")));
        if (p.duration > 0) add("Durée", Media::durationLabel(p.duration));
        if (p.ok) {
            const QSize d = p.display();
            QString size = QStringLiteral("%1 × %2").arg(d.width()).arg(d.height());
            if (p.fps > 0) size += QStringLiteral(" · %1 images/s").arg(fr.toString(p.fps, 'f', p.fps == qRound(p.fps) ? 0 : 2));
            add("Image", size);
            add("Codage vidéo", Media::codecLabel(p.videoCodec));
        }
        if (p.audio) add("Son", Media::codecLabel(p.audioCodec) + (p.audioChannels == 1 ? " · mono" : p.audioChannels == 2 ? " · stéréo"
                                                                   : p.audioChannels > 2 ? QStringLiteral(" · %1 canaux").arg(p.audioChannels) : QString()));
        else if (p.ok) add("Son", "Aucun");
        add("Poids", fr.formattedDataSize(info.size(), 1, QLocale::DataSizeTraditionalFormat).replace("B", "o") +
                         (p.bitrate > 0 ? QStringLiteral(" · %1 Mbit/s").arg(fr.toString(p.bitrate / 1e6, 'f', 1)) : QString()));
        add("Format", QMimeDatabase().mimeTypeForFile(info).comment());
        add("Modifiée", capital(fr.toString(info.lastModified(), "d MMMM yyyy 'à' HH:mm")));
        add("Dossier", QDir::toNativeSeparators(info.absolutePath()).replace(QDir::homePath(), "~"));
        return rows;
    }
    Q_INVOKABLE QString trash(const QString &path) const {
        QFile file(path);
        return file.moveToTrash() ? file.fileName() : QString();
    }
    Q_INVOKABLE bool untrash(const QString &trashed, const QString &original) const {
        if (QFileInfo::exists(original) || !QFile::rename(trashed, original)) return false;
        const QFileInfo info(trashed);
        QFile::remove(info.dir().absoluteFilePath("../info/" + info.fileName() + ".trashinfo"));
        return true;
    }
    Q_INVOKABLE void openFolder(const QString &path) const {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).isDir() ? path : QFileInfo(path).absolutePath()));
    }
    Q_INVOKABLE QString folderName(const QString &folder) const {
        if (QFileInfo(folder) == QFileInfo(QDir::homePath())) return QStringLiteral("Dossier personnel");
        return QFileInfo(folder).fileName();
    }
    Q_INVOKABLE QString localPath(const QUrl &url) const { return url.isLocalFile() ? url.toLocalFile() : url.toString(); }
    Q_INVOKABLE QString fileName(const QString &path) const { return QFileInfo(path).fileName(); }
    Q_INVOKABLE QString folderOf(const QString &path) const { return QFileInfo(path).absolutePath(); }
    Q_INVOKABLE bool isVideo(const QString &path) const { return Media::isVideo(path); }
private:
    static QString capital(QString s) { if (!s.isEmpty()) s[0] = s[0].toUpper(); return s; }
};
