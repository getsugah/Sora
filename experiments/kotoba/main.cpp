// kotoba [--working-directory DOSSIER] [-e COMMANDE…] [-- COMMANDE…] [COMMANDE…]
// -e et la forme nue couvrent x-terminal-emulator et xdg-terminal-exec.
#include "kotoba.h"
#include "../common/soratheme.h"
#include <qtermwidget.h>
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QMenu>
#include <QPainter>
#include <QPalette>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTimer>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

static Launch parse(const QStringList &args) {
    Launch launch;
    launch.workdir = QDir::currentPath();
    for (int i = 1; i < args.size(); ++i) {
        const QString &a = args[i];
        if ((a == "--working-directory" || a == "--workdir" || a == "-w") && i + 1 < args.size()) {
            launch.workdir = args[++i];
        } else if (a.startsWith("--working-directory=")) {
            launch.workdir = a.section('=', 1);
        } else if (a == "-e" || a == "-x" || a == "--") {
            launch.command = args.mid(i + 1);
            break;
        } else if (!a.startsWith('-')) {
            launch.command = args.mid(i);
            break;
        }
    }
    // « -e "commande avec espaces" » (usage courant de x-terminal-emulator) : via le shell.
    if (launch.command.size() == 1 && launch.command.first().contains(' '))
        launch.command = {"/bin/sh", "-c", launch.command.first()};
    return launch;
}

static void applyPalette(QApplication &app, bool dark) {
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette p;
    const QColor window(dark ? "#2a2f37" : "#ffffff"), base(dark ? "#1f232a" : "#fbfcfe"),
        text(dark ? "#e7eaef" : "#202a38"), button(dark ? "#323843" : "#f5f7fb"), accent("#609bc5");
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, button);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, button);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    p.setColor(QPalette::ToolTipBase, button);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, QColor(dark ? "#8b94a1" : "#8792a2"));
    app.setPalette(p);
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("Kotoba");
    app.setDesktopFileName("org.sora.Kotoba");
    // Textes Qt en français (raccourcis « Ctrl+Maj+C »…), paquet qt6-translations-l10n.
    QTranslator qtbase;
    if (qtbase.load(QLocale(), "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&qtbase);
    SoraTheme theme;
    applyPalette(app, theme.dark());
    // Bascule à chaud : toutes les fenêtres Kotoba de ce processus suivent.
    QObject::connect(&theme, &SoraTheme::darkChanged, &app, [&] {
        applyPalette(app, theme.dark());
        for (auto *w : QApplication::topLevelWidgets())
            if (auto *k = qobject_cast<Kotoba *>(w)) k->setDark(theme.dark());
    });
    // Palettes Sora : à côté de l'exécutable (paquet), sinon dans les sources.
    for (const QString &dir : {app.applicationDirPath() + "/color-schemes", QStringLiteral(KOTOBA_SOURCE_DIR "/color-schemes")})
        if (QFileInfo(dir).isDir()) { QTermWidget::addCustomColorSchemeDir(dir); break; }

    Kotoba window(parse(app.arguments()));
    if (qEnvironmentVariableIsSet("KOTOBA_SIZE")) {
        const auto wh = qEnvironmentVariable("KOTOBA_SIZE").split('x');
        window.resize(wh.value(0).toInt(), wh.value(1).toInt());
    }
    window.show();

    // Contrôles hors écran : texte envoyé, menu contextuel ouvert, capture.
    if (qEnvironmentVariableIsSet("KOTOBA_SEND"))
        QTimer::singleShot(900, &window, [&] {
            if (auto *t = window.current()) t->sendText(qEnvironmentVariable("KOTOBA_SEND").replace("\\n", "\n"));
        });
    if (qEnvironmentVariableIsSet("KOTOBA_MENU")) QTimer::singleShot(qEnvironmentVariableIntValue("KOTOBA_MENU"), &window, [&] { window.popupMenuForTest(); });
    if (qEnvironmentVariableIsSet("KOTOBA_CAPTURE")) {
        const int delay = qEnvironmentVariableIsSet("KOTOBA_DELAY") ? qEnvironmentVariableIntValue("KOTOBA_DELAY") : 2500;
        QTimer::singleShot(delay, &app, [&] {
            QImage image = window.grab().toImage();
            if (auto *popup = QApplication::activePopupWidget()) {
                QPainter p(&image);
                p.drawPixmap(window.mapFromGlobal(popup->pos()), popup->grab());
            }
            app.exit(image.save(qEnvironmentVariable("KOTOBA_CAPTURE")) ? 0 : 3);
        });
    }
    return app.exec();
}
