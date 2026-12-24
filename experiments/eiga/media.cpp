#include "media.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <cmath>

namespace Media {

const QStringList &suffixes() {
    static const QStringList list = {"mp4", "m4v", "mkv", "webm", "mov", "avi", "ogv", "ts", "mts", "m2ts",
                                     "3gp", "wmv", "flv", "mpg", "mpeg", "vob", "mxf"};
    return list;
}

bool isVideo(const QString &path) { return suffixes().contains(QFileInfo(path).suffix().toLower()); }

QSize Probe::display() const {
    return rotation == 90 || rotation == 270 ? QSize(height, width) : QSize(width, height);
}

static double ratio(const QString &text) {
    const auto parts = text.split('/');
    if (parts.size() == 2 && parts[1].toDouble() > 0) return parts[0].toDouble() / parts[1].toDouble();
    return text.toDouble();
}

Probe parseProbe(const QByteArray &json) {
    Probe p;
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    const QJsonObject format = root.value("format").toObject();
    bool video = false;
    for (const QJsonValue &v : root.value("streams").toArray()) {
        const QJsonObject s = v.toObject();
        const QString type = s.value("codec_type").toString();
        const QJsonObject disposition = s.value("disposition").toObject();
        if (type == "video" && !video && disposition.value("attached_pic").toInt() == 0) {
            video = true;
            p.width = s.value("width").toInt();
            p.height = s.value("height").toInt();
            p.videoCodec = s.value("codec_name").toString();
            p.fps = ratio(s.value("avg_frame_rate").toString());
            if (p.fps <= 0 || p.fps > 1000) p.fps = ratio(s.value("r_frame_rate").toString());
            if (p.fps > 1000) p.fps = 0;
            // Matrice d'affichage (sens trigonométrique, -90 pour un téléphone tenu droit) ou
            // ancienne balise « rotate » (sens horaire).
            double rotation = 0;
            bool found = false;
            for (const QJsonValue &d : s.value("side_data_list").toArray()) {
                const QJsonObject side = d.toObject();
                if (side.contains("rotation")) { rotation = -side.value("rotation").toDouble(); found = true; }
            }
            if (!found) rotation = s.value("tags").toObject().value("rotate").toString().toDouble();
            int r = int(std::lround(rotation / 90.0)) * 90 % 360;
            p.rotation = r < 0 ? r + 360 : r;
            if (p.duration <= 0) p.duration = s.value("duration").toString().toDouble();
        } else if (type == "audio" && !p.audio) {
            p.audio = true;
            p.audioCodec = s.value("codec_name").toString();
            p.audioChannels = s.value("channels").toInt();
        }
    }
    const double total = format.value("duration").toString().toDouble();
    if (total > 0) p.duration = total;
    p.bitrate = format.value("bit_rate").toString().toLongLong();
    p.container = format.value("format_long_name").toString();
    const QString created = format.value("tags").toObject().value("creation_time").toString();
    if (!created.isEmpty()) p.created = QDateTime::fromString(created, Qt::ISODateWithMs).toLocalTime();
    p.ok = video && p.width > 0 && p.height > 0;
    return p;
}

Probe probe(const QString &path) {
    QProcess process;
    process.start("ffprobe", {"-v", "error", "-print_format", "json", "-show_format", "-show_streams", "--", path});
    if (!process.waitForFinished(15000)) { process.kill(); process.waitForFinished(); return {}; }
    return parseProbe(process.readAllStandardOutput());
}

QImage frame(const QString &path, double seconds, int edge) {
    QProcess process;
    const QString scale = QStringLiteral("scale='min(iw,%1)':'min(ih,%1)':force_original_aspect_ratio=decrease").arg(edge);
    process.start("ffmpeg", {"-v", "error", "-nostdin", "-ss", QString::number(qMax(0.0, seconds), 'f', 3), "-i", path,
                             "-an", "-sn", "-frames:v", "1", "-vf", scale, "-f", "image2pipe", "-c:v", "png", "-"});
    if (!process.waitForFinished(20000)) { process.kill(); process.waitForFinished(); return {}; }
    return QImage::fromData(process.readAllStandardOutput(), "png");
}

QString durationLabel(double seconds) {
    const qint64 s = qMax<qint64>(0, qint64(std::floor(seconds)));
    if (s >= 3600) return QStringLiteral("%1:%2:%3").arg(s / 3600).arg(s / 60 % 60, 2, 10, QChar('0')).arg(s % 60, 2, 10, QChar('0'));
    return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QChar('0'));
}

QString codecLabel(const QString &codec) {
    static const QHash<QString, QString> names = {
        {"h264", "H.264"}, {"hevc", "HEVC (H.265)"}, {"av1", "AV1"}, {"vp9", "VP9"}, {"vp8", "VP8"},
        {"mpeg4", "MPEG-4"}, {"mpeg2video", "MPEG-2"}, {"prores", "ProRes"}, {"aac", "AAC"}, {"opus", "Opus"},
        {"mp3", "MP3"}, {"ac3", "Dolby Digital"}, {"eac3", "Dolby Digital Plus"}, {"flac", "FLAC"}, {"vorbis", "Vorbis"},
        {"pcm_s16le", "PCM"}, {"dts", "DTS"}};
    return names.value(codec, codec.toUpper());
}

QImage thumbnail(const QString &file, int size) {
    const QFileInfo info(file);
    const int edge = size <= 128 ? 128 : size <= 256 ? 256 : 512;
    const QString folder = edge == 128 ? "normal" : edge == 256 ? "large" : "x-large";
    const QByteArray uri = QUrl::fromLocalFile(info.absoluteFilePath()).toEncoded();
    const QString cached = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/thumbnails/" + folder +
                           '/' + QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex() + ".png";
    const QString mtime = QString::number(info.lastModified().toSecsSinceEpoch());
    {
        const QImage image(cached, "png");
        if (!image.isNull() && image.text("Thumb::MTime") == mtime && image.text("Thumb::URI").toUtf8() == uri) return image;
    }
    const Probe p = probe(file);
    // Première image souvent noire : un peu plus loin, sans dépasser 2 s.
    QImage image = frame(file, p.duration > 0 ? qMin(2.0, p.duration * 0.1) : 0, edge);
    if (image.isNull()) return {};
    QDir().mkpath(QFileInfo(cached).absolutePath());
    QImage stored = image.convertToFormat(QImage::Format_RGB32);
    stored.setText("Thumb::URI", QString::fromUtf8(uri));
    stored.setText("Thumb::MTime", mtime);
    stored.setText("Thumb::Size", QString::number(info.size()));
    if (p.duration > 0) stored.setText("Thumb::Movie::Length", QString::number(qRound(p.duration)));
    stored.setText("Software", "Eiga");
    QSaveFile out(cached);
    if (out.open(QIODevice::WriteOnly) && stored.save(&out, "png")) {
        out.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        out.commit();
    }
    return image;
}

}

namespace VideoEdit {

static int even(double v) { return qMax(2, int(std::floor(v / 2.0)) * 2); }

static QSize rotated(const Media::Probe &p, const Edit &e) {
    const QSize d = p.display();
    return e.rotation == 90 || e.rotation == 270 ? QSize(d.height(), d.width()) : d;
}

static QRect cropPixels(const Media::Probe &p, const Edit &e) {
    const QSize r = rotated(p, e);
    const QRectF c = e.crop.normalized().intersected(QRectF(0, 0, 1, 1));
    if (c.isEmpty() || (c.width() > 0.999 && c.height() > 0.999)) return QRect(QPoint(0, 0), QSize(even(r.width()), even(r.height())));
    const int w = qMin(even(c.width() * r.width()), even(r.width())), h = qMin(even(c.height() * r.height()), even(r.height()));
    const int x = qBound(0, int(std::round(c.x() * r.width() / 2.0)) * 2, r.width() - w);
    const int y = qBound(0, int(std::round(c.y() * r.height() / 2.0)) * 2, r.height() - h);
    return QRect(x, y, qMax(16, w), qMax(16, h));
}

// Taille demandée = petit côté (« 1080p » vaut 1920 × 1080 comme 1080 × 1920).
static QSize shrink(QSize s, int target) {
    const int shortSide = qMin(s.width(), s.height());
    if (target <= 0 || target >= shortSide) return s;
    const double f = double(target) / shortSide;
    return QSize(even(s.width() * f), even(s.height() * f));
}

QSize outputSize(const Media::Probe &p, const Edit &e) { return shrink(cropPixels(p, e).size(), e.height); }

bool Edit::isNoop(const Media::Probe &p) const {
    const bool fullCrop = crop.isEmpty() || (crop.width() > 0.999 && crop.height() > 0.999);
    return start <= 0.01 && (end <= start || end >= p.duration - 0.01) && rotation == 0 && !mirror && fullCrop &&
           (height <= 0 || height >= qMin(p.width, p.height)) && !(mute && p.audio);
}

QString vaapiDevice() {
    const auto nodes = QDir("/dev/dri").entryList({"renderD*"}, QDir::System, QDir::Name);
    return nodes.isEmpty() ? QString() : "/dev/dri/" + nodes.first();
}

QStringList encoderArgs(Encoder enc) {
    if (enc == Encoder::Vaapi) return {"-c:v", "h264_vaapi", "-rc_mode", "CQP", "-qp", "20"};
    return {"-c:v", "libx264", "-preset", "medium", "-crf", "18"};
}

static QStringList head(Encoder enc) {
    QStringList args{"-hide_banner", "-nostdin", "-y", "-loglevel", "error", "-progress", "pipe:1", "-nostats"};
    if (enc == Encoder::Vaapi) args << "-vaapi_device" << vaapiDevice();
    return args;
}

static QStringList tail(const QString &output) {
    return {"-map_metadata", "0", "-movflags", "+faststart", "-f", "mp4", output};
}

QStringList editArgs(const QString &input, const Media::Probe &p, const Edit &e, Encoder enc, const QString &output) {
    QStringList args = head(enc);
    if (e.start > 0.001) args << "-ss" << QString::number(e.start, 'f', 3);
    args << "-i" << input;
    if (e.end > e.start) args << "-t" << QString::number(e.end - e.start, 'f', 3);
    args << "-map" << "0:v:0";
    const bool audio = p.audio && !e.mute;
    if (audio) args << "-map" << "0:a:0";
    QStringList filters;
    if (e.mirror) filters << "hflip";
    if (e.rotation == 90) filters << "transpose=clock";
    else if (e.rotation == 180) filters << "hflip,vflip";
    else if (e.rotation == 270) filters << "transpose=cclock";
    const QRect crop = cropPixels(p, e);
    const QSize r = rotated(p, e);
    if (crop.size() != r) filters << QStringLiteral("crop=%1:%2:%3:%4").arg(crop.width()).arg(crop.height()).arg(crop.x()).arg(crop.y());
    const QSize out = outputSize(p, e);
    if (out != crop.size()) filters << QStringLiteral("scale=%1:%2:flags=lanczos").arg(out.width()).arg(out.height());
    filters << (enc == Encoder::Vaapi ? "format=nv12,hwupload" : "format=yuv420p");
    args << "-vf" << filters.join(',');
    args << encoderArgs(enc);
    if (audio) args << "-c:a" << "aac" << "-b:a" << "192k";
    else args << "-an";
    args << "-sn" << "-dn";
    return args + tail(output);
}

QSize concatSize(const QList<Clip> &clips, int height) {
    if (clips.isEmpty()) return {};
    // Forme de la première vidéo, au petit côté le plus grand de l'ensemble.
    const QSize first = clips.first().probe.display();
    int shortSide = 0;
    for (const Clip &c : clips) shortSide = qMax(shortSide, qMin(c.probe.width, c.probe.height));
    if (height > 0 && height < shortSide) shortSide = height;
    const double aspect = double(first.width()) / qMax(1, first.height());
    return aspect >= 1 ? QSize(even(shortSide * aspect), even(shortSide)) : QSize(even(shortSide), even(shortSide / aspect));
}

double concatFps(const QList<Clip> &clips) {
    double fps = 0;
    for (const Clip &c : clips) fps = qMax(fps, c.probe.fps);
    return fps <= 0 ? 30 : qMin(fps, 60.0);
}

QStringList concatArgs(const QList<Clip> &clips, int height, Encoder enc, const QString &output) {
    QStringList args = head(enc);
    for (const Clip &c : clips) args << "-i" << c.path;
    const QSize size = concatSize(clips, height);
    const QString fps = QString::number(concatFps(clips), 'f', 3);
    bool audio = false;
    for (const Clip &c : clips) audio = audio || c.probe.audio;
    QStringList graph;
    QString inputs;
    for (int i = 0; i < clips.size(); ++i) {
        const Clip &c = clips[i];
        graph << QStringLiteral("[%1:v:0]scale=%2:%3:force_original_aspect_ratio=decrease:flags=lanczos,"
                                "pad=%2:%3:(ow-iw)/2:(oh-ih)/2:color=black,setsar=1,fps=%4,format=yuv420p[v%1]")
                     .arg(i).arg(size.width()).arg(size.height()).arg(fps);
        inputs += QStringLiteral("[v%1]").arg(i);
        if (!audio) continue;
        // Son de la même durée que l'image : silence pour une vidéo muette.
        const QString duration = QString::number(c.probe.duration, 'f', 3);
        if (c.probe.audio)
            graph << QStringLiteral("[%1:a:0]aresample=48000,aformat=sample_fmts=fltp:channel_layouts=stereo,apad,atrim=duration=%2[a%1]")
                         .arg(i).arg(duration);
        else
            graph << QStringLiteral("anullsrc=r=48000:cl=stereo,atrim=duration=%2[a%1]").arg(i).arg(duration);
        inputs += QStringLiteral("[a%1]").arg(i);
    }
    graph << inputs + QStringLiteral("concat=n=%1:v=1:a=%2[v]%3").arg(clips.size()).arg(audio ? 1 : 0).arg(audio ? "[a]" : "");
    QString video = "[v]";
    if (enc == Encoder::Vaapi) { graph << "[v]format=nv12,hwupload[vh]"; video = "[vh]"; }
    args << "-filter_complex" << graph.join(';') << "-map" << video;
    if (audio) args << "-map" << "[a]";
    args << encoderArgs(enc);
    if (audio) args << "-c:a" << "aac" << "-b:a" << "192k";
    args << "-movflags" << "+faststart" << "-f" << "mp4" << output;
    return args;
}

QString freeName(const QString &folder, const QString &base, const QString &label) {
    const QDir dir(folder);
    for (int n = 1;; ++n) {
        const QString name = n == 1 ? QStringLiteral("%1 (%2).mp4").arg(base, label) : QStringLiteral("%1 (%2 %3).mp4").arg(base, label).arg(n);
        if (!dir.exists(name) && !dir.exists(name + ".part")) return dir.filePath(name);
    }
}

}
