#!/bin/bash
# Rendu de la maquette de Tana : une image par écran dans design/maquettes/tana/.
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
    view.setSource(QUrl::fromLocalFile(QString(argv[1]) + "/Tana.qml"));
    if (view.status() != QQuickView::Ready) return 1;
    view.show();
    // Variante A (catégories dans la barre latérale) puis variante B (tuiles sur Découvrir).
    const QStringList names{"01-decouvrir", "02-fiche", "03-mises-a-jour", "04-installees", "05-sources", "06-deb", "07-categorie",
                            "B1-decouvrir-tuiles", "B2-categorie"};
    const QList<int> pages{0, 1, 2, 3, 4, 5, 6, 0, 6};
    int page = 0;
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        if (!view.grabWindow().save(QString(argv[1]) + "/" + names[page] + ".png")) return app.exit(2);
        if (++page == names.size()) return app.quit();
        view.rootObject()->setProperty("page", pages[page]);
        view.rootObject()->setProperty("tiles", page >= 7);
    });
    clock.start(500);
    return app.exec();
}
EOF
c++ -std=c++17 -fPIC "$build/render.cpp" -o "$build/render" $(pkg-config --cflags --libs Qt6Quick Qt6Qml)
QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=1 "$build/render" "$here" "$here/../../../ui"
rm -rf "$build"
