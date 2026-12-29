#include <gio/gio.h>  // avant Qt : « signals » de GLib
#include "karakuri.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDateTime>
#include <QDirIterator>
#include <QFile>
#include <QFutureWatcher>
#include <QMimeDatabase>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>
#include <QtConcurrentRun>
#include <csignal>
#include <sys/syscall.h>
#include <unistd.h>

using namespace Karakuri;

static QString configPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/Sora/Karakuri.json";
}
static QString stateDir() {
    return qEnvironmentVariable("XDG_STATE_HOME", QDir::homePath() + "/.local/state") + "/sora";
}
static bool exists(const QString &path) { return QFileInfo::exists(path) || QFileInfo(path).isSymLink(); }
static QString folderName(const QString &folder) {
    if (folder == QDir::homePath()) return "Accueil";
    return QFileInfo(folder).fileName();
}
static QString taskPath() {
    const QString env = qEnvironmentVariable("SORA_KARAKURI_TASK");
    if (!env.isEmpty()) return env;
    const QString near = QCoreApplication::applicationDirPath() + "/sora-karakuri-task";
    return QFileInfo::exists(near) ? near : QStringLiteral("/usr/lib/sora/sora-karakuri-task");
}
static QString upscaleDir() { return qEnvironmentVariable("SORA_UPSCALE_DIR", "/usr/lib/sora/upscale"); }
static QString upscaler() { return upscaleDir() + "/realesrgan-ncnn-vulkan"; }
static void removePath(const QString &path) {
    if (path.isEmpty()) return;
    QFileInfo(path).isDir() && !QFileInfo(path).isSymLink() ? (void)QDir(path).removeRecursively() : (void)QFile::remove(path);
}
// Arrêt d'une commande et de tous ses enfants (groupe créé par setsid). Jamais le groupe du shell.
static void killGroup(QProcess *p) {
    if (!p) return;
    const qint64 pid = p->processId();
    if (pid > 1) ::kill(-pid_t(pid), SIGKILL);
}
// Outils nécessaires à chaque action (vérifiés avant de déclarer une action disponible).
static QStringList toolsFor(const QString &action) {
    if (action == "video" || action == "audio") return {"ffmpeg", "ffprobe"};
    if (action == "image-convert" || action == "image-resize") return {"vips", "vipsheader"};
    if (action == "image-strip") return {"exiftool"};
    if (action == "ocr") return {"ocrmypdf", "tesseract", "pdftotext", "vips"};
    if (action == "office") return {"soffice"};
    if (action == "duplicates") return {"b3sum"};
    return {};
}
// Taille cumulée et date la plus récente d'un dossier (stabilité d'un dossier en cours de copie).
static QPair<qint64, qint64> treeState(const QString &path) {
    qint64 size = 0, latest = QFileInfo(path).lastModified().toMSecsSinceEpoch();
    int count = 0;
    QDirIterator it(path, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext() && ++count < 50000) {
        const QFileInfo info = it.nextFileInfo();
        size += info.size() + 1;
        latest = qMax(latest, info.lastModified().toMSecsSinceEpoch());
    }
    return {size, latest};
}

KarakuriFolders::KarakuriFolders(std::function<void(const QVariantMap &)> progress) : progress(std::move(progress)) {
    load();
    connect(&watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &dir) { scan(dir, false); });
    stability.setInterval(1500);
    connect(&stability, &QTimer::timeout, this, &KarakuriFolders::poll);
    watchdog.setSingleShot(true);
    connect(&watchdog, &QTimer::timeout, this, [this] {
        if (!process) return;
        qWarning("SORA_KARAKURI délai dépassé");
        process->setProperty("timedOut", true);
        killGroup(process);
    });
    rewatch();
    detect();
}
KarakuriFolders::~KarakuriFolders() {
    if (process) {
        process->disconnect(this);
        killGroup(process);
        process->waitForFinished(1000);
    }
    cleanup();
}

// Isolement disponible (systemd-run --scope pour la mémoire, unshare pour le réseau) et carte
// Vulkan pour l'agrandissement haute qualité ; vérifiés une fois, sans bloquer le shell.
void KarakuriFolders::detect() {
    auto test = [this](const QString &program, const QStringList &args, std::function<void(int, const QByteArray &)> done) {
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, this, [p, done](int code, QProcess::ExitStatus status) {
            done(status == QProcess::NormalExit ? code : -1, p->readAllStandardOutput());
            p->deleteLater();
        });
        connect(p, &QProcess::errorOccurred, this, [p, done](QProcess::ProcessError e) {
            if (e != QProcess::FailedToStart) return;
            done(-1, {});
            p->deleteLater();
        });
        p->start(program, args);
    };
    if (qEnvironmentVariable("SORA_KARAKURI_ISOLATE", "1") != "0") {
        test("systemd-run", {"--user", "--scope", "--quiet", "--collect", "--", "true"}, [this](int code, const QByteArray &) { scopes = code == 0; });
        test("unshare", {"--net", "--map-current-user", "--", "true"}, [this](int code, const QByteArray &) { unshare = code == 0; });
    }
    test(taskPath(), {"vulkan"}, [this](int code, const QByteArray &out) {
        vulkan = code == 0 ? QString::fromUtf8(out).trimmed() : QString();
        vulkanKnown = true;
        qInfo("SORA_KARAKURI vulkan « %s »", qUtf8Printable(vulkan));
    });
}
QString KarakuriFolders::hqReason() const {
    if (!QFileInfo(upscaler()).isExecutable()) return "Moteur haute qualité absent (paquet sora-upscale).";
    if (!vulkanKnown) return "Vérification de la carte graphique en cours.";
    if (vulkan.isEmpty()) return "Aucune carte graphique compatible Vulkan : la méthode haute qualité en a besoin.";
    return {};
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

// Surveillance : un dossier par règle, sans ses sous-dossiers. Ce qui s'y trouve déjà n'est
// jamais traité.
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
    const auto *action = find(rule->action);
    auto &known = seen[folder];
    QSet<QString> now;
    for (const auto &entry : QDir(folder).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString name = entry.fileName();
        now << name;
        if (initial || known.contains(name)) continue;
        known << name;
        const bool dir = entry.isDir();
        // Sous-dossier de résultat (« Archives »…) et liens : jamais repris.
        if (dir && (name == action->subfolder || entry.isSymLink())) continue;
        if (!accepts(*rule, name, dir)) continue;
        const auto state = dir ? treeState(entry.absoluteFilePath()) : qMakePair(entry.size(), entry.lastModified().toMSecsSinceEpoch());
        pending.insert(entry.absoluteFilePath(), {state.first, state.second, 0, dir});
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
        const auto state = it->folder ? treeState(it.key()) : qMakePair(info.size(), info.lastModified().toMSecsSinceEpoch());
        if (state.first == it->size && state.second == it->modified && (state.first > 0 || it->folder)) ++it->stable;
        else { it->size = state.first; it->modified = state.second; it->stable = 0; }
        if (it->stable < 2) { ++it; continue; }
        const QString folder = info.absolutePath();
        const auto rule = std::find_if(rules.cbegin(), rules.cend(), [&](const Rule &r) { return r.folder == folder; });
        if (rule != rules.cend()) queue << Job{*rule, it.key(), it->folder};
        it = pending.erase(it);
    }
    if (pending.isEmpty()) stability.stop();
    if (!current) next();
}

QString KarakuriFolders::temporary(const QString &dir, const QString &ext) const {
    return QDir(dir).filePath(".karakuri-" + QUuid::createUuid().toString(QUuid::Id128).left(12) + (ext.isEmpty() ? "" : "." + ext));
}
void KarakuriFolders::cleanup() {
    removePath(work);
    work.clear();
    result.clear();
}

// Lance une commande isolée : groupe de processus à part (arrêt de tous ses enfants), priorité
// basse, mémoire limitée (systemd-run) et sans réseau (unshare) quand c'est possible.
void KarakuriFolders::launch(const Step &step, const QStringList &args) {
    QString program = step.program;
    QStringList all = args;
    if (step.isolate && unshare) { all.prepend(program); all = QStringList{"--net", "--map-current-user", "--"} + all; program = "unshare"; }
    if (scopes) {
        all.prepend(program);
        all = QStringList{"--user", "--scope", "--quiet", "--collect", "-p", "MemoryMax=70%", "-p", "CPUWeight=40", "--"} + all;
        program = "systemd-run";
    }
    auto *p = new QProcess(this);
    process = p;
    const quint64 job = serial;
    p->setProcessChannelMode(QProcess::SeparateChannels);
    p->setWorkingDirectory(current ? QFileInfo(current->input).absolutePath() : QDir::homePath());
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("SAL_USE_VCLPLUGIN", "svp");  // LibreOffice : aucune fenêtre
    env.insert("SORA_KARAKURI_FILE", current ? current->input : QString());
    env.insert("SORA_KARAKURI_FOLDER", current ? current->rule.folder : QString());
    p->setProcessEnvironment(env);
    p->setChildProcessModifier([] {
        ::setsid();
        if (::nice(10) == -1) {}
        ::syscall(SYS_ioprio_set, 1 /* IOPRIO_WHO_PROCESS */, 0, (2 << 13) | 7 /* au mieux, la plus basse */);
    });
    auto out = std::make_shared<QByteArray>(), err = std::make_shared<QByteArray>();
    connect(p, &QProcess::readyReadStandardOutput, this, [this, p, out] {
        while (p->canReadLine()) {
            const QByteArray line = p->readLine();
            if (out->size() < 1 << 20) *out += line;
            const QByteArray t = line.trimmed();
            if (duration > 0 && t.startsWith("out_time_us=")) showProgress(qBound(0.0, t.mid(12).toDouble() / 1e6 / duration, 1.0));
            else if (t.startsWith("progress=") && t != "progress=end" && t != "progress=continue") showProgress(t.mid(9).toDouble());
        }
    });
    connect(p, &QProcess::readyReadStandardError, this, [this, p, err] {
        const QByteArray chunk = p->readAllStandardError();
        if (err->size() < 1 << 16) *err += chunk;
        // realesrgan-ncnn-vulkan : « 42.50% »
        static const QRegularExpression percent("^(\\d+(?:[.,]\\d+)?)%\\s*$", QRegularExpression::MultilineOption);
        auto match = percent.globalMatch(QString::fromUtf8(chunk));
        double last = -1;
        while (match.hasNext()) last = match.next().captured(1).replace(',', '.').toDouble() / 100;
        if (last >= 0) showProgress(last);
    });
    connect(p, &QProcess::finished, this, [this, p, step, out, err, job](int code, QProcess::ExitStatus status) {
        watchdog.stop();
        *out += p->readAllStandardOutput();
        *err += p->readAllStandardError();
        const bool timedOut = p->property("timedOut").toBool();
        p->deleteLater();
        if (!current || job != serial) return;
        if (cancelled) return finish(false, {}, "annulé");
        if (timedOut) return finish(false, {}, "délai dépassé");
        const int exit = status == QProcess::NormalExit ? code : -1;
        const QString error = step.verdict ? step.verdict(exit, *out, *err) : (exit == 0 ? QString() : QStringLiteral("échec"));
        if (error == "probe") { steps.clear(); attempt = 0; return start(); }
        if (error.startsWith("skip:")) return finish(false, {}, {}, error.mid(5));
        if (!error.isEmpty()) {
            if (!err->trimmed().isEmpty())
                qWarning("SORA_KARAKURI %s : %s", qUtf8Printable(QFileInfo(step.program).fileName()), err->trimmed().right(600).constData());
            if (attempt + 1 < steps.first().attempts.size()) { ++attempt; return runStep(); }
            return finish(false, {}, error);
        }
        steps.removeFirst();
        attempt = 0;
        runStep();
    });
    connect(p, &QProcess::errorOccurred, this, [this, p, step, job](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        watchdog.stop();
        p->deleteLater();
        if (current && job == serial) finish(false, {}, "outil absent : " + QFileInfo(step.program).fileName());
    });
    watchdog.start(step.timeout * 1000);
    p->start(program, all);
}

void KarakuriFolders::runStep() {
    if (!current) return;
    if (steps.isEmpty()) return finalize();
    launch(steps.first(), steps.first().attempts.value(attempt));
}

void KarakuriFolders::next() {
    if (current || queue.isEmpty()) { if (!current) showProgress(-2); return; }
    current = queue.takeFirst();
    ++serial;
    cancelled = false;
    attempt = 0;
    duration = 0;
    const QFileInfo info(current->input);
    if (!info.exists()) { current.reset(); return next(); }
    current->facts.name = info.fileName();
    current->facts.size = current->folder ? -1 : info.size();
    current->facts.modified = info.lastModified();
    showProgress(-1);
    qInfo("SORA_KARAKURI start %s %s", qUtf8Printable(current->rule.action), qUtf8Printable(info.fileName()));
    if (!current->folder && needsMedia(current->rule)) probe();
    else start();
}

// Mesures du fichier (durée, dimensions, codecs) pour les conditions et les choix de conversion.
void KarakuriFolders::probe() {
    const bool image = imageExtensions().contains(extensionOf(current->facts.name));
    Step s;
    s.program = image ? "vipsheader" : "ffprobe";
    s.timeout = 60;
    s.attempts = {image ? QStringList{current->input}
                        : QStringList{"-v", "error", "-show_entries", "format=duration:stream=codec_type,codec_name,width,height",
                                      "-of", "json", current->input}};
    // Sans mesures, les conditions qui en dépendent sont fausses ; « probe » : start() ensuite.
    s.verdict = [this, image](int code, const QByteArray &out, const QByteArray &) -> QString {
        if (code != 0) return "probe";
        if (image) {
            static const QRegularExpression size(": (\\d+)x(\\d+) ");
            const auto m = size.match(QString::fromUtf8(out));
            if (m.hasMatch()) { current->facts.width = m.captured(1).toInt(); current->facts.height = m.captured(2).toInt(); }
            return "probe";
        }
        const auto o = QJsonDocument::fromJson(out).object();
        current->facts.duration = o["format"].toObject()["duration"].toString().toDouble();
        duration = current->facts.duration;
        for (const auto &v : o["streams"].toArray()) {
            const auto st = v.toObject();
            const QString type = st["codec_type"].toString(), codec = st["codec_name"].toString();
            current->facts.codecs << codec;
            if (type == "video" && current->streams.video.isEmpty() && codec != "mjpeg" && codec != "png") {
                current->streams.video = codec;
                current->facts.width = st["width"].toInt();
                current->facts.height = st["height"].toInt();
            }
            if (type == "audio" && current->streams.audio.isEmpty()) current->streams.audio = codec;
        }
        return "probe";
    };
    steps = {s};
    runStep();
}

void KarakuriFolders::start() {
    Job &job = *current;
    const Rule &rule = job.rule;
    const QJsonObject p = params(rule);
    const QString input = job.input, name = job.facts.name, ext = extensionOf(name);
    steps.clear();
    attempt = 0;
    if (!job.folder && !matches(rule, job.facts)) {
        skipped << name;
        qInfo("SORA_KARAKURI skip %s (conditions)", qUtf8Printable(name));
        current.reset();
        return next();
    }
    const QString outDir = outputDir(rule);
    const bool inPlace = rule.action == "move" || rule.action == "rename" || rule.action == "sort"
                      || rule.action == "duplicates" || rule.action == "script";
    if (!inPlace) {
        if (!QDir().mkpath(outDir)) return finish(false, {}, "dossier de destination inaccessible");
        work = temporary(outDir, {});
        if (!QDir().mkpath(work)) return finish(false, {}, "dossier de destination inaccessible");
    }
    const QString outExt = outputExtension(rule, name);
    const QString out = QDir(work).filePath("out" + (outExt.isEmpty() ? QString() : "." + outExt));
    auto step = [](const QString &program, const QStringList &args, int timeout = 30 * 60,
                   const QString &failure = QStringLiteral("échec")) {
        Step s;
        s.program = program;
        s.attempts = {args};
        s.timeout = timeout;
        s.verdict = [failure](int code, const QByteArray &, const QByteArray &) { return code == 0 ? QString() : failure; };
        return s;
    };

    if (rule.action == "video") {
        const auto nodes = QDir("/dev/dri").entryList({"renderD*"}, QDir::System, QDir::Name);
        Step s = step("ffmpeg", {}, 6 * 3600, "conversion impossible");
        s.attempts = videoAttempts(input, out, p, job.streams, nodes.isEmpty() ? QString() : "/dev/dri/" + nodes.first());
        steps << s;
        result = out;
    } else if (rule.action == "audio") {
        if (job.streams.audio.isEmpty()) return finish(false, {}, "aucune piste son");
        Step s = step("ffmpeg", audioArgs(input, out, p, job.streams.audio), 2 * 3600, "conversion impossible");
        s.attempts << audioArgs(input, out, p);  // copie refusée : réencodage
        steps << s;
        result = out;
    } else if (rule.action == "image-convert") {
        steps << step("vips", imageConvertArgs(input, out, outExt), 1800, "image illisible");
        result = out;
    } else if (rule.action == "image-resize") {
        if (p["method"].toString() == "hq") {
            // Jamais de repli silencieux vers la méthode classique.
            if (const QString reason = hqReason(); !reason.isEmpty()) return finish(false, {}, reason);
            const int factor = p["factor"].toInt();
            if (job.facts.width > 0 && double(job.facts.width) * job.facts.height * factor * factor > 100e6)
                return finish(false, {}, "image trop grande pour la haute qualité (plus de 100 mégapixels en sortie)");
            const QString a = QDir(work).filePath("a.png"), b = QDir(work).filePath("b.png");
            steps << step("vips", {"autorot", input, a}, 600, "image illisible");
            Step up = step(upscaler(), {"-i", a, "-o", b, "-n", "realesrgan-x4plus", "-s", "4", "-f", "png",
                                        "-m", upscaleDir() + "/models", "-j", "1:1:1"});
            up.verdict = [b](int code, const QByteArray &, const QByteArray &) {
                return code == 0 && QFileInfo(b).size() > 0 ? QString() : QStringLiteral("agrandissement impossible (carte graphique)");
            };
            steps << up;
            steps << (factor == 4 ? step("vips", {"copy", b, out + vipsSave(outExt)})
                                  : step("vips", {"resize", b, out + vipsSave(outExt), "0.5", "--kernel", "lanczos3"}));
        } else steps << step("vips", imageResizeArgs(input, out, outExt, p), 1800, "image illisible");
        result = out;
    } else if (rule.action == "image-strip") {
        Step s = step("exiftool", stripArgs(input, out, p["scope"].toString()));
        s.verdict = [out](int code, const QByteArray &, const QByteArray &) {
            return code == 0 && QFileInfo::exists(out) ? QString() : QStringLiteral("métadonnées illisibles");
        };
        steps << s;
        result = out;
    } else if (rule.action == "ocr") {
        const bool image = ext != "pdf";
        QString source = input;
        if (image && !QStringList{"png", "jpg", "jpeg", "tif", "tiff"}.contains(ext)) {
            source = QDir(work).filePath("a.png");
            steps << step("vips", {"autorot", input, source}, 600, "image illisible");
        }
        const QString pdf = QDir(work).filePath("o.pdf"), txt = QDir(work).filePath("pre.txt");
        const bool wantText = p["output"].toString() == "txt";
        if (!image) {
            // PDF qui a déjà du texte sur chaque page : rien à reconnaître.
            Step pre = step("pdftotext", {"-q", "-layout", input, txt}, 300);
            pre.verdict = [this, txt, wantText](int, const QByteArray &, const QByteArray &) -> QString {
                QFile f(txt);
                if (!f.open(QIODevice::ReadOnly)) return {};
                QStringList pages = QString::fromUtf8(f.readAll()).split('\f');
                if (!pages.isEmpty() && pages.last().trimmed().isEmpty()) pages.removeLast();
                int withText = 0;
                for (const auto &page : std::as_const(pages))
                    if (QString(page).remove(QRegularExpression("\\s")).size() >= 3) ++withText;
                if (pages.isEmpty() || withText < pages.size()) return {};
                if (!wantText) return "skip:contient déjà du texte, rien à reconnaître";
                result = txt;
                steps = {steps.first()};  // texte déjà là : il suffit de le garder
                return {};
            };
            steps << pre;
        }
        Step ocr = step("ocrmypdf", ocrArgs(source, pdf, p, image), 3600);
        ocr.verdict = [](int code, const QByteArray &, const QByteArray &) -> QString {
            if (code == 0) return {};
            if (code == 2) return "fichier non reconnu";
            if (code == 8) return "PDF protégé par mot de passe";
            return "reconnaissance impossible";
        };
        steps << ocr;
        if (wantText) {
            steps << step("pdftotext", {"-q", "-layout", pdf, out}, 300);
            result = out;
        } else result = pdf;
    } else if (rule.action == "office") {
        const QString profile = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/sora/karakuri-office";
        // Profil à part : n'interfère pas avec un LibreOffice ouvert ; macros désactivées.
        QDir().mkpath(profile + "/user");
        QSaveFile xcu(profile + "/user/registrymodifications.xcu");
        if (xcu.open(QIODevice::WriteOnly)) {
            xcu.write(R"(<?xml version="1.0" encoding="UTF-8"?>
<oor:items xmlns:oor="http://openoffice.org/2001/registry" xmlns:xs="http://www.w3.org/2001/XMLSchema" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance">
<item oor:path="/org.openoffice.Office.Common/Security/Scripting"><prop oor:name="MacroSecurityLevel" oor:op="fuse"><value>3</value></prop></item>
<item oor:path="/org.openoffice.Office.Common/Security/Scripting"><prop oor:name="DisableMacrosExecution" oor:op="fuse"><value>true</value></prop></item>
<item oor:path="/org.openoffice.Office.Common/Security/Scripting"><prop oor:name="BlockUntrustedRefererLinks" oor:op="fuse"><value>true</value></prop></item>
</oor:items>
)");
            xcu.commit();
        }
        const QString produced = QDir(work).filePath(stem(name) + "." + outExt);
        Step s = step("soffice", officeArgs(profile, input, work, outExt), 600);
        s.verdict = [produced](int code, const QByteArray &, const QByteArray &) {
            return code == 0 && QFileInfo(produced).size() > 0 ? QString() : QStringLiteral("conversion impossible");
        };
        steps << s;
        result = produced;
    } else if (rule.action == "archive-extract") {
        const QString into = QDir(work).filePath("x");
        QDir().mkpath(into);
        Step s = step(taskPath(), {"extract", input, into}, 3600);
        s.verdict = [](int code, const QByteArray &, const QByteArray &) -> QString {
            if (code == 0) return {};
            if (code == 3) return "archive démesurée (trop grande pour la place libre, ou suspecte)";
            if (code == 4) return "archive protégée par mot de passe";
            return "archive illisible";
        };
        steps << s;
        result = into;
    } else if (rule.action == "archive-compress") {
        steps << step(taskPath(), {"compress", p["format"].toString(), input, out}, 3600, "compression impossible");
        result = out;
    } else if (rule.action == "duplicates") {
        // Même taille d'abord, puis contenu comparé (BLAKE3).
        QStringList candidates{input};
        for (const auto &e : QDir(rule.folder).entryInfoList(QDir::Files | QDir::NoDotAndDotDot))
            if (e.absoluteFilePath() != input && !partial(e.fileName()) && e.size() == job.facts.size) candidates << e.absoluteFilePath();
        if (candidates.size() == 1) return finish(false, {}, {});
        Step s = step("b3sum", QStringList{"--"} + candidates, 1800);
        s.verdict = [this, input](int code, const QByteArray &out, const QByteArray &) -> QString {
            if (code != 0) return "comparaison impossible";
            QHash<QString, QString> hashes;
            for (const auto &line : QString::fromUtf8(out).split('\n', Qt::SkipEmptyParts)) {
                const int space = line.indexOf("  ");
                if (space > 0) hashes.insert(line.mid(space + 2), line.left(space));
            }
            const QString mine = hashes.value(input);
            for (auto it = hashes.cbegin(); it != hashes.cend(); ++it)
                if (it.key() != input && it.value() == mine && !mine.isEmpty()) { result = it.key(); return {}; }
            return "skip:";  // aucun doublon : rien à signaler
        };
        steps << s;
    } else if (rule.action == "script") {
        const QString script = p["script"].toString();
        Step s = step(script, {input}, 1800);
        s.isolate = false;  // un script peut vouloir le réseau (envoi vers un serveur)
        s.verdict = [script, name](int code, const QByteArray &out, const QByteArray &err) -> QString {
            // Journal : ~/.local/state/sora/karakuri.log (1 Mio au plus, puis .1).
            QDir().mkpath(stateDir());
            const QString log = stateDir() + "/karakuri.log";
            if (QFileInfo(log).size() > 1 << 20) { QFile::remove(log + ".1"); QFile::rename(log, log + ".1"); }
            QFile f(log);
            if (f.open(QIODevice::Append)) {
                f.write(QStringLiteral("%1  %2  %3  code %4\n").arg(QDateTime::currentDateTime().toString(Qt::ISODate), script, name).arg(code).toUtf8());
                if (!out.trimmed().isEmpty()) f.write(out.right(8192).trimmed() + "\n");
                if (!err.trimmed().isEmpty()) f.write("erreurs : " + err.right(8192).trimmed() + "\n");
            }
            return code == 0 ? QString() : QStringLiteral("le script a échoué (code %1, voir ~/.local/state/sora/karakuri.log)").arg(code);
        };
        steps << s;
    } else {
        // move, rename, sort : opérations de fichiers, sans outil externe.
        QString target;
        if (rule.action == "move") target = freeName(outDir, stem(name), ext, exists);
        else if (rule.action == "rename") {
            const QString renamedName = renamed(p, name, job.facts.modified.date(), QDate::currentDate(), p["next"].toInt());
            target = freeName(rule.folder, stem(renamedName), extensionOf(renamedName), exists);
            seen[rule.folder] << QFileInfo(target).fileName();
            if (p["number"].toBool()) {
                for (auto &r : rules)
                    if (r.folder == rule.folder) { r.params = params(r); r.params["next"] = p["next"].toInt() + 1; }
                store();
            }
        } else {
            const QString mime = QMimeDatabase().mimeTypeForFile(input).name();
            const QString sub = QDir(rule.folder).filePath(sortFolder(p, name, mime, job.facts.modified.date()));
            if (!QDir().mkpath(sub)) return finish(false, {}, "sous-dossier impossible à créer");
            target = freeName(sub, stem(name), ext, exists);
        }
        if (target.isEmpty()) return finish(false, {}, "aucun nom libre");
        auto *watch = new QFutureWatcher<QString>(this);
        const quint64 id = serial;
        connect(watch, &QFutureWatcher<QString>::finished, this, [this, watch, target, id] {
            const QString error = watch->result();
            watch->deleteLater();
            if (current && id == serial) finish(error.isEmpty(), target, error);
        });
        watch->setFuture(QtConcurrent::run([input, target]() -> QString {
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
    runStep();
}

// Étapes terminées : le produit est renommé à son nom définitif, sans rien écraser.
void KarakuriFolders::finalize() {
    const Job job = *current;
    const Rule &rule = job.rule;
    const QString name = job.facts.name;
    const QString outDir = outputDir(rule);
    if (rule.action == "script") return finish(true, job.input, {});
    if (rule.action == "duplicates") {
        // result : fichier identique déjà présent.
        if (param(rule, "mode") != "move") return finish(true, job.input, {});
        if (!QDir().mkpath(outDir)) return finish(false, {}, "dossier « Doublons » impossible à créer");
        const QString target = freeName(outDir, stem(name), extensionOf(name), exists);
        if (!QFile::rename(job.input, target)) return finish(false, {}, "déplacement impossible");
        return finish(true, target, {});
    }
    QString final;
    bool ok = false;
    if (rule.action == "archive-extract") {
        // Un seul élément à la racine : sorti tel quel (sauf « toujours un dossier ») ; sinon
        // dossier au nom de l'archive.
        const auto top = QDir(result).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
        if (top.isEmpty()) return finish(false, {}, "archive vide");
        if (top.size() == 1 && param(rule, "folder") != "always") {
            const bool dir = top.first().isDir();
            final = freeName(outDir, dir ? top.first().fileName() : stem(top.first().fileName()),
                             dir ? QString() : extensionOf(top.first().fileName()), exists);
            if (rule.same) seen[rule.folder] << QFileInfo(final).fileName();
            ok = QFile::rename(top.first().absoluteFilePath(), final);
        } else {
            final = freeName(outDir, stem(name), {}, exists);
            if (rule.same) seen[rule.folder] << QFileInfo(final).fileName();
            ok = QFile::rename(result, final);
        }
    } else {
        if (!QFileInfo::exists(result) || (QFileInfo(result).isFile() && QFileInfo(result).size() == 0))
            return finish(false, {}, "aucun résultat");
        final = freeName(outDir, resultBase(rule, name, job.folder), outputExtension(rule, name), exists);
        if (rule.same) seen[rule.folder] << QFileInfo(final).fileName();
        ok = !final.isEmpty() && QFile::rename(result, final);
    }
    finish(ok, final, ok ? QString() : "écriture impossible");
}

// final : chemin du résultat. Sans réussite ni erreur : rien à faire (message signalé si non vide).
void KarakuriFolders::finish(bool ok, const QString &final, const QString &error, const QString &message) {
    if (!current) return;
    if (process) {
        process->disconnect(this);
        if (process->state() != QProcess::NotRunning) killGroup(process);
        process->deleteLater();
        process.clear();
    }
    watchdog.stop();
    const Job job = *current;
    const Rule &rule = job.rule;
    const QString name = job.facts.name.isEmpty() ? QFileInfo(job.input).fileName() : job.facts.name;
    const QString identical = result;  // doublons : fichier identique
    cleanup();
    steps.clear();
    if (ok) {
        const auto *a = find(rule.action);
        // Original à la corbeille seulement si demandé, et seulement après réussite.
        if (!rule.keep && a && a->output) {
            GFile *file = g_file_new_for_path(QFile::encodeName(job.input).constData());
            g_file_trash(file, nullptr, nullptr);
            g_object_unref(file);
        }
        done << QFileInfo(final).fileName();
        qInfo("SORA_KARAKURI done %s → %s", qUtf8Printable(name), qUtf8Printable(QFileInfo(final).fileName()));
        QString body;
        if (rule.action == "duplicates")
            body = name + " est identique à " + QFileInfo(identical).fileName()
                 + (param(rule, "mode") == "move" ? "  ·  déplacé dans « Doublons »" : QString());
        else if (rule.action == "script") body = name + " traité par " + QFileInfo(param(rule, "script")).fileName();
        else if (rule.action == "sort") body = name + " → " + QDir(rule.folder).relativeFilePath(QFileInfo(final).absolutePath());
        else {
            const QString outDir = outputDir(rule);
            const QString where = rule.action == "move" ? QFileInfo(final).absolutePath()
                                : outDir == rule.folder ? QString() : QFileInfo(outDir).fileName();
            body = name + " → " + QFileInfo(final).fileName() + (where.isEmpty() ? QString() : "  ·  " + where);
        }
        if (rule.notify || (rule.action == "duplicates" && param(rule, "mode") == "report")) notify(rule, body);
    } else if (error.isEmpty()) {
        skipped << name;
        qInfo("SORA_KARAKURI skip %s %s", qUtf8Printable(name), qUtf8Printable(message));
        if (!message.isEmpty() && rule.notify) notify(rule, name + " : " + message);
    } else {
        failed << name;
        qWarning("SORA_KARAKURI failed %s : %s", qUtf8Printable(name), qUtf8Printable(error));
        notify(rule, name + " : " + error);
    }
    current.reset();
    cancelled = false;
    QTimer::singleShot(0, this, &KarakuriFolders::next);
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

// fraction : 0..1, -1 indéterminée, -2 retrait. Sans Mado, rien n'est affiché.
void KarakuriFolders::showProgress(double fraction) {
    if (!progress) return;
    if (fraction == -2 || !current) return progress({});
    const auto *a = find(current->rule.action);
    const QString waiting = queue.isEmpty() ? QString() : QString("  ·  %1 en attente").arg(queue.size());
    progress({{"title", a ? a->label : QStringLiteral("Karakuri")},
              {"description", QFileInfo(current->input).fileName() + waiting},
              {"icon", "folder"}, {"progress", fraction}});
}

QString KarakuriFolders::Actions() const {
    QJsonArray cats, list;
    for (const auto &c : categories()) cats << QJsonObject{{"id", c.id}, {"label", c.label}};
    for (const auto &a : actions()) {
        QString reason;
        for (const auto &tool : toolsFor(a.id))
            if (QStandardPaths::findExecutable(tool).isEmpty()) { reason = "Outil absent : " + tool + "."; break; }
        if (a.id.startsWith("archive-") && !QFileInfo(taskPath()).isExecutable()) reason = "Outil absent : sora-karakuri-task.";
        list << QJsonObject{{"id", a.id}, {"category", a.category}, {"label", a.label}, {"description", a.description},
                            {"subfolder", a.subfolder}, {"output", a.output}, {"defaults", a.defaults},
                            {"available", reason.isEmpty()}, {"reason", reason}};
    }
    const QString hq = hqReason();
    return QString::fromUtf8(QJsonDocument(QJsonObject{{"categories", cats}, {"actions", list},
                                                       {"hq", QJsonObject{{"available", hq.isEmpty()}, {"reason", hq}, {"device", vulkan}}}})
                                 .toJson(QJsonDocument::Compact));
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
    if (rule.action == "move" && !QFileInfo(rule.destination).isDir()) return "Dossier de destination introuvable.";
    if (rule.action == "script") {
        const QFileInfo script(param(rule, "script"));
        if (!script.isFile()) return "Script introuvable.";
        if (!script.isExecutable()) return "Le script n'est pas exécutable (droit d'exécution à donner dans Propriétés).";
    }
    if (rule.action == "image-resize" && param(rule, "method") == "hq")
        if (const QString reason = hqReason(); !reason.isEmpty()) return reason;
    // Numérotation : reprise là où la règle en était.
    const auto it = std::find_if(rules.begin(), rules.end(), [&](const Rule &r) { return r.folder == rule.folder; });
    if (it != rules.end() && it->action == "rename" && rule.action == "rename") {
        rule.params = params(rule);
        rule.params["next"] = qMax(params(*it)["next"].toInt(), 1);
    }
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
QString KarakuriFolders::Status() const {
    if (!current) return "{}";
    const QString folder = current->rule.folder;
    const int waiting = int(std::count_if(queue.cbegin(), queue.cend(), [&](const Job &j) { return j.rule.folder == folder; }));
    return QString::fromUtf8(QJsonDocument(QJsonObject{{"folder", folder}, {"file", QFileInfo(current->input).fileName()},
                                                       {"action", current->rule.action}, {"queue", waiting}})
                                 .toJson(QJsonDocument::Compact));
}
void KarakuriFolders::Cancel() {
    if (!current) return;
    const QString folder = current->rule.folder;
    queue.erase(std::remove_if(queue.begin(), queue.end(), [&](const Job &j) { return j.rule.folder == folder; }), queue.end());
    cancelled = true;
    if (process && process->state() != QProcess::NotRunning) killGroup(process);  // finished() → « annulé »
    else finish(false, {}, "annulé");
}
QString KarakuriFolders::Example(const QString &json) const {
    const Rule rule = fromJson(QJsonDocument::fromJson(json.toUtf8()).object());
    const QDate today = QDate::currentDate();
    return renamed(params(rule), "IMG_0042.jpg", today, today, qMax(1, params(rule)["next"].toInt()));
}
QString KarakuriFolders::Describe() const {
    return QString::fromUtf8(QJsonDocument(QJsonObject{
        {"rules", int(rules.size())}, {"queue", int(queue.size())}, {"pending", int(pending.size())},
        {"current", current ? QFileInfo(current->input).fileName() : QString()},
        {"scopes", scopes}, {"unshare", unshare}, {"vulkan", vulkan},
        {"done", QJsonArray::fromStringList(done)}, {"failed", QJsonArray::fromStringList(failed)},
        {"skipped", QJsonArray::fromStringList(skipped)}}).toJson(QJsonDocument::Compact));
}
