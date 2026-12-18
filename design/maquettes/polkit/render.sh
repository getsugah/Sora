#!/bin/bash
# Rendu de la maquette de l'agent polkit : une image par état dans design/maquettes/polkit/.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
build=$(mktemp -d)
python3 "$here/../../../experiments/icons/make-icons.py" "$build/icons" >/dev/null
rsvg-convert -w 36 -h 36 "$build/icons/org.sora.Tana.svg" -o "$build/icons/org.sora.Tana.png"
cat > "$build/render.cpp" <<'CPP'
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlEngine>
#include <QTimer>
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QQuickView view;
    view.engine()->addImportPath(argv[2]);
    view.setInitialProperties({{"iconDir", QString(argv[3])}});
    view.setSource(QUrl::fromLocalFile(QString(argv[1]) + "/Polkit.qml"));
    if (view.status() != QQuickView::Ready) return 1;
    view.show();
    const QStringList names{"01-demande", "02-erreur", "03-details", "04-comptes", "05-verification"};
    int step = 0;
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        if (!view.grabWindow().save(QString(argv[1]) + "/" + names[step] + ".png")) return app.exit(2);
        if (++step == names.size()) return app.quit();
        view.rootObject()->setProperty("step", step);
    });
    clock.start(500);
    return app.exec();
}
CPP
c++ -std=c++17 -fPIC "$build/render.cpp" -o "$build/render" $(pkg-config --cflags --libs Qt6Quick Qt6Qml)
QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=1 "$build/render" "$here" "$here/../../../ui" "$build/icons"
rm -rf "$build"
