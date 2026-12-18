#!/bin/bash
# Rendu de la maquette de Myaku : une image par écran dans design/maquettes/tana/.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
build=$(mktemp -d)
cat > "$build/render.cpp" <<'EOF'
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlEngine>
#include <QTimer>
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QQuickView view;
    view.engine()->addImportPath(argv[2]);
    view.setSource(QUrl::fromLocalFile(QString(argv[1]) + "/Myaku.qml"));
    if (view.status() != QQuickView::Ready) return 1;
    view.show();
    // Aperçu (une image par ressource), puis les autres pages.
    const QStringList names{"01a-apercu-processeur", "01b-apercu-memoire", "01c-apercu-carte-graphique", "01d-apercu-disque", "01e-apercu-ethernet",
                            "02-applications", "03-processus", "04-materiel", "05-forcer-fermeture"};
    const QList<int> pages{0, 0, 0, 0, 0, 1, 2, 3, 4};
    const QList<int> res{0, 1, 2, 3, 6, 0, 0, 0, 0};
    int page = 0;
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        if (!view.grabWindow().save(QString(argv[1]) + "/" + names[page] + ".png")) return app.exit(2);
        if (++page == names.size()) return app.quit();
        view.rootObject()->setProperty("page", pages[page]);
        view.rootObject()->setProperty("res", res[page]);
    });
    clock.start(500);
    return app.exec();
}
EOF
c++ -std=c++17 -fPIC "$build/render.cpp" -o "$build/render" $(pkg-config --cflags --libs Qt6Quick Qt6Qml)
QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=1 "$build/render" "$here" "$here/../../../ui"
rm -rf "$build"
