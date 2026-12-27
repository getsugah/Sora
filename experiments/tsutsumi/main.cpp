// tsutsumi [ARCHIVE]                      parcourir une archive (rien : choisir une archive)
// tsutsumi --extract-here ARCHIVE         extraire à côté (un dossier racine, sinon un dossier au nom de l'archive)
// tsutsumi --extract-folder ARCHIVE       extraire dans un dossier au nom de l'archive
// tsutsumi --extract-to ARCHIVE           choisir le dossier (sélecteur du portail), puis extraire
// tsutsumi --compress FICHIER…            créer une archive à côté des fichiers
// Les deux derniers modes (menu de Hako) n'affichent une fenêtre qu'au-delà d'un court délai,
// ou pour demander un mot de passe ou signaler une erreur.
#include "tsutsumi.h"
#include "../common/sorathemeqml.h"
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QTimer>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Tsutsumi");
    app.setDesktopFileName("org.sora.Tsutsumi");

    QString mode = "browse";
    bool intoFolder = false, chooseFolder = false;
    QStringList paths;
    for (const QString &arg : app.arguments().mid(1)) {
        if (arg == "--extract-here") { mode = "here"; continue; }
        if (arg == "--extract-folder") { mode = "here"; intoFolder = true; continue; }
        if (arg == "--extract-to") { mode = "here"; chooseFolder = true; continue; }
        if (arg == "--compress") { mode = "compress"; continue; }
        if (arg.startsWith('-')) continue;
        const QUrl url(arg);
        paths << QFileInfo(url.isLocalFile() ? url.toLocalFile() : arg).absoluteFilePath();
    }
    if (mode != "browse" && paths.isEmpty()) return 2;

    Tsutsumi tsutsumi(mode, paths);
    QQuickView view;
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    QString ui = qEnvironmentVariable("SORA_UI_PATH");
    if (ui.isEmpty()) ui = QFileInfo::exists(app.applicationDirPath() + "/ui/Sora/UI/qmldir") ? app.applicationDirPath() + "/ui"
                                                                                            : QStringLiteral(SORA_UI_DIR);
    view.engine()->addImportPath(ui);
    // Qt.quit() (Annuler, Fermer) : QQuickView ne relie pas le signal du moteur à l'application.
    QObject::connect(view.engine(), &QQmlEngine::quit, &app, &QCoreApplication::quit, Qt::QueuedConnection);
    SoraTheme theme;
    attachSoraTheme(view.engine(), &theme);
    view.rootContext()->setContextProperty("tsutsumi", &tsutsumi);
    view.rootContext()->setContextProperty("testFlags", qEnvironmentVariable("TSUTSUMI_TEST"));
    const QString qml = QFileInfo::exists(app.applicationDirPath() + "/Tsutsumi.qml") ? app.applicationDirPath() + "/Tsutsumi.qml"
                                                                                      : QStringLiteral(TSUTSUMI_SOURCE_DIR "/Tsutsumi.qml");
    view.setSource(QUrl::fromLocalFile(qml));
    if (view.status() != QQuickView::Ready) return 3;

    QSize size = mode == "browse" ? QSize(900, 620) : mode == "compress" ? QSize(480, 360) : QSize(460, 170);
    if (qEnvironmentVariableIsSet("TSUTSUMI_SIZE")) {
        const auto wh = qEnvironmentVariable("TSUTSUMI_SIZE").split('x');
        size = QSize(wh.value(0).toInt(), wh.value(1).toInt());
    }
    view.resize(size);
    if (mode == "here") {
        view.setMinimumSize(size);
        QObject::connect(&tsutsumi, &Tsutsumi::done, &app, &QCoreApplication::quit);
        QObject::connect(&tsutsumi, &Tsutsumi::cancelled, &app, &QCoreApplication::quit);
        // Fenêtre seulement si l'extraction dure, ou s'il faut un mot de passe ou signaler une erreur.
        auto reveal = [&] { if (!view.isVisible()) view.show(); };
        QObject::connect(&tsutsumi, &Tsutsumi::stateChanged, &app, [&] {
            if (tsutsumi.property("askPassword").toBool() || !tsutsumi.property("error").toString().isEmpty()) reveal();
        });
        QTimer::singleShot(400, &app, [&] { if (tsutsumi.property("busy").toBool()) reveal(); });
        tsutsumi.open(paths.first());   // titre et liste (mot de passe demandé si besoin)
        QObject::connect(&tsutsumi, &Tsutsumi::opened, &app, [&, intoFolder, chooseFolder] {
            static bool started = false;
            if (started || tsutsumi.property("busy").toBool() || !tsutsumi.property("summary").toString().size()) return;
            started = true;
            // Choix du dossier : dialogue de Tsutsumi.qml, qui lance extractTo ou quitte.
            if (chooseFolder) QMetaObject::invokeMethod(view.rootObject(), "chooseDestination");
            else tsutsumi.extractHere(intoFolder);
        });
        if (qEnvironmentVariableIsSet("TSUTSUMI_CAPTURE")) reveal();
    } else {
        // Titre posé par Tsutsumi.qml (nom de l'archive).
        if (mode == "compress") {
            view.setMinimumSize(size);
            QObject::connect(&tsutsumi, &Tsutsumi::done, &app, &QCoreApplication::quit);
        } else {
            view.setMinimumSize(QSize(520, 360));
            if (!paths.isEmpty()) tsutsumi.open(paths.first());
        }
        view.show();
    }

    if (qEnvironmentVariableIsSet("TSUTSUMI_CAPTURE")) {
        const int delay = qEnvironmentVariableIsSet("TSUTSUMI_DELAY") ? qEnvironmentVariableIntValue("TSUTSUMI_DELAY") : 1200;
        QTimer::singleShot(delay, &app, [&] {
            app.exit(view.grabWindow().save(qEnvironmentVariable("TSUTSUMI_CAPTURE")) ? 0 : 3);
        });
    }
    return app.exec();
}
