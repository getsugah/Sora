// Karakuri, partie pure : filtres, conditions, noms, dossiers de résultat, commandes, fichier.
#include "karakuricore.h"
#include <QSet>
#include <QTest>

using namespace Karakuri;

static Rule rule(const QString &folder, const QString &action, const QJsonObject &p = {}, bool same = false) {
    Rule r{folder, action, same};
    r.params = p;
    return r;
}

class KarakuriTest : public QObject {
    Q_OBJECT
private slots:
    void filters() {
        const Rule mp4 = rule("/home/a/Vidéos", "video", {{"format", "mp4"}});
        QVERIFY(accepts(mp4, "film.MKV"));
        QVERIFY(!accepts(mp4, "film.mp4"));          // déjà au bon format
        QVERIFY(accepts(rule("/a", "video", {{"format", "webm"}}), "film.mp4"));
        QVERIFY(!accepts(mp4, "film.mkv.part"));     // téléchargement en cours
        QVERIFY(!accepts(mp4, ".film.mkv"));         // caché (dont nos fichiers temporaires)
        QVERIFY(!accepts(mp4, "film.mkv.crdownload"));
        QVERIFY(accepts(rule("/a", "audio", {{"format", "opus"}}), "chanson.flac"));
        QVERIFY(!accepts(rule("/a", "audio", {{"format", "ogg"}}), "chanson.oga"));
        const Rule archive = rule("/home/a/Dépôt", "archive-extract");
        QVERIFY(accepts(archive, "x.tar.gz") && accepts(archive, "x.zip") && accepts(archive, "x.7z"));
        QVERIFY(!accepts(archive, "journal.gz"));      // pas une archive de dossier
        const Rule zip = rule("/a", "archive-compress", {{"format", "zip"}});
        QVERIFY(accepts(zip, "Projet", true) && accepts(zip, "notes.txt") && !accepts(zip, "x.zip"));
        QVERIFY(!accepts(mp4, "Dossier", true));       // dossiers : compression seulement
        Rule move{"/home/a/Dépôt", "move", false, "/mnt/nas"};
        QVERIFY(accepts(move, "n'importe.quoi") && !accepts(move, "x.part"));
        QVERIFY(!accepts(Rule{"/a", "inconnue"}, "x.mkv"));
        const Rule office = rule("/a", "office", {{"text", "odt"}, {"sheet", "xlsx"}});
        QVERIFY(!accepts(office, "lettre.odt") && accepts(office, "lettre.docx") && accepts(office, "comptes.ods"));
        QVERIFY(!accepts(office, "comptes.xlsx") && !accepts(office, "photo.jpg"));
    }
    void parameters() {
        // Valeurs inconnues ou de mauvais type : valeurs par défaut.
        const auto p = params(rule("/a", "image-resize", {{"width", "grand"}, {"height", 800}, {"inconnu", 1}}));
        QCOMPARE(p["width"].toInt(), 1920);
        QCOMPARE(p["height"].toInt(), 800);
        QVERIFY(!p.contains("inconnu"));
        QVERIFY(check(rule("/a", "image-resize", {{"method", "hq"}, {"factor", 3}})).contains("×2 ou ×4"));
        QVERIFY(check(rule("/a", "image-resize", {{"method", "hq"}, {"factor", 4}})).isEmpty());
        QVERIFY(!check(rule("/a", "video", {{"format", "avi"}})).isEmpty());
        QVERIFY(!check(rule("/a", "rename")).isEmpty());  // rien à ajouter au nom
        QVERIFY(check(rule("/a", "rename", {{"prefix", "a/b"}})).contains("/"));
        QVERIFY(check(rule("/a", "script", {{"script", "/home/a/s.sh"}})).contains("Confirmez"));
        QVERIFY(check(rule("/a", "script", {{"script", "/home/a/s.sh"}, {"confirmed", true}})).isEmpty());
        // Catégories : chaque action dans une catégorie connue.
        QSet<QString> ids;
        for (const auto &c : categories()) ids << c.id;
        for (const auto &a : actions()) QVERIFY2(ids.contains(a.category), qPrintable(a.id));
    }
    void conditions() {
        Facts f;
        f.name = "Vacances 2025.MOV";
        f.size = 300 * 1024 * 1024;
        f.modified = QDateTime(QDate(2026, 12, 1), QTime(12, 0));
        f.width = 3840; f.height = 2160; f.duration = 95; f.codecs = {"hevc", "aac"};
        const QDateTime now(QDate(2026, 12, 29), QTime(12, 0));
        Rule r = rule("/a", "video");
        QVERIFY(matches(r, f, now));  // aucune condition : tout
        r.conditions = {{"size", "more", {}, 100, "Mio"}, {"extension", "is", ".mov, mkv"}};
        QVERIFY(matches(r, f, now));
        r.conditions << Condition{"duration", "less", {}, 1, "min"};
        QVERIFY(!matches(r, f, now));     // ET : une condition fausse suffit
        r.any = true;
        QVERIFY(matches(r, f, now));      // OU : une vraie suffit
        r.any = false;
        r.conditions = {{"resolution", "more", {}, 1920}, {"codec", "is", "H265"}, {"name", "starts", "vacances"},
                        {"modified", "newer", {}, 5, "semaines"}};
        QVERIFY(matches(r, f, now));
        r.conditions = {{"modified", "older", {}, 30, "jours"}};
        QVERIFY(!matches(r, f, now));
        r.conditions = {{"codec", "isnot", "h264"}, {"name", "notcontains", "brouillon"}};
        QVERIFY(matches(r, f, now));
        Facts none; none.name = "x.mkv";
        r.conditions = {{"duration", "more", {}, 10, "s"}};
        QVERIFY(!matches(r, none, now));  // mesure absente : condition fausse
        QVERIFY(needsMedia(r) && !needsMedia(rule("/a", "move")) && needsMedia(rule("/a", "image-resize", {{"method", "hq"}})));
    }
    void names() {
        QCOMPARE(extensionOf("Été.Tar.GZ"), QString("tar.gz"));
        QCOMPARE(stem("Été.tar.gz"), QString("Été"));
        QCOMPARE(stem("sans-extension"), QString("sans-extension"));
        QSet<QString> taken{"/d/film.mp4", "/d/film (2).mp4"};
        auto exists = [&](const QString &p) { return taken.contains(p); };
        QCOMPARE(freeName("/d", "film", "mp4", exists), QString("/d/film (3).mp4"));
        QCOMPARE(freeName("/d", "autre", "mp4", exists), QString("/d/autre.mp4"));
        QCOMPARE(freeName("/d", "dossier", "", exists), QString("/d/dossier"));
        QCOMPARE(resultBase(rule("/d", "image-resize", {}, true), "photo.jpg"), QString("photo (redimensionnée)"));
        QCOMPARE(resultBase(rule("/d", "image-resize", {{"format", "webp"}}, true), "photo.jpg"), QString("photo"));
        QCOMPARE(resultBase(rule("/d", "image-resize"), "photo.jpg"), QString("photo"));
        QCOMPARE(resultBase(rule("/d", "ocr", {}, true), "scan.pdf"), QString("scan (texte)"));
        QCOMPARE(outputExtension(rule("/d", "image-strip"), "a.JPEG"), QString("jpg"));
        QCOMPARE(outputExtension(rule("/d", "image-resize"), "a.bmp"), QString("png"));
        QCOMPARE(outputExtension(rule("/d", "image-resize"), "a.heif"), QString("heic"));
        QCOMPARE(outputExtension(rule("/d", "office", {{"sheet", "csv"}}), "a.xlsx"), QString("csv"));
        QCOMPARE(outputExtension(rule("/d", "archive-compress"), "Projet"), QString("tar.zst"));
    }
    void organisation() {
        const QDate d(2026, 12, 29);
        QCOMPARE(renamed({{"prefix", "Vacances "}, {"date", "none"}, {"number", false}}, "IMG_1.jpg", d, d, 1), QString("Vacances IMG_1.jpg"));
        QCOMPARE(renamed({{"suffix", " (scan)"}, {"date", "modified"}, {"number", true}}, "facture.pdf", QDate(2026, 3, 4), d, 7),
                 QString("2026-03-04 facture (scan) 007.pdf"));
        QCOMPARE(renamed({{"date", "today"}}, "sans", d, d, 1), QString("2026-12-29 sans"));
        QCOMPARE(sortFolder({{"by", "type"}}, "a.jpg", "image/jpeg", d), QString("Images"));
        QCOMPARE(sortFolder({{"by", "type"}}, "a.zip", "application/zip", d), QString("Archives"));
        QCOMPARE(sortFolder({{"by", "type"}}, "a.odt", "application/vnd.oasis.opendocument.text", d), QString("Documents"));
        QCOMPARE(sortFolder({{"by", "type"}}, "a.bin", "application/octet-stream", d), QString("Autres"));
        QCOMPARE(sortFolder({{"by", "extension"}}, "a.tar.gz", "", d), QString("TAR.GZ"));
        QCOMPARE(sortFolder({{"by", "extension"}}, "Makefile", "", d), QString("Sans extension"));
        QCOMPARE(sortFolder({{"by", "month"}}, "a", "", QDate(2026, 3, 4)), QString("2026/03"));
        QCOMPARE(sortFolder({{"by", "year"}}, "a", "", QDate(2026, 3, 4)), QString("2026"));
    }
    void folders() {
        QCOMPARE(outputDir(rule("/home/a/Vidéos/", "video")), QString("/home/a/Vidéos/Convertis"));
        QCOMPARE(outputDir(rule("/home/a/Vidéos", "video", {}, true)), QString("/home/a/Vidéos"));
        QCOMPARE(outputDir(Rule{"/home/a/x", "move", false, "/mnt/nas/"}), QString("/mnt/nas"));
        QCOMPARE(outputDir(rule("/home/a/x", "duplicates")), QString("/home/a/x/Doublons"));
        QCOMPARE(outputDir(rule("/home/a/x", "rename")), QString("/home/a/x"));
        QVERIFY(check(Rule{"/home/a/x", "move", false, "/home/a/x/sous"}).contains("en dehors"));
        QVERIFY(check(Rule{"/home/a/x", "move", false, "/home/a/x"}).contains("en dehors"));
        QVERIFY(check(Rule{"/home/a/x", "move", false, "/home/a/xy"}).isEmpty());
        QVERIFY(!check(Rule{"/home/a/x", "move"}).isEmpty());
        QVERIFY(!check(rule("relatif", "video")).isEmpty());
        QVERIFY(!check(rule("/", "video")).isEmpty());
    }
    void commands() {
        const QJsonObject mp4{{"format", "mp4"}, {"codec", "vp9"}};
        // H.264 + AAC vers MP4 : copie seule.
        auto tries = videoAttempts("/a/in.mkv", "/a/.k/out.mp4", mp4, {"h264", "aac"}, "/dev/dri/renderD128");
        QCOMPARE(tries.size(), 3);
        QVERIFY(tries[0].contains("copy") && !tries[0].contains("libx264") && tries[0].last() == "/a/.k/out.mp4");
        QVERIFY(tries[1].contains("h264_vaapi") && tries[1].contains("/dev/dri/renderD128"));
        QVERIFY(tries[2].contains("libx264") && tries[2].contains("aac"));
        // VP9 + Opus vers WebM VP9 : copie ; H.264 vers WebM : réencodage seulement.
        const QJsonObject webm{{"format", "webm"}, {"codec", "vp9"}};
        QVERIFY(videoAttempts("/i.mkv", "/o.webm", webm, {"vp9", "opus"}, {}).first().contains("copy"));
        tries = videoAttempts("/i.mp4", "/o.webm", webm, {"h264", "aac"}, {});
        QCOMPARE(tries.size(), 1);
        QVERIFY(tries[0].contains("libvpx-vp9") && tries[0].contains("libopus") && tries[0].contains("webm"));
        tries = videoAttempts("/i.mp4", "/o.webm", {{"format", "webm"}, {"codec", "av1"}}, {"h264", "aac"}, "/dev/dri/renderD128");
        QVERIFY(tries[0].contains("av1_vaapi") && tries[1].contains("libsvtav1"));
        // Vidéo compatible, son non : vidéo copiée, son réencodé.
        const auto mixed = videoArgs("/i.mkv", "/o.mp4", "mp4", "vp9", {"h264", "vorbis"}, Encoder::Copy);
        QVERIFY(mixed.join(' ').contains("-c:v copy") && mixed.join(' ').contains("-c:a aac"));
        QVERIFY(videoArgs("/i.mov", "/o.mkv", "mkv", "", {"prores", "pcm_s24le"}, Encoder::Copy).contains("matroska"));
        // Son : copie si le codec est déjà le bon.
        QVERIFY(audioArgs("/a.webm", "/a.opus", {{"format", "opus"}, {"quality", "standard"}}, "opus").join(' ').contains("-c:a copy"));
        QVERIFY(audioArgs("/a.mkv", "/a.mp3", {{"format", "mp3"}, {"quality", "high"}}, "aac").join(' ').contains("libmp3lame -q:a 0"));
        QVERIFY(audioArgs("/a.mkv", "/a.ogg", {{"format", "ogg"}, {"quality", "standard"}}).contains("libvorbis"));
        // Images : options d'enregistrement libvips, transparence JPEG sur blanc.
        QCOMPARE(imageConvertArgs("/i.png", "/o.jpg", "jpg").last(), QString("/o.jpg[Q=88,optimize-coding,background=255]"));
        const auto resize = imageResizeArgs("/i.jpg", "/o.jpg", "jpg", params(rule("/a", "image-resize")));
        QVERIFY(resize.first() == "thumbnail" && resize.contains("down") && resize.contains("1920"));
        QVERIFY(imageResizeArgs("/i", "/o.png", "png", params(rule("/a", "image-resize", {{"mode", "scale"}, {"scale", 200}}))).contains("2"));
        QVERIFY(stripArgs("/i.jpg", "/o.jpg", "all").contains("-ColorSpaceTags") && stripArgs("/i", "/o", "personal").contains("-gps:all="));
        QVERIFY(ocrArgs("/s.pdf", "/o.pdf", params(rule("/a", "ocr", {{"lang", "both"}})), false).join(' ').contains("-l fra+eng --skip-text"));
        const auto lo = officeArgs("/p", "/a/lettre.docx", "/a/.k", "csv");
        QVERIFY(lo.first() == "-env:UserInstallation=file:///p" && lo.contains("--headless") && lo.last() == "/a/lettre.docx");
        QVERIFY(lo.contains("csv:Text - txt - csv (StarCalc):44,34,76,1"));
    }
    void file() {
        QList<Rule> out;
        QVERIFY(!load("", out) && !load("{ abîmé", out) && !load(R"({"version": 3, "rules": []})", out));
        Rule first = rule("/home/a/Vidéos « x » \\ é", "video", {{"format", "webm"}}, true);
        first.keep = false; first.notify = false;
        first.conditions = {{"size", "more", {}, 10, "Mio"}};
        first.any = true;
        const QList<Rule> rules{first, Rule{"/home/a/Dépôt", "move", false, "/mnt/nas"}};
        QVERIFY(load(save(rules), out));
        QCOMPARE(out.size(), 2);
        QCOMPARE(out[0].folder, rules[0].folder);
        QVERIFY(out[0].same && !out[0].keep && !out[0].notify && out[0].any);
        QCOMPARE(param(out[0], "format"), QString("webm"));
        QCOMPARE(out[0].conditions.size(), 1);
        QCOMPARE(out[0].conditions[0].unit, QString("Mio"));
        QCOMPARE(out[1].destination, QString("/mnt/nas"));
        // Fichier de la première version : règles reprises sous leur nouveau nom.
        QVERIFY(load(R"({"version":1,"rules":[{"folder":"/a","action":"rien"},{"folder":"/b","action":"audio-mp3"},
                         {"folder":"/c","action":"image-reduce","same":true},{"folder":"/d","action":"video-mp4"}]})", out));
        QCOMPARE(out.size(), 3);
        QVERIFY(out[0].keep && out[0].notify);  // valeurs par défaut
        QCOMPARE(out[0].action, QString("audio"));
        QCOMPARE(param(out[0], "format"), QString("mp3"));
        QCOMPARE(out[1].action, QString("image-resize"));
        QCOMPARE(outputExtension(out[1], "x.png"), QString("jpg"));
        QCOMPARE(params(out[1])["width"].toInt(), 1920);
        QCOMPARE(param(out[2], "format"), QString("mp4"));
    }
};

QTEST_GUILESS_MAIN(KarakuriTest)
#include "karakuri-test.moc"
