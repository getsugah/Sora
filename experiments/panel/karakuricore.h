// Karakuri (絡繰) : dossiers automatisés, partie pure (règles, filtres, noms, commandes).
// Un vrai dossier déclenche une action quand un fichier y arrive (docs/EVOLUTIONS.md §7,
// docs/KARAKURI.md). Testé par karakuri-test, sans système de fichiers surveillé ni processus.
#pragma once
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

namespace Karakuri {

struct Action {
    QString id, label, description;
    QStringList extensions;  // en minuscules ; vide : tous les fichiers
    QString subfolder;       // sous-dossier du résultat
    bool output = true;      // produit un fichier (faux : déplacer)
};

inline const QList<Action> &actions() {
    static const QStringList video{"mkv", "avi", "mov", "webm", "wmv", "flv", "ts", "m2ts", "mts", "mpg", "mpeg", "m4v", "3gp", "ogv"};
    static const QList<Action> list{
        {"video-mp4", "Convertir les vidéos en MP4", "Lisibles partout (téléphone, téléviseur). Sans réencodage quand c'est possible.",
         video, "Convertis"},
        {"audio-mp3", "Extraire le son des vidéos", "Piste son de la vidéo, en MP3.", video + QStringList{"mp4"}, "Son"},
        {"image-jpeg", "Convertir les images en JPEG", "HEIC, PNG, WebP, AVIF, TIFF et BMP.",
         {"heic", "heif", "png", "webp", "avif", "tif", "tiff", "bmp"}, "Convertis"},
        {"image-reduce", "Réduire les photos", "1920 pixels au plus grand côté, en JPEG.",
         {"jpg", "jpeg", "heic", "heif", "png", "webp", "avif", "tif", "tiff", "bmp"}, "Réduites"},
        {"image-strip", "Retirer les métadonnées des photos", "Lieu, appareil et date de prise de vue retirés.",
         {"jpg", "jpeg", "png", "webp"}, "Sans métadonnées"},
        {"archive-extract", "Extraire les archives", "ZIP, 7z, RAR et TAR, chacune dans un dossier à son nom.",
         {"zip", "7z", "rar", "tar", "tar.gz", "tar.xz", "tar.bz2", "tar.zst", "tgz", "txz", "tbz2"}, "Extraits"},
        {"move", "Déplacer vers un autre dossier", "Par exemple vers un dossier du NAS.", {}, {}, false},
    };
    return list;
}
inline const Action *find(const QString &id) {
    for (const auto &a : actions()) if (a.id == id) return &a;
    return nullptr;
}

struct Rule {
    QString folder, action;
    bool same = false;       // résultat dans le même dossier (sinon le sous-dossier de l'action)
    QString destination;     // « move » : dossier de destination
    bool keep = true;        // garder les originaux (sinon corbeille après réussite)
    bool notify = true;
};

// Extension reconnue, y compris les doubles (« .tar.gz »).
inline QString extensionOf(const QString &name) {
    const QString lower = name.toLower();
    for (const char *two : {".tar.gz", ".tar.xz", ".tar.bz2", ".tar.zst"})
        if (lower.endsWith(two)) return QString::fromLatin1(two + 1);
    const int dot = lower.lastIndexOf('.');
    return dot > 0 ? lower.mid(dot + 1) : QString();
}
inline QString stem(const QString &name) {
    const QString ext = extensionOf(name);
    return ext.isEmpty() ? name : name.left(name.size() - ext.size() - 1);
}
// Fichiers en cours d'écriture ou temporaires : jamais traités.
inline bool partial(const QString &name) {
    static const QStringList ends{".part", ".crdownload", ".download", ".tmp", ".temp", ".!qb", ".opdownload", "~", ".partial"};
    const QString lower = name.toLower();
    if (name.startsWith('.') || name.startsWith("~$")) return true;
    for (const auto &e : ends) if (lower.endsWith(e)) return true;
    return false;
}
inline bool accepts(const Rule &rule, const QString &name) {
    const auto *a = find(rule.action);
    if (!a || partial(name)) return false;
    if (a->extensions.isEmpty()) return true;
    // « .gz » seul (sans tar) n'est pas dans la liste : un fichier compressé, pas une archive.
    return a->extensions.contains(extensionOf(name));
}
// Dossier du résultat : sous-dossier de l'action, le dossier lui-même, ou la destination.
inline QString outputDir(const Rule &rule) {
    const auto *a = find(rule.action);
    if (!a) return {};
    if (!a->output) return QDir::cleanPath(rule.destination);
    return rule.same ? QDir::cleanPath(rule.folder) : QDir(rule.folder).filePath(a->subfolder);
}
// Extension du résultat.
inline QString outputExtension(const Rule &rule, const QString &name) {
    if (rule.action == "video-mp4") return "mp4";
    if (rule.action == "audio-mp3") return "mp3";
    if (rule.action == "image-jpeg" || rule.action == "image-reduce") return "jpg";
    if (rule.action == "image-strip") { const QString e = extensionOf(name); return e == "jpeg" ? "jpg" : e; }
    if (rule.action == "move") return extensionOf(name);
    return {};  // archives : un dossier
}
// Nom libre : « nom.ext », « nom (2).ext »… ; exists() est fourni (essais sans disque).
template <typename Exists>
QString freeName(const QString &dir, const QString &base, const QString &ext, Exists exists) {
    for (int n = 1; n < 10000; ++n) {
        const QString name = (n == 1 ? base : QStringLiteral("%1 (%2)").arg(base).arg(n)) + (ext.isEmpty() ? QString() : "." + ext);
        const QString path = QDir(dir).filePath(name);
        if (!exists(path)) return path;
    }
    return {};
}
// Même dossier : un résultat (« photo.jpg » réduite) ne doit pas être repris.
inline QString resultBase(const Rule &rule, const QString &name) {
    QString base = stem(name);
    if (rule.same && (rule.action == "image-reduce")) base += " (réduite)";
    if (rule.same && (rule.action == "image-strip")) base += " (sans métadonnées)";
    return base;
}

// ffmpeg : « remux » copie les flux (rapide, sans perte), sinon réencodage matériel ou logiciel.
enum class Video { Remux, Vaapi, Software };
inline QStringList videoArgs(const QString &input, const QString &output, Video mode, const QString &device = {}) {
    QStringList args{"-hide_banner", "-nostdin", "-y", "-loglevel", "error", "-progress", "pipe:1", "-nostats"};
    if (mode == Video::Vaapi) args << "-vaapi_device" << device;
    args << "-i" << input << "-map" << "0:v:0" << "-map" << "0:a?" << "-sn" << "-dn" << "-map_metadata" << "0";
    if (mode == Video::Remux) args << "-c" << "copy";
    else {
        if (mode == Video::Vaapi) args << "-vf" << "format=nv12,hwupload" << "-c:v" << "h264_vaapi" << "-rc_mode" << "CQP" << "-qp" << "20";
        else args << "-vf" << "format=yuv420p" << "-c:v" << "libx264" << "-preset" << "medium" << "-crf" << "20";
        args << "-c:a" << "aac" << "-b:a" << "192k";
    }
    return args << "-movflags" << "+faststart" << "-f" << "mp4" << output;
}
inline QStringList audioArgs(const QString &input, const QString &output) {
    return {"-hide_banner", "-nostdin", "-y", "-loglevel", "error", "-progress", "pipe:1", "-nostats",
            "-i", input, "-vn", "-sn", "-dn", "-map", "0:a:0", "-c:a", "libmp3lame", "-q:a", "2", "-f", "mp3", output};
}
// Archives : tar pour les .tar.*, 7z pour le reste ; extraites dans un dossier vide.
inline QPair<QString, QStringList> extractCommand(const QString &input, const QString &into) {
    const QString ext = extensionOf(QFileInfo(input).fileName());
    if (ext.startsWith("tar") || ext == "tgz" || ext == "txz" || ext == "tbz2")
        return {"tar", {"-xf", input, "-C", into, "--no-same-owner"}};
    return {"7z", {"x", "-y", "-bd", "-o" + into, "--", input}};
}

inline QJsonObject toJson(const Rule &r) {
    QJsonObject o{{"folder", r.folder}, {"action", r.action}, {"same", r.same}, {"keep", r.keep}, {"notify", r.notify}};
    if (!r.destination.isEmpty()) o["destination"] = r.destination;
    return o;
}
inline Rule fromJson(const QJsonObject &o) {
    return {o["folder"].toString(), o["action"].toString(), o["same"].toBool(), o["destination"].toString(),
            o["keep"].toBool(true), o["notify"].toBool(true)};
}
// Vérification d'une règle avant enregistrement ; texte d'erreur affichable, vide si correcte.
inline QString check(const Rule &r) {
    const auto *a = find(r.action);
    if (!a) return "Action inconnue.";
    if (!QDir::isAbsolutePath(r.folder) || QDir::cleanPath(r.folder) == "/") return "Dossier invalide.";
    if (!a->output) {
        if (!QDir::isAbsolutePath(r.destination)) return "Choisissez le dossier de destination.";
        const QString from = QDir::cleanPath(r.folder) + "/", to = QDir::cleanPath(r.destination) + "/";
        if (to == from || to.startsWith(from)) return "La destination doit être en dehors du dossier.";
    }
    return {};
}
inline QByteArray save(const QList<Rule> &rules) {
    QJsonArray list;
    for (const auto &r : rules) list << toJson(r);
    return QJsonDocument(QJsonObject{{"version", 1}, {"rules", list}}).toJson();
}
inline bool load(const QByteArray &data, QList<Rule> &out) {
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject() || doc.object()["version"].toInt() != 1) return false;
    out.clear();
    for (const auto &v : doc.object()["rules"].toArray()) {
        const Rule r = fromJson(v.toObject());
        if (check(r).isEmpty()) out << r;
    }
    return true;
}

}  // namespace Karakuri
