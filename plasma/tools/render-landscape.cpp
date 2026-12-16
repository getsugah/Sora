#include <QGuiApplication>
#include <QQuickView>
#include <QTimer>
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QQuickView view;
    view.setSource(QUrl::fromLocalFile(argv[1]));
    view.resize(2560, 1440);
    view.show();
    QTimer::singleShot(2500, [&] { view.grabWindow().save(argv[2]); app.quit(); });
    return app.exec();
}
