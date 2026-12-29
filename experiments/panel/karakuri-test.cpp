// Karakuri, partie pure : filtres, noms, dossiers de résultat, commandes, fichier.
#include "karakuricore.h"
#include <QSet>
#include <QTest>

using namespace Karakuri;

class KarakuriTest : public QObject {
    Q_OBJECT
private slots:
    void filters() {
        Rule video{"/home/a/Vidéos", "video-mp4"};
        QVERIFY(accepts(video, "film.MKV"));
        QVERIFY(!accepts(video, "film.mp4"));          // déjà au bon format
        QVERIFY(!accepts(video, "film.mkv.part"));     // téléchargement en cours
        QVERIFY(!accepts(video, ".film.mkv"));         // caché (dont nos fichiers temporaires)
        QVERIFY(!accepts(video, "film.mkv.crdownload"));
        Rule archive{"/home/a/Dépôt", "archive-extract"};
        QVERIFY(accepts(archive, "x.tar.gz") && accepts(archive, "x.zip") && accepts(archive, "x.7z"));
        QVERIFY(!accepts(archive, "journal.gz"));      // pas une archive de dossier
        Rule move{"/home/a/Dépôt", "move", false, "/mnt/nas"};
        QVERIFY(accepts(move, "n'importe.quoi") && !accepts(move, "x.part"));
        QVERIFY(!accepts(Rule{"/a", "inconnue"}, "x.mkv"));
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
        Rule same{"/d", "image-reduce", true};
        QCOMPARE(resultBase(same, "photo.jpg"), QString("photo (réduite)"));
        QCOMPARE(resultBase(Rule{"/d", "image-reduce"}, "photo.jpg"), QString("photo"));
        QCOMPARE(outputExtension(Rule{"/d", "image-strip"}, "a.JPEG"), QString("jpg"));
        QCOMPARE(outputExtension(Rule{"/d", "image-strip"}, "a.png"), QString("png"));
    }
    void folders() {
        QCOMPARE(outputDir(Rule{"/home/a/Vidéos/", "video-mp4"}), QString("/home/a/Vidéos/Convertis"));
        QCOMPARE(outputDir(Rule{"/home/a/Vidéos", "video-mp4", true}), QString("/home/a/Vidéos"));
        QCOMPARE(outputDir(Rule{"/home/a/x", "move", false, "/mnt/nas/"}), QString("/mnt/nas"));
        QVERIFY(check(Rule{"/home/a/x", "move", false, "/home/a/x/sous"}).contains("en dehors"));
        QVERIFY(check(Rule{"/home/a/x", "move", false, "/home/a/x"}).contains("en dehors"));
        QVERIFY(check(Rule{"/home/a/x", "move", false, "/home/a/xy"}).isEmpty());
        QVERIFY(!check(Rule{"/home/a/x", "move"}).isEmpty());
        QVERIFY(!check(Rule{"relatif", "video-mp4"}).isEmpty());
        QVERIFY(!check(Rule{"/", "video-mp4"}).isEmpty());
    }
    void commands() {
        const auto remux = videoArgs("/a/in.mkv", "/a/.k.mp4", Video::Remux);
        QVERIFY(remux.contains("copy") && remux.last() == "/a/.k.mp4" && !remux.contains("libx264"));
        const auto soft = videoArgs("/a/in.mkv", "/o.mp4", Video::Software);
        QVERIFY(soft.contains("libx264") && soft.contains("aac"));
        const auto hw = videoArgs("/a/in.mkv", "/o.mp4", Video::Vaapi, "/dev/dri/renderD128");
        QVERIFY(hw.contains("h264_vaapi") && hw.contains("/dev/dri/renderD128"));
        // Nom commençant par un tiret : jamais pris pour une option.
        QCOMPARE(extractCommand("/d/-x.zip", "/d/.t").second.mid(4), QStringList({"--", "/d/-x.zip"}));
        QCOMPARE(extractCommand("/d/x.tar.xz", "/d/.t").first, QString("tar"));
        QVERIFY(audioArgs("/a.mkv", "/a.mp3").contains("libmp3lame"));
    }
    void file() {
        QList<Rule> out;
        QVERIFY(!load("", out) && !load("{ abîmé", out) && !load(R"({"version": 2, "rules": []})", out));
        const QList<Rule> rules{{"/home/a/Vidéos « x » \\ é", "video-mp4", true, {}, false, false},
                                {"/home/a/Dépôt", "move", false, "/mnt/nas"}};
        QVERIFY(load(save(rules), out));
        QCOMPARE(out.size(), 2);
        QCOMPARE(out[0].folder, rules[0].folder);
        QVERIFY(out[0].same && !out[0].keep && !out[0].notify);
        QCOMPARE(out[1].destination, QString("/mnt/nas"));
        // Règle invalide dans le fichier : ignorée, les autres gardées.
        QVERIFY(load(R"({"version":1,"rules":[{"folder":"/a","action":"rien"},{"folder":"/b","action":"audio-mp3"}]})", out));
        QCOMPARE(out.size(), 1);
        QVERIFY(out[0].keep && out[0].notify);  // valeurs par défaut
    }
};

QTEST_GUILESS_MAIN(KarakuriTest)
#include "karakuri-test.moc"
