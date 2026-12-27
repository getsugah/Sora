#pragma once
// Pont QML de Tsutsumi : archive ouverte, dossier affiché, opérations en arrière-plan
// (progression, annulation, mot de passe redemandé puis action relancée).
#include "archive.h"
#include <QCollator>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QDrag>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QLocale>
#include <QMimeData>
#include <QObject>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVariant>
#include <QtConcurrentRun>
#include <memory>

class Tsutsumi : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString mode MEMBER mode CONSTANT)                 // browse, here, compress
    Q_PROPERTY(QString archive MEMBER archive NOTIFY opened)
    Q_PROPERTY(QString title READ title NOTIFY opened)
    Q_PROPERTY(QString summary MEMBER summary NOTIFY opened)
    Q_PROPERTY(QString folder MEMBER folder NOTIFY folderChanged)
    Q_PROPERTY(QVariantList entries MEMBER entries NOTIFY folderChanged)
    Q_PROPERTY(bool busy MEMBER busy NOTIFY stateChanged)
    Q_PROPERTY(double progress MEMBER progress NOTIFY progressChanged)
    Q_PROPERTY(QString activity MEMBER activity NOTIFY stateChanged)
    Q_PROPERTY(QString error MEMBER error NOTIFY stateChanged)
    Q_PROPERTY(bool askPassword MEMBER askPassword NOTIFY stateChanged)
    Q_PROPERTY(bool wrongPassword MEMBER wrongPassword NOTIFY stateChanged)
    Q_PROPERTY(QStringList sources MEMBER sources CONSTANT)
    Q_PROPERTY(QString suggestedName READ suggestedName CONSTANT)
    Q_PROPERTY(bool sevenZip READ hasSevenZip CONSTANT)
public:
    Tsutsumi(QString mode, QStringList paths, QObject *parent = nullptr) : QObject(parent), mode(mode) {
        if (mode == "compress") sources = paths;
        else if (!paths.isEmpty()) archive = paths.first();
    }

    QString title() const { return archive.isEmpty() ? "Tsutsumi" : QFileInfo(archive).fileName(); }
    bool hasSevenZip() const { return !Archive::sevenZip().isEmpty(); }
    QString suggestedName() const {
        if (sources.size() == 1) return QFileInfo(sources.first()).fileName();
        const QString parent = sources.isEmpty() ? QString() : QFileInfo(sources.first()).absolutePath();
        return parent.isEmpty() || parent == "/" ? "Archive" : QFileInfo(parent).fileName();
    }

    // ── Parcourir ─────────────────────────────────────────────────────────────
    Q_INVOKABLE void open(QString path) {
        if (path.startsWith("file://")) path = QUrl(path).toLocalFile();
        archive = QFileInfo(path).absoluteFilePath();
        password.clear();
        listing = {};
        folder.clear();
        emit opened();
        load();
    }
    Q_INVOKABLE void cd(QString path) { folder = path; refreshFolder(); }
    Q_INVOKABLE void up() { cd(folder.contains('/') ? folder.left(folder.lastIndexOf('/')) : QString()); }
    Q_INVOKABLE QStringList crumbs() const { return folder.isEmpty() ? QStringList() : folder.split('/'); }

    // Extraire (sélection vide : tout). destination vide : à côté de l'archive.
    Q_INVOKABLE void extract(QStringList selection, QString destination) {
        if (destination.startsWith("file://")) destination = QUrl(destination).toLocalFile();
        const QString archivePath = archive, strip = folder.isEmpty() ? QString() : folder + "/";
        const QString target = destination.isEmpty() ? QFileInfo(archive).absolutePath() : destination;
        // Sans sélection : toute l'archive, rangée comme « Extraire ici » (un seul dossier racine
        // ou un dossier au nom de l'archive) ; avec sélection : les éléments choisis.
        start("Extraction", [=, this](const Archive::Control &c) {
            if (selection.isEmpty()) return Archive::extractHere(archivePath, password, false, c, target);
            return Archive::extract(archivePath, target, selection, strip, password, c);
        }, [=, this](const Archive::Result &r) {
            if (!r.created.isEmpty()) emit finished("Extrait dans « " + QDir(target).dirName() + " » : " + r.created.join(", "),
                                                    target + "/" + r.created.first());
        });
    }
    // Ouvrir un fichier de l'archive avec l'application par défaut (copie dans le cache).
    Q_INVOKABLE void openEntry(QString path) {
        const QString cache = cacheFor(archive) ;
        QDir(cache).removeRecursively();
        QDir().mkpath(cache);
        const QString strip = path.contains('/') ? path.left(path.lastIndexOf('/') + 1) : QString();
        const QString archivePath = archive;
        start("Ouverture", [=, this](const Archive::Control &c) {
            return Archive::extract(archivePath, cache, {path}, strip, password, c);
        }, [=](const Archive::Result &r) {
            if (!r.created.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(cache + "/" + r.created.first()));
        });
    }
    // Glisser vers Hako ou ailleurs : extraction dans le cache puis vrai glisser-déposer.
    Q_INVOKABLE void dragOut(QStringList selection) {
        if (busy || selection.isEmpty()) return;
        const QString cache = cacheFor(archive) + "-glisser";
        QDir(cache).removeRecursively();
        QDir().mkpath(cache);
        Archive::Control none;
        const auto r = Archive::extract(archive, cache, selection, folder.isEmpty() ? QString() : folder + "/", password, none);
        if (r.needsPassword) { pendingRetry = [this, selection] { dragOut(selection); }; askPassword = true; emit stateChanged(); return; }
        if (!r.error.isEmpty()) { error = r.error; emit stateChanged(); return; }
        // QDrag::exec ouvre sa propre boucle : hors du gestionnaire QML qui l'a demandé (comme Hako).
        QStringList paths;
        for (const auto &name : r.created) paths << cache + "/" + name;
        QTimer::singleShot(0, this, [this, paths] {
            auto data = new QMimeData;
            QList<QUrl> urls;
            for (const auto &p : paths) urls << QUrl::fromLocalFile(p);
            data->setUrls(urls);
            data->setText(paths.join('\n'));
            auto drag = new QDrag(this);
            drag->setMimeData(data);
            drag->exec(Qt::CopyAction, Qt::CopyAction);
            drag->deleteLater();
        });
    }

    // ── Extraire ici (depuis Hako) ────────────────────────────────────────────
    Q_INVOKABLE void extractHere(bool intoFolder) {
        const QString archivePath = archive;
        start("Extraction", [=, this](const Archive::Control &c) {
            return Archive::extractHere(archivePath, password, intoFolder, c);
        }, [this](const Archive::Result &r) { if (!r.created.isEmpty()) emit done(); });
    }

    // Extraire vers un dossier choisi (Hako, « Extraire vers… ») : rangé comme « Extraire ici ».
    Q_INVOKABLE void extractTo(QString destination) {
        if (destination.startsWith("file://")) destination = QUrl(destination).toLocalFile();
        if (destination.isEmpty()) return;
        const QString archivePath = archive;
        start("Extraction", [=, this](const Archive::Control &c) {
            return Archive::extractHere(archivePath, password, false, c, destination);
        }, [this](const Archive::Result &r) { if (!r.created.isEmpty()) emit done(); });
    }

    // ── Compresser (depuis Hako) ──────────────────────────────────────────────
    Q_INVOKABLE QString outputName(QString name, QString format) const {
        name = name.trimmed().replace('/', '-');
        if (name.isEmpty()) name = suggestedName();
        const QString folderPath = sources.isEmpty() ? QDir::homePath() : QFileInfo(sources.first()).absolutePath();
        return Archive::freeName(folderPath, name + "." + format);
    }
    Q_INVOKABLE void compress(QString name, QString format, QString secret) {
        const QString folderPath = QFileInfo(sources.first()).absolutePath();
        const QString output = folderPath + "/" + outputName(name, format);
        const QStringList files = sources;
        start("Compression", [=](const Archive::Control &c) {
            return Archive::create(files, output, format, secret, c);
        }, [this](const Archive::Result &r) { if (!r.created.isEmpty()) emit done(); });
    }

    // ── Commun ────────────────────────────────────────────────────────────────
    Q_INVOKABLE void submitPassword(QString secret) {
        password = secret;
        askPassword = false;
        emit stateChanged();
        if (pendingRetry) { auto retry = pendingRetry; pendingRetry = nullptr; retry(); }
    }
    Q_INVOKABLE void dismissPassword() { askPassword = false; pendingRetry = nullptr; emit stateChanged(); }
    // Dossier contenant ce chemin, ouvert dans le gestionnaire de fichiers.
    Q_INVOKABLE void showFolder(QString path) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
    }
    Q_INVOKABLE void cancel() { if (cancelFlag) cancelFlag->store(true); }
    Q_INVOKABLE void clearError() { error.clear(); emit stateChanged(); }

signals:
    void opened();
    void folderChanged();
    void stateChanged();
    void progressChanged();
    void finished(QString message, QString created);
    void done();

private:
    using Job = std::function<Archive::Result(const Archive::Control &)>;

    static QString cacheFor(const QString &archive) {
        const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/sora/tsutsumi/";
        return base + QCryptographicHash::hash(archive.toUtf8(), QCryptographicHash::Md5).toHex().left(12);
    }

    void load() {
        if (archive.isEmpty()) return;
        busy = true; activity = "Lecture"; error.clear(); progress = -1;
        emit stateChanged();
        auto watcher = new QFutureWatcher<Archive::Listing>(this);
        connect(watcher, &QFutureWatcher<Archive::Listing>::finished, this, [this, watcher] {
            watcher->deleteLater();
            busy = false;
            listing = watcher->result();
            if (listing.needsPassword) {
                wrongPassword = !password.isEmpty();
                pendingRetry = [this] { load(); };
                askPassword = true;
            } else error = listing.error;
            const QLocale fr(QLocale::French);
            int files = 0;
            for (const auto &e : listing.entries) files += !e.dir;
            summary = listing.error.isEmpty() && !listing.needsPassword
                ? (files == 1 ? QString("1 fichier") : QString("%1 fichiers").arg(files)) + " · " + fr.formattedDataSize(listing.total)
                : QString();
            emit opened();
            emit stateChanged();
            refreshFolder();
        });
        const QString path = archive, secret = password;
        watcher->setFuture(QtConcurrent::run([path, secret] { return Archive::list(path, secret); }));
    }

    void refreshFolder() {
        const QString prefix = folder.isEmpty() ? QString() : folder + "/";
        const QLocale fr(QLocale::French);
        QList<Archive::Entry> here;
        for (const auto &e : listing.entries)
            if (e.path.startsWith(prefix) && e.path.size() > prefix.size() && !e.path.mid(prefix.size()).contains('/'))
                here << e;
        QCollator collator(fr);
        collator.setNumericMode(true);
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        std::sort(here.begin(), here.end(), [&](const Archive::Entry &a, const Archive::Entry &b) {
            if (a.dir != b.dir) return a.dir;
            return collator.compare(a.path, b.path) < 0;
        });
        entries.clear();
        for (const auto &e : here) {
            int children = 0;
            if (e.dir) for (const auto &c : listing.entries)
                children += c.path.startsWith(e.path + "/") && !c.path.mid(e.path.size() + 1).contains('/');
            entries << QVariantMap{
                {"name", e.path.mid(prefix.size())}, {"path", e.path}, {"dir", e.dir}, {"encrypted", e.encrypted},
                {"size", e.dir ? (children == 1 ? QString("1 élément") : QString("%1 éléments").arg(children)) : fr.formattedDataSize(e.size)},
                {"date", e.modified.isValid() ? fr.toString(e.modified, "d MMM yyyy HH:mm") : QString()}};
        }
        emit folderChanged();
    }

    void start(const QString &what, Job job, std::function<void(const Archive::Result &)> after) {
        if (busy) return;
        busy = true; activity = what; error.clear(); progress = 0; wrongPassword = false;
        emit stateChanged(); emit progressChanged();
        cancelFlag = std::make_shared<std::atomic_bool>(false);
        auto flag = cancelFlag;
        Archive::Control control;
        control.cancel = flag.get();
        control.progress = [this, flag](qint64 done, qint64 total) {
            const double value = total > 0 ? double(done) / double(total) : -1;
            QMetaObject::invokeMethod(this, [this, value] {
                if (std::abs(value - progress) >= 0.01 || value >= 1) { progress = value; emit progressChanged(); }
            }, Qt::QueuedConnection);
        };
        auto watcher = new QFutureWatcher<Archive::Result>(this);
        connect(watcher, &QFutureWatcher<Archive::Result>::finished, this, [=, this] {
            watcher->deleteLater();
            busy = false;
            const auto r = watcher->result();
            if (r.needsPassword) {
                wrongPassword = !password.isEmpty();
                pendingRetry = [this, what, job, after] { start(what, job, after); };
                askPassword = true;
            } else if (!r.error.isEmpty()) error = r.error;
            emit stateChanged();
            if (!r.needsPassword && r.error.isEmpty() && !r.cancelled) after(r);
            if (r.cancelled) emit cancelled();
        });
        watcher->setFuture(QtConcurrent::run([job, control, flag] { return job(control); }));
    }
signals:
    void cancelled();
private:
    QString mode, archive, folder, summary, activity, error, password;
    QStringList sources;
    QVariantList entries;
    Archive::Listing listing;
    bool busy = false, askPassword = false, wrongPassword = false;
    double progress = -1;
    std::shared_ptr<std::atomic_bool> cancelFlag;
    std::function<void()> pendingRetry;
};
