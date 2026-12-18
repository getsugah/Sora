#include "archive.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <archive.h>
#include <archive_entry.h>
#include <sys/stat.h>
#include <unistd.h>

namespace Archive {
namespace {

// Suffixes reconnus, les plus longs d'abord (pour baseName).
const QStringList known{
    ".tar.gz", ".tar.bz2", ".tar.xz", ".tar.zst", ".tar.lz", ".tar.lzma", ".tar.Z",
    ".tgz", ".tbz", ".tbz2", ".txz", ".tzst", ".tlz",
    ".zip", ".7z", ".rar", ".tar", ".iso", ".deb", ".cab", ".cpio", ".jar", ".xpi", ".apk",
    ".gz", ".bz2", ".xz", ".zst", ".lz", ".lzma", ".Z"};
// Fichier compressé seul (sans tar) : lu en format brut.
const QStringList rawOnly{".gz", ".bz2", ".xz", ".zst", ".lz", ".lzma", ".Z"};

QString matchedSuffix(const QString &path) {
    const auto name = QFileInfo(path).fileName();
    for (const auto &s : known)
        if (name.endsWith(s, s == ".Z" ? Qt::CaseSensitive : Qt::CaseInsensitive) && name.size() > s.size()) return s;
    return {};
}
bool isRaw(const QString &path) { return rawOnly.contains(matchedSuffix(path), Qt::CaseInsensitive); }
bool is7z(const QString &path) { return matchedSuffix(path).compare(".7z", Qt::CaseInsensitive) == 0; }

// Chemin d'entrée sûr : sans « ./ » ni « / » de tête ; vide si un composant vaut « .. ».
QString clean(QString name) {
    name.replace('\\', '/');
    QStringList parts;
    for (const auto &part : name.split('/', Qt::SkipEmptyParts)) {
        if (part == ".") continue;
        if (part == "..") return {};
        parts << part;
    }
    return parts.join('/');
}

QString fromArchive(const char *utf8, const char *native) {
    return utf8 ? QString::fromUtf8(utf8) : native ? QString::fromLocal8Bit(native) : QString();
}

bool mentionsPassword(const QString &message) {
    return message.contains("passphrase", Qt::CaseInsensitive) || message.contains("password", Qt::CaseInsensitive)
        || message.contains("decrypt", Qt::CaseInsensitive);
}

QString describe(struct archive *a) {
    const QString message = QString::fromLocal8Bit(archive_error_string(a));
    if (message.contains("encrypt", Qt::CaseInsensitive) && message.contains("support", Qt::CaseInsensitive))
        return "Chiffrement de cette archive non pris en charge.";
    if (message.contains("Unrecognized archive format", Qt::CaseInsensitive))
        return "Format d'archive non reconnu.";
    if (message.contains("truncated", Qt::CaseInsensitive) || message.contains("Truncated", Qt::CaseInsensitive))
        return "Archive incomplète (téléchargement interrompu ?).";
    return "Archive illisible ou endommagée" + (message.isEmpty() ? QString(".") : " (" + message + ").");
}

struct Reader {
    struct archive *a = nullptr;
    bool raw = false;
    ~Reader() { if (a) archive_read_free(a); }
    bool open(const QString &path, const QString &password) {
        raw = isRaw(path);
        a = archive_read_new();
        archive_read_support_filter_all(a);
        if (raw) archive_read_support_format_raw(a);
        else archive_read_support_format_all(a);
        if (!password.isEmpty()) archive_read_add_passphrase(a, password.toUtf8().constData());
        return archive_read_open_filename(a, QFile::encodeName(path).constData(), 1 << 16) == ARCHIVE_OK;
    }
};

QString entryName(struct archive_entry *e, bool raw, const QString &archive) {
    if (raw) return baseName(archive);
    return clean(fromArchive(archive_entry_pathname_utf8(e), archive_entry_pathname(e)));
}

void addParents(Listing &out) {
    QSet<QString> present;
    for (const auto &e : out.entries) present.insert(e.path);
    QList<Entry> parents;
    for (const auto &e : out.entries) {
        QString p = e.path;
        while (p.contains('/')) {
            p = p.left(p.lastIndexOf('/'));
            if (present.contains(p)) break;
            present.insert(p);
            Entry dir; dir.path = p; dir.dir = true;
            parents << dir;
        }
    }
    out.entries += parents;
}

// Correspondance chemin d'archive → chemin relatif écrit (vide : entrée ignorée).
struct Plan {
    QStringList selection;          // vide : tout
    QString strip;                  // préfixe retiré, avec « / » final ou vide
    QMap<QString, QString> rename;  // premier niveau renommé (nom libre)
    QString map(const QString &path) const {
        if (!selection.isEmpty()) {
            bool chosen = false;
            for (const auto &s : selection) chosen = chosen || path == s || path.startsWith(s + "/");
            if (!chosen) return {};
        }
        if (!path.startsWith(strip) || path.size() == strip.size()) return {};
        QString rel = path.mid(strip.size());
        const QString top = rel.section('/', 0, 0);
        if (rename.contains(top)) rel = rename.value(top) + rel.mid(top.size());
        return rel;
    }
};

void removeCreated(const QString &destination, const QStringList &created) {
    for (const auto &name : created) {
        const QString path = destination + "/" + name;
        if (QFileInfo(path).isDir() && !QFileInfo(path).isSymLink()) QDir(path).removeRecursively();
        else QFile::remove(path);
    }
}

// ── 7-Zip ───────────────────────────────────────────────────────────────────
struct SevenRun { QString output; int code = -1; bool cancelled = false; };

SevenRun run7z(const QStringList &args, const QString &workdir, const Control &control, qint64 total) {
    SevenRun out;
    QProcess p;
    p.setProgram(sevenZip());
    p.setArguments(args);
    if (!workdir.isEmpty()) p.setWorkingDirectory(workdir);
    p.setProcessChannelMode(QProcess::MergedChannels);
    p.setStandardInputFile(QProcess::nullDevice());   // jamais de question interactive
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C.UTF-8");
    p.setProcessEnvironment(env);
    p.start();
    if (!p.waitForStarted()) { out.output = "7-Zip n'a pas pu démarrer."; return out; }
    static const QRegularExpression percent(R"((\d+)%)");
    while (!p.waitForFinished(100)) {
        if (control.cancelled()) { p.kill(); p.waitForFinished(); out.cancelled = true; return out; }
        const QString chunk = QString::fromUtf8(p.readAll());
        out.output += chunk;
        auto it = percent.globalMatch(chunk);
        int last = -1;
        while (it.hasNext()) last = it.next().captured(1).toInt();
        if (last >= 0 && control.progress) control.progress(total * last / 100, total);
    }
    out.output += QString::fromUtf8(p.readAll());
    out.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    return out;
}

bool wrongPassword(const QString &output) {
    return output.contains("Wrong password", Qt::CaseInsensitive) || output.contains("Can not open encrypted archive", Qt::CaseInsensitive)
        || output.contains("Data Error in encrypted", Qt::CaseInsensitive);
}

Listing list7z(const QString &archive, const QString &password) {
    Listing out;
    if (sevenZip().isEmpty()) { out.error = "7-Zip (paquet 7zip) est nécessaire pour les archives 7z."; return out; }
    const auto r = run7z({"l", "-slt", "-ba", "-p" + password, archive}, {}, {}, 0);
    if (wrongPassword(r.output)) { out.needsPassword = true; return out; }
    if (r.code != 0) { out.error = "Archive 7z illisible ou endommagée."; return out; }
    Entry e;
    bool any = false;
    auto flush = [&] {
        if (any && !e.path.isEmpty()) { out.entries << e; if (!e.dir) out.total += e.size; }
        e = Entry(); any = false;
    };
    for (const auto &line : r.output.split('\n')) {
        const auto l = line.trimmed();
        if (l.isEmpty()) { flush(); continue; }
        const auto key = l.section(" = ", 0, 0), value = l.section(" = ", 1);
        if (key == "Path") { flush(); e.path = clean(value); any = true; }
        else if (key == "Size") e.size = value.toLongLong();
        else if (key == "Modified") e.modified = QDateTime::fromString(value.left(19), "yyyy-MM-dd HH:mm:ss");
        else if (key == "Attributes") e.dir = value.startsWith('D');
        else if (key == "Folder") e.dir = e.dir || value == "+";
        else if (key == "Encrypted") e.encrypted = value == "+";
    }
    flush();
    addParents(out);
    return out;
}

Result extract7z(const QString &archive, const QString &destination, const Plan &plan,
                 const QString &password, const Control &control) {
    Result out;
    if (sevenZip().isEmpty()) { out.error = "7-Zip (paquet 7zip) est nécessaire pour les archives 7z."; return out; }
    const auto listing = list7z(archive, password);
    if (listing.needsPassword || !listing.error.isEmpty()) { out.needsPassword = listing.needsPassword; out.error = listing.error; return out; }
    bool locked = false;
    for (const auto &e : listing.entries) locked = locked || e.encrypted;
    if (locked && password.isEmpty()) { out.needsPassword = true; return out; }
    // Extraction dans un dossier caché de la destination, puis déplacement (même volume).
    QTemporaryDir staging(destination + "/.tsutsumi-XXXXXX");
    if (!staging.isValid()) { out.error = "Impossible d'écrire dans « " + destination + " »."; return out; }
    QStringList args{"x", "-y", "-bsp1", "-bso0", "-p" + password, "-o" + staging.path(), archive};
    for (const auto &s : plan.selection) args << s;
    const auto r = run7z(args, {}, control, listing.total);
    if (r.cancelled) { out.cancelled = true; return out; }
    if (wrongPassword(r.output)) { out.needsPassword = true; out.error = password.isEmpty() ? QString() : "Mot de passe incorrect."; return out; }
    if (r.code != 0) { out.error = "Extraction 7z interrompue : archive endommagée ou disque plein."; return out; }
    // Premier niveau à déplacer : sous le préfixe retiré, éléments choisis ou tout.
    const QDir base(staging.path() + "/" + plan.strip);
    for (const auto &name : base.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System)) {
        const QString mapped = plan.map(plan.strip + name);
        if (mapped.isEmpty()) continue;
        if (!QFile::rename(base.filePath(name), destination + "/" + mapped)) {
            removeCreated(destination, out.created);
            out.created.clear();
            out.error = "Impossible d'écrire dans « " + destination + " ».";
            return out;
        }
        out.created << mapped;
    }
    return out;
}

// ── libarchive ──────────────────────────────────────────────────────────────
Result extractLib(const QString &archive, const QString &destination, const Plan &plan,
                  const QString &password, const Control &control, qint64 total) {
    Result out;
    Reader reader;
    if (!reader.open(archive, password)) { out.error = describe(reader.a); return out; }
    struct archive *disk = archive_write_disk_new();
    archive_write_disk_set_options(disk, ARCHIVE_EXTRACT_TIME | ARCHIVE_EXTRACT_PERM | ARCHIVE_EXTRACT_SECURE_SYMLINKS
                                         | ARCHIVE_EXTRACT_SECURE_NODOTDOT);
    archive_write_disk_set_standard_lookup(disk);
    QSet<QString> tops;
    qint64 done = 0;
    auto fail = [&](QString error, bool needsPassword = false) {
        out.error = error;
        out.needsPassword = needsPassword;
    };
    struct archive_entry *e;
    int status;
    while ((status = archive_read_next_header(reader.a, &e)) == ARCHIVE_OK || status == ARCHIVE_WARN) {
        if (control.cancelled()) { out.cancelled = true; break; }
        const QString name = entryName(e, reader.raw, archive);
        const QString rel = name.isEmpty() ? QString() : plan.map(name);
        if (rel.isEmpty()) { archive_read_data_skip(reader.a); continue; }
        if (archive_entry_is_encrypted(e) && password.isEmpty()) { fail({}, true); break; }
        const QString target = destination + "/" + rel;
        archive_entry_set_pathname_utf8(e, target.toUtf8().constData());
        if (const char *link = archive_entry_hardlink(e)) {
            const QString linked = plan.map(clean(QString::fromUtf8(link)));
            if (linked.isEmpty()) { archive_read_data_skip(reader.a); continue; }
            archive_entry_set_hardlink_utf8(e, (destination + "/" + linked).toUtf8().constData());
        }
        // Jamais de droits spéciaux venus d'une archive.
        archive_entry_set_perm(e, archive_entry_perm(e) & 0777);
        if (archive_write_header(disk, e) < ARCHIVE_WARN) { fail("Impossible d'écrire « " + rel + " » : " + QString::fromLocal8Bit(archive_error_string(disk))); break; }
        const QString top = rel.section('/', 0, 0);
        if (!tops.contains(top)) { tops.insert(top); out.created << top; }
        const void *buffer; size_t size; la_int64_t offset;
        int r;
        while ((r = archive_read_data_block(reader.a, &buffer, &size, &offset)) == ARCHIVE_OK) {
            if (archive_write_data_block(disk, buffer, size, offset) < ARCHIVE_OK) { r = ARCHIVE_FATAL - 1; break; }
            done += qint64(size);
            if (control.progress) control.progress(done, total);
            if (control.cancelled()) break;
        }
        if (control.cancelled()) { out.cancelled = true; break; }
        if (r == ARCHIVE_FATAL - 1) { fail("Écriture impossible (disque plein ?) : " + QString::fromLocal8Bit(archive_error_string(disk))); break; }
        if (r != ARCHIVE_EOF) {
            const QString message = QString::fromLocal8Bit(archive_error_string(reader.a));
            if (mentionsPassword(message)) fail(password.isEmpty() ? QString() : "Mot de passe incorrect.", true);
            else fail(describe(reader.a));
            break;
        }
        archive_write_finish_entry(disk);
    }
    if (out.error.isEmpty() && !out.needsPassword && !out.cancelled && status != ARCHIVE_EOF
        && status != ARCHIVE_OK && status != ARCHIVE_WARN) {
        const QString message = QString::fromLocal8Bit(archive_error_string(reader.a));
        if (mentionsPassword(message)) fail(password.isEmpty() ? QString() : "Mot de passe incorrect.", true);
        else fail(describe(reader.a));
    }
    archive_write_close(disk);
    archive_write_free(disk);
    return out;
}

Result run(const QString &archive, const QString &destination, const Plan &plan,
           const QString &password, const Control &control, qint64 total) {
    if (!QFileInfo(destination).isDir() || !QFileInfo(destination).isWritable())
        return Result{"Impossible d'écrire dans « " + destination + " ».", false, false, {}};
    Result r = is7z(archive) ? extract7z(archive, destination, plan, password, control)
                             : extractLib(archive, destination, plan, password, control, total);
    // Rien ne reste d'une extraction incomplète.
    if (!r.error.isEmpty() || r.needsPassword || r.cancelled) {
        removeCreated(destination, r.created);
        r.created.clear();
    }
    return r;
}

} // namespace

QStringList suffixes() { return known; }
bool isArchive(const QString &path) { return !matchedSuffix(path).isEmpty() && QFileInfo(path).isFile(); }

QString baseName(const QString &archive) {
    const QString name = QFileInfo(archive).fileName(), suffix = matchedSuffix(archive);
    return suffix.isEmpty() ? name : name.left(name.size() - suffix.size());
}

QString freeName(const QString &folder, const QString &name) {
    if (!QFileInfo::exists(folder + "/" + name) && !QFileInfo(folder + "/" + name).isSymLink()) return name;
    // L'extension reste à la fin : « rapport (2).pdf », « photos (2).tar.gz ».
    QString stem = name, ext;
    const QString suffix = matchedSuffix(name);
    if (!suffix.isEmpty()) { stem = name.left(name.size() - suffix.size()); ext = suffix; }
    else if (const int dot = name.lastIndexOf('.'); dot > 0) { stem = name.left(dot); ext = name.mid(dot); }
    for (int i = 2;; ++i) {
        const QString candidate = QString("%1 (%2)%3").arg(stem).arg(i).arg(ext);
        if (!QFileInfo::exists(folder + "/" + candidate)) return candidate;
    }
}

QString sevenZip() {
    for (const char *name : {"7z", "7zz", "7za"})
        if (const auto path = QStandardPaths::findExecutable(name); !path.isEmpty()) return path;
    return {};
}

Listing list(const QString &archive, const QString &password) {
    if (is7z(archive)) return list7z(archive, password);
    Listing out;
    Reader reader;
    if (!reader.open(archive, password)) { out.error = describe(reader.a); return out; }
    struct archive_entry *e;
    int status;
    QSet<QString> seen;
    while ((status = archive_read_next_header(reader.a, &e)) == ARCHIVE_OK || status == ARCHIVE_WARN) {
        Entry entry;
        entry.path = entryName(e, reader.raw, archive);
        entry.dir = archive_entry_filetype(e) == AE_IFDIR;
        entry.size = archive_entry_size_is_set(e) ? archive_entry_size(e) : 0;
        if (archive_entry_mtime_is_set(e)) entry.modified = QDateTime::fromSecsSinceEpoch(archive_entry_mtime(e));
        entry.encrypted = archive_entry_is_encrypted(e);
        if (!entry.path.isEmpty() && !seen.contains(entry.path)) {
            seen.insert(entry.path);
            out.entries << entry;
            if (!entry.dir) out.total += entry.size;
        }
        archive_read_data_skip(reader.a);
    }
    if (status != ARCHIVE_EOF) {
        const QString message = QString::fromLocal8Bit(archive_error_string(reader.a));
        if (mentionsPassword(message)) out.needsPassword = true;
        else out.error = describe(reader.a);
    }
    addParents(out);
    return out;
}

Result extract(const QString &archive, const QString &destination, const QStringList &selection,
               const QString &strip, const QString &password, const Control &control) {
    const auto listing = list(archive, password);
    if (!listing.error.isEmpty() || listing.needsPassword) return Result{listing.error, listing.needsPassword, false, {}};
    Plan plan;
    plan.selection = selection;
    plan.strip = strip.isEmpty() || strip.endsWith('/') ? strip : strip + "/";
    QSet<QString> tops;
    for (const auto &e : listing.entries)
        if (e.path.startsWith(plan.strip) && e.path.size() > plan.strip.size()) {
            const QString top = e.path.mid(plan.strip.size()).section('/', 0, 0);
            if (selection.isEmpty() || selection.contains(plan.strip + top)) tops.insert(top);
        }
    for (const auto &top : tops) {
        const QString free = freeName(destination, top);
        if (free != top) plan.rename[top] = free;
    }
    qint64 total = 0;
    for (const auto &e : listing.entries) if (!e.dir && !plan.map(e.path).isEmpty()) total += e.size;
    return run(archive, destination, plan, password, control, total);
}

Result extractHere(const QString &archive, const QString &password, bool intoFolder, const Control &control,
                   const QString &destination) {
    const QString folder = destination.isEmpty() ? QFileInfo(archive).absolutePath() : destination;
    const auto listing = list(archive, password);
    if (!listing.error.isEmpty() || listing.needsPassword) return Result{listing.error, listing.needsPassword, false, {}};
    if (listing.entries.isEmpty()) return Result{"Archive vide.", false, false, {}};
    QSet<QString> roots;
    for (const auto &e : listing.entries) roots.insert(e.path.section('/', 0, 0));
    Plan plan;
    // Un seul élément à la racine (dossier ou fichier) : posé tel quel à côté.
    if (!intoFolder && roots.size() == 1) {
        const QString root = *roots.begin();
        const QString free = freeName(folder, root);
        if (free != root) plan.rename[root] = free;
        return run(archive, folder, plan, password, control, listing.total);
    }
    // Plusieurs éléments à la racine : un dossier au nom de l'archive, créé pour l'occasion.
    const QString name = freeName(folder, baseName(archive));
    if (!QDir(folder).mkdir(name)) return Result{"Impossible d'écrire dans « " + folder + " ».", false, false, {}};
    Result r = run(archive, folder + "/" + name, plan, password, control, listing.total);
    if (!r.error.isEmpty() || r.needsPassword || r.cancelled) QDir(folder + "/" + name).removeRecursively();
    else r.created = {name};
    return r;
}

QStringList formats() { return {"zip", "7z", "tar.xz", "tar.zst", "tar.gz"}; }

Result create(const QStringList &files, const QString &output, const QString &format,
              const QString &password, const Control &control) {
    Result out;
    if (files.isEmpty()) { out.error = "Aucun fichier à compresser."; return out; }
    if (!formats().contains(format)) { out.error = "Format inconnu : " + format; return out; }
    if (!password.isEmpty() && format != "zip" && format != "7z") { out.error = "Mot de passe possible en ZIP et 7z seulement."; return out; }
    const QString parent = QFileInfo(files.first()).absolutePath();
    qint64 total = 0;
    QStringList relative;
    for (const auto &f : files) {
        const QFileInfo info(f);
        if (!info.exists() && !info.isSymLink()) { out.error = "« " + f + " » n'existe plus."; return out; }
        if (info.absolutePath() != parent) { out.error = "Les fichiers doivent être dans le même dossier."; return out; }
        relative << info.fileName();
        if (info.isDir() && !info.isSymLink()) {
            QDirIterator it(f, QDir::Files | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            while (it.hasNext()) { it.next(); if (!it.fileInfo().isSymLink()) total += it.fileInfo().size(); }
        } else if (!info.isSymLink()) total += info.size();
    }
    const QString partial = output + ".part";
    QFile::remove(partial);

    if (format == "7z") {
        if (sevenZip().isEmpty()) { out.error = "7-Zip (paquet 7zip) est nécessaire pour créer une archive 7z."; return out; }
        QStringList args{"a", "-t7z", "-mx=7", "-bsp1", "-bso0", "-snl"};
        if (!password.isEmpty()) args << "-p" + password << "-mhe=on";
        args << partial << "--";
        args += relative;
        const auto r = run7z(args, parent, control, total);
        if (r.cancelled || r.code != 0) {
            QFile::remove(partial);
            out.cancelled = r.cancelled;
            if (!r.cancelled) out.error = "Création interrompue (disque plein ou fichier illisible).";
            return out;
        }
    } else {
        struct archive *w = archive_write_new();
        if (format == "zip") {
            archive_write_set_format_zip(w);
            if (!password.isEmpty()) {
                archive_write_set_options(w, "zip:encryption=aes256");
                archive_write_set_passphrase(w, password.toUtf8().constData());
            }
        } else {
            archive_write_set_format_pax_restricted(w);
            if (format == "tar.xz") archive_write_add_filter_xz(w);
            else if (format == "tar.zst") archive_write_add_filter_zstd(w);
            else archive_write_add_filter_gzip(w);
        }
        if (archive_write_open_filename(w, QFile::encodeName(partial).constData()) != ARCHIVE_OK) {
            out.error = "Impossible de créer « " + QFileInfo(output).fileName() + " » : " + QString::fromLocal8Bit(archive_error_string(w));
            archive_write_free(w);
            return out;
        }
        qint64 done = 0;
        auto add = [&](const QString &path, const QString &name) -> bool {
            struct stat st;
            if (lstat(QFile::encodeName(path).constData(), &st) != 0) return true;   // disparu entre-temps
            struct archive_entry *e = archive_entry_new();
            archive_entry_copy_stat(e, &st);
            archive_entry_set_pathname_utf8(e, name.toUtf8().constData());
            archive_entry_set_uname(e, ""); archive_entry_set_gname(e, "");
            if (S_ISLNK(st.st_mode)) {
                // Cible enregistrée telle quelle (relative reste relative).
                char target[4096];
                const ssize_t n = readlink(QFile::encodeName(path).constData(), target, sizeof target - 1);
                if (n >= 0) { target[n] = 0; archive_entry_set_symlink(e, target); }
            }
            if (!S_ISREG(st.st_mode)) archive_entry_set_size(e, 0);
            bool ok = archive_write_header(w, e) >= ARCHIVE_WARN;
            if (ok && S_ISREG(st.st_mode)) {
                QFile file(path);
                ok = file.open(QIODevice::ReadOnly);
                QByteArray buffer(1 << 16, Qt::Uninitialized);
                while (ok && !file.atEnd()) {
                    const qint64 n = file.read(buffer.data(), buffer.size());
                    if (n < 0 || archive_write_data(w, buffer.constData(), size_t(n)) < 0) { ok = false; break; }
                    done += n;
                    if (control.progress) control.progress(done, total);
                    if (control.cancelled()) break;
                }
            }
            archive_entry_free(e);
            if (!ok && out.error.isEmpty())
                out.error = "Impossible d'ajouter « " + name + " » : " + QString::fromLocal8Bit(archive_error_string(w));
            return ok && !control.cancelled();
        };
        bool ok = true;
        for (int i = 0; ok && i < files.size(); ++i) {
            const QFileInfo info(files[i]);
            ok = add(info.absoluteFilePath(), relative[i]);
            if (ok && info.isDir() && !info.isSymLink()) {
                QDirIterator it(info.absoluteFilePath(), QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                                QDirIterator::Subdirectories);
                while (ok && it.hasNext()) {
                    const QString path = it.next();
                    ok = add(path, relative[i] + path.mid(info.absoluteFilePath().size()));
                }
            }
        }
        const bool closed = archive_write_close(w) == ARCHIVE_OK;
        archive_write_free(w);
        if (!ok || !closed) {
            QFile::remove(partial);
            out.cancelled = control.cancelled();
            if (!out.cancelled && out.error.isEmpty()) out.error = "Création interrompue (disque plein ?).";
            return out;
        }
    }
    if (!QFile::rename(partial, output)) {
        QFile::remove(partial);
        out.error = "Impossible de créer « " + QFileInfo(output).fileName() + " » (le nom existe déjà ?).";
        return out;
    }
    out.created << QFileInfo(output).fileName();
    return out;
}

} // namespace Archive
