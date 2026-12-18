// Contrôles de Kagami hors écran (QT_QPA_PLATFORM=offscreen).
#include "kagami.h"
#include "../common/sorathemeqml.h"
#include <exiv2/exiv2.hpp>
#include <QDirIterator>
#include <QImageReader>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

namespace {
QImage pattern(int w, int h) {
    QImage image(w, h, QImage::Format_RGB32);
    image.fill(Qt::white);
    for (int y = 0; y < h / 2; ++y)
        for (int x = 0; x < w / 2; ++x) image.setPixel(x, y, qRgb(200, 0, 0));  // quart haut-gauche rouge
    return image;
}
void setExif(const QString &path, const std::function<void(Exiv2::ExifData &)> &fill) {
    auto image = Exiv2::ImageFactory::open(QFile::encodeName(path).toStdString());
    image->readMetadata();
    fill(image->exifData());
    image->writeMetadata();
}
QSize shown(const QString &path) {
    QImageReader reader(path);
    reader.setAutoTransform(true);
    return reader.read().size();
}
}

class KagamiTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;

private slots:
    void initTestCase() {
        QVERIFY(dir.isValid());
        qputenv("XDG_CACHE_HOME", dir.filePath("cache").toUtf8());
        qputenv("XDG_DATA_HOME", dir.filePath("data").toUtf8());
        QDir().mkpath(dir.filePath("data"));
        // Dossier personnel de test : la corbeille utilisée est celle de XDG_DATA_HOME
        // (même volume), jamais la vraie corbeille.
        qputenv("HOME", dir.path().toUtf8());
        qputenv("XDG_CONFIG_HOME", dir.filePath("config").toUtf8());
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

    void orientationTables() {
        for (int o = 1; o <= 8; ++o) {
            int v = o;
            for (int k = 0; k < 4; ++k) v = Photos::composeOrientation(v, true);
            QCOMPARE(v, o);  // quatre quarts de tour : retour au départ
            QCOMPARE(Photos::composeOrientation(Photos::composeOrientation(o, true), false), o);
        }
        QCOMPARE(Photos::composeOrientation(1, true), 6);
        QCOMPARE(Photos::composeOrientation(1, false), 8);
    }

    // JPEG : seule la balise change, les pixels stockés restent identiques.
    void rotateJpegLossless() {
        const QString path = dir.filePath("photo.jpg");
        QVERIFY(pattern(80, 40).save(path, "jpg", 90));
        QImageReader raw(path);
        raw.setAutoTransform(false);
        const QImage before = raw.read();
        QCOMPARE(Photos::rotate(path, true), QString());
        QCOMPARE(Photos::readMetadata(path).orientation, 6);
        QCOMPARE(shown(path), QSize(40, 80));
        QImageReader again(path);
        again.setAutoTransform(false);
        QCOMPARE(again.read(), before);
        QCOMPARE(Photos::rotate(path, false), QString());
        QCOMPARE(Photos::readMetadata(path).orientation, 1);
        QCOMPARE(shown(path), QSize(80, 40));
    }

    void rotatePngAndRefusals() {
        const QString png = dir.filePath("plan.png");
        QVERIFY(pattern(80, 40).save(png));
        QCOMPARE(Photos::rotate(png, true), QString());
        const QImage turned(png);
        QCOMPARE(turned.size(), QSize(40, 80));
        QCOMPARE(QColor(turned.pixel(35, 5)), QColor(200, 0, 0));   // le rouge passe en haut à droite
        QCOMPARE(QColor(turned.pixel(5, 5)), QColor(Qt::white));
        const QString webp = dir.filePath("photo.webp");
        QVERIFY(pattern(20, 10).save(webp));
        QVERIFY(Photos::rotate(webp, true).contains("WEBP"));
    }

    void metadata() {
        const QString path = dir.filePath("exif.jpg");
        QVERIFY(pattern(64, 48).save(path, "jpg"));
        setExif(path, [](Exiv2::ExifData &exif) {
            exif["Exif.Image.Make"] = "Canon";
            exif["Exif.Image.Model"] = "Canon EOS 80D";
            exif["Exif.Photo.DateTimeOriginal"] = "2024:07:14 18:42:05";
            exif["Exif.Photo.FNumber"] = Exiv2::URational(18, 10);
            exif["Exif.Photo.ExposureTime"] = Exiv2::URational(1, 250);
            exif["Exif.Photo.ISOSpeedRatings"] = uint16_t(200);
            exif["Exif.Photo.FocalLength"] = Exiv2::URational(35, 1);
            exif["Exif.Photo.LensModel"] = "EF-S 18-135mm";
        });
        const auto m = Photos::readMetadata(path);
        QCOMPARE(m.taken, QDateTime(QDate(2024, 7, 14), QTime(18, 42, 5)));
        QCOMPARE(m.camera, QString("Canon EOS 80D"));
        QCOMPARE(m.aperture, QString("f/1,8"));
        QCOMPARE(m.exposure, QString("1/250 s"));
        QCOMPARE(m.iso, QString("ISO 200"));
        QCOMPARE(m.focal, QString("35 mm"));
        Photos::PhotoModel model;
        Kagami kagami(&model);
        const auto rows = kagami.details(path);
        QStringList text;
        for (const auto &row : rows) text << row.toMap().value("label").toString() + "=" + row.toMap().value("value").toString();
        QVERIFY2(text.contains("Prise de vue=Dimanche 14 juillet 2024 à 18:42"), qPrintable(text.join(" | ")));
        QVERIFY(text.contains("Dimensions=64 × 48 · 0,0 Mpx"));
        QVERIFY(text.contains("Réglages=f/1,8 · 1/250 s · ISO 200 · 35 mm"));
        QVERIFY(Photos::readMetadata(dir.filePath("plan.png")).camera.isEmpty());  // sans EXIF : rien
    }

    void thumbnails() {
        const QString path = dir.filePath("grande.jpg");
        QVERIFY(pattern(1200, 600).save(path, "jpg"));
        setExif(path, [](Exiv2::ExifData &exif) { exif["Exif.Image.Orientation"] = uint16_t(6); });
        const QImage thumb = Photos::thumbnail(path, 256);
        QCOMPARE(thumb.size(), QSize(128, 256));  // orientation appliquée
        const QString cached = Photos::thumbnailPath(path, 256);
        QVERIFY(cached.startsWith(dir.filePath("cache/thumbnails/large/")));
        QImage stored(cached, "png");
        QCOMPARE(stored.text("Thumb::URI"), QUrl::fromLocalFile(path).toString());
        QCOMPARE(stored.text("Thumb::MTime"), QString::number(QFileInfo(path).lastModified().toSecsSinceEpoch()));
        QCOMPARE(QFileInfo(cached).permissions() & (QFile::ReadGroup | QFile::ReadOther), QFileDevice::Permissions());
        // Deuxième demande : lue depuis le cache. Preuve : une miniature marquée (verte) placée
        // dans le cache avec les mêmes textes est celle qui revient.
        QImage marked(128, 256, QImage::Format_RGB32);
        marked.fill(Qt::green);
        for (const QString &key : stored.textKeys()) marked.setText(key, stored.text(key));
        QVERIFY(marked.save(cached, "png"));
        QCOMPARE(QColor(Photos::thumbnail(path, 256).pixel(5, 5)), QColor(Qt::green));
        // Photo modifiée (rotation) : miniature refaite.
        QTest::qWait(1100);
        QCOMPARE(Photos::rotate(path, false), QString());
        QCOMPARE(Photos::thumbnail(path, 256).size(), QSize(256, 128));
        QCOMPARE(Photos::thumbnail(path, 100).size(), QSize(128, 64));  // taille « normal »
    }

    void model() {
        QTemporaryDir folder(dir.filePath("dossier-XXXXXX"));
        for (const QString name : {"img10.png", "img2.png", "B.JPG"}) QVERIFY(pattern(8, 8).save(folder.filePath(name), name.endsWith("JPG") ? "jpg" : "png"));
        QFile notes(folder.filePath("notes.txt"));
        QVERIFY(notes.open(QIODevice::WriteOnly));
        notes.close();
        Photos::PhotoModel model;
        model.setFolder(folder.path());
        QCOMPARE(model.rowCount(), 3);
        QCOMPARE(QFileInfo(model.path(0)).fileName(), QString("B.JPG"));
        QCOMPARE(QFileInfo(model.path(1)).fileName(), QString("img2.png"));   // ordre naturel
        QCOMPARE(QFileInfo(model.path(2)).fileName(), QString("img10.png"));
        {
            QFile f(folder.filePath("img10.png"));
            QVERIFY(f.open(QIODevice::ReadWrite));
            QVERIFY(f.setFileTime(QDateTime::currentDateTime().addDays(1), QFileDevice::FileModificationTime));
        }
        model.setFolder(folder.path());
        model.setSort("date");
        QCOMPARE(QFileInfo(model.path(0)).fileName(), QString("img10.png"));
        QSignalSpy changed(&model, &Photos::PhotoModel::changedOnDisk);
        QVERIFY(pattern(8, 8).save(folder.filePath("nouvelle.webp")));
        QTRY_COMPARE_WITH_TIMEOUT(model.rowCount(), 4, 3000);
        QVERIFY(changed.count() >= 1);
        // Source quelconque (future photothèque).
        model.setPaths({folder.filePath("img2.png"), folder.filePath("notes.txt")});
        QCOMPARE(model.rowCount(), 1);
    }

    void trashAndUndo() {
        QTemporaryDir folder(dir.filePath("dossier-XXXXXX"));
        const QString path = folder.filePath("a.png");
        QVERIFY(pattern(8, 8).save(path));
        Photos::PhotoModel model;
        model.setFolder(folder.path());
        Kagami kagami(&model);
        const QString trashed = kagami.trash(path);
        QVERIFY(!trashed.isEmpty());
        QVERIFY(!QFileInfo::exists(path));
        QVERIFY(QFileInfo::exists(trashed));
        QCOMPARE(model.rowCount(), 0);
        const QString info = QFileInfo(trashed).dir().absoluteFilePath("../info/" + QFileInfo(trashed).fileName() + ".trashinfo");
        QVERIFY(QFileInfo::exists(info));
        QVERIFY(kagami.untrash(trashed, path));
        QVERIFY(QFileInfo::exists(path));
        QVERIFY(!QFileInfo::exists(info));
        QCOMPARE(model.rowCount(), 1);
    }

    // Interface : chargement sans erreur, ouverture d'une image, navigation, retour.
    void interface() {
        QTemporaryDir folder(dir.filePath("dossier-XXXXXX"));
        for (const QString name : {"1.png", "2.png", "3.png"}) QVERIFY(pattern(300, 200).save(folder.filePath(name)));
        Photos::PhotoModel model;
        model.setFolder(folder.path());
        Kagami kagami(&model);
        QQuickView view;
        view.engine()->addImageProvider("photo", new PhotoProvider(false));
        view.engine()->addImageProvider("thumb", new PhotoProvider(true));
        view.engine()->addImportPath(QStringLiteral(SORA_UI_DIR));
        SoraTheme theme;
        attachSoraTheme(view.engine(), &theme);
        view.rootContext()->setContextProperty("photos", &model);
        view.rootContext()->setContextProperty("kagami", &kagami);
        view.rootContext()->setContextProperty("testFlags", QString());
        view.rootContext()->setContextProperty("startPath", folder.filePath("2.png"));
        QList<QQmlError> warnings;
        connect(view.engine(), &QQmlEngine::warnings, this, [&](const QList<QQmlError> &list) { warnings << list; });
        view.setSource(QUrl::fromLocalFile(KAGAMI_SOURCE_DIR "/Kagami.qml"));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.resize(900, 600);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto *root = view.rootObject();
        QCOMPARE(root->property("viewing").toBool(), true);
        QCOMPARE(root->property("current").toInt(), 1);
        QCOMPARE(view.title(), QString("2.png — Kagami"));
        QTest::keyClick(&view, Qt::Key_Right);
        QCOMPARE(root->property("current").toInt(), 2);
        QTest::keyClick(&view, Qt::Key_Right);  // boucle
        QCOMPARE(root->property("current").toInt(), 0);
        QTest::keyClick(&view, Qt::Key_1);      // 100 %
        QTest::keyClick(&view, Qt::Key_I);
        QCOMPARE(root->property("infoShown").toBool(), true);
        QTest::keyClick(&view, Qt::Key_Escape);
        QCOMPARE(root->property("viewing").toBool(), false);
        QCOMPARE(view.title(), QString("Kagami"));
        QTest::qWait(300);
        for (const auto &w : warnings) qWarning() << w.toString();
        QVERIFY(warnings.isEmpty());
    }
};

QTEST_MAIN(KagamiTest)
#include "kagami-test.moc"
