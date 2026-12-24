// eiga [VIDÉO | DOSSIER] — vidéos de Sora : lecture, coupe, recadrage, assemblage.
// Une vidéo : lecture, les autres vidéos du dossier à portée de Page préc./suiv.
// Un dossier ou rien : grille du dossier (Vidéos par défaut).
#include "eiga.h"
#include "exporter.h"
#include "mpvitem.h"
#include "../common/sorathemeqml.h"
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <clocale>

int main(int argc, char **argv) {
    // libmpv : rendu OpenGL dans Qt Quick.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QGuiApplication app(argc, argv);
    app.setApplicationName("Eiga");
    app.setDesktopFileName("org.sora.Eiga");
    std::setlocale(LC_NUMERIC, "C");  // exigé par libmpv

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
        folder = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        if (!QFileInfo(folder).isDir()) folder = QDir::homePath();
    }

    qmlRegisterType<MpvItem>("Eiga", 1, 0, "MpvPlayer");
    VideoModel videos;
    videos.setFolder(folder);
    Eiga eiga;
    Exporter exporter;

    QQuickView view;
    view.setTitle("Eiga");
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.engine()->addImageProvider("thumb", new FrameProvider(true));
    view.engine()->addImageProvider("frame", new FrameProvider(false));
    QString ui = qEnvironmentVariable("SORA_UI_PATH");
    if (ui.isEmpty()) ui = QFileInfo::exists(app.applicationDirPath() + "/ui/Sora/UI/qmldir") ? app.applicationDirPath() + "/ui"
                                                                                            : QStringLiteral(SORA_UI_DIR);
    view.engine()->addImportPath(ui);
    SoraTheme theme;
    attachSoraTheme(view.engine(), &theme);
    view.rootContext()->setContextProperty("videos", &videos);
    view.rootContext()->setContextProperty("eiga", &eiga);
    view.rootContext()->setContextProperty("exporter", &exporter);
    view.rootContext()->setContextProperty("testFlags", qEnvironmentVariable("EIGA_TEST"));
    view.rootContext()->setContextProperty("startPath", info.isFile() ? info.absoluteFilePath() : QString());
    view.rootContext()->setContextProperty("homeFolders", QVariantList{
        QVariantMap{{"name", "Vidéos"}, {"path", QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)}},
        QVariantMap{{"name", "Téléchargements"}, {"path", QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)}},
        QVariantMap{{"name", "Images"}, {"path", QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)}},
        QVariantMap{{"name", "Bureau"}, {"path", QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)}}});
    const QString qml = QFileInfo::exists(app.applicationDirPath() + "/Eiga.qml") ? app.applicationDirPath() + "/Eiga.qml"
                                                                                  : QStringLiteral(EIGA_SOURCE_DIR "/Eiga.qml");
    view.setSource(QUrl::fromLocalFile(qml));
    if (view.status() != QQuickView::Ready) return 3;
    if (qEnvironmentVariableIsSet("EIGA_SIZE")) {
        const auto wh = qEnvironmentVariable("EIGA_SIZE").split('x');
        view.resize(wh.value(0).toInt(), wh.value(1).toInt());
    } else {
        view.resize(1180, 760);
    }
    view.show();
    if (qEnvironmentVariableIsSet("EIGA_CAPTURE")) {
        const int delay = qEnvironmentVariableIsSet("EIGA_DELAY") ? qEnvironmentVariableIntValue("EIGA_DELAY") : 2500;
        QTimer::singleShot(delay, &app, [&] { app.exit(view.grabWindow().save(qEnvironmentVariable("EIGA_CAPTURE")) ? 0 : 3); });
    }
    return app.exec();
}
