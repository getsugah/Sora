#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QTimer>
#include <QDir>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QQuickWindow::setDefaultAlphaBuffer(true);
    QQuickView view;
    view.setColor(Qt::transparent);
    view.setSource(QUrl::fromLocalFile(QDir::current().filePath("Desktop.qml")));
    if (view.status() != QQuickView::Ready) return 1;
    view.show();
    const QStringList names{"01-desktop", "02-windows", "03-overview", "desk", "windows", "overview", "empty", "active", "desk-numbers", "windows-numbers", "overview-numbers"};
    int page = 0;
    QTimer clock;
    QObject::connect(&clock, &QTimer::timeout, [&] {
        auto frame = view.grabWindow();
        if (page == 6 || page == 7) frame = frame.copy(916,1286,728,123);
        if (frame.isNull() || !frame.save(names[page]+".png"))
            return app.exit(1);
        if (++page == names.size()) return app.quit();
        view.rootObject()->setProperty("page", page >= 8 ? page - 8 : page % 3);
        view.rootObject()->setProperty("renderLayer", page >= 8 ? 1 : page / 3);
        view.rootObject()->setProperty("showWorkspaceNumbers", page >= 8);
    });
    clock.start(600);
    return app.exec();
}
