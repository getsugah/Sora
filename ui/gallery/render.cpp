// Charge la galerie Sora UI hors écran ; échoue sur toute erreur QML.
// Usage : render <dossier ui> <sortie-sombre.png> <sortie-claire.png>
#include <QGuiApplication>
#include <QQmlEngine>
#include <QQuickView>
#include <QQuickItem>
#include <QTimer>
#include <QKeyEvent>
#include <cstdio>

static bool failed = false;
static void handler(QtMsgType type, const QMessageLogContext &, const QString &msg) {
    fprintf(stderr, "%s\n", qPrintable(msg));
    if (type >= QtWarningMsg) failed = true;
}

int main(int argc, char **argv) {
    qInstallMessageHandler(handler);
    QGuiApplication app(argc, argv);
    if (argc != 4) return 2;
    QQuickView view;
    view.engine()->addImportPath(QString::fromLocal8Bit(argv[1]));
    view.setSource(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1]) + "/gallery/Gallery.qml"));
    if (view.status() != QQuickView::Ready) return 1;
    view.show();
    view.requestActivate();
    QCoreApplication::processEvents();
    // Test clavier : chaque contrôle réagit aux touches attendues.
    auto key = [&](int k) {
        QKeyEvent press(QEvent::KeyPress, k, Qt::NoModifier), release(QEvent::KeyRelease, k, Qt::NoModifier);
        QCoreApplication::sendEvent(&view, &press);
        QCoreApplication::sendEvent(&view, &release);
        QCoreApplication::processEvents();
    };
    auto item = [&](const char *name) { return view.rootObject()->findChild<QQuickItem *>(name); };
    auto expect = [&](bool ok, const char *what) { fprintf(stderr, "%s %s\n", ok ? "OK  " : "ÉCHEC", what); if (!ok) failed = true; };
    QQuickItem *back = item("back"), *autohide = item("autohide"), *size = item("size");
    if (!back || !autohide || !size) return 1;
    back->forceActiveFocus();
    expect(back->hasActiveFocus(), "focus sur le bouton Précédent");
    key(Qt::Key_Return);
    expect(back->property("hits").toInt() == 1, "Entrée active le bouton");
    key(Qt::Key_Tab);
    expect(!back->hasActiveFocus() && view.activeFocusItem(), "Tab passe à l'élément suivant");
    autohide->forceActiveFocus();
    key(Qt::Key_Space);
    expect(autohide->property("checked").toBool(), "Espace bascule l'interrupteur");
    size->forceActiveFocus();
    key(Qt::Key_Right); key(Qt::Key_Right);
    expect(size->property("currentIndex").toInt() == 2, "Flèche droite, arrêt au dernier segment");
    key(Qt::Key_Home);
    expect(size->property("currentIndex").toInt() == 0, "Début revient au premier segment");
    key(Qt::Key_Right);
    expect(size->property("currentIndex").toInt() == 1, "Flèche droite avance d'un segment");
    QObject *theme = view.engine()->singletonInstance<QObject *>("Sora.UI", "Theme");
    if (!theme) return 1;
    int step = 0;
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        if (!view.grabWindow().save(QString::fromLocal8Bit(argv[2 + step]))) return app.exit(1);
        if (++step == 2) return app.exit(failed ? 1 : 0);
        theme->setProperty("dark", false);
    });
    clock.start(600);
    return app.exec();
}
