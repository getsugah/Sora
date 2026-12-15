// Charge la galerie Sora UI hors écran ; échoue sur toute erreur QML.
// Usage : render <dossier ui> <sortie-sombre.png> <sortie-claire.png>
#include <QGuiApplication>
#include <QQmlEngine>
#include <QQuickView>
#include <QQuickItem>
#include <QTimer>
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
