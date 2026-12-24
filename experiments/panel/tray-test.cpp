// Essai de la zone de notification (ctest, sous dbus-run-session) : deux icônes fake-tray,
// enregistrement KDE et Ayatana, image, menu, Activate et Event, retrait à l'arrêt.
#include "tray.h"
#include <QFile>
#include <QGuiApplication>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    if (argc < 2) return 2;
    QTemporaryDir dir;
    Tray tray;
    int failures = 0;
    auto check = [&](bool ok, const char *what) { std::printf("%s %s\n", ok ? "ok" : "ÉCHEC", what); if (!ok) ++failures; };
    check(tray.ownsWatcher(), "service org.kde.StatusNotifierWatcher");
    QProcess kde, ayatana;
    kde.start(argv[1], {dir.filePath("kde")});
    ayatana.start(argv[1], {dir.filePath("ayatana"), "ayatana"});
    QString key;
    QTimer::singleShot(2000, &app, [&] {
        const auto items = tray.list();
        check(items.size() == 2, "deux icônes");
        for (const auto &v : items) if (v.toMap()["key"].toString().contains("ayatana")) key = v.toMap()["key"].toString();
        check(!key.isEmpty(), "icône Ayatana (chemin d'objet)");
        const auto image = tray.image(key, 22);
        check(image.width() == 22 && image.pixel(5, 5) == 0xfff08c32, "image ARGB");
        // Teinte unie : un aplat orange garde sa forme, dans la couleur demandée.
        const auto inked = tray.image(key, 22, QColor("#e7eaef"));
        check(inked.width() == 22 && inked.pixel(5, 5) == 0xffe7eaef, "icône d'une seule couleur");
        const auto rows = tray.menu(key);
        QStringList labels;
        for (const auto &r : rows) labels << r.toMap().value("label", "—").toString();
        check(labels.join('|') == "Ouvrir Nuage|—|Synchroniser|Comptes|Maison|—|Désactivé|Quitter", "menu aplati");
        check(rows.value(2).toMap().value("checked").toBool() && !rows.value(6).toMap().value("enabled").toBool(), "coche et entrée inactive");
        tray.activate(key, 1, 2);
        tray.event(key, 3);
    });
    QTimer::singleShot(2600, &app, [&] {
        QFile log(dir.filePath("ayatana"));
        log.open(QIODevice::ReadOnly);
        const auto text = log.readAll();
        check(text.contains("Activate (1, 2)") && text.contains("Event 3 clicked"), "Activate et Event reçus");
        kde.kill();
        tray.event(key, 8);  // « Quitter »
    });
    QTimer::singleShot(3600, &app, [&] {
        check(tray.list().isEmpty(), "icônes retirées à l'arrêt");
        app.exit(failures ? 1 : 0);
    });
    return app.exec();
}
