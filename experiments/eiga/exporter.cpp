#include "exporter.h"
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>

int Exporter::vaapi = -1;

Exporter::Exporter(QObject *parent) : QObject(parent) {
    process.setProcessChannelMode(QProcess::SeparateChannels);
    connect(&process, &QProcess::readyReadStandardOutput, this, [this] {
        while (process.canReadLine()) {
            const QByteArray line = process.readLine().trimmed();
            if (line.startsWith("out_time_us=") && total > 0) {
                const double t = line.mid(12).toDouble() / 1e6;
                m_progress = qBound(0.0, t / total, 0.999);
                emit changed();
            }
        }
    });
    connect(&process, &QProcess::readyReadStandardError, this, [this] { errors += QString::fromUtf8(process.readAllStandardError()); });
    connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        if (probing) return;
        const bool ok = status == QProcess::NormalExit && code == 0 && QFileInfo(output + ".part").size() > 0;
        if (!ok && !cancelled && current == VideoEdit::Encoder::Vaapi && !retried) {
            // Pilote ou format refusé par l'encodeur matériel : même travail en x264.
            qWarning().noquote() << "Eiga : VA-API a échoué, nouvel essai en x264 :" << errors.trimmed().right(400);
            retried = true;
            current = VideoEdit::Encoder::Software;
            launch();
            return;
        }
        done(ok, cancelled ? QString() : errors.trimmed().section('\n', -1));
    });
}

Exporter::~Exporter() {
    if (process.state() != QProcess::NotRunning) {
        cancelled = true;
        process.kill();
        process.waitForFinished(2000);
        QFile::remove(output + ".part");
    }
}

QString Exporter::encoderName() const {
    if (!running()) return {};
    return current == VideoEdit::Encoder::Vaapi ? QStringLiteral("carte graphique") : QStringLiteral("processeur");
}

VideoEdit::Edit Exporter::editFrom(const QVariantMap &map) {
    VideoEdit::Edit e;
    e.start = map.value("start").toDouble();
    e.end = map.value("end").toDouble();
    e.rotation = ((map.value("rotation").toInt() % 360) + 360) % 360 / 90 * 90;
    e.mirror = map.value("mirror").toBool();
    const QVariantMap c = map.value("crop").toMap();
    if (!c.isEmpty()) e.crop = QRectF(c.value("x").toDouble(), c.value("y").toDouble(), c.value("width").toDouble(), c.value("height").toDouble());
    e.height = map.value("height").toInt();
    e.mute = map.value("mute").toBool();
    return e;
}

QString Exporter::folderFor(const QString &source) {
    const QFileInfo info(source);
    if (QFileInfo(info.absolutePath()).isWritable()) return info.absolutePath();
    QString videos = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (videos.isEmpty()) videos = QDir::homePath();
    QDir().mkpath(videos);
    return videos;
}

QString Exporter::exportEdit(const QString &path, const QVariantMap &map) {
    if (running()) return QStringLiteral("Un enregistrement est déjà en cours.");
    sourceProbe = Media::probe(path);
    if (!sourceProbe.ok) return QStringLiteral("Vidéo illisible.");
    edit = editFrom(map);
    if (edit.end <= edit.start || edit.end > sourceProbe.duration) edit.end = 0;
    if (edit.isNoop(sourceProbe)) return QStringLiteral("Aucune modification à enregistrer.");
    kind = Kind::Edit;
    source = path;
    total = (edit.end > edit.start ? edit.end : sourceProbe.duration) - edit.start;
    output = VideoEdit::freeName(folderFor(path), QFileInfo(path).completeBaseName(), QStringLiteral("modifiée"));
    m_task = QStringLiteral("Enregistrement de « %1 »").arg(QFileInfo(output).fileName());
    detectThenLaunch();
    return {};
}

QString Exporter::assemble(const QStringList &paths, int h) {
    if (running()) return QStringLiteral("Un enregistrement est déjà en cours.");
    if (paths.size() < 2) return QStringLiteral("Choisissez au moins deux vidéos.");
    clips.clear();
    total = 0;
    for (const QString &p : paths) {
        const Media::Probe probe = Media::probe(p);
        if (!probe.ok) return QStringLiteral("Vidéo illisible : %1").arg(QFileInfo(p).fileName());
        clips << VideoEdit::Clip{p, probe};
        total += probe.duration;
    }
    kind = Kind::Assemble;
    height = h;
    const QString stamp = QLocale(QLocale::French).toString(QDateTime::currentDateTime(), "d-MM-yyyy HH 'h' mm");
    output = VideoEdit::freeName(folderFor(paths.first()), QStringLiteral("Assemblage"), stamp);
    m_task = QStringLiteral("Assemblage de %1 vidéos").arg(paths.size());
    detectThenLaunch();
    return {};
}

void Exporter::detectThenLaunch() {
    retried = false;
    cancelled = false;
    m_progress = 0;
    const QString forced = qEnvironmentVariable("EIGA_ENCODER");
    if (forced == "software") vaapi = 0;
    if (vaapi < 0 && VideoEdit::vaapiDevice().isEmpty()) vaapi = 0;
    if (vaapi >= 0) {
        current = vaapi ? VideoEdit::Encoder::Vaapi : VideoEdit::Encoder::Software;
        launch();
        return;
    }
    // Essai bref de l'encodeur matériel, une fois par session.
    probing = true;
    emit changed();
    auto *test = new QProcess(this);
    connect(test, &QProcess::finished, this, [this, test](int code, QProcess::ExitStatus status) {
        test->deleteLater();
        probing = false;
        vaapi = status == QProcess::NormalExit && code == 0 ? 1 : 0;
        if (cancelled) { done(false, {}); return; }
        current = vaapi ? VideoEdit::Encoder::Vaapi : VideoEdit::Encoder::Software;
        launch();
    });
    test->start("ffmpeg", {"-hide_banner", "-nostdin", "-v", "error", "-vaapi_device", VideoEdit::vaapiDevice(), "-f", "lavfi",
                           "-i", "testsrc2=s=320x240:d=0.2", "-vf", "format=nv12,hwupload", "-c:v", "h264_vaapi", "-f", "null", "-"});
}

void Exporter::launch() {
    errors.clear();
    m_progress = 0;
    const QString part = output + ".part";
    const QStringList args = kind == Kind::Edit ? VideoEdit::editArgs(source, sourceProbe, edit, current, part)
                                                : VideoEdit::concatArgs(clips, height, current, part);
    process.start("ffmpeg", args);
    emit changed();
}

void Exporter::cancel() {
    if (!running()) return;
    cancelled = true;
    if (process.state() != QProcess::NotRunning) process.kill();
}

void Exporter::done(bool ok, const QString &error) {
    const QString part = output + ".part";
    QString final;
    if (ok && QFile::rename(part, output)) final = output;
    else QFile::remove(part);
    m_progress = 0;
    emit changed();
    if (cancelled) emit finished(false, {}, {});
    else if (final.isEmpty()) emit finished(false, {}, error.isEmpty() ? QStringLiteral("L'enregistrement a échoué.") : error);
    else emit finished(true, final, {});
}
