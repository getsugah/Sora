// Karakuri (絡繰) : dossiers automatisés, partie pure (règles, conditions, noms, commandes).
// Un vrai dossier déclenche une action quand un fichier y arrive (docs/KARAKURI.md). Testé par
// karakuri-test, sans système de fichiers surveillé ni processus. Toute la complexité est ici et
// dans karakuri.cpp ; l'interface (HakoAutomation.qml) n'expose que des choix simples.
#pragma once
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace Karakuri {

// ----- Actions -----
struct Category { QString id, label; };
inline const QList<Category> &categories() {
    static const QList<Category> list{
        {"media", "Vidéo et audio"}, {"images", "Images et photos"}, {"documents", "Documents"},
        {"archives", "Archives"}, {"organisation", "Organisation des fichiers"}, {"custom", "Personnalisé"}};
    return list;
}

inline const QStringList &videoExtensions() {
    static const QStringList l{"mkv", "avi", "mov", "webm", "wmv", "flv", "ts", "m2ts", "mts", "mpg", "mpeg", "m4v", "3gp", "ogv", "mp4"};
    return l;
}
inline const QStringList &audioExtensions() {
    static const QStringList l{"mp3", "flac", "wav", "ogg", "oga", "opus", "m4a", "aac", "wma", "aiff", "aif", "ape", "mka", "wv"};
    return l;
}
inline const QStringList &imageExtensions() {
    static const QStringList l{"jpg", "jpeg", "png", "webp", "avif", "heic", "heif", "tif", "tiff", "bmp", "jxl"};
    return l;
}
inline const QStringList &archiveExtensions() {
    static const QStringList l{"zip", "7z", "rar", "tar", "tar.gz", "tar.xz", "tar.bz2", "tar.zst", "tgz", "txz", "tbz2", "tzst"};
    return l;
}
// Bureautique, par famille (texte, tableur, présentation).
inline const QStringList &textExtensions() { static const QStringList l{"doc", "docx", "odt", "rtf", "fodt"}; return l; }
inline const QStringList &sheetExtensions() { static const QStringList l{"xls", "xlsx", "ods", "fods", "csv"}; return l; }
inline const QStringList &slideExtensions() { static const QStringList l{"ppt", "pptx", "odp", "fodp", "pps", "ppsx"}; return l; }

struct Action {
    QString id, category, label, description;
    QStringList extensions;  // en minuscules ; vide : tous les fichiers
    QString subfolder;       // sous-dossier du résultat (vide : pas de fichier produit à part)
    QJsonObject defaults;    // paramètres par défaut, normalisés par params()
    bool output = true;      // produit un nouveau fichier (« Résultat », « Garder les originaux »)
    bool folders = false;    // accepte aussi les dossiers ajoutés
};

inline const QList<Action> &actions() {
    static const QList<Action> list{
        {"video", "media", "Convertir les vidéos", "Sans réencodage quand les flux conviennent déjà.",
         videoExtensions(), "Convertis", {{"format", "mp4"}, {"codec", "vp9"}}},
        {"audio", "media", "Extraire ou convertir le son", "Piste son des vidéos, ou fichiers audio dans un autre format.",
         videoExtensions() + audioExtensions(), "Son", {{"format", "opus"}, {"quality", "standard"}}},
        {"image-convert", "images", "Convertir les images", "La transparence est gardée quand le format la permet.",
         imageExtensions(), "Convertis", {{"format", "webp"}}},
        {"image-resize", "images", "Redimensionner les images", "Proportions gardées.",
         imageExtensions(), "Redimensionnées",
         {{"method", "classic"}, {"mode", "max"}, {"width", 1920}, {"height", 1920}, {"ratio", true}, {"enlarge", false},
          {"scale", 50}, {"factor", 2}, {"format", "original"}}},
        {"image-strip", "images", "Retirer les métadonnées", "Orientation et couleurs préservées.",
         {"jpg", "jpeg", "png", "webp", "tif", "tiff", "heic", "heif", "avif"}, "Sans métadonnées", {{"scope", "personal"}}},
        {"ocr", "documents", "Reconnaître le texte (OCR)", "Images et PDF numérisés, entièrement sur cet ordinateur.",
         {"pdf", "png", "jpg", "jpeg", "tif", "tiff", "webp", "bmp", "heic", "heif", "avif"}, "Texte reconnu",
         {{"lang", "fra"}, {"output", "pdf"}, {"rotate", true}}},
        {"office", "documents", "Convertir les documents", "Textes, tableurs et présentations, par LibreOffice.",
         textExtensions() + sheetExtensions() + slideExtensions(), "Convertis",
         {{"text", "pdf"}, {"sheet", "pdf"}, {"slides", "pdf"}}},
        {"archive-extract", "archives", "Extraire les archives", "ZIP, 7z, RAR et TAR.",
         archiveExtensions(), "Extraits", {{"folder", "auto"}}},
        {"archive-compress", "archives", "Compresser", "Une archive par fichier ou dossier ajouté.",
         {}, "Archives", {{"format", "tar.zst"}}, true, true},
        {"move", "organisation", "Déplacer vers un autre dossier", "Par exemple vers un dossier du NAS.", {}, {}, {}, false},
        {"rename", "organisation", "Renommer", "Préfixe, suffixe, date ou numéro ajoutés au nom.", {}, {},
         {{"prefix", ""}, {"suffix", ""}, {"date", "none"}, {"number", false}, {"next", 1}}, false},
        {"sort", "organisation", "Classer dans des sous-dossiers", "Sous-dossiers créés au besoin.", {}, {}, {{"by", "type"}}, false},
        {"duplicates", "organisation", "Détecter les doublons", "Contenu comparé, jamais de suppression.", {}, "Doublons",
         {{"mode", "report"}}, false},
        {"script", "custom", "Lancer un script", "Script choisi par vous, exécuté avec vos droits.", {}, {},
         {{"script", ""}, {"confirmed", false}}, false},
    };
    return list;
}
inline const Action *find(const QString &id) {
    for (const auto &a : actions()) if (a.id == id) return &a;
    return nullptr;
}

// ----- Règles -----
// Condition : field extension, name, size, modified, resolution, duration, codec. Valeurs
// simples, unités fixes ; jamais de syntaxe à écrire.
struct Condition { QString field, op; QString text; double number = 0; QString unit; };

struct Rule {
    QString folder, action;
    bool same = false;       // résultat dans le même dossier (sinon le sous-dossier de l'action)
    QString destination;     // « move » : dossier de destination
    bool keep = true;        // garder les originaux (sinon corbeille après réussite)
    bool notify = true;
    QJsonObject params;      // propres à l'action (voir Action::defaults)
    QList<Condition> conditions;
    bool any = false;        // conditions : au moins une (sinon toutes)
};

// Paramètres complets : valeurs par défaut, puis valeurs reçues si leur type convient.
inline QJsonObject params(const Rule &r) {
    const auto *a = find(r.action);
    if (!a) return {};
    QJsonObject out = a->defaults;
    for (auto it = a->defaults.begin(); it != a->defaults.end(); ++it) {
        const QJsonValue v = r.params[it.key()];
        if (v.type() == it.value().type()) out[it.key()] = v;
        else if (v.isDouble() && it.value().isDouble()) out[it.key()] = v;
    }
    return out;
}
inline QString param(const Rule &r, const QString &key) { return params(r)[key].toString(); }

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
inline QString officeFamily(const QString &ext) {
    if (textExtensions().contains(ext)) return "text";
    if (sheetExtensions().contains(ext)) return "sheet";
    if (slideExtensions().contains(ext)) return "slides";
    return {};
}
inline QString normalizedExtension(const QString &ext) {
    if (ext == "jpeg") return "jpg";
    if (ext == "tif") return "tiff";
    if (ext == "heif") return "heic";
    return ext;
}
// Formats d'arrivée déjà au format demandé : rien à faire.
inline QStringList targetExtensions(const Rule &r, const QString &ext = {}) {
    const QJsonObject p = params(r);
    const QString f = p["format"].toString();
    if (r.action == "video") return {f};
    if (r.action == "audio") return f == "ogg" ? QStringList{"ogg", "oga"} : QStringList{f};
    if (r.action == "image-convert") return f == "jpeg" ? QStringList{"jpg", "jpeg"} : QStringList{f};
    if (r.action == "office") {
        const QString family = officeFamily(ext);
        return family.isEmpty() ? QStringList{} : QStringList{p[family].toString()};
    }
    if (r.action == "archive-compress")
        return f == "tar.zst" ? QStringList{"tar.zst", "tzst"} : f == "tar.gz" ? QStringList{"tar.gz", "tgz"} : QStringList{f};
    return {};
}
inline bool accepts(const Rule &rule, const QString &name, bool folder = false) {
    const auto *a = find(rule.action);
    if (!a || partial(name)) return false;
    if (folder) return a->folders;
    const QString ext = extensionOf(name);
    if (!a->extensions.isEmpty() && !a->extensions.contains(ext)) return false;
    // « .gz » seul (sans tar) n'est pas dans la liste : un fichier compressé, pas une archive.
    return !targetExtensions(rule, ext).contains(ext);
}
// Dossier du résultat : sous-dossier de l'action, le dossier lui-même, ou la destination.
inline QString outputDir(const Rule &rule) {
    const auto *a = find(rule.action);
    if (!a) return {};
    if (rule.action == "move") return QDir::cleanPath(rule.destination);
    if (rule.action == "duplicates") return QDir(rule.folder).filePath(a->subfolder);
    if (!a->output) return QDir::cleanPath(rule.folder);
    return rule.same ? QDir::cleanPath(rule.folder) : QDir(rule.folder).filePath(a->subfolder);
}
// Extension du résultat (vide : un dossier).
inline QString outputExtension(const Rule &rule, const QString &name) {
    const QJsonObject p = params(rule);
    const QString ext = extensionOf(name), f = p["format"].toString();
    if (rule.action == "video" || rule.action == "audio" || rule.action == "archive-compress") return f;
    if (rule.action == "image-convert") return f == "jpeg" ? "jpg" : f;
    if (rule.action == "image-resize") {
        if (f != "original") return f == "jpeg" ? "jpg" : f;
        const QString n = normalizedExtension(ext);
        return n == "bmp" ? "png" : n;  // BMP : réécrit en PNG, sans perte
    }
    if (rule.action == "image-strip") return ext == "jpeg" ? "jpg" : ext;
    if (rule.action == "ocr") return p["output"].toString();
    if (rule.action == "office") { const QString family = officeFamily(ext); return family.isEmpty() ? QString() : p[family].toString(); }
    if (rule.action == "archive-extract") return {};
    return ext;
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
// Même dossier et même extension : le résultat porte une mention, pour ne pas être confondu.
inline QString resultBase(const Rule &rule, const QString &name, bool folder = false) {
    if (folder) return name;
    const QString base = stem(name);
    if (!rule.same || normalizedExtension(outputExtension(rule, name)) != normalizedExtension(extensionOf(name))) return base;
    if (rule.action == "image-resize") return base + " (redimensionnée)";
    if (rule.action == "image-strip") return base + " (sans métadonnées)";
    if (rule.action == "ocr") return base + " (texte)";
    return base + " (converti)";
}

// ----- Organisation -----
// Nouveau nom : [date ]préfixe + nom + suffixe[ numéro].ext
inline QString renamed(const QJsonObject &p, const QString &name, const QDate &modified, const QDate &today, int number) {
    const QString ext = extensionOf(name);
    QString base = p["prefix"].toString() + stem(name) + p["suffix"].toString();
    const QString date = p["date"].toString();
    if (date == "modified" && modified.isValid()) base = modified.toString("yyyy-MM-dd") + " " + base;
    if (date == "today") base = today.toString("yyyy-MM-dd") + " " + base;
    if (p["number"].toBool()) base += QStringLiteral(" %1").arg(number, 3, 10, QChar('0'));
    base.replace('/', '-');
    return ext.isEmpty() ? base : base + "." + ext;
}
// Famille d'un type MIME, pour le classement par type.
inline QString typeFolder(const QString &mime) {
    static const QStringList archives{"application/zip", "application/x-7z-compressed", "application/vnd.rar", "application/x-rar",
                                      "application/x-tar", "application/gzip", "application/x-compressed-tar", "application/x-xz",
                                      "application/x-xz-compressed-tar", "application/zstd", "application/x-zstd-compressed-tar",
                                      "application/x-bzip2", "application/x-bzip2-compressed-tar"};
    if (mime.startsWith("image/")) return "Images";
    if (mime.startsWith("video/")) return "Vidéos";
    if (mime.startsWith("audio/")) return "Musique";
    if (archives.contains(mime)) return "Archives";
    if (mime.startsWith("text/") || mime == "application/pdf" || mime.startsWith("application/vnd.oasis.opendocument")
        || mime.startsWith("application/vnd.openxmlformats") || mime == "application/msword" || mime == "application/rtf"
        || mime.startsWith("application/vnd.ms-") || mime == "application/epub+zip")
        return "Documents";
    if (mime == "application/vnd.debian.binary-package" || mime == "application/vnd.flatpak.ref" || mime == "application/x-executable"
        || mime == "application/vnd.appimage" || mime == "application/x-shellscript")
        return "Programmes";
    return "Autres";
}
// Sous-dossier relatif de classement.
inline QString sortFolder(const QJsonObject &p, const QString &name, const QString &mime, const QDate &modified) {
    const QString by = p["by"].toString();
    if (by == "extension") { const QString e = extensionOf(name); return e.isEmpty() ? "Sans extension" : e.toUpper(); }
    if (by == "year") return QString::number(modified.year());
    if (by == "month") return QStringLiteral("%1/%2").arg(modified.year()).arg(modified.month(), 2, 10, QChar('0'));
    return typeFolder(mime);
}

// ----- Conditions -----
struct Facts {
    QString name;
    qint64 size = -1;
    QDateTime modified;
    int width = -1, height = -1;      // images et vidéos
    double duration = -1;             // secondes
    QStringList codecs;               // noms ffprobe (h264, aac…)
};
inline bool needsMedia(const Rule &r) {
    for (const auto &c : r.conditions) if (c.field == "resolution" || c.field == "duration" || c.field == "codec") return true;
    return r.action == "video" || r.action == "audio" || (r.action == "image-resize" && param(r, "method") == "hq");
}
inline QStringList listOf(const QString &text) {
    QStringList out;
    for (QString s : text.toLower().split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts)) {
        while (s.startsWith('.')) s.remove(0, 1);
        if (!s.isEmpty()) out << s;
    }
    return out;
}
inline double unitFactor(const QString &unit) {
    static const QHash<QString, double> u{{"Kio", 1024.}, {"Mio", 1024. * 1024}, {"Gio", 1024. * 1024 * 1024},
                                          {"s", 1}, {"min", 60}, {"h", 3600}, {"jours", 1}, {"semaines", 7}, {"mois", 30}};
    return u.value(unit, 1);
}
inline bool holds(const Condition &c, const Facts &f, const QDateTime &now) {
    const double limit = c.number * unitFactor(c.unit);
    auto compare = [&](double value) { return value >= 0 && (c.op == "less" ? value < limit : value > limit); };
    if (c.field == "extension") {
        const QStringList wanted = listOf(c.text);
        const QString ext = extensionOf(f.name);
        const bool in = wanted.contains(ext) || wanted.contains(normalizedExtension(ext));
        return c.op == "isnot" ? !in : in;
    }
    if (c.field == "name") {
        const QString n = stem(f.name), t = c.text;
        if (t.isEmpty()) return true;
        if (c.op == "starts") return n.startsWith(t, Qt::CaseInsensitive);
        if (c.op == "ends") return n.endsWith(t, Qt::CaseInsensitive);
        if (c.op == "notcontains") return !n.contains(t, Qt::CaseInsensitive);
        return n.contains(t, Qt::CaseInsensitive);
    }
    if (c.field == "size") return compare(double(f.size));
    if (c.field == "modified") {
        if (!f.modified.isValid()) return false;
        const double days = f.modified.secsTo(now) / 86400.0;
        return c.op == "older" ? days > limit : days < limit;
    }
    if (c.field == "resolution") return compare(f.width < 0 ? -1 : qMax(f.width, f.height));
    if (c.field == "duration") return compare(f.duration);
    if (c.field == "codec") {
        QStringList wanted = listOf(c.text);
        if (wanted.contains("h265")) wanted << "hevc";
        bool in = false;
        for (const auto &codec : f.codecs) in = in || wanted.contains(codec.toLower());
        return c.op == "isnot" ? !in : in;
    }
    return false;
}
// Aucune condition : tous les fichiers compatibles.
inline bool matches(const Rule &r, const Facts &f, const QDateTime &now = QDateTime::currentDateTime()) {
    if (r.conditions.isEmpty()) return true;
    for (const auto &c : r.conditions) {
        const bool ok = holds(c, f, now);
        if (r.any && ok) return true;
        if (!r.any && !ok) return false;
    }
    return !r.any;
}

// ----- Commandes (arguments séparés, jamais de shell ; chemins absolus, jamais pris pour une option) -----
struct Streams { QString video, audio; };
enum class Encoder { Copy, Hardware, Software };

inline bool fitsContainer(const QString &format, const QString &codec, bool audio, const QString &webm) {
    if (codec.isEmpty() || format == "mkv") return true;
    if (format == "mp4")
        return audio ? QStringList{"aac", "mp3", "opus", "flac", "ac3", "eac3", "alac"}.contains(codec)
                     : QStringList{"h264", "hevc", "av1", "mpeg4"}.contains(codec);
    // WebM : VP9 ou AV1 selon le choix, son Opus ou Vorbis.
    return audio ? (codec == "opus" || codec == "vorbis") : (webm == "av1" ? codec == "av1" : codec == "vp9");
}
// Une tentative. Copy : chaque flux compatible copié, les autres réencodés (logiciel) ;
// Hardware / Software : vidéo réencodée.
inline QStringList videoArgs(const QString &input, const QString &output, const QString &format, const QString &webm,
                             const Streams &s, Encoder mode, const QString &device = {}) {
    QStringList args{"-hide_banner", "-nostdin", "-y", "-loglevel", "error", "-progress", "pipe:1", "-nostats"};
    const bool copyVideo = mode == Encoder::Copy && fitsContainer(format, s.video, false, webm);
    const bool hw = mode == Encoder::Hardware && !device.isEmpty();
    if (hw) args << "-vaapi_device" << device;
    args << "-i" << input << "-map" << "0:v:0" << "-map" << "0:a?";
    if (format == "mkv") args << "-map" << "0:s?" << "-c:s" << "copy"; else args << "-sn";
    args << "-dn" << "-map_metadata" << "0";
    const QString codec = format == "mp4" ? "h264" : format == "webm" && webm == "vp9" ? "vp9" : "av1";
    if (copyVideo) args << "-c:v" << "copy";
    else if (hw) {
        args << "-vf" << "format=nv12,hwupload";
        if (codec == "h264") args << "-c:v" << "h264_vaapi" << "-rc_mode" << "CQP" << "-qp" << "20";
        else args << "-c:v" << (codec + "_vaapi") << "-rc_mode" << "CQP" << "-global_quality" << (codec == "vp9" ? "90" : "120");
    } else if (codec == "h264") args << "-vf" << "format=yuv420p" << "-c:v" << "libx264" << "-preset" << "medium" << "-crf" << "20";
    else if (codec == "vp9")
        args << "-vf" << "format=yuv420p" << "-c:v" << "libvpx-vp9" << "-b:v" << "0" << "-crf" << "32" << "-deadline" << "good"
             << "-cpu-used" << "4" << "-row-mt" << "1";
    else args << "-vf" << "format=yuv420p" << "-c:v" << "libsvtav1" << "-preset" << "8" << "-crf" << "32";
    if (mode == Encoder::Copy && fitsContainer(format, s.audio, true, webm)) args << "-c:a" << "copy";
    else if (format == "mp4") args << "-c:a" << "aac" << "-b:a" << "192k";
    else args << "-c:a" << "libopus" << "-b:a" << "160k";
    if (format == "mp4") args << "-movflags" << "+faststart";
    return args << "-f" << (format == "mkv" ? "matroska" : format) << output;
}
// Tentatives dans l'ordre : copie des flux compatibles, puis matériel (VA-API), puis logiciel.
inline QList<QStringList> videoAttempts(const QString &input, const QString &output, const QJsonObject &p, const Streams &s,
                                        const QString &device) {
    const QString format = p["format"].toString(), webm = p["codec"].toString();
    QList<QStringList> out;
    if (fitsContainer(format, s.video, false, webm)) out << videoArgs(input, output, format, webm, s, Encoder::Copy);
    if (!device.isEmpty()) out << videoArgs(input, output, format, webm, s, Encoder::Hardware, device);
    out << videoArgs(input, output, format, webm, s, Encoder::Software);
    return out;
}
inline QString audioMatches(const QString &format) {
    if (format == "ogg") return "vorbis";
    if (format == "wav") return "pcm_s16le";
    return format;  // opus, flac, mp3
}
inline QStringList audioArgs(const QString &input, const QString &output, const QJsonObject &p, const QString &codec = {}) {
    const QString f = p["format"].toString();
    const bool high = p["quality"].toString() == "high";
    QStringList args{"-hide_banner", "-nostdin", "-y", "-loglevel", "error", "-progress", "pipe:1", "-nostats",
                     "-i", input, "-vn", "-sn", "-dn", "-map", "0:a:0", "-map_metadata", "0"};
    if (!codec.isEmpty() && codec == audioMatches(f)) args << "-c:a" << "copy";
    else if (f == "opus") args << "-c:a" << "libopus" << "-b:a" << (high ? "192k" : "128k");
    else if (f == "flac") args << "-c:a" << "flac";
    else if (f == "ogg") args << "-c:a" << "libvorbis" << "-q:a" << (high ? "8" : "5");
    else if (f == "mp3") args << "-c:a" << "libmp3lame" << "-q:a" << (high ? "0" : "2");
    else args << "-c:a" << "pcm_s16le";
    return args << "-f" << f << output;
}
// Options d'enregistrement de libvips (suffixe du fichier de sortie).
inline QString vipsSave(const QString &ext) {
    if (ext == "jpg") return "[Q=88,optimize-coding,background=255]";
    if (ext == "webp") return "[Q=85]";
    if (ext == "avif") return "[Q=55]";
    if (ext == "heic") return "[Q=60]";
    if (ext == "png") return "[compression=6]";
    if (ext == "tiff") return "[compression=deflate]";
    return {};
}
// Conversion : orientation appliquée, métadonnées gardées. JPEG : transparence sur fond blanc
// (annoncé dans l'interface).
inline QStringList imageConvertArgs(const QString &input, const QString &output, const QString &ext) {
    return {"autorot", input, output + vipsSave(ext)};
}
// Redimensionnement classique (Lanczos).
inline QStringList imageResizeArgs(const QString &input, const QString &output, const QString &ext, const QJsonObject &p) {
    if (p["mode"].toString() == "scale")
        return {"resize", input, output + vipsSave(ext), QString::number(p["scale"].toInt() / 100.0), "--kernel", "lanczos3"};
    const QString size = !p["ratio"].toBool() ? "force" : p["enlarge"].toBool() ? "both" : "down";
    return {"thumbnail", input, output + vipsSave(ext), QString::number(p["width"].toInt()),
            "--height", QString::number(p["height"].toInt()), "--size", size};
}
// Métadonnées (exiftool, sans réencodage). « personal » : lieu et données identifiantes.
inline QStringList stripArgs(const QString &input, const QString &output, const QString &scope) {
    QStringList args{"-q", "-q", "-m"};
    if (scope == "all") args << "-all=" << "-tagsFromFile" << "@" << "-ColorSpaceTags" << "-Orientation";
    else args << "-gps:all=" << "-xmp-exif:all=" << "-makernotes:all=" << "-XMP-iptcCore:all=" << "-XMP-xmpMM:all="
              << "-SerialNumber=" << "-BodySerialNumber=" << "-LensSerialNumber=" << "-InternalSerialNumber="
              << "-OwnerName=" << "-CameraOwnerName=" << "-Artist=" << "-Creator=" << "-By-line=" << "-ImageUniqueID=";
    return args << "-o" << output << input;
}
// OCR : ocrmypdf ; les pages qui ont déjà du texte ne sont pas retraitées.
inline QStringList ocrArgs(const QString &input, const QString &outputPdf, const QJsonObject &p, bool image) {
    const QString lang = p["lang"].toString() == "both" ? "fra+eng" : p["lang"].toString();
    QStringList args{"-l", lang, "--skip-text", "--output-type", "pdf", "--optimize", "1", "--jobs", "2"};
    if (p["rotate"].toBool()) args << "--rotate-pages";
    if (image) args << "--image-dpi" << "300";
    return args << input << outputPdf;
}
// LibreOffice sans interface, profil à part (réglages de sécurité dans karakuri.cpp).
inline QString officeFilter(const QString &target) {
    static const QHash<QString, QString> f{{"pdf", "pdf"}, {"odt", "odt"}, {"txt", "txt:Text (encoded):UTF8"},
                                           {"docx", "docx:MS Word 2007 XML"}, {"html", "html:XHTML Writer File:UTF8"},
                                           {"ods", "ods"}, {"csv", "csv:Text - txt - csv (StarCalc):44,34,76,1"},
                                           {"xlsx", "xlsx:Calc MS Excel 2007 XML"}, {"odp", "odp"},
                                           {"pptx", "pptx:Impress MS PowerPoint 2007 XML"}};
    return f.value(target);
}
inline QStringList officeArgs(const QString &profile, const QString &input, const QString &outdir, const QString &target) {
    return {"-env:UserInstallation=" + QUrl::fromLocalFile(profile).toString(), "--headless", "--invisible", "--nologo",
            "--nodefault", "--norestore", "--nolockcheck", "--convert-to", officeFilter(target), "--outdir", outdir, input};
}

// ----- Fichier -----
inline QJsonObject toJson(const Rule &r) {
    QJsonObject o{{"folder", r.folder}, {"action", r.action}, {"same", r.same}, {"keep", r.keep}, {"notify", r.notify},
                  {"params", params(r)}, {"any", r.any}};
    if (!r.destination.isEmpty()) o["destination"] = r.destination;
    QJsonArray conditions;
    for (const auto &c : r.conditions)
        conditions << QJsonObject{{"field", c.field}, {"op", c.op}, {"text", c.text}, {"number", c.number}, {"unit", c.unit}};
    o["conditions"] = conditions;
    return o;
}
inline Rule fromJson(const QJsonObject &o) {
    Rule r{o["folder"].toString(), o["action"].toString(), o["same"].toBool(), o["destination"].toString(),
           o["keep"].toBool(true), o["notify"].toBool(true), o["params"].toObject()};
    r.any = o["any"].toBool();
    for (const auto &v : o["conditions"].toArray()) {
        const auto c = v.toObject();
        r.conditions << Condition{c["field"].toString(), c["op"].toString(), c["text"].toString(), c["number"].toDouble(), c["unit"].toString()};
    }
    // Règles de la première version (preview116).
    static const QHash<QString, QPair<QString, QJsonObject>> old{
        {"video-mp4", {"video", {{"format", "mp4"}}}}, {"audio-mp3", {"audio", {{"format", "mp3"}}}},
        {"image-jpeg", {"image-convert", {{"format", "jpeg"}}}},
        {"image-reduce", {"image-resize", {{"format", "jpeg"}, {"mode", "max"}, {"width", 1920}, {"height", 1920}}}},
        {"image-strip", {"image-strip", {{"scope", "all"}}}}};
    if (old.contains(r.action) && !o.contains("params")) { r.params = old[r.action].second; r.action = old[r.action].first; }
    return r;
}
// Vérification d'une règle avant enregistrement ; texte d'erreur affichable, vide si correcte.
inline QString check(const Rule &r) {
    const auto *a = find(r.action);
    if (!a) return "Action inconnue.";
    if (!QDir::isAbsolutePath(r.folder) || QDir::cleanPath(r.folder) == "/") return "Dossier invalide.";
    const QJsonObject p = params(r);
    auto oneOf = [&](const QString &key, const QStringList &values) { return values.contains(p[key].toString()); };
    if (r.action == "move") {
        if (!QDir::isAbsolutePath(r.destination)) return "Choisissez le dossier de destination.";
        const QString from = QDir::cleanPath(r.folder) + "/", to = QDir::cleanPath(r.destination) + "/";
        if (to == from || to.startsWith(from)) return "La destination doit être en dehors du dossier.";
    }
    if (r.action == "video" && (!oneOf("format", {"mp4", "mkv", "webm"}) || !oneOf("codec", {"vp9", "av1"}))) return "Format inconnu.";
    if (r.action == "audio" && (!oneOf("format", {"opus", "flac", "ogg", "mp3", "wav"}) || !oneOf("quality", {"standard", "high"})))
        return "Format inconnu.";
    if (r.action == "image-convert" && !oneOf("format", {"png", "webp", "avif", "jpeg"})) return "Format inconnu.";
    if (r.action == "image-resize") {
        if (!oneOf("method", {"classic", "hq"}) || !oneOf("mode", {"max", "scale"}) || !oneOf("format", {"original", "png", "webp", "avif", "jpeg"}))
            return "Réglage inconnu.";
        const bool hq = p["method"].toString() == "hq";
        if (hq && p["factor"].toInt() != 2 && p["factor"].toInt() != 4) return "Agrandissement ×2 ou ×4 seulement.";
        if (!hq && p["mode"].toString() == "max"
            && (p["width"].toInt() < 16 || p["height"].toInt() < 16 || p["width"].toInt() > 20000 || p["height"].toInt() > 20000))
            return "Dimensions entre 16 et 20 000 pixels.";
        if (!hq && p["mode"].toString() == "scale" && (p["scale"].toInt() < 5 || p["scale"].toInt() > 800))
            return "Échelle entre 5 et 800 %.";
    }
    if (r.action == "image-strip" && !oneOf("scope", {"all", "personal"})) return "Réglage inconnu.";
    if (r.action == "ocr" && (!oneOf("lang", {"fra", "eng", "both"}) || !oneOf("output", {"pdf", "txt"}))) return "Réglage inconnu.";
    if (r.action == "office" && (!oneOf("text", {"pdf", "odt", "txt", "docx", "html"}) || !oneOf("sheet", {"pdf", "ods", "csv", "xlsx"})
                                 || !oneOf("slides", {"pdf", "odp", "pptx"})))
        return "Format inconnu.";
    if (r.action == "archive-extract" && !oneOf("folder", {"auto", "always"})) return "Réglage inconnu.";
    if (r.action == "archive-compress" && !oneOf("format", {"tar.zst", "tar.gz", "zip", "7z"})) return "Format inconnu.";
    if (r.action == "rename") {
        if (!oneOf("date", {"none", "modified", "today"})) return "Réglage inconnu.";
        if (p["prefix"].toString().contains('/') || p["suffix"].toString().contains('/')) return "Le nom ne peut pas contenir « / ».";
        if (p["prefix"].toString().isEmpty() && p["suffix"].toString().isEmpty() && p["date"].toString() == "none" && !p["number"].toBool())
            return "Choisissez au moins un ajout au nom.";
    }
    if (r.action == "sort" && !oneOf("by", {"type", "extension", "year", "month"})) return "Réglage inconnu.";
    if (r.action == "duplicates" && !oneOf("mode", {"report", "move"})) return "Réglage inconnu.";
    if (r.action == "script") {
        if (!QDir::isAbsolutePath(p["script"].toString())) return "Choisissez le script.";
        if (!p["confirmed"].toBool()) return "Confirmez l'exécution du script.";
    }
    static const QStringList fields{"extension", "name", "size", "modified", "resolution", "duration", "codec"};
    for (const auto &c : r.conditions)
        if (!fields.contains(c.field)) return "Condition inconnue.";
    return {};
}
inline QByteArray save(const QList<Rule> &rules) {
    QJsonArray list;
    for (const auto &r : rules) list << toJson(r);
    return QJsonDocument(QJsonObject{{"version", 2}, {"rules", list}}).toJson();
}
inline bool load(const QByteArray &data, QList<Rule> &out) {
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(data, &error);
    const int version = doc.object()["version"].toInt();
    if (error.error != QJsonParseError::NoError || !doc.isObject() || (version != 1 && version != 2)) return false;
    out.clear();
    for (const auto &v : doc.object()["rules"].toArray()) {
        const Rule r = fromJson(v.toObject());
        if (check(r).isEmpty()) out << r;
    }
    return true;
}

}  // namespace Karakuri
