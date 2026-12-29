#include <gio/gio.h>  // avant Qt : « signals » de GLib
#include <QDBusConnection>
#include <QDBusPendingReply>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QMimeDatabase>
#include <QDateTime>
#include <QClipboard>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QCoreApplication>
#include <QMimeData>
#include <QDrag>
#include <filesystem>
#include <algorithm>
#include <QHash>
#include <fcntl.h>
#include <cstdio>
#include "hako.h"
#include <QDir>
#include <QFutureWatcher>
#include "appimage.h"
#include "sendto.h"
#include "volumes.h"
#include "transfers.h"
#include <QLocale>
#include <QStandardPaths>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStorageInfo>
#include <QTimer>
#include <QUrl>
#include <QtConcurrentRun>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QImageReader>
#include <unistd.h>

namespace {
struct Listing {
    QVariantList entries;
    QString error, space;
    double usage = -1;  // part occupée du volume, -1 si inconnue
};
// Fichier .trashinfo d'un élément de la corbeille : emplacement d'origine et date.
struct TrashInfo { QString origin; QDateTime deleted; };

// Famille d'un fichier pour son icône (FileIcon.qml), d'après le type MIME de l'extension.
QString kindOf(const QMimeType &mime) {
    const QString n = mime.name();
    const auto any = [&](std::initializer_list<const char *> keys) {
        for (const char *k : keys) if (n.contains(QLatin1String(k))) return true;
        return false;
    };
    const auto is = [&](const char *type) { return mime.inherits(QLatin1String(type)); };
    // Debian 13 : .iso = application/vnd.efi.iso, .img = application/vnd.efi.img (anciens noms en alias).
    if (n.startsWith("application/vnd.efi.") || n == "application/x-cd-image" || n == "application/x-raw-disk-image"
        || n == "application/x-apple-diskimage") return "disc";
    if (n == "application/vnd.debian.binary-package" || any({"x-rpm", "vnd.flatpak", "x-redhat-package"})) return "package";
    if (n.startsWith("video/")) return "video";
    if (n.startsWith("audio/")) return "audio";
    if (n.startsWith("image/")) return "image";
    if (n == "application/pdf") return "pdf";
    if (any({"spreadsheet", "ms-excel"}) || n == "text/csv") return "sheet";
    if (any({"presentation", "powerpoint"})) return "slides";
    if (any({"wordprocessing", "msword", "opendocument.text", "application/rtf", "epub"})) return "document";
    if (n.startsWith("font/") || any({"x-font", "font-"})) return "font";
    if (any({"zip", "compressed", "x-tar", "x-7z", "rar", "gzip", "x-xz", "bzip", "zstd", "x-cpio", "x-lz", "java-archive", "cab"})) return "archive";
    if (n == "application/x-executable" || n == "application/x-desktop" || n == "application/vnd.appimage") return "app";
    if (n == "text/plain" || n == "text/markdown" || n == "text/x-log") return "text";
    if (n.startsWith("text/") || is("text/plain") || any({"json", "xml", "javascript", "x-shellscript", "yaml", "toml", "x-sql"})) return "code";
    return "file";
}

// Dossier personnel connu (Documents, Musique…) : pictogramme posé sur le dossier.
QString placeOf(const QString &path) {
    static const QList<QPair<QStandardPaths::StandardLocation, QString>> known{
        {QStandardPaths::DesktopLocation, "desktop"}, {QStandardPaths::DocumentsLocation, "doc"},
        {QStandardPaths::DownloadLocation, "download"}, {QStandardPaths::MusicLocation, "music"},
        {QStandardPaths::PicturesLocation, "image"}, {QStandardPaths::MoviesLocation, "video"}};
    const QString home = QDir::homePath();
    for (const auto &[where, glyph] : known) {
        const QString dir = QStandardPaths::writableLocation(where);
        if (dir == path && dir != home) return glyph;
    }
    return {};
}
TrashInfo trashInfo(const QString &trashed) {
    TrashInfo info;
    QFile file(QFileInfo(trashed).dir().filePath("../info/" + QFileInfo(trashed).fileName() + ".trashinfo"));
    if (!file.open(QIODevice::ReadOnly)) return info;
    for (const auto &line : QString::fromUtf8(file.readAll()).split('\n')) {
        if (line.startsWith("Path=")) {
            const auto value = QUrl::fromPercentEncoding(line.mid(5).trimmed().toUtf8());
            info.origin = QDir::isAbsolutePath(value) ? value : QDir::home().filePath(value);
        } else if (line.startsWith("DeletionDate=")) {
            info.deleted = QDateTime::fromString(line.mid(13).trimmed(), Qt::ISODate);
        }
    }
    return info;
}

Listing scan(const QString &path, bool hidden) {
    Listing out;
    const bool trash = path == Hako::trashPath();
    QDir dir(path);
    if (!dir.exists() || !dir.isReadable() || !QFileInfo(path).isExecutable()) {
        out.error = "Dossier introuvable ou inaccessible";
        return out;
    }
    auto files = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | (hidden || trash ? QDir::Hidden | QDir::System : QDir::Filters{}),
                                   QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    // Corbeille : nom et emplacement d'origine, éléments les plus récemment jetés d'abord.
    QHash<QString, TrashInfo> infos;
    if (trash) {
        for (const auto &file : files) infos.insert(file.fileName(), trashInfo(file.absoluteFilePath()));
        std::stable_sort(files.begin(), files.end(), [&](const QFileInfo &a, const QFileInfo &b) {
            return infos[a.fileName()].deleted > infos[b.fileName()].deleted;
        });
    }
    for (const auto &file : files) {
        static const QStringList images{"png","jpg","jpeg","webp","bmp","gif"};
        const bool preview = images.contains(file.suffix().toLower()) && file.isFile();
        const bool appimage = file.isFile() && file.suffix().compare("AppImage", Qt::CaseInsensitive) == 0
                              && AppImage::detect(file.absoluteFilePath());
        // Archive reconnue par Tsutsumi (d'après l'extension, sans lire le fichier).
        static const QStringList archiveTypes{
            "application/zip", "application/x-7z-compressed", "application/vnd.rar", "application/x-rar",
            "application/x-tar", "application/x-compressed-tar", "application/x-bzip2-compressed-tar",
            "application/x-bzip-compressed-tar", "application/x-xz-compressed-tar", "application/x-zstd-compressed-tar",
            "application/x-lzip-compressed-tar", "application/gzip", "application/x-xz", "application/x-bzip2",
            "application/x-bzip", "application/zstd", "application/x-zstd", "application/x-cd-image", "application/vnd.efi.iso",
            "application/vnd.debian.binary-package", "application/x-cpio", "application/vnd.ms-cab-compressed",
            "application/x-lzma", "application/x-lzip", "application/java-archive"};
        static const QMimeDatabase mimes;
        const bool archive = file.isFile() && !appimage
                             && archiveTypes.contains(mimes.mimeTypeForFile(file, QMimeDatabase::MatchExtension).name());
        const TrashInfo info = infos.value(file.fileName());
        const QString kind = file.isDir() ? QString() : appimage ? QStringLiteral("app")
                             : kindOf(mimes.mimeTypeForFile(file, QMimeDatabase::MatchExtension));
        const QString name = trash && !info.origin.isEmpty() ? QFileInfo(info.origin).fileName() : file.fileName();
        out.entries.append(QVariantMap{{"name", name}, {"target", file.absoluteFilePath()},
                                       {"hidden", file.fileName().startsWith('.')},
                                       {"origin", trash ? QFileInfo(info.origin).absolutePath() : QString()},
                                       {"preview", preview ? QUrl::fromLocalFile(file.absoluteFilePath()) : QUrl()},
                                       {"size", file.isDir() ? QString("Dossier") : QLocale(QLocale::French).formattedDataSize(file.size())},
                                       {"folder", file.isDir()}, {"appimage", appimage}, {"archive", archive},
                                       {"kind", kind}, {"extension", file.isDir() ? QString() : appimage ? QStringLiteral("app") : file.suffix()},
                                       {"place", file.isDir() ? placeOf(file.absoluteFilePath()) : QString()}});
    }
    const QStorageInfo volume(path);
    const auto bytes = volume.bytesAvailable();
    if (bytes >= 0 && volume.bytesTotal() > 0)
        out.usage = 1.0 - double(volume.bytesFree()) / double(volume.bytesTotal());
    out.space = bytes < 0 ? QStringLiteral("Espace inconnu")
                          : QLocale(QLocale::French).formattedDataSize(bytes) + " libres";
    return out;
}
}

static QList<Hako *> &instances() {
    static QList<Hako *> list;
    return list;
}

QString Hako::trashPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/Trash/files";
}

void Hako::setShowHidden(bool show) {
    if (show == showHidden()) return;
    if (!HakoPreferences::setShowHidden(show)) return emit failed("Impossible d’enregistrer le réglage de Hako.");
    // Toutes les fenêtres et tous les panneaux suivent.
    for (auto *hako : instances()) {
        if (hako->busy) hako->pending = true;
        else hako->refresh();
    }
}

Hako::~Hako() { instances().removeAll(this); }

Hako::Hako(QObject *parent) : QObject(parent) {
    instances().append(this);
    connect(&watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        if (busy) pending = true;
        else refresh();
    });
    connect(Transfers::shared(), &Transfers::finished, this, [this](int id, QString kind, QStringList sources, QString error) {
        if (!jobs.remove(id)) return;
        if (kind == "move" && cut == sources) { QGuiApplication::clipboard()->clear(); cut.clear(); }
        if (!busy) refresh();   // espace libre à jour, même si seul un fichier caché a changé
        if (!error.isEmpty()) emit failed(error);
    });
    volumes = new Volumes(false, this);
    connect(volumes, &Volumes::changed, this, &Hako::updatePlaces);
    connect(volumes, &Volumes::ready, this, [this](QString, QString target) { open(target); });
    connect(volumes, &Volumes::failed, this, &Hako::failed);
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Hako::updatePlaces);
    timer->start(10000);
    updatePlaces();
}

void Hako::open(QString target) {
    if (target.isEmpty()) return;
    if (target.startsWith("file://")) target = QUrl(target).toLocalFile();
    else if (target.contains("://") && !target.startsWith('/')) {
        message = "Utilisez le chemin du partage monté";
        emit changed();
        return;
    }
    if (target == "~" || target.startsWith("~/")) target.replace(0, 1, QDir::homePath());
    if (QDir::cleanPath(target) == trashPath()) QDir().mkpath(trashPath());
    load(QDir::cleanPath(QDir(path).absoluteFilePath(target)), -1);
}

void Hako::move(int delta) {
    if ((delta == -1 && back()) || (delta == 1 && forward()))
        load(history.at(position + delta), position + delta);
}

void Hako::refresh() {
    load(path.isEmpty() ? QDir::homePath() : path, position);
}

void Hako::load(QString target, int index) {
    if (busy) return;
    busy = true;
    message.clear();
    emit changed();
    auto job = new QFutureWatcher<Listing>(this);
    connect(job, &QFutureWatcher<Listing>::finished, this, [this,job,target,index] {
        const auto result = job->result();
        job->deleteLater();
        busy = false;
        message = result.error;
        refreshAutomation();
        if (message.isEmpty()) {
            if (index >= 0) position = index;
            else if (target != path) {
                history = history.mid(0, position + 1);
                history.append(target);
                ++position;
            }
            if (path != target && !watcher.directories().isEmpty())
                watcher.removePaths(watcher.directories());
            path = target;
            if (watcher.directories().isEmpty()) watcher.addPath(path);
            items = result.entries;
            space = result.space;
            usage = result.usage;
        }
        emit changed();
        if (pending) {
            pending = false;
            refresh();
        }
    });
    job->setFuture(QtConcurrent::run(scan, target, HakoPreferences::showHidden()));
}

static QVariantList listPlaces(const QVariantList &volumes) {
    QVariantList next;
    auto add = [&](QString label, QString icon = {}, QString target = {}) {
        next.append(QVariantMap{{"label", label}, {"icon", icon}, {"target", target}});
    };
    add("Favoris");
    add("Accueil", "user-home", QDir::homePath());
    auto favorite = [&](QStandardPaths::StandardLocation type, QString label, QString icon) {
        auto dir = QStandardPaths::writableLocation(type);
        if (!QDir(dir).exists()) dir = QDir::home().filePath(label);
        if (QDir(dir).exists() && dir != QDir::homePath()) add(label,icon,dir);
    };
    favorite(QStandardPaths::DesktopLocation,"Bureau","user-desktop");
    favorite(QStandardPaths::DocumentsLocation,"Documents","folder-documents");
    favorite(QStandardPaths::DownloadLocation,"Téléchargements","folder-download");
    favorite(QStandardPaths::PicturesLocation,"Images","folder-pictures");
    favorite(QStandardPaths::MusicLocation,"Musique","folder-music");
    favorite(QStandardPaths::MoviesLocation,"Vidéos","folder-videos");
    add("Corbeille", "user-trash", Hako::trashPath());
    add("Périphériques");
    add("Système", "drive-harddisk", "/");
    // Disques et clés connus d'UDisks2, montés ou non (montés au clic).
    QStringList listed;
    for (const auto &v : volumes) {
        auto entry = v.toMap();
        entry["volume"] = entry.take("id");
        listed << entry["target"].toString();
        next.append(entry);
    }
    QStringList network;
    const auto systemDevice = QStorageInfo::root().device();
    for (const auto &disk : QStorageInfo::mountedVolumes()) {
        const auto root = disk.rootPath();
        if (listed.contains(root)) continue;
        // Sous-volumes btrfs du disque système (/home, /var/log, /.snapshots…) et autres montages
        // du système : déjà sous « Système ».
        if (disk.device() == systemDevice) continue;
        static const QStringList system{"/", "/home", "/usr", "/var", "/srv", "/opt", "/tmp", "/root", "/efi", "/boot"};
        if (system.contains(root) || root.startsWith("/boot/") || root.startsWith("/var/") || !disk.isReady() || !QFileInfo(root).isDir()) continue;
        const auto fs = disk.fileSystemType();
        if (fs.startsWith("nfs") || fs.startsWith("smb") || fs == "cifs" ||
            fs.contains("sshfs") || fs.contains("davfs") || fs == "ceph")
            network << root;
        else if (disk.device().startsWith("/dev/") || root.startsWith("/media/") ||
                 root.startsWith("/mnt/") || root.startsWith("/run/media/"))
            add(disk.name().isEmpty() ? QFileInfo(root).fileName() : disk.name(),"drive-removable-media",root);
    }
    const auto runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    QDir gvfs(runtime + "/gvfs");
    if (!runtime.isEmpty()) {
        for (const auto &entry : gvfs.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            const auto protocol = entry.section(':', 0, 0);
            if (QStringList{"smb-share","sftp","ftp","ftps","dav","davs","afp-volume","nfs"}.contains(protocol))
                network << gvfs.filePath(entry);
            else
                add(entry,"drive-removable-media",gvfs.filePath(entry));
        }
    }
    add("Réseau");
    for (const auto &root : network) add(QFileInfo(root).fileName(),"network-server",root);
    if (network.isEmpty()) add("Aucun partage", "network-workgroup");
    return next;
}

void Hako::updatePlaces() {
    if (checkingPlaces) { placesPending = true; return; }
    checkingPlaces = true;
    auto job = new QFutureWatcher<QVariantList>(this);
    connect(job, &QFutureWatcher<QVariantList>::finished, this, [this,job] {
        checkingPlaces = false;
        job->deleteLater();
        if (places != job->result()) {
            places = job->result();
            emit placesChanged();
        }
        // Support retiré ou démonté sous le dossier affiché : retour à l'accueil.
        if (!path.isEmpty() && !QFileInfo(path).isDir() && !busy) open(QDir::homePath());
        if (placesPending) { placesPending = false; updatePlaces(); }
    });
    job->setFuture(QtConcurrent::run(listPlaces, volumes->list()));
}

// Archives : Tsutsumi, dans son propre processus (fenêtre seulement si l'opération dure).
void Hako::archive(QString action, QStringList targets) {
    QString program = QCoreApplication::applicationDirPath() + "/tsutsumi";
    if (!QFileInfo(program).isExecutable()) program = QStandardPaths::findExecutable("tsutsumi");
    if (program.isEmpty() || targets.isEmpty()) return emit failed("Tsutsumi (archives) n'est pas installé.");
    const QString flag = action == "extract-folder" ? "--extract-folder" : action == "extract-to" ? "--extract-to"
                       : action == "compress" ? "--compress" : "--extract-here";
    auto env = QProcessEnvironment::systemEnvironment();
    env.remove("QT_WAYLAND_SHELL_INTEGRATION");
    QProcess p;
    p.setProgram(program);
    p.setArguments(QStringList{flag} + targets);
    p.setProcessEnvironment(env);
    if (!p.startDetached()) emit failed("Tsutsumi n'a pas pu démarrer.");
}

void Hako::openVolume(QString id) { volumes->mount(id); }
QObject *Hako::transfers() const { return Transfers::shared(); }

void Hako::ejectVolume(QString id) {
    for (const auto &v : volumes->list())
        if (const auto t = v.toMap()["target"].toString(); v.toMap()["id"] == id && !t.isEmpty() && Transfers::shared()->touches(t))
            return emit failed("Une copie vers « " + v.toMap()["label"].toString() + " » est en cours. Attendez la fin ou annulez-la.");
    // Quitter le support avant de l'éjecter, sinon il resterait occupé par la surveillance.
    for (const auto &v : volumes->list())
        if (const auto t = v.toMap()["target"].toString(); v.toMap()["id"] == id && !t.isEmpty()
            && (path == t || path.startsWith(t + "/"))) {
            if (!watcher.directories().isEmpty()) watcher.removePaths(watcher.directories());
            open(QDir::homePath());
        }
    volumes->eject(id);
}

void Hako::activate(QString target) {
    if (busy) return;
    if (QFileInfo(target).isDir()) open(target);
    else if (AppImage::detect(target)) {
        // Programme téléchargé : confirmation avant la première exécution.
        if (!QFileInfo(target).isExecutable()) emit confirmRun(target);
        else if (const auto error = AppImage::run(target, false); !error.isEmpty()) emit failed(error);
    }
    else if (!QFileInfo(target).isFile() || !QDesktopServices::openUrl(QUrl::fromLocalFile(target)))
        emit failed("Impossible d’ouvrir ce fichier avec l’application par défaut.");
}

QVariantList Hako::sendTargets() const { return SendTo::entries(); }

void Hako::send(QString exec, QStringList targets) {
    // Seules les commandes publiées par Hashi sont acceptées.
    bool known = false;
    for (const auto &e : SendTo::entries()) known = known || e.toMap()["exec"].toString() == exec;
    if (!known) return emit failed("Cet ordinateur n’est plus proposé par Hashi.");
    if (const auto error = SendTo::run(exec, targets); !error.isEmpty()) emit failed(error);
}

static QString terminalProgram() {
    for (const char *name : {"kotoba", "x-terminal-emulator"})
        if (const auto path = QStandardPaths::findExecutable(name); !path.isEmpty()) return path;
    return {};
}
bool Hako::terminalAvailable() const { return !terminalProgram().isEmpty(); }
void Hako::openTerminal(QString folder) {
    const auto program = terminalProgram();
    if (program.isEmpty() || !QFileInfo(folder).isDir()) return emit failed("Aucun terminal disponible.");
    auto env = QProcessEnvironment::systemEnvironment();
    env.remove("QT_WAYLAND_SHELL_INTEGRATION");
    QProcess p;
    p.setProgram(program);
    p.setArguments(program.endsWith("/kotoba") ? QStringList{"--working-directory", folder} : QStringList{});
    p.setWorkingDirectory(folder);
    p.setProcessEnvironment(env);
    if (!p.startDetached()) emit failed("Le terminal n’a pas pu démarrer.");
}

void Hako::allowRun(QString target) {
    if (const auto error = AppImage::run(target, true); !error.isEmpty()) emit failed(error);
    else refresh();
}

void Hako::integrate(QString target) {
    if (busy || !AppImage::detect(target)) return emit failed("Ce fichier n’est pas un AppImage reconnu.");
    struct Outcome { QString error, name; };
    auto job = new QFutureWatcher<Outcome>(this);
    connect(job, &QFutureWatcher<Outcome>::finished, this, [this, job] {
        const auto r = job->result();
        job->deleteLater();
        if (!r.error.isEmpty()) return emit failed(r.error);
        emit notice("« " + (r.name.isEmpty() ? QStringLiteral("Application") : r.name)
                    + " » est ajoutée aux applications. Retrouvez-la dans le lanceur ; "
                      "le fichier est rangé dans ~/Applications.");
    });
    job->setFuture(QtConcurrent::run([target] {
        Outcome o;
        o.error = AppImage::integrate(target, &o.name);
        return o;
    }));
}

namespace {
// Créer un dossier, renommer : immédiats. Copier, déplacer, corbeille : Transfers.
QString execute(const QString &action, const QStringList &sources, const QString &path, const QString &name) {
    QDir dir(path);
    if (name.trimmed().isEmpty() || name == "." || name == ".." || name.contains('/') || name.contains(QChar::Null))
        return "Nom invalide";
    if (action == "mkdir")
        return dir.mkdir(name) ? QString() : "Création impossible. Vérifiez le nom et les droits.";
    const QFileInfo file(sources.value(0));
    const auto dest = dir.filePath(name);
    if (QFileInfo::exists(dest) || QFileInfo(dest).isSymLink())
        return "Ce nom existe déjà dans le dossier. Aucun remplacement de " + QFileInfo(dest).fileName();
    if (::renameat2(AT_FDCWD, QFile::encodeName(file.absoluteFilePath()).constData(),
                    AT_FDCWD, QFile::encodeName(dest).constData(), RENAME_NOREPLACE) != 0)
        return "Renommage impossible pour " + file.fileName();
    return {};
}
}

namespace {
// Nom libre pour une restauration : « nom (restauré).ext », puis « nom (restauré 2).ext »…
QString freeOrigin(const QString &origin) {
    if (!QFileInfo::exists(origin) && !QFileInfo(origin).isSymLink()) return origin;
    const QFileInfo info(origin);
    const QString base = info.completeBaseName().isEmpty() ? info.fileName() : info.completeBaseName();
    const QString ext = info.completeBaseName().isEmpty() || info.suffix().isEmpty() ? QString() : "." + info.completeSuffix();
    for (int i = 1; i < 1000; ++i) {
        const QString candidate = info.dir().filePath(base + (i == 1 ? QString(" (restauré)") : QString(" (restauré %1)").arg(i)) + ext);
        if (!QFileInfo::exists(candidate) && !QFileInfo(candidate).isSymLink()) return candidate;
    }
    return {};
}

QString trashExecute(const QString &action, const QStringList &targets) {
    const QDir files(Hako::trashPath()), info(Hako::trashPath() + "/../info");
    auto erase = [&](const QString &target) {
        std::error_code error;
        std::filesystem::remove_all(std::filesystem::path(QFile::encodeName(target).toStdString()), error);
        QFile::remove(info.filePath(QFileInfo(target).fileName() + ".trashinfo"));
        return !error;
    };
    if (action == "empty") {
        bool ok = true;
        for (const auto &entry : files.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
            ok = erase(entry.absoluteFilePath()) && ok;
        for (const auto &left : info.entryList({"*.trashinfo"}, QDir::Files | QDir::Hidden)) QFile::remove(info.filePath(left));
        QFile::remove(QDir(Hako::trashPath() + "/..").filePath("directorysizes"));
        return ok ? QString() : "Certains éléments n’ont pas pu être supprimés.";
    }
    for (const auto &target : targets) {
        const QString name = QFileInfo(target).fileName();
        // Hors corbeille (Maj+Suppr) : supprimé sans passer par elle ; un lien est retiré, pas sa cible.
        if (action == "delete") {
            std::error_code error;
            std::filesystem::remove_all(std::filesystem::path(QFile::encodeName(target).toStdString()), error);
            if (error) return "Suppression impossible pour " + name;
            continue;
        }
        if (action == "erase") {
            if (!erase(target)) return "Suppression impossible pour " + name;
            continue;
        }
        const TrashInfo trashed = trashInfo(target);
        if (trashed.origin.isEmpty()) return "Emplacement d’origine inconnu pour " + name;
        QDir().mkpath(QFileInfo(trashed.origin).absolutePath());
        const QString dest = freeOrigin(trashed.origin);
        if (dest.isEmpty() || ::renameat2(AT_FDCWD, QFile::encodeName(target).constData(),
                                          AT_FDCWD, QFile::encodeName(dest).constData(), RENAME_NOREPLACE) != 0)
            return "Restauration impossible pour " + QFileInfo(trashed.origin).fileName();
        QFile::remove(info.filePath(name + ".trashinfo"));
    }
    return {};
}
}

void Hako::trashAction(QString action, QStringList targets) {
    if (busy || (inTrash() ? !QStringList{"restore", "erase", "empty"}.contains(action) : action != "delete")) return;
    for (const auto &target : targets)
        if (target != QDir(path).filePath(QFileInfo(target).fileName()) || target != QDir::cleanPath(target))
            return emit failed("Sélection invalide.");
    if (action != "empty" && targets.isEmpty()) return;
    busy = true;
    message.clear();
    emit changed();
    auto job = new QFutureWatcher<QString>(this);
    connect(job, &QFutureWatcher<QString>::finished, this, [this,job] {
        const auto error = job->result();
        job->deleteLater();
        busy = pending = false;
        refresh();
        if (!error.isEmpty()) emit failed(error);
    });
    job->setFuture(QtConcurrent::run(trashExecute, action, targets));
}

void Hako::act(QString action, QStringList targets, QString name) {
    if (busy || path.isEmpty()) return;
    // Corbeille : seulement copier ce qu'elle contient ; rien n'y entre sans « Mettre à la corbeille »
    // (sinon un élément sans .trashinfo, impossible à restaurer).
    if (inTrash() && action != "copy") return;
    if ((action == "dropCopy" || action == "dropMove" || action == "importCopy") && QDir::cleanPath(name) == trashPath())
        return emit failed("Utilisez « Mettre à la corbeille » pour y placer des éléments.");
    QString destination = path;
    auto clipboard = QGuiApplication::clipboard();
    if (action == "paste") {
        targets.clear();
        const auto data = clipboard->mimeData();
        if (data) for (const auto &url : data->urls()) {
            if (!url.isLocalFile() || !url.host().isEmpty()) continue;
            const auto local = QDir::cleanPath(url.toLocalFile());
            if (QDir::isAbsolutePath(local) && local != "/") targets << local;
        }
        if (targets.isEmpty()) return emit failed("Aucun fichier local à coller.");
        // « Couper » est marqué dans le presse-papiers lui-même (formats KDE et GNOME) : sous
        // Wayland, le presse-papiers signale des changements à tout moment, un état gardé ici
        // se perdait et le collage devenait une copie.
        const bool moving = data->data("application/x-kde-cutselection").startsWith('1')
                         || data->data("x-special/gnome-copied-files").startsWith("cut");
        action = moving ? "move" : "copy";
        cut = moving ? targets : QStringList{};
    } else if (action == "importCopy") {
        // Glisser venu d'une autre application : copie, comme « Coller », vers le dossier visé.
        QStringList local;
        for (const auto &target : targets) {
            const auto clean = QDir::cleanPath(target);
            if (QDir::isAbsolutePath(clean) && clean != "/" && QFileInfo::exists(clean)) local << clean;
        }
        if (local.isEmpty()) return emit failed("Aucun fichier local à copier.");
        targets = local;
        if (!name.isEmpty()) {
            if (!QDir::isAbsolutePath(name) || !QFileInfo(name).isDir()) return emit failed("Choisissez un autre dossier.");
            destination = name;
        }
        action = "copy";
    } else {
        if (action == "mkdir") targets.clear();
        else if (targets.isEmpty()) return;
        for (const auto &target : targets)
            if (target != QDir(path).filePath(QFileInfo(target).fileName()) ||
                target != QDir::cleanPath(target)) return emit failed("Sélection invalide.");
        if (action == "copy" || action == "cut") {
            auto data = new QMimeData;
            QList<QUrl> urls;
            for (const auto &target : targets) urls << QUrl::fromLocalFile(target);
            data->setUrls(urls);
            QByteArray gnome = action == "cut" ? "cut" : "copy";
            for (const auto &url : urls) gnome += "\n" + url.toEncoded();
            data->setData("x-special/gnome-copied-files", gnome);
            if (action == "cut") data->setData("application/x-kde-cutselection", "1");
            clipboard->setMimeData(data);
            return;
        }
        if (action == "dropCopy" || action == "dropMove") {
            if (!QDir::isAbsolutePath(name) || name == path)
                return emit failed("Choisissez un autre dossier.");
            destination = name;
            action = action == "dropCopy" ? "copy" : "move";
        } else if (action != "mkdir" && action != "trash" && !(action == "rename" && targets.size() == 1)) return;
    }
    if (action == "copy" || action == "move" || action == "trash") {
        // En arrière-plan, progression en bas de la fenêtre ; Hako reste utilisable.
        if (action == "trash") destination = path;
        jobs.insert(Transfers::shared()->start(action, targets, destination));
        return;
    }
    busy = true;
    message.clear();
    emit changed();
    auto job = new QFutureWatcher<QString>(this);
    connect(job, &QFutureWatcher<QString>::finished, this, [this,job] {
        const auto error = job->result();
        job->deleteLater();
        busy = pending = false;
        refresh();
        if (!error.isEmpty()) emit failed(error);
    });
    job->setFuture(QtConcurrent::run(execute, action, targets, destination, name));
}

QObject *Hako::favorites() const {
    static HakoFavorites shared;
    return &shared;
}

QStringList HakoFavorites::paths() const {
    return QSettings("Sora", "Hako").value("favorites").toStringList();
}

bool HakoFavorites::toggle(const QString &path) {
    auto list = paths();
    if (!list.removeAll(path)) {
        if (!QDir::isAbsolutePath(path) || !QFileInfo(path).isDir()) return false;
        list.append(path);
    }
    QSettings settings("Sora", "Hako");
    settings.setValue("favorites", list);
    settings.sync();
    if (settings.status() != QSettings::NoError) return false;
    emit changed();
    return true;
}

// Volet Propriétés (docs/APPLICATIONS.md) : faits en langage courant, détails techniques à part.
static QString accessOf(bool read, bool write) {
    return read && write ? QString("Lecture et modification") : read ? QString("Lecture seule") : QString("Aucun accès");
}
static QVariantMap describe(const QString &target, bool preview) {
    QFileInfo file(target);
    const QLocale locale(QLocale::French);
    const QMimeDatabase mimes;
    const auto type = file.isDir() ? mimes.mimeTypeForName("inode/directory") : mimes.mimeTypeForFile(file, QMimeDatabase::MatchDefault);
    const auto perms = file.permissions();
    const int bits = ((perms.toInt() >> 12) & 7) * 64 + ((perms.toInt() >> 4) & 7) * 8 + (perms.toInt() & 7);
    auto when = [&](const QDateTime &t) { return t.isValid() ? locale.toString(t, "d MMMM yyyy 'à' HH:mm") : QString(); };
    QString kind = file.isDir() ? QString("Dossier") : type.comment();
    if (!kind.isEmpty()) kind[0] = kind[0].toUpper();
    QString rwx;
    for (int i = 8; i >= 0; --i) rwx += (bits >> i) & 1 ? "rwx"[(8 - i) % 3] : '-';
    QVariantMap result{{"name", file.fileName()}, {"path", target}, {"folder", file.absolutePath()},
                       {"type", kind}, {"mime", type.name()},
                       {"size", file.isDir() ? QString() : locale.formattedDataSize(file.size())
                                + (file.size() >= 1024 ? " (" + locale.toString(file.size()) + " octets)" : QString())},
                       {"created", when(file.birthTime())}, {"modified", when(file.lastModified())},
                       {"read", when(file.lastRead())},
                       {"owner", file.owner()}, {"group", file.group()}, {"mine", file.ownerId() == ::getuid()},
                       {"you", accessOf(file.isReadable(), file.isWritable())},
                       {"others", accessOf(bits & 04, bits & 02)},
                       {"executable", file.isFile() && file.isExecutable()},
                       {"rights", rwx + "  (" + QString::number(bits, 8) + ")"}};
    if (file.isSymLink()) result["link"] = file.symLinkTarget();
    if (file.isDir() && !preview) {
        // Contenu : compté sans suivre les liens, 2 s au plus.
        qint64 bytes = 0, files = 0, folders = 0;
        bool partial = false;
        QElapsedTimer clock;
        clock.start();
        QDirIterator it(target, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            const auto entry = it.fileInfo();
            if (entry.isDir() && !entry.isSymLink()) ++folders; else { ++files; if (!entry.isSymLink()) bytes += entry.size(); }
            if (clock.elapsed() > 2000) { partial = true; break; }
        }
        QStringList parts;
        if (folders) parts << QString("%1 dossier%2").arg(locale.toString(folders), folders > 1 ? "s" : "");
        if (files) parts << QString("%1 fichier%2").arg(locale.toString(files), files > 1 ? "s" : "");
        result["content"] = parts.isEmpty() ? QString("Vide")
            : (partial ? "Au moins " : "") + parts.join(", ") + " · " + locale.formattedDataSize(bytes);
    }
    if (file.isFile() && !preview) {
        if (type.name().startsWith("image/")) {
            QImageReader reader(target);
            const auto dims = reader.size();
            if (dims.isValid()) result["dimensions"] = QString("%1 × %2 pixels").arg(dims.width()).arg(dims.height());
        }
        // Application qui l'ouvre (associations XDG, comme un double clic).
        if (auto app = g_app_info_get_default_for_type(type.name().toUtf8().constData(), FALSE)) {
            result["opener"] = QString::fromUtf8(g_app_info_get_display_name(app));
            g_object_unref(app);
        }
    }
    if (!file.exists()) result["error"] = "Élément introuvable";
    if (!preview || !file.isFile()) return result;
    if (type.name().startsWith("image/") && !type.name().contains("svg")) {
        result["image"] = QUrl::fromLocalFile(target);
    } else {
        QFile input(target);
        if (!input.open(QIODevice::ReadOnly)) result["error"] = input.errorString();
        else {
            auto bytes = input.read(65536);
            if (bytes.size() == 65536 && !input.atEnd()) {
                result["truncated"] = true;
                for (int i = 0; i < 3 && !bytes.isValidUtf8(); ++i) bytes.chop(1);
            }
            if (!bytes.contains('\0') && bytes.isValidUtf8())
                result["text"] = bytes.isEmpty() ? QString("Fichier vide") : QString::fromUtf8(bytes);
        }
    }
    return result;
}

void Hako::inspect(QString target, bool preview) {
    if (busy || target != QDir(path).filePath(QFileInfo(target).fileName())) return;
    auto job = new QFutureWatcher<QVariantMap>(this);
    connect(job, &QFutureWatcher<QVariantMap>::finished, this, [this,job] {
        emit inspected(job->result());
        job->deleteLater();
    });
    job->setFuture(QtConcurrent::run(describe, target, preview));
}

// ----- Karakuri (dossiers automatisés, objet /Karakuri du shell) -----
static QDBusMessage karakuri(const QString &method, const QVariantList &args = {}) {
    auto call = QDBusMessage::createMethodCall("org.sora.Probe", "/Karakuri", "org.sora.Karakuri", method);
    call.setArguments(args);
    return call;
}
void Hako::refreshAutomation() {
    auto *job = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(karakuri("Rules"), 2000), this);
    connect(job, &QDBusPendingCallWatcher::finished, this, [this, job] {
        QDBusPendingReply<QString> reply = *job;
        job->deleteLater();
        const bool ready = !reply.isError();
        const auto rules = ready ? QJsonDocument::fromJson(reply.value().toUtf8()).toVariant().toList() : QVariantList{};
        if (ready == automationReady && rules == automationRules) return;
        automationReady = ready;
        automationRules = rules;
        emit automationChanged();
    });
}
QStringList Hako::automated() const {
    QStringList out;
    for (const auto &r : automationRules) out << r.toMap().value("folder").toString();
    return out;
}
QVariantMap Hako::automationActions() const {
    const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(karakuri("Actions"), QDBus::Block, 2000);
    return reply.isValid() ? QJsonDocument::fromJson(reply.value().toUtf8()).toVariant().toMap() : QVariantMap{};
}
QVariantMap Hako::automationStatus() const {
    const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(karakuri("Status"), QDBus::Block, 1000);
    return reply.isValid() ? QJsonDocument::fromJson(reply.value().toUtf8()).toVariant().toMap() : QVariantMap{};
}
void Hako::automationCancel() {
    QDBusConnection::sessionBus().call(karakuri("Cancel"), QDBus::Block, 2000);
}
QString Hako::automationExample(QVariantMap rule) const {
    const QString json = QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(rule)).toJson(QJsonDocument::Compact));
    const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(karakuri("Example", {json}), QDBus::Block, 1000);
    return reply.isValid() ? reply.value() : QString();
}
QVariantMap Hako::automationFor(QString folder) const {
    for (const auto &r : automationRules) if (r.toMap().value("folder") == QDir::cleanPath(folder)) return r.toMap();
    return {};
}
QString Hako::setAutomation(QVariantMap rule) {
    const QString json = QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(rule)).toJson(QJsonDocument::Compact));
    const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(karakuri("SetRule", {json}), QDBus::Block, 3000);
    refreshAutomation();
    if (!reply.isValid()) return "Le bureau Sora ne répond pas.";
    return reply.value();
}
void Hako::removeAutomation(QString folder) {
    QDBusConnection::sessionBus().call(karakuri("RemoveRule", {folder}), QDBus::Block, 3000);
    refreshAutomation();
}

void Hako::copyText(QString text) {
    if (!text.isEmpty()) QGuiApplication::clipboard()->setText(text);
}

void Hako::wallpaper(QString target) {
    auto request = QDBusMessage::createMethodCall("org.sora.Settings1", "/org/sora/Settings",
                                                  "org.sora.Settings1", "SetWallpaper");
    request << target;
    auto job = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request, 3000), this);
    connect(job, &QDBusPendingCallWatcher::finished, this, [this,job] {
        QDBusPendingReply<bool> result = *job;
        job->deleteLater();
        if (result.isError()) emit failed("Le bureau Sora ne répond pas.");
        else if (!result.value()) emit failed("Cette image ne peut pas être utilisée comme fond d’écran.");
    });
}

void Hako::dragOut(QStringList targets) {
    if (targets.isEmpty() || dragging) return;
    dragging = true;
    // QDrag::exec ouvre sa propre boucle : hors du gestionnaire QML qui l'a demandé.
    QTimer::singleShot(0, this, [this, targets] {
        auto *data = new QMimeData;
        QList<QUrl> urls;
        for (const auto &target : targets) urls << QUrl::fromLocalFile(target);
        data->setUrls(urls);
        data->setText(targets.join('\n'));
        auto *drag = new QDrag(this);
        drag->setMimeData(data);
        drag->exec(Qt::CopyAction, Qt::CopyAction);
        drag->deleteLater();
        dragging = false;
        emit dragOutDone();
    });
}
