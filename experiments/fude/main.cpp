// fude [FICHIER…] — éditeur de texte de Sora.
// Instance unique : si Fude tourne déjà (org.sora.Fude sur le bus de session),
// les fichiers lui sont transmis et ce processus se termine.
#include "fude.h"
#include "page.h"
#include "../common/sorapalette.h"
#include "../common/soratheme.h"
#include <KSyntaxHighlighting/Repository>
#include <QApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDir>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QTimer>
#include <QTranslator>
#include <QUrl>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("Fude");
    app.setDesktopFileName("org.sora.Fude");
    QStringList files;
    for (const QString &arg : app.arguments().mid(1)) {
        if (arg.startsWith('-') && arg != "-") continue;
        const QUrl url(arg);
        files << QFileInfo(url.isLocalFile() ? url.toLocalFile() : arg).absoluteFilePath();
    }

    auto bus = QDBusConnection::sessionBus();
    const bool alone = qEnvironmentVariableIsSet("FUDE_ALONE");  // essais : pas d'instance unique
    if (!alone && bus.isConnected() && !bus.registerService("org.sora.Fude")) {
        auto call = QDBusMessage::createMethodCall("org.sora.Fude", "/", "org.sora.Fude", "Open");
        call << files;
        const auto reply = bus.call(call, QDBus::Block, 3000);
        if (reply.type() == QDBusMessage::ReplyMessage) return 0;
        // Instance précédente bloquée : ouvrir une fenêtre indépendante.
    }

    QTranslator qtbase;
    if (qtbase.load(QLocale(), "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&qtbase);
    SoraTheme theme;
    applySoraPalette(app, theme.dark());
    KSyntaxHighlighting::Repository repository;
    Fude window(&repository);
    QObject::connect(&theme, &SoraTheme::darkChanged, &app, [&] {
        applySoraPalette(app, theme.dark());
        window.setDark(theme.dark());
    });
    window.setDark(theme.dark());
    if (!alone) bus.registerObject("/", &window, QDBusConnection::ExportScriptableSlots);

    if (!qEnvironmentVariableIsSet("FUDE_NO_SESSION")) window.restoreSession();
    for (const QString &file : files) window.open(file);
    if (window.count() == 0) window.newPage();
    if (qEnvironmentVariableIsSet("FUDE_SIZE")) {
        const auto wh = qEnvironmentVariable("FUDE_SIZE").split('x');
        window.resize(wh.value(0).toInt(), wh.value(1).toInt());
    }
    window.show();

    // Contrôles hors écran : recherche, capture de la fenêtre (et d'un menu ouvert).
    if (qEnvironmentVariableIsSet("FUDE_FIND")) {
        QTimer::singleShot(300, &window, [&] {
            window.showFind(qEnvironmentVariableIsSet("FUDE_REPLACE"));
            window.findField()->setText(qEnvironmentVariable("FUDE_FIND"));
            if (qEnvironmentVariableIsSet("FUDE_REPLACE")) window.replaceField()->setText(qEnvironmentVariable("FUDE_REPLACE"));
        });
    }
    if (qEnvironmentVariableIsSet("FUDE_CAPTURE")) {
        const int delay = qEnvironmentVariableIsSet("FUDE_DELAY") ? qEnvironmentVariableIntValue("FUDE_DELAY") : 1200;
        QTimer::singleShot(delay, &app, [&] {
            QImage image = window.grab().toImage();
            if (auto *popup = QApplication::activePopupWidget()) {
                QPainter p(&image);
                p.drawPixmap(window.mapFromGlobal(popup->pos()), popup->grab());
            }
            app.exit(image.save(qEnvironmentVariable("FUDE_CAPTURE")) ? 0 : 3);
        });
    }
    return app.exec();
}
