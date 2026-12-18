// Contrôles de Fude hors écran (QT_QPA_PLATFORM=offscreen) : lecture/écriture,
// encodages, fins de ligne, recherche/remplacement, indentation, session, surveillance.
#include "fude.h"
#include "page.h"
#include "textio.h"
#include <KSyntaxHighlighting/Repository>
#include <QApplication>
#include <QFile>
#include <QLineEdit>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>

namespace {
QByteArray readAll(const QString &path) {
    QFile f(path);
    f.open(QIODevice::ReadOnly);
    return f.readAll();
}
void write(const QString &path, const QByteArray &data) {
    QFile f(path);
    f.open(QIODevice::WriteOnly);
    f.write(data);
}
}

class FudeTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    KSyntaxHighlighting::Repository repository;

private slots:
    void initTestCase() {
        QVERIFY(dir.isValid());
        qputenv("XDG_CONFIG_HOME", dir.filePath("config").toUtf8());
    }

    void decoding() {
        auto utf8 = TextIO::decode("caf\xC3\xA9\nligne\n");
        QCOMPARE(utf8.encoding, QByteArray("UTF-8"));
        QCOMPARE(utf8.text, QString("café\nligne\n"));
        QCOMPARE(utf8.eol, QString("\n"));
        auto latin = TextIO::decode("caf\xE9\r\nt\xEAte\r\n");
        QCOMPARE(latin.encoding, QByteArray("windows-1252"));
        QCOMPARE(latin.text, QString("café\ntête\n"));
        QCOMPARE(latin.eol, QString("\r\n"));
        auto euro = TextIO::decode("\x80 5");  // l'euro de Windows-1252
        QCOMPARE(euro.text, QString("€ 5"));
        auto bom = TextIO::decode("\xEF\xBB\xBFok");
        QVERIFY(bom.bom);
        QCOMPARE(bom.text, QString("ok"));
        auto utf16 = TextIO::decode(QByteArray("\xFF\xFE" "a\0b\0", 6));
        QCOMPARE(utf16.encoding, QByteArray("UTF-16LE"));
        QCOMPARE(utf16.text, QString("ab"));
        QVERIFY(TextIO::decode(QByteArray("ELF\0\1\2", 6)).binary);
        auto forced = TextIO::decode("caf\xC3\xA9", "windows-1252");
        QCOMPARE(forced.text, QString("cafÃ©"));
    }

    void encoding() {
        bool lossless = false;
        QCOMPARE(TextIO::encode("é\nb\n", "windows-1252", false, "\r\n", &lossless), QByteArray("\xE9\r\nb\r\n"));
        QVERIFY(lossless);
        TextIO::encode("日本", "windows-1252", false, "\n", &lossless);
        QVERIFY(!lossless);
        QCOMPARE(TextIO::encode("a", "UTF-8", true, "\n"), QByteArray("\xEF\xBB\xBF" "a"));
    }

    // Un fichier relu puis enregistré sans modification reste identique à l'octet près.
    void roundTrip() {
        const QList<QByteArray> samples{
            "caf\xE9\r\nt\xEAte\r\n",                 // Windows-1252, CRLF
            "\xEF\xBB\xBF" "BOM\nfin",                // UTF-8 avec BOM, sans saut final
            "tab\tulations\n\n\n",                    // lignes vides finales
            QByteArray("\xFF\xFE" "h\0i\0\r\0\n\0", 10),  // UTF-16LE, CRLF
        };
        int n = 0;
        for (const QByteArray &data : samples) {
            const QString path = dir.filePath(QString("rt%1.txt").arg(n++));
            write(path, data);
            Page page(&repository);
            QString error;
            QVERIFY2(page.load(path, &error), qPrintable(error));
            QVERIFY(!page.document()->isModified());
            QVERIFY(page.save(path, &error));
            QCOMPARE(readAll(path), data);
        }
    }

    void refusals() {
        Page page(&repository);
        QString error;
        write(dir.filePath("bin"), QByteArray("\x7F" "ELF\0\0\0", 7));
        QVERIFY(!page.load(dir.filePath("bin"), &error));
        QCOMPARE(error, QString("Ce n'est pas un fichier texte."));
        QVERIFY(!page.load(dir.path(), &error));
        write(dir.filePath("ja.txt"), "x");
        QVERIFY(page.load(dir.filePath("ja.txt"), &error));
        page.encoding = "windows-1252";
        page.setPlainText("日本");
        bool lossless = true;
        QVERIFY(!page.save(dir.filePath("ja.txt"), &error, &lossless));
        QVERIFY(!lossless);
        QCOMPARE(readAll(dir.filePath("ja.txt")), QByteArray("x"));  // rien d'écrit
    }

    void language() {
        write(dir.filePath("script.py"), "def f():\n    return 1\n");
        Page page(&repository);
        QString error;
        QVERIFY(page.load(dir.filePath("script.py"), &error));
        QCOMPARE(page.definitionName(), QString("Python"));
        write(dir.filePath("notes"), "texte\n");
        QVERIFY(page.load(dir.filePath("notes"), &error));
        QCOMPARE(page.language(), QString("Texte brut"));
    }

    void indentation() {
        Page page(&repository);
        page.setPlainText("    if x:");
        page.moveCursor(QTextCursor::End);
        QTest::keyClick(&page, Qt::Key_Return);
        QTest::keyClicks(&page, "y");
        QCOMPARE(page.toPlainText(), QString("    if x:\n    y"));
        // Tab sur plusieurs lignes : chaque ligne indentée, une seule annulation.
        page.setPlainText("a\nb\nc");
        page.selectAll();
        QTest::keyClick(&page, Qt::Key_Tab);
        QCOMPARE(page.toPlainText(), QString("    a\n    b\n    c"));
        QTest::keyClick(&page, Qt::Key_Backtab);
        QCOMPARE(page.toPlainText(), QString("a\nb\nc"));
        page.undo();
        QCOMPARE(page.toPlainText(), QString("    a\n    b\n    c"));
        // Fichier indenté par tabulations : Tab insère une tabulation.
        page.usesTabs = true;
        page.setPlainText("x");
        page.moveCursor(QTextCursor::Start);
        QTest::keyClick(&page, Qt::Key_Tab);
        QCOMPARE(page.toPlainText(), QString("\tx"));
        // Début intelligent.
        page.setPlainText("    mot");
        page.moveCursor(QTextCursor::End);
        QTest::keyClick(&page, Qt::Key_Home);
        QCOMPARE(page.textCursor().positionInBlock(), 4);
        QTest::keyClick(&page, Qt::Key_Home);
        QCOMPARE(page.textCursor().positionInBlock(), 0);
    }

    void searchAndReplace() {
        Page page(&repository);
        page.setPlainText("Chat chat CHAT\nchaton");
        page.setSearch("chat", false);
        QCOMPARE(page.matchCount(), 4);
        page.setSearch("chat", true);
        QCOMPARE(page.matchCount(), 2);
        page.moveCursor(QTextCursor::Start);
        QVERIFY(page.find(false));
        QCOMPARE(page.matchIndex(), 1);
        QVERIFY(page.find(false));
        QCOMPARE(page.matchIndex(), 2);
        QVERIFY(page.find(false));  // reprise au début
        QCOMPARE(page.matchIndex(), 1);
        QVERIFY(page.find(true));   // reprise à la fin
        QCOMPARE(page.matchIndex(), 2);
        QCOMPARE(page.replaceAll("chien"), 2);
        QCOMPARE(page.toPlainText(), QString("Chat chien CHAT\nchienon"));
        QCOMPARE(page.matchCount(), 0);
        page.undo();  // un seul pas d'annulation
        QCOMPARE(page.toPlainText(), QString("Chat chat CHAT\nchaton"));
    }

    void window() {
        const QString a = dir.filePath("a.txt"), b = dir.filePath("b.md");
        write(a, "un\ndeux\ntrois\n");
        write(b, "# Titre\n");
        Fude fude(&repository);
        fude.newPage();
        QCOMPARE(fude.count(), 1);
        QVERIFY(fude.open(a));
        QCOMPARE(fude.count(), 1);  // le « Sans titre » vide a laissé sa place
        QVERIFY(fude.open(b));
        QCOMPARE(fude.open(a), fude.page(0));  // déjà ouvert : même onglet
        QCOMPARE(fude.count(), 2);
        QCOMPARE(fude.current()->path, a);
        auto *page = fude.current();
        page->goToLine(2, 3);
        QVERIFY(fude.status().startsWith("Ligne 2, colonne 3"));
        page->textCursor().insertText("X");
        QVERIFY(page->document()->isModified());
        QVERIFY(fude.save(page));
        QCOMPARE(readAll(a), QByteArray("un\ndeXux\ntrois\n"));
        QVERIFY(!page->document()->isModified());

        // Recherche par la barre : compte affiché, remplacement global.
        fude.show();
        fude.showFind(true);
        fude.findField()->setText("u");
        QTRY_VERIFY(fude.status().contains("sur 2"));
        fude.replaceField()->setText("U");
        fude.replaceAllForTest();
        QCOMPARE(page->toPlainText(), QString("Un\ndeXUx\ntrois\n"));
        QVERIFY(fude.status().contains("2 remplacements"));
        QVERIFY(fude.save(page));

        // Modification externe : rechargement silencieux si rien n'est en cours.
        QTest::qWait(1100);  // horodatage différent
        write(a, "autre contenu\n");
        QTRY_COMPARE_WITH_TIMEOUT(page->toPlainText(), QString("autre contenu\n"), 3000);
        QCOMPARE(page->conflict, Page::None);
        // … et bandeau si le document a des modifications non enregistrées.
        page->textCursor().insertText("local ");
        QTest::qWait(1100);
        write(a, "encore\n");
        QTRY_COMPARE_WITH_TIMEOUT(page->conflict, Page::Changed, 3000);
        QVERIFY(page->toPlainText().contains("local "));  // texte local conservé
        page->document()->setModified(false);

        // Session : fichiers et positions retrouvés.
        fude.page(1)->goToLine(1, 3);
        fude.storeSession();
        Fude again(&repository);
        again.restoreSession();
        QCOMPARE(again.count(), 2);
        QCOMPARE(again.page(0)->path, a);
        QCOMPARE(again.page(1)->path, b);
        QCOMPARE(again.page(1)->textCursor().positionInBlock(), 2);
        QCOMPARE(again.page(1)->definitionName(), QString("Markdown"));
    }

    // Session écrite sans fermeture de la fenêtre (déconnexion, arrêt brutal).
    void sessionAutoSave() {
        const QString c = dir.filePath("auto.txt");
        write(c, "auto\n");
        Fude fude(&repository);
        fude.restoreSession();
        fude.open(c);
        QTRY_VERIFY_WITH_TIMEOUT(QSettings(Fude::configPath(), QSettings::IniFormat).value("Session/files").toStringList().contains(c), 4000);
    }

    // Bascule de thème en direct : fond de l'éditeur, barres et texte suivent ensemble.
    void liveTheme() {
        const QString f = dir.filePath("theme.txt");
        write(f, "texte\n");
        Fude fude(&repository);
        fude.setDark(true);
        fude.open(f);
        fude.resize(600, 400);
        fude.show();
        QVERIFY(QTest::qWaitForWindowExposed(&fude));
        auto editorPixel = [&] {
            const QImage image = fude.grab().toImage();
            const QPoint at = fude.current()->viewport()->mapTo(&fude, QPoint(300, 200));
            return QColor(image.pixel(at));
        };
        QVERIFY(editorPixel().lightness() < 80);
        fude.setDark(false);
        QVERIFY2(editorPixel().lightness() > 200, qPrintable(editorPixel().name()));
        QVERIFY(QColor(fude.grab().toImage().pixel(300, 5)).lightness() > 200);  // en-tête
        fude.setDark(true);
        QVERIFY(editorPixel().lightness() < 80);
    }

    void createMissing() {
        Fude fude(&repository);
        const QString fresh = dir.filePath("nouveau.txt");
        auto *page = fude.open(fresh);
        QVERIFY(page);
        QCOMPARE(page->path, fresh);
        page->setPlainText("neuf");
        QVERIFY(fude.save(page));
        QCOMPARE(readAll(fresh), QByteArray("neuf"));
    }
};

QTEST_MAIN(FudeTest)
#include "fude-test.moc"
