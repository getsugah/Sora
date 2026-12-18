// Contrôles de Tsutsumi hors écran (QT_QPA_PLATFORM=offscreen).
#include "tsutsumi.h"
#include "../common/sorathemeqml.h"
#include <QDirIterator>
#include <QProcess>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <archive.h>
#include <archive_entry.h>

namespace {
void write(const QString &path, const QByteArray &data) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}
QByteArray read(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<absent>");
}
// Arborescence relative → contenu, pour comparer avant/après.
QMap<QString, QByteArray> tree(const QString &root) {
    QMap<QString, QByteArray> out;
    QDirIterator it(root, QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        out[p.mid(root.size() + 1)] = it.fileInfo().isSymLink() ? "-> " + it.fileInfo().readSymLink().toUtf8()
                                    : it.fileInfo().isDir() ? QByteArray("<dossier>") : read(p);
    }
    return out;
}
// Archive tar écrite à la main, entrées piégées comprises.
struct RawEntry { QByteArray name; QByteArray data; QByteArray symlink; };
void handTar(const QString &path, const QList<RawEntry> &entries) {
    struct archive *w = archive_write_new();
    archive_write_set_format_pax_restricted(w);
    archive_write_open_filename(w, QFile::encodeName(path).constData());
    for (const auto &e : entries) {
        struct archive_entry *x = archive_entry_new();
        archive_entry_set_pathname(x, e.name.constData());
        if (!e.symlink.isEmpty()) {
            archive_entry_set_filetype(x, AE_IFLNK);
            archive_entry_set_symlink(x, e.symlink.constData());
            archive_entry_set_perm(x, 0777);
        } else {
            archive_entry_set_filetype(x, AE_IFREG);
            archive_entry_set_perm(x, 06755);   // setuid : doit disparaître à l'extraction
            archive_entry_set_size(x, e.data.size());
        }
        archive_write_header(w, x);
        if (e.symlink.isEmpty()) archive_write_data(w, e.data.constData(), size_t(e.data.size()));
        archive_entry_free(x);
    }
    archive_write_close(w);
    archive_write_free(w);
}
}

class TsutsumiTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString src;   // dossier d'origine : « Été 2025 » (un dossier racine) et deux fichiers libres

private slots:
    void initTestCase() {
        QVERIFY(dir.isValid());
        qputenv("XDG_CACHE_HOME", (dir.path() + "/cache").toUtf8());
        src = dir.path() + "/src";
        write(src + "/Été 2025/ça va.txt", "bonjour\n");
        write(src + "/Été 2025/photos/plage.jpg", QByteArray(300000, 'x'));
        write(src + "/Été 2025/.caché", "secret");
        QDir().mkpath(src + "/Été 2025/vide");
        QVERIFY(QFile::link("ça va.txt", src + "/Été 2025/lien"));
        write(src + "/notes.md", "# notes\n");
        write(src + "/image.png", "png");
    }

    void names() {
        QCOMPARE(Archive::baseName("/a/photos.tar.gz"), QString("photos"));
        QCOMPARE(Archive::baseName("notes.txt.gz"), QString("notes.txt"));
        QCOMPARE(Archive::baseName("Archive.ZIP"), QString("Archive"));
        QVERIFY(Archive::isArchive(dir.path()) == false);
        write(dir.path() + "/names/rapport.pdf", "x");
        write(dir.path() + "/names/photos.tar.gz", "x");
        QCOMPARE(Archive::freeName(dir.path() + "/names", "rapport.pdf"), QString("rapport (2).pdf"));
        QCOMPARE(Archive::freeName(dir.path() + "/names", "photos.tar.gz"), QString("photos (2).tar.gz"));
        QCOMPARE(Archive::freeName(dir.path() + "/names", "autre"), QString("autre"));
    }

    // Aller-retour dans chaque format : contenu, accents, fichier caché, dossier vide, lien.
    void roundTrip_data() {
        QTest::addColumn<QString>("format");
        for (const auto &f : Archive::formats()) QTest::newRow(f.toUtf8()) << f;
    }
    void roundTrip() {
        QFETCH(QString, format);
        if (format == "7z" && Archive::sevenZip().isEmpty()) QSKIP("7-Zip absent");
        const QString out = dir.path() + "/rt-" + format;
        QDir().mkpath(out);
        const QString file = out + "/Été 2025." + format;
        auto r = Archive::create({src + "/Été 2025"}, file, format, {});
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QVERIFY(QFileInfo(file).size() > 0 && !QFileInfo::exists(file + ".part"));
        const auto listing = Archive::list(file);
        QVERIFY2(listing.error.isEmpty(), qPrintable(listing.error));
        QStringList paths;
        for (const auto &e : listing.entries) paths << e.path;
        QVERIFY2(paths.contains("Été 2025/photos/plage.jpg") && paths.contains("Été 2025/ça va.txt")
                 && paths.contains("Été 2025/vide"), qPrintable(paths.join(", ")));
        // 7-Zip compte aussi le texte du lien symbolique (10 octets).
        QCOMPARE(listing.total, qint64(300000 + 8 + 6) + (format == "7z" ? 10 : 0));
        // Un seul dossier racine : extrait tel quel à côté, puis « (2) » la seconde fois.
        QDir(out).rename("Été 2025." + format, "a." + format);
        const QString archive = out + "/a." + format;
        r = Archive::extractHere(archive, {}, false);
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.created, QStringList{"Été 2025"});
        auto expected = tree(src + "/Été 2025");
        QCOMPARE(tree(out + "/Été 2025"), expected);
        r = Archive::extractHere(archive, {}, false);
        QCOMPARE(r.created, QStringList{"Été 2025 (2)"});
        QCOMPARE(tree(out + "/Été 2025 (2)"), expected);
        // « Extraire dans un dossier » : toujours un dossier au nom de l'archive.
        r = Archive::extractHere(archive, {}, true);
        QCOMPARE(r.created, QStringList{"a"});
        QCOMPARE(read(out + "/a/Été 2025/ça va.txt"), QByteArray("bonjour\n"));
    }

    // Plusieurs éléments à la racine : un dossier au nom de l'archive, rien d'éparpillé.
    void severalRoots() {
        const QString out = dir.path() + "/multi";
        QDir().mkpath(out);
        auto r = Archive::create({src + "/notes.md", src + "/image.png"}, out + "/lot.tar.xz", "tar.xz", {});
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        r = Archive::extractHere(out + "/lot.tar.xz", {}, false);
        QCOMPARE(r.created, QStringList{"lot"});
        QCOMPARE(read(out + "/lot/notes.md"), QByteArray("# notes\n"));
        QCOMPARE(QDir(out).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size(), 2);
        // Erreur de mélange de dossiers refusée.
        r = Archive::create({src + "/notes.md", src + "/Été 2025/ça va.txt"}, out + "/x.zip", "zip", {});
        QVERIFY(!r.error.isEmpty());
    }

    // Sélection depuis un sous-dossier : chemins relatifs à ce dossier, sans écraser.
    void selection() {
        const QString out = dir.path() + "/sel";
        QDir().mkpath(out + "/dest");
        QVERIFY(Archive::create({src + "/Été 2025"}, out + "/a.zip", "zip", {}).error.isEmpty());
        write(out + "/dest/ça va.txt", "déjà là");
        auto r = Archive::extract(out + "/a.zip", out + "/dest", {"Été 2025/ça va.txt", "Été 2025/photos"}, "Été 2025/", {});
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(read(out + "/dest/ça va.txt"), QByteArray("déjà là"));
        QCOMPARE(read(out + "/dest/ça va (2).txt"), QByteArray("bonjour\n"));
        QCOMPARE(QFileInfo(out + "/dest/photos/plage.jpg").size(), qint64(300000));
        QVERIFY(!QFileInfo::exists(out + "/dest/.caché"));
    }

    // Fichier compressé seul : le fichier d'origine, pas « data ».
    void singleCompressedFile() {
        const QString out = dir.path() + "/gz";
        write(out + "/journal.txt", "ligne\n");
        QCOMPARE(QProcess::execute("gzip", {"-k", out + "/journal.txt"}), 0);
        QFile::remove(out + "/journal.txt");
        QVERIFY(Archive::isArchive(out + "/journal.txt.gz"));
        const auto r = Archive::extractHere(out + "/journal.txt.gz", {}, false);
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.created, QStringList{"journal.txt"});
        QCOMPARE(read(out + "/journal.txt"), QByteArray("ligne\n"));
    }

    void passwords_data() {
        QTest::addColumn<QString>("format");
        QTest::newRow("zip") << "zip";
        QTest::newRow("7z") << "7z";
    }
    void passwords() {
        QFETCH(QString, format);
        if (format == "7z" && Archive::sevenZip().isEmpty()) QSKIP("7-Zip absent");
        const QString out = dir.path() + "/pw-" + format;
        QDir().mkpath(out);
        const QString file = out + "/s." + format;
        QVERIFY(Archive::create({src + "/notes.md"}, file, format, "sésame").error.isEmpty());
        QVERIFY(!read(file).contains("# notes"));
        auto r = Archive::extractHere(file, {}, false);
        QVERIFY(r.needsPassword && r.error.isEmpty() && r.created.isEmpty());
        r = Archive::extractHere(file, "faux", false);
        QVERIFY(r.needsPassword);
        QCOMPARE(QDir(out).entryList(QDir::AllEntries | QDir::NoDotAndDotDot), QStringList{"s." + format});
        r = Archive::extractHere(file, "sésame", false);
        QVERIFY2(r.error.isEmpty() && !r.needsPassword, qPrintable(r.error));
        QCOMPARE(read(out + "/notes.md"), QByteArray("# notes\n"));
        // 7z : noms chiffrés aussi, la liste elle-même demande le mot de passe.
        if (format == "7z") QVERIFY(Archive::list(file).needsPassword);
        else QVERIFY(Archive::list(file).entries.first().encrypted);
    }

    // Archives piégées : rien ne sort de la destination.
    void hostile() {
        const QString out = dir.path() + "/hostile";
        QDir().mkpath(out + "/dehors");
        handTar(out + "/piege.tar", {{"../evade.txt", "x", {}}, {"/etc-faux/abs.txt", "abs", {}},
                                     {"ok/../../evade2.txt", "x", {}}, {"bon.txt", "bon", {}}});
        auto r = Archive::extractHere(out + "/piege.tar", {}, false);
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QVERIFY(!QFileInfo::exists(dir.path() + "/evade.txt") && !QFileInfo::exists(dir.path() + "/evade2.txt")
                && !QFileInfo::exists("/etc-faux"));
        QCOMPARE(read(out + "/piege/bon.txt"), QByteArray("bon"));
        QCOMPARE(read(out + "/piege/etc-faux/abs.txt"), QByteArray("abs"));
        struct stat st;
        QVERIFY(stat(QFile::encodeName(out + "/piege/bon.txt").constData(), &st) == 0 && !(st.st_mode & (S_ISUID | S_ISGID)));
        // Lien vers l'extérieur puis écriture à travers : refusé, rien de créé.
        handTar(out + "/lien.tar", {{"a/sortie", {}, (out + "/dehors").toUtf8()}, {"a/sortie/pwn.txt", "pwn", {}}});
        r = Archive::extractHere(out + "/lien.tar", {}, false);
        QVERIFY(!r.error.isEmpty());
        QVERIFY(!QFileInfo::exists(out + "/dehors/pwn.txt"));
        QVERIFY(!QFileInfo::exists(out + "/a"));
    }

    // Annulation : ni archive partielle ni dossier à moitié extrait.
    void cancel() {
        const QString out = dir.path() + "/cancel";
        write(out + "/gros/data.bin", QByteArray(8 << 20, 'z'));
        std::atomic_bool stop{false};
        Archive::Control c;
        c.cancel = &stop;
        c.progress = [&](qint64 done, qint64) { if (done > (1 << 20)) stop = true; };
        auto r = Archive::create({out + "/gros"}, out + "/gros.tar.gz", "tar.gz", {}, c);
        QVERIFY(r.cancelled);
        QVERIFY(!QFileInfo::exists(out + "/gros.tar.gz") && !QFileInfo::exists(out + "/gros.tar.gz.part"));
        QVERIFY(Archive::create({out + "/gros"}, out + "/gros.zip", "zip", {}).error.isEmpty());
        QDir(out + "/gros").removeRecursively();
        stop = false;
        r = Archive::extractHere(out + "/gros.zip", {}, false, c);
        QVERIFY(r.cancelled);
        QCOMPARE(QDir(out).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden), QStringList{"gros.zip"});
    }

    void damaged() {
        const QString out = dir.path() + "/abime";
        write(out + "/faux.zip", "ceci n'est pas une archive");
        auto listing = Archive::list(out + "/faux.zip");
        QVERIFY(!listing.error.isEmpty());
        QVERIFY(Archive::create({src + "/Été 2025"}, out + "/coupe.tar.gz", "tar.gz", {}).error.isEmpty());
        QFile f(out + "/coupe.tar.gz");
        QVERIFY(f.resize(f.size() / 2));
        const auto r = Archive::extractHere(out + "/coupe.tar.gz", {}, false);
        QVERIFY(!r.error.isEmpty());
        QCOMPARE(QDir(out).entryList(QDir::AllEntries | QDir::NoDotAndDotDot), QStringList({"coupe.tar.gz", "faux.zip"}));
    }

    // Interface : parcourir une archive, entrer dans un dossier.
    void interface() {
        const QString out = dir.path() + "/ui";
        QDir().mkpath(out);
        QVERIFY(Archive::create({src + "/Été 2025"}, out + "/a.zip", "zip", {}).error.isEmpty());
        Tsutsumi t("browse", {out + "/a.zip"});
        QQuickView view;
        view.engine()->addImportPath(SORA_UI_DIR);
        SoraTheme theme;
        attachSoraTheme(view.engine(), &theme);
        view.rootContext()->setContextProperty("tsutsumi", &t);
        view.rootContext()->setContextProperty("testFlags", QString());
        view.setSource(QUrl::fromLocalFile(TSUTSUMI_SOURCE_DIR "/Tsutsumi.qml"));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.resize(900, 600);
        view.show();
        QSignalSpy spy(&t, &Tsutsumi::folderChanged);
        t.open(out + "/a.zip");
        QVERIFY(spy.wait(5000));
        QCOMPARE(t.property("entries").toList().size(), 1);
        t.cd("Été 2025");
        QStringList names;
        for (const auto &e : t.property("entries").toList()) names << e.toMap()["name"].toString();
        QCOMPARE(names.mid(0, 2), QStringList({"photos", "vide"}));
        QCOMPARE(QSet<QString>(names.begin() + 2, names.end()), QSet<QString>({".caché", "ça va.txt", "lien"}));
        QVERIFY(t.property("summary").toString().startsWith("4 fichiers"));
        QSignalSpy finished(&t, &Tsutsumi::finished);
        QDir().mkpath(out + "/dest");
        t.extract({"Été 2025/ça va.txt"}, out + "/dest");
        QVERIFY(finished.wait(5000));
        QCOMPARE(read(out + "/dest/ça va.txt"), QByteArray("bonjour\n"));
    }
};

QTEST_MAIN(TsutsumiTest)
#include "tsutsumi-test.moc"
