#include <gio/gio.h>  // avant Qt : « signals » de GLib
#include "karakuri.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QPainter>
#include <QDateTime>
#include <QFile>
#include <QImageReader>
#include <QImageWriter>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>
#include <QtConcurrentRun>
#include <QFutureWatcher>

using namespace Karakuri;

static QString configPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/Sora/Karakuri.json";
}
static bool exists(const QString &path) { return QFileInfo::exists(path) || QFileInfo(path).isSymLink(); }
static QString folderName(const QString &folder) {
    const QString home = QDir::homePath();
    if (folder == home) return "Accueil";
    return QFileInfo(folder).fileName();
}

KarakuriFolders::KarakuriFolders(std::function<void(const QVariantMap &)> progress) : progress(std::move(progress)) {
    load();
    connect(&watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &dir) { scan(dir, false); });
    stability.setInterval(1500);
    connect(&stability, &QTimer::timeout, this, &KarakuriFolders::poll);
    rewatch();
}
KarakuriFolders::~KarakuriFolders() {
    if (process) { process->kill(); process->waitForFinished(1000); }
    if (!currentTemp.isEmpty()) {
        QFileInfo(currentTemp).isDir() ? (void)QDir(currentTemp).removeRecursively() : (void)QFile::remove(currentTemp);
    }
}

void KarakuriFolders::load() {
    QFile f(configPath());
    if (!f.exists()) return;
    if (!f.open(QIODevice::ReadOnly) || !Karakuri::load(f.readAll(), rules)) {
        f.close();
        const QString aside = configPath() + ".illisible-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
        QFile::rename(configPath(), aside);
        qWarning("SORA_KARAKURI fichier illisible, mis de côté : %s", qUtf8Printable(aside));
        rules.clear();
    }
}
void KarakuriFolders::store() {
    QDir().mkpath(QFileInfo(configPath()).path());
    QSaveFile f(configPath());
    if (!f.open(QIODevice::WriteOnly) || f.write(Karakuri::save(rules)) < 0 || !f.commit())
        qWarning("SORA_KARAKURI écriture impossible : %s", qUtf8Printable(configPath()));
}

// Surveillance : un dossier par règle. Ce qui s'y trouve déjà n'est jamais traité.
void KarakuriFolders::rewatch() {
    if (!watcher.directories().isEmpty()) watcher.removePaths(watcher.directories());
    QHash<QString, QSet<QString>> kept;
    for (const auto &r : std::as_const(rules)) {
        if (!QFileInfo(r.folder).isDir()) continue;
        watcher.addPath(r.folder);
        if (seen.contains(r.folder)) kept[r.folder] = seen.value(r.folder);
    }
    seen = kept;
    for (const auto &r : std::as_const(rules)) if (!seen.contains(r.folder)) scan(r.folder, true);
}

void KarakuriFolders::scan(const QString &folder, bool initial) {
    const auto rule = std::find_if(rules.cbegin(), rules.cend(), [&](const Rule &r) { return r.folder == folder; });
    if (rule == rules.cend()) return;
    // Dossier recréé (supprimé puis remis) : la surveillance est perdue, la reprendre.
    if (!watcher.directories().contains(folder) && QFileInfo(folder).isDir()) watcher.addPath(folder);
    auto &known = seen[folder];
    QSet<QString> now;
    for (const auto &entry : QDir(folder).entryInfoList(QDir::Files | QDir::NoDotAndDotDot)) {
        const QString name = entry.fileName();
        now << name;
        if (initial || known.contains(name)) continue;
        known << name;
        if (!accepts(*rule, name)) continue;
        pending.insert(entry.absoluteFilePath(), {entry.size(), entry.lastModified().toMSecsSinceEpoch(), 0});
    }
    if (initial) { known = now; return; }
    // Noms disparus : oubliés (un fichier remis plus tard sous ce nom sera traité).
    for (auto it = known.begin(); it != known.end();) it = now.contains(*it) ? std::next(it) : known.erase(it);
    if (!pending.isEmpty() && !stability.isActive()) stability.start();
}

// Copie terminée : taille et date inchangées sur deux relevés (3 s), fichier non vide.
void KarakuriFolders::poll() {
    for (auto it = pending.begin(); it != pending.end();) {
        const QFileInfo info(it.key());
        if (!info.exists()) { it = pending.erase(it); continue; }
        const qint64 size = info.size(), modified = info.lastModified().toMSecsSinceEpoch();
        if (size == it->size && modified == it->modified && size > 0) ++it->stable;
        else { it->size = size; it->modified = modified; it->stable = 0; }
        if (it->stable < 2) { ++it; continue; }
        const QString folder = info.absolutePath();
        const auto rule = std::find_if(rules.cbegin(), rules.cend(), [&](const Rule &r) { return r.folder == folder; });
        if (rule != rules.cend()) queue << Job{*rule, it.key()};
        it = pending.erase(it);
    }
    if (pending.isEmpty()) stability.stop();
    if (!current) next();
}

QString KarakuriFolders::temporary(const QString &dir, const QString &ext) const {
    return QDir(dir).filePath(".karakuri-" + QUuid::createUuid().toString(QUuid::Id128).left(12) + (ext.isEmpty() ? "" : "." + ext));
}

void KarakuriFolders::next() {
    if (current || queue.isEmpty()) { if (!current) showProgress(-2); return; }
    current = queue.takeFirst();
    const Rule &rule = current->rule;
    const QString input = current->input;
    if (!QFileInfo::exists(input)) { current.reset(); return next(); }
    const QString outDir = outputDir(rule);
    if (!QDir().mkpath(outDir)) return finish(false, {}, "dossier de destination inaccessible");
    // Le sous-dossier de résultat n'est pas surveillé ; le même dossier l'est : nom réservé.
    const QString ext = outputExtension(rule, QFileInfo(input).fileName());
    showProgress(-1);
    qInfo("SORA_KARAKURI start %s %s", qUtf8Printable(rule.action), qUtf8Printable(QFileInfo(input).fileName()));

    if (rule.action == "move") {
        const QString target = freeName(outDir, stem(QFileInfo(input).fileName()), ext, exists);
        auto *job = new QFutureWatcher<QString>(this);
        connect(job, &QFutureWatcher<QString>::finished, this, [this, job, target] {
            const QString error = job->result();
            job->deleteLater();
            finish(error.isEmpty(), target, error);
        });
        job->setFuture(QtConcurrent::run([input, target]() -> QString {
            if (QFile::rename(input, target)) return {};
            // Autre disque (NAS) : copie, vérification de la taille, puis retrait de l'original.
            const QString part = QFileInfo(target).absolutePath() + "/.karakuri-" + QFileInfo(target).fileName() + ".part";
            QFile::remove(part);
            if (!QFile::copy(input, part)) { QFile::remove(part); return "copie impossible"; }
            if (QFileInfo(part).size() != QFileInfo(input).size() || !QFile::rename(part, target)) { QFile::remove(part); return "copie incomplète"; }
            QFile::remove(input);
            return {};
        }));
        return;
    }
    if (rule.action.startsWith("image-")) {
        currentTemp = temporary(outDir, ext);
        const QString temp = currentTemp, action = rule.action;
        auto *job = new QFutureWatcher<QString>(this);
        connect(job, &QFutureWatcher<QString>::finished, this, [this, job] {
            const QString error = job->result();
            job->deleteLater();
            finish(error.isEmpty(), currentTemp, error);
        });
        job->setFuture(QtConcurrent::run([input, temp, action, ext]() -> QString {
            QImageReader reader(input);
            reader.setAutoTransform(true);  // orientation appliquée avant de retirer les métadonnées
            QImage image = reader.read();
            if (image.isNull()) return "image illisible";
            if (action == "image-reduce" && qMax(image.width(), image.height()) > 1920)
                image = image.scaled(1920, 1920, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            const QByteArray format = ext == "jpg" ? "jpeg" : ext.toLatin1();
            if (format == "jpeg" && image.hasAlphaChannel()) {
                QImage flat(image.size(), QImage::Format_RGB32);
                flat.fill(Qt::white);
                QPainter(&flat).drawImage(0, 0, image);
                image = flat;
            }
            QImageWriter writer(temp, format);
            if (format == "jpeg") writer.setQuality(action == "image-strip" ? 95 : 88);
            return writer.write(image) ? QString() : "écriture impossible";
        }));
        return;
    }
    if (rule.action == "archive-extract") {
        currentTemp = temporary(outDir, {});
        QDir().mkpath(currentTemp);
        const auto [program, args] = extractCommand(input, currentTemp);
        runProcess(program, args, [this](bool ok) { finish(ok, currentTemp, ok ? QString() : "archive illisible ou protégée"); });
        return;
    }
    // Vidéo et son : durée lue d'abord, pour la progression.
    duration = 0;
    QProcess probe;
    probe.start("ffprobe", {"-v", "error", "-show_entries", "format=duration", "-of", "default=nw=1:nk=1", input});
    if (probe.waitForFinished(5000)) duration = probe.readAllStandardOutput().trimmed().toDouble();
    currentTemp = temporary(outDir, ext);
    if (rule.action == "audio-mp3")
        runProcess("ffmpeg", audioArgs(input, currentTemp), [this](bool ok) { finish(ok, currentTemp, ok ? QString() : "aucune piste son"); });
    else runVideo(Video::Remux);
}

// Remux d'abord ; si les flux ne vont pas dans un MP4, réencodage (matériel puis logiciel).
void KarakuriFolders::runVideo(Video mode) {
    QString device;
    if (mode == Video::Vaapi) {
        const auto nodes = QDir("/dev/dri").entryList({"renderD*"}, QDir::System, QDir::Name);
        if (nodes.isEmpty()) return runVideo(Video::Software);
        device = "/dev/dri/" + nodes.first();
    }
    runProcess("ffmpeg", videoArgs(current->input, currentTemp, mode, device), [this, mode](bool ok) {
        if (ok) return finish(true, currentTemp, {});
        QFile::remove(currentTemp);
        if (mode == Video::Remux) return runVideo(Video::Vaapi);
        if (mode == Video::Vaapi) return runVideo(Video::Software);
        finish(false, {}, "conversion impossible");
    });
}

void KarakuriFolders::runProcess(const QString &program, const QStringList &args, std::function<void(bool)> done) {
    auto *p = new QProcess(this);
    process = p;
    p->setProcessChannelMode(QProcess::SeparateChannels);
    connect(p, &QProcess::readyReadStandardOutput, this, [this, p] {
        // ffmpeg -progress : « out_time_us=… »
        while (p->canReadLine()) {
            const QByteArray line = p->readLine().trimmed();
            if (duration > 0 && line.startsWith("out_time_us="))
                showProgress(qBound(0.0, line.mid(12).toDouble() / 1e6 / duration, 1.0));
        }
    });
    connect(p, &QProcess::finished, this, [p, done](int code, QProcess::ExitStatus status) {
        p->deleteLater();
        done(status == QProcess::NormalExit && code == 0);
    });
    connect(p, &QProcess::errorOccurred, this, [p, done](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        p->deleteLater();
        done(false);
    });
    p->start(program, args);
}

// result : fichier ou dossier temporaire (ou cible du déplacement), renommé à son nom définitif.
void KarakuriFolders::finish(bool ok, const QString &result, const QString &error) {
    const Job job = *current;
    const QString name = QFileInfo(job.input).fileName();
    QString final;
    if (ok && job.rule.action != "move") {
        const QString outDir = outputDir(job.rule);
        const QString ext = outputExtension(job.rule, name);
        if (job.rule.action == "archive-extract") {
            // Un seul élément à la racine : sorti tel quel ; sinon dossier au nom de l'archive.
            const auto top = QDir(result).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
            if (top.size() == 1) {
                final = freeName(outDir, top.first().isDir() ? top.first().fileName() : stem(top.first().fileName()),
                                 top.first().isDir() ? QString() : extensionOf(top.first().fileName()), exists);
                if (job.rule.same) seen[job.rule.folder] << QFileInfo(final).fileName();
                ok = QFile::rename(top.first().absoluteFilePath(), final);
                QDir(result).removeRecursively();
            } else {
                final = freeName(outDir, stem(name), {}, exists);
                if (job.rule.same) seen[job.rule.folder] << QFileInfo(final).fileName();
                ok = QFile::rename(result, final);
            }
        } else {
            final = freeName(outDir, resultBase(job.rule, name), ext, exists);
            if (job.rule.same) seen[job.rule.folder] << QFileInfo(final).fileName();
            ok = !final.isEmpty() && QFile::rename(result, final);
        }
        if (!ok) { QFileInfo(result).isDir() ? (void)QDir(result).removeRecursively() : (void)QFile::remove(result); }
    } else if (ok) {
        final = result;
    } else if (!result.isEmpty()) {
        QFileInfo(result).isDir() ? (void)QDir(result).removeRecursively() : (void)QFile::remove(result);
    }
    currentTemp.clear();
    if (ok) {
        // Original à la corbeille seulement si demandé, et seulement après réussite.
        if (!job.rule.keep && job.rule.action != "move") {
            GFile *file = g_file_new_for_path(QFile::encodeName(job.input).constData());
            g_file_trash(file, nullptr, nullptr);
            g_object_unref(file);
        }
        done << QFileInfo(final).fileName();
        qInfo("SORA_KARAKURI done %s → %s", qUtf8Printable(name), qUtf8Printable(QFileInfo(final).fileName()));
        if (job.rule.notify) {
            const QString where = job.rule.action == "move" ? QFileInfo(final).absolutePath()
                                : outputDir(job.rule) == job.rule.folder ? QString() : QFileInfo(outputDir(job.rule)).fileName();
            notify(job.rule, name + " → " + QFileInfo(final).fileName() + (where.isEmpty() ? QString() : "  ·  " + where));
        }
    } else {
        failed << name;
        qWarning("SORA_KARAKURI failed %s : %s", qUtf8Printable(name), qUtf8Printable(error));
        notify(job.rule, name + " : " + error);
    }
    current.reset();
    next();
}

void KarakuriFolders::notify(const Rule &rule, const QString &body) {
    auto call = QDBusMessage::createMethodCall("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                               "org.freedesktop.Notifications", "Notify");
    call << QString("Karakuri") << lastNotice << QString("folder") << ("Karakuri · " + folderName(rule.folder)) << body
         << QStringList{} << QVariantMap{{"desktop-entry", "org.sora.Hako"}} << -1;
    // Une seule bulle pour Karakuri : chaque notification remplace la précédente.
    auto *watch = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watch, &QDBusPendingCallWatcher::finished, this, [this, watch] {
        QDBusPendingReply<uint> reply = *watch;
        if (!reply.isError()) lastNotice = reply.value();
        watch->deleteLater();
    });
}

// fraction : 0..1, -1 indéterminée, -2 retrait.
void KarakuriFolders::showProgress(double fraction) {
    if (!progress) return;
    if (fraction == -2 || !current) return progress({});
    const QString waiting = queue.isEmpty() ? QString() : QString("  ·  %1 en attente").arg(queue.size());
    progress({{"title", "Karakuri"}, {"description", QFileInfo(current->input).fileName() + waiting},
              {"icon", "folder"}, {"progress", fraction}});
}

QString KarakuriFolders::Actions() const {
    QJsonArray list;
    for (const auto &a : actions())
        list << QJsonObject{{"id", a.id}, {"label", a.label}, {"description", a.description},
                            {"subfolder", a.subfolder}, {"output", a.output}};
    return QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact));
}
QString KarakuriFolders::Rules() const {
    QJsonArray list;
    for (const auto &r : rules) list << toJson(r);
    return QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact));
}
QString KarakuriFolders::SetRule(const QString &json) {
    Rule rule = fromJson(QJsonDocument::fromJson(json.toUtf8()).object());
    rule.folder = QDir::cleanPath(rule.folder);
    if (!rule.destination.isEmpty()) rule.destination = QDir::cleanPath(rule.destination);
    if (const QString error = check(rule); !error.isEmpty()) return error;
    if (!QFileInfo(rule.folder).isDir() || !QFileInfo(rule.folder).isWritable()) return "Dossier inaccessible.";
    if (!find(rule.action)->output && !QFileInfo(rule.destination).isDir()) return "Dossier de destination introuvable.";
    const auto it = std::find_if(rules.begin(), rules.end(), [&](const Rule &r) { return r.folder == rule.folder; });
    if (it != rules.end()) *it = rule; else rules << rule;
    store();
    rewatch();
    qInfo("SORA_KARAKURI rule %s %s", qUtf8Printable(rule.action), qUtf8Printable(rule.folder));
    return {};
}
void KarakuriFolders::RemoveRule(const QString &folder) {
    const QString clean = QDir::cleanPath(folder);
    rules.erase(std::remove_if(rules.begin(), rules.end(), [&](const Rule &r) { return r.folder == clean; }), rules.end());
    queue.erase(std::remove_if(queue.begin(), queue.end(), [&](const Job &j) { return j.rule.folder == clean; }), queue.end());
    for (auto it = pending.begin(); it != pending.end();) it = QFileInfo(it.key()).absolutePath() == clean ? pending.erase(it) : std::next(it);
    seen.remove(clean);
    store();
    rewatch();
}
QString KarakuriFolders::Describe() const {
    return QString::fromUtf8(QJsonDocument(QJsonObject{
        {"rules", int(rules.size())}, {"queue", int(queue.size())}, {"pending", int(pending.size())},
        {"current", current ? QFileInfo(current->input).fileName() : QString()},
        {"done", QJsonArray::fromStringList(done)}, {"failed", QJsonArray::fromStringList(failed)}}).toJson(QJsonDocument::Compact));
}
