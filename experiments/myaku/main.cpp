// myaku — moniteur système de Sora.
// Une seule fenêtre par session : un second lancement (ou Ctrl+Maj+Échap, script KWin)
// appelle org.sora.Myaku.Activate sur la fenêtre existante.
#include "monitor.h"
#include "../common/sorathemeqml.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQuickImageProvider>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QTimer>

// Icônes d'applications : nom du thème (Sora, puis Adwaita et hicolor) ou chemin absolu.
class Icons : public QQuickImageProvider {
public:
    Icons() : QQuickImageProvider(Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requested) override {
        const QString name = QUrl::fromPercentEncoding(id.toUtf8());
        const QIcon icon = name.startsWith('/') ? QIcon(name) : QIcon::fromTheme(name);
        const int side = requested.width() > 0 ? requested.width() : 64;
        const QPixmap pixmap = icon.pixmap(side, side);
        if (size) *size = pixmap.size();
        return pixmap;
    }
};

class Activation : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Myaku")
public:
    explicit Activation(QQuickView *view) : view(view) {}
public slots:
    void Activate() {
        if (view->windowStates() & Qt::WindowMinimized) view->showNormal();
        view->show();
        view->raise();
        view->requestActivate();
    }
private:
    QQuickView *view;
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Myaku");
    app.setDesktopFileName("org.sora.Myaku");

    const bool test = qEnvironmentVariableIsSet("MYAKU_CAPTURE");
    auto bus = QDBusConnection::sessionBus();
    if (!test && bus.isConnected() && !bus.registerService("org.sora.Myaku")) {
        bus.call(QDBusMessage::createMethodCall("org.sora.Myaku", "/Myaku", "org.sora.Myaku", "Activate"));
        return 0;
    }

    // Dossiers d'icônes XDG (dont Flatpak) : sans thème de plateforme, Qt ne regarde que :/icons.
    QStringList iconPaths = QIcon::themeSearchPaths();
    QStringList dataDirs = qEnvironmentVariable("XDG_DATA_DIRS", "/usr/local/share:/usr/share").split(':', Qt::SkipEmptyParts);
    dataDirs.prepend(QDir::homePath() + "/.local/share");
    dataDirs << "/var/lib/flatpak/exports/share" << QDir::homePath() + "/.local/share/flatpak/exports/share";
    for (const QString &dir : dataDirs)
        if (!iconPaths.contains(dir + "/icons") && QDir(dir + "/icons").exists()) iconPaths << dir + "/icons";
    QIcon::setThemeSearchPaths(iconPaths);
    if (QIcon::themeName().isEmpty() || QIcon::themeName() == "hicolor")
        QIcon::setThemeName(QDir("/usr/share/icons/Sora").exists() ? "Sora" : "Adwaita");
    QIcon::setFallbackThemeName("hicolor");

    Monitor monitor;
    QQuickView view;
    view.setTitle("Myaku");
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    QString ui = qEnvironmentVariable("SORA_UI_PATH");
    if (ui.isEmpty()) ui = QFileInfo::exists(app.applicationDirPath() + "/ui/Sora/UI/qmldir") ? app.applicationDirPath() + "/ui"
                                                                                            : QStringLiteral(SORA_UI_DIR);
    view.engine()->addImportPath(ui);
    view.engine()->addImageProvider("icon", new Icons);
    SoraTheme theme;
    attachSoraTheme(view.engine(), &theme);
    view.rootContext()->setContextProperty("monitor", &monitor);
    view.rootContext()->setContextProperty("testFlags", qEnvironmentVariable("MYAKU_TEST"));
    const QString qml = QFileInfo::exists(app.applicationDirPath() + "/Myaku.qml") ? app.applicationDirPath() + "/Myaku.qml"
                                                                                   : QStringLiteral(MYAKU_SOURCE_DIR "/Myaku.qml");
    view.setSource(QUrl::fromLocalFile(qml));
    if (view.status() != QQuickView::Ready) return 3;
    if (qEnvironmentVariableIsSet("MYAKU_SIZE")) {
        const auto wh = qEnvironmentVariable("MYAKU_SIZE").split('x');
        view.resize(wh.value(0).toInt(), wh.value(1).toInt());
    } else {
        view.resize(1160, 740);
    }
    view.setMinimumSize(QSize(860, 600));

    Activation activation(&view);
    if (!test) bus.registerObject("/Myaku", &activation, QDBusConnection::ExportAllSlots);

    // Nom et version OpenGL (Mesa) par un contexte hors écran, une fois.
    {
        QOpenGLContext context;
        QOffscreenSurface surface;
        surface.create();
        if (context.create() && context.makeCurrent(&surface)) {
            auto *gl = context.functions();
            monitor.setGl(QString::fromLatin1(reinterpret_cast<const char *>(gl->glGetString(GL_RENDERER))),
                          QString::fromLatin1(reinterpret_cast<const char *>(gl->glGetString(GL_VERSION))));
            context.doneCurrent();
        }
    }
    monitor.start();
    view.show();

    if (test) {
        const int delay = qEnvironmentVariableIsSet("MYAKU_DELAY") ? qEnvironmentVariableIntValue("MYAKU_DELAY") : 3500;
        QTimer::singleShot(delay, &app, [&] { app.exit(view.grabWindow().save(qEnvironmentVariable("MYAKU_CAPTURE")) ? 0 : 3); });
    }
    return app.exec();
}

#include "main.moc"
