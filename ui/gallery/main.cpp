// Sora UI Gallery : tous les jetons, composants et contrôles, en sombre et en clair.
//   sora-gallery                      fenêtre interactive (suit le thème de Sora)
//   sora-gallery --capture DOSSIER    une image par page et par thème (référence visuelle)
#include "../../experiments/common/soralocale.h"
#include "../../experiments/common/soratheme.h"
#include <QDir>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickView>
#include <QTimer>

int main(int argc, char **argv) {
    QElapsedTimer started;
    started.start();
    QGuiApplication app(argc, argv);
    app.setApplicationName("Sora UI Gallery");
    app.setDesktopFileName("org.sora.Gallery");
    installQtTranslations(app);
    const QStringList args = app.arguments();
    const int captureAt = args.indexOf("--capture");
    const QString ui = qEnvironmentVariable("SORA_UI_PATH", QStringLiteral(SORA_UI_DIR));
    QQuickStyle::setStyle("Sora.Controls");
    QQuickView view;
    view.engine()->addImportPath(ui);
    SoraTheme theme;
    view.rootContext()->setContextProperty("soraTheme", &theme);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setTitle("Sora UI Gallery");
    view.resize(1100, 760);
    view.setSource(QUrl("qrc:/qt/qml/SoraGallery/Gallery.qml"));
    if (view.status() != QQuickView::Ready) return 1;
    QObject *root = view.rootObject();
    if (captureAt < 0) {
        root->setProperty("dark", theme.dark());
        QObject::connect(&theme, &SoraTheme::darkChanged, root, [&] { root->setProperty("dark", theme.dark()); });
        view.show();
        QTimer::singleShot(0, [&] { qInfo("première image en %lld ms", started.elapsed()); });
        return app.exec();
    }
    // Capture : chaque page en sombre puis en clair.
    const QString dir = args.value(captureAt + 1, QStringLiteral("."));
    QDir().mkpath(dir);
    const int pages = root->property("pageCount").toInt();
    int step = 0;
    view.show();
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        const int page = step / 2;
        const bool dark = step % 2 == 0;
        if (step > 0) {
            const int prev = step - 1;
            const QString name = QString("%1/%2-%3.png").arg(dir).arg(root->property("pageNames").toStringList().value(prev / 2)).arg(prev % 2 == 0 ? "sombre" : "clair");
            if (!view.grabWindow().save(name)) { app.exit(2); return; }
        }
        if (page >= pages) { app.quit(); return; }
        root->setProperty("dark", dark);
        root->setProperty("page", page);
        ++step;
    });
    clock.start(400);
    return app.exec();
}
