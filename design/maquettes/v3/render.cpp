// Rendu des maquettes V3 : sombre, clair et détail de la barre de fenêtre.
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QTimer>
#include <QDir>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QQuickView view;
    view.setSource(QUrl::fromLocalFile(QDir::current().filePath("Intention.qml")));
    if (view.status() != QQuickView::Ready) return 1;
    view.show();
    int step = 0;
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        const bool dark = step == 0;
        const QImage frame = view.grabWindow();
        const QString name = dark ? "sora-v3-sombre" : "sora-v3-clair";
        // Détail : coin supérieur droit de Hako, logique (600,150)-(960,270) à 160 %.
        const QImage detail = frame.copy(QRect(600*1.6, 150*1.6, 360*1.6, 120*1.6));
        if (frame.isNull() || !frame.save(name + ".png") || !detail.save(name + "-detail.png"))
            return app.exit(1);
        if (++step == 2) return app.quit();
        view.rootObject()->setProperty("dark", false);
    });
    clock.start(800);
    return app.exec();
}
