#include "transfers.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QLocale>
#include <QStandardPaths>
#include <QtConcurrentRun>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/statfs.h>
#include <sys/statvfs.h>
#include <unistd.h>

namespace {

constexpr long FatMagic = 0x4d44;   // MSDOS_SUPER_MAGIC : FAT/FAT32 (clés USB)

QByteArray local(const QString &path) { return QFile::encodeName(path); }

// Parcours d'un élément (sans suivre les liens) : taille des fichiers, plus gros fichier.
void measure(const QByteArray &path, qint64 &bytes, qint64 &largest, int &count, const std::atomic_bool *cancel) {
    struct stat st;
    if (lstat(path.constData(), &st) != 0) return;
    ++count;
    if (S_ISREG(st.st_mode)) { bytes += st.st_size; largest = std::max<qint64>(largest, st.st_size); return; }
    if (!S_ISDIR(st.st_mode)) return;
    DIR *dir = opendir(path.constData());
    if (!dir) return;
    while (dirent *e = readdir(dir)) {
        if (cancel && cancel->load()) break;
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        measure(path + "/" + e->d_name, bytes, largest, count, cancel);
    }
    closedir(dir);
}

void removeTree(const QByteArray &path) {
    struct stat st;
    if (lstat(path.constData(), &st) != 0) return;
    if (S_ISDIR(st.st_mode)) {
        if (DIR *dir = opendir(path.constData())) {
            while (dirent *e = readdir(dir))
                if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) removeTree(path + "/" + e->d_name);
            closedir(dir);
        }
        rmdir(path.constData());
    } else unlink(path.constData());
}

// Support amovible (clé, disque USB) : le cache du système accepterait des centaines de Mo
// d'avance ; la barre arriverait trop tôt à la fin et une annulation attendrait leur écriture.
bool removable(const QString &folder) {
    struct stat st;
    if (stat(local(folder).constData(), &st) != 0) return false;
    const QString node = QFileInfo(QString("/sys/dev/block/%1:%2").arg(major(st.st_dev)).arg(minor(st.st_dev))).canonicalFilePath();
    if (node.isEmpty()) return false;
    if (node.contains("/usb")) return true;
    for (const QString &dir : {node, QFileInfo(node).path()}) {
        QFile flag(dir + "/removable");
        if (flag.open(QIODevice::ReadOnly) && flag.read(1) == "1") return true;
    }
    return false;
}

struct Copier {
    const Transfers::Progress &progress;
    bool paced = false;   // n'avancer que de ce qui est réellement écrit (par tranches de 16 Mo)
    qint64 done = 0, total = 0, lastReport = 0;
    QString error;
    QByteArray buffer;

    void report(bool force = false) {
        if (!progress.report) return;
        if (force || done - lastReport >= (4 << 20) || done == total) { lastReport = done; progress.report(done, total, 1); }
    }
    bool fail(const QString &name, int code) {
        if (progress.cancelled()) return false;
        error = code == ENOSPC ? QString("Espace insuffisant sur la destination.")
              : code == EACCES || code == EPERM ? "Accès refusé : « " + name + " »."
              : code == EFBIG ? "« " + name + " » est trop gros pour ce support."
              : "Copie interrompue pour « " + name + " » (" + QString::fromLocal8Bit(strerror(code)) + ").";
        return false;
    }

    bool file(const QByteArray &from, const QByteArray &to, const struct stat &st, const QString &name) {
        const int in = open(from.constData(), O_RDONLY | O_CLOEXEC);
        if (in < 0) return fail(name, errno);
        const int out = open(to.constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (out < 0) { const int e = errno; close(in); return fail(name, e); }
        bool kernel = true, ok = true;
        off_t position = 0, pushed = 0, previous = 0;
        for (;;) {
            if (progress.cancelled()) { ok = false; break; }
            ssize_t n;
            if (kernel) {
                n = copy_file_range(in, nullptr, out, nullptr, 8 << 20, 0);
                if (n < 0 && (errno == EXDEV || errno == EINVAL || errno == ENOSYS || errno == EOPNOTSUPP)) { kernel = false; continue; }
            } else {
                if (buffer.isEmpty()) buffer.resize(1 << 20);
                n = read(in, buffer.data(), buffer.size());
                for (ssize_t written = 0; n > 0 && written < n;) {
                    const ssize_t w = write(out, buffer.constData() + written, size_t(n - written));
                    if (w < 0) { if (errno == EINTR) continue; n = -1; break; }
                    written += w;
                }
            }
            if (n < 0) { if (errno == EINTR) continue; ok = fail(name, errno); break; }
            if (n == 0) break;
            position += n;
            if (paced && position - pushed >= (16 << 20)) {
                // Lancer l'écriture de la tranche courante, attendre celle d'avant.
                sync_file_range(out, pushed, position - pushed, SYNC_FILE_RANGE_WRITE);
                if (pushed > previous)
                    sync_file_range(out, previous, pushed - previous,
                                    SYNC_FILE_RANGE_WAIT_BEFORE | SYNC_FILE_RANGE_WRITE | SYNC_FILE_RANGE_WAIT_AFTER);
                previous = pushed;
                pushed = position;
            }
            done += n;
            report();
        }
        if (ok) {
            fchmod(out, st.st_mode & 0777);
            const struct timespec times[2] = {st.st_atim, st.st_mtim};
            futimens(out, times);
        }
        if (close(out) != 0 && ok) ok = fail(name, errno);
        close(in);
        return ok;
    }

    bool tree(const QByteArray &from, const QByteArray &to, const QString &name) {
        if (progress.cancelled()) return false;
        struct stat st;
        if (lstat(from.constData(), &st) != 0) return fail(name, errno);
        if (S_ISLNK(st.st_mode)) {
            QByteArray target(4096, 0);
            const ssize_t n = readlink(from.constData(), target.data(), target.size() - 1);
            if (n < 0) return fail(name, errno);
            target.truncate(n);
            // FAT n'a pas de liens symboliques : ignorés plutôt que de tout arrêter.
            if (symlink(target.constData(), to.constData()) != 0 && errno != EPERM && errno != EOPNOTSUPP) return fail(name, errno);
            return true;
        }
        if (S_ISREG(st.st_mode)) return file(from, to, st, name);
        if (!S_ISDIR(st.st_mode)) return true;   // tubes, périphériques : non copiés
        if (mkdir(to.constData(), 0700) != 0) return fail(name, errno);
        DIR *dir = opendir(from.constData());
        if (!dir) return fail(name, errno);
        bool ok = true;
        while (dirent *e = readdir(dir)) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            if (!(ok = tree(from + "/" + e->d_name, to + "/" + e->d_name, QFile::decodeName(e->d_name)))) break;
        }
        closedir(dir);
        if (ok) {
            chmod(to.constData(), st.st_mode & 0777);
            const struct timespec times[2] = {st.st_atim, st.st_mtim};
            utimensat(AT_FDCWD, to.constData(), times, AT_SYMLINK_NOFOLLOW);
        }
        return ok;
    }
};

QString sizeText(qint64 bytes) { return QLocale(QLocale::French).formattedDataSize(bytes, 1, QLocale::DataSizeSIFormat); }

} // namespace

Transfers *Transfers::shared() {
    static Transfers instance;
    return &instance;
}

Transfers::Outcome Transfers::perform(const QString &kind, const QStringList &sources, const QString &destination,
                                      const Progress &progress) {
    Outcome out;
    if (progress.report) progress.report(0, -1, 0);
    if (kind == "trash") {
        if (!QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation))) {
            out.error = "Dossier de données inaccessible pour la corbeille.";
            return out;
        }
        for (int i = 0; i < sources.size(); ++i) {
            if (progress.cancelled()) { out.cancelled = true; return out; }
            if (!QFile::moveToTrash(sources[i])) {
                out.error = "Mise à la corbeille impossible pour " + QFileInfo(sources[i]).fileName();
                return out;
            }
            if (progress.report) progress.report(i + 1, sources.size(), 1);
        }
        return out;
    }

    // Vérifications avant tout : noms libres, pas de dossier dans lui-même.
    const QDir dir(destination);
    QStringList pending;   // éléments à copier (pour un déplacement : seulement entre deux volumes)
    for (const auto &source : sources) {
        const QFileInfo file(source);
        const QString dest = dir.filePath(file.fileName());
        if (QFileInfo::exists(dest) || QFileInfo(dest).isSymLink()) {
            out.error = "Ce nom existe déjà dans le dossier. Aucun remplacement de " + file.fileName();
            return out;
        }
        if (file.isDir() && !file.isSymLink()) {
            const auto from = file.canonicalFilePath(), to = dir.canonicalPath();
            if (from.isEmpty() || to.isEmpty() || from == "/" || to == from || to.startsWith(from + "/")) {
                out.error = kind == "copy" ? "Impossible de copier un dossier dans lui-même." : "Impossible de déplacer un dossier dans lui-même.";
                return out;
            }
        }
    }
    for (const auto &source : sources) {
        const QString dest = dir.filePath(QFileInfo(source).fileName());
        if (kind == "move") {
            // Même volume : simple renommage, immédiat.
            if (::renameat2(AT_FDCWD, local(source).constData(), AT_FDCWD, local(dest).constData(), RENAME_NOREPLACE) == 0) continue;
            if (errno != EXDEV) { out.error = "Déplacement impossible pour " + QFileInfo(source).fileName(); return out; }
        }
        pending << source;
    }
    if (pending.isEmpty()) return out;

    qint64 total = 0, largest = 0;
    int count = 0;
    for (const auto &source : pending) measure(local(source), total, largest, count, progress.cancel);
    if (progress.cancelled()) { out.cancelled = true; return out; }
    struct statvfs space;
    if (statvfs(local(destination).constData(), &space) == 0) {
        const qint64 free = qint64(space.f_bavail) * qint64(space.f_frsize);
        if (total > free) {
            out.error = "Espace insuffisant : " + sizeText(total) + " nécessaires, " + sizeText(free) + " libres.";
            return out;
        }
    }
    struct statfs fs;
    if (statfs(local(destination).constData(), &fs) == 0 && fs.f_type == FatMagic && largest >= (4ll << 30) - 1) {
        out.error = "Un fichier dépasse 4 Go, la taille maximale sur ce support (FAT32). Reformatez-le en exFAT pour ce type de fichier.";
        return out;
    }

    Copier copier{progress};
    copier.paced = removable(destination);
    copier.total = total;
    copier.report(true);
    QStringList finished, arrived;   // noms copiés ; pour un déplacement, originaux à supprimer
    // Écriture réelle sur le support (clé USB : cache du système), puis seulement alors
    // suppression des originaux d'un déplacement.
    auto settle = [&] {
        if (progress.report) progress.report(total, total, 2);
        const int fd = open(local(destination).constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        const bool written = fd >= 0 && syncfs(fd) == 0;
        if (fd >= 0) close(fd);
        if (written) for (const auto &source : arrived) removeTree(local(source));
        else if (!arrived.isEmpty() && out.error.isEmpty())
            out.error = "L'écriture sur la destination n'a pas pu être confirmée. Les originaux sont conservés.";
    };
    for (const auto &source : pending) {
        const QString name = QFileInfo(source).fileName();
        const QByteArray partial = local(dir.filePath("." + name + ".hako-partiel"));
        const QByteArray dest = local(dir.filePath(name));
        removeTree(partial);
        const bool ok = copier.tree(local(source), partial, name);
        if (!ok || ::renameat2(AT_FDCWD, partial.constData(), AT_FDCWD, dest.constData(), RENAME_NOREPLACE) != 0) {
            if (ok) copier.error = "Ce nom existe déjà dans le dossier. Aucun remplacement de " + name;
            removeTree(partial);
            // Copie annulée ou en échec : rien de cette opération ne reste. Déplacement : ce qui
            // est déjà arrivé reste (l'original n'existe plus).
            if (kind == "copy") for (const auto &done : finished) removeTree(local(dir.filePath(done)));
            out.cancelled = progress.cancelled();
            out.error = out.cancelled ? QString() : copier.error;
            if (kind == "move" && !arrived.isEmpty()) settle();
            return out;
        }
        finished << name;
        if (kind == "move") arrived << source;
    }
    settle();
    return out;
}

int Transfers::start(const QString &kind, const QStringList &sources, const QString &destination) {
    Job job;
    job.id = ++lastId;
    job.kind = kind;
    job.sources = sources;
    job.destination = destination;
    job.cancel = std::make_shared<std::atomic_bool>(false);
    queue.append(job);
    emit changed();
    next();
    return job.id;
}

void Transfers::cancel(int id) {
    for (int i = 0; i < queue.size(); ++i) {
        if (queue[i].id != id) continue;
        if (i == 0 && running) { queue[i].cancel->store(true); emit changed(); return; }
        const auto job = queue.takeAt(i);
        emit changed();
        emit finished(job.id, job.kind, job.sources, {});
        return;
    }
}

bool Transfers::touches(const QString &folder) const {
    auto under = [&](const QString &p) { return p == folder || p.startsWith(folder + "/"); };
    for (const auto &job : queue) {
        if (under(job.destination)) return true;
        for (const auto &s : job.sources) if (under(s)) return true;
    }
    return false;
}

void Transfers::next() {
    if (running || queue.isEmpty()) return;
    running = true;
    Job &job = queue.first();
    job.clock.start();
    const int id = job.id;
    Progress progress;
    progress.cancel = job.cancel.get();
    progress.report = [this, id](qint64 done, qint64 total, int phase) {
        QMetaObject::invokeMethod(this, [this, id, done, total, phase] {
            if (queue.isEmpty() || queue.first().id != id) return;
            Job &j = queue.first();
            const qint64 now = j.clock.elapsed();
            if (phase == 1 && now - j.lastTime >= 500) {
                const double instant = double(done - j.lastDone) * 1000.0 / double(now - j.lastTime);
                j.rate = j.rate <= 0 ? instant : 0.7 * j.rate + 0.3 * instant;
                j.lastDone = done;
                j.lastTime = now;
            }
            j.done = done; j.total = total; j.phase = phase;
            emit changed();
        }, Qt::QueuedConnection);
    };
    const QString kind = job.kind, destination = job.destination;
    const QStringList sources = job.sources;
    auto keep = job.cancel;
    auto watcher = new QFutureWatcher<Outcome>(this);
    connect(watcher, &QFutureWatcher<Outcome>::finished, this, [this, watcher, id] {
        watcher->deleteLater();
        const auto r = watcher->result();
        Job job = queue.takeFirst();
        running = false;
        emit changed();
        emit finished(id, job.kind, job.sources, r.cancelled ? QString() : r.error);
        next();
    });
    watcher->setFuture(QtConcurrent::run([kind, sources, destination, progress, keep] {
        return perform(kind, sources, destination, progress);
    }));
}

QVariantList Transfers::jobs() const {
    QVariantList out;
    const QLocale fr(QLocale::French);
    for (int i = 0; i < queue.size(); ++i) {
        const Job &j = queue[i];
        const QString what = j.sources.size() == 1 ? "« " + QFileInfo(j.sources.first()).fileName() + " »"
                                                   : QString("%1 éléments").arg(j.sources.size());
        const QString where = "« " + QFileInfo(j.destination).fileName() + " »";
        const QString title = j.kind == "trash" ? "Mise à la corbeille de " + what
                            : (j.kind == "move" ? "Déplacement de " : "Copie de ") + what + " vers " + where;
        QString detail;
        double progress = -1;
        if (i > 0 || !running) detail = "En attente";
        else if (j.cancel->load()) detail = "Annulation…";
        else if (j.phase == 0) detail = "Préparation…";
        else if (j.phase == 2 || (j.kind != "trash" && j.total > 0 && j.done >= j.total)) { detail = "Écriture sur le support…"; progress = 1; }
        else if (j.kind == "trash") { detail = QString("%1 sur %2").arg(j.done).arg(j.total); progress = j.total > 0 ? double(j.done) / j.total : -1; }
        else if (j.total >= 0) {
            progress = j.total > 0 ? double(j.done) / double(j.total) : 1;
            detail = sizeText(j.done) + " sur " + sizeText(j.total);
            if (j.rate > 0 && j.total > j.done && j.clock.elapsed() > 1500) {
                detail += " · " + sizeText(qint64(j.rate)) + "/s";
                const qint64 left = qint64(double(j.total - j.done) / j.rate);
                detail += left < 5 ? QString(" · quelques secondes")
                        : left < 60 ? QString(" · environ %1 s").arg((left + 4) / 5 * 5)
                        : left < 3600 ? QString(" · environ %1 min").arg((left + 30) / 60)
                        : QString(" · environ %1 h %2").arg(left / 3600).arg((left % 3600) / 60, 2, 10, QChar('0'));
            }
        }
        out << QVariantMap{{"id", j.id}, {"title", title}, {"detail", detail}, {"progress", progress},
                           {"waiting", i > 0}};
    }
    return out;
}
