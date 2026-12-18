// kagami [IMAGE | DOSSIER] — visionneuse de photos de Sora.
// Une image : visionneuse sur cette image, les autres images du dossier à portée des flèches.
// Un dossier ou rien : grille du dossier (Images par défaut).
#include "kagami.h"
#include "../common/sorathemeqml.h"
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QStandardPaths>
#include <QTimer>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Kagami");
    app.setDesktopFileName("org.sora.Kagami");

    QString target;
    for (const QString &arg : app.arguments().mid(1)) {
        if (arg.startsWith('-')) continue;
        const QUrl url(arg);
        target = QFileInfo(url.isLocalFile() ? url.toLocalFile() : arg).absoluteFilePath();
        break;
    }
    const QFileInfo info(target);
    QString folder = info.isDir() ? info.absoluteFilePath() : info.isFile() ? info.absolutePath() : QString();
    if (folder.isEmpty()) {
        folder = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        if (!QFileInfo(folder).isDir()) folder = QDir::homePath();
    }

    Photos::PhotoModel model;
    model.setFolder(folder);
    Kagami kagami(&model);

    QQuickView view;
    view.setTitle("Kagami");
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.engine()->addImageProvider("photo", new PhotoProvider(false));
    view.engine()->addImageProvider("thumb", new PhotoProvider(true));
    // Sora UI : SORA_UI_PATH (session), sinon à côté de l'exécutable (paquet : /usr/lib/sora/ui,
    // utile si Kagami est lancé hors du shell), sinon les sources.
    QString ui = qEnvironmentVariable("SORA_UI_PATH");
    if (ui.isEmpty()) ui = QFileInfo::exists(app.applicationDirPath() + "/ui/Sora/UI/qmldir") ? app.applicationDirPath() + "/ui"
                                                                                            : QStringLiteral(SORA_UI_DIR);
    view.engine()->addImportPath(ui);
    SoraTheme theme;
    attachSoraTheme(view.engine(), &theme);
    view.rootContext()->setContextProperty("photos", &model);
    view.rootContext()->setContextProperty("kagami", &kagami);
    view.rootContext()->setContextProperty("testFlags", qEnvironmentVariable("KAGAMI_TEST"));
    view.rootContext()->setContextProperty("startPath", info.isFile() ? info.absoluteFilePath() : QString());
    const QString qml = QFileInfo::exists(app.applicationDirPath() + "/Kagami.qml") ? app.applicationDirPath() + "/Kagami.qml"
                                                                                    : QStringLiteral(KAGAMI_SOURCE_DIR "/Kagami.qml");
    view.setSource(QUrl::fromLocalFile(qml));
    if (view.status() != QQuickView::Ready) return 3;
    if (qEnvironmentVariableIsSet("KAGAMI_SIZE")) {
        const auto wh = qEnvironmentVariable("KAGAMI_SIZE").split('x');
        view.resize(wh.value(0).toInt(), wh.value(1).toInt());
    } else {
        view.resize(1100, 720);
    }
    view.show();

    // Contrôles hors écran : touches simulées par QML (KAGAMI_KEYS), capture.
    if (qEnvironmentVariableIsSet("KAGAMI_CAPTURE")) {
        const int delay = qEnvironmentVariableIsSet("KAGAMI_DELAY") ? qEnvironmentVariableIntValue("KAGAMI_DELAY") : 1500;
        QTimer::singleShot(delay, &app, [&] {
            app.exit(view.grabWindow().save(qEnvironmentVariable("KAGAMI_CAPTURE")) ? 0 : 3);
        });
    }
    return app.exec();
}
