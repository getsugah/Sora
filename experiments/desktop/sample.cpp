#include "hako.h"
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QIcon>
#include <QPainter>
#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>

class Icons : public QQuickImageProvider {
public:
    Icons() : QQuickImageProvider(Pixmap) {}
    QPixmap requestPixmap(const QString &name, QSize *size, const QSize &requested) override {
        auto pixmap = QIcon::fromTheme(name).pixmap(requested);
        if (pixmap.isNull()) {
            pixmap = QPixmap(requested);
            pixmap.fill(Qt::transparent);
            QPainter painter(&pixmap);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setWindow(0,0,20,20);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor("#b8d5ef"));
            if (name.startsWith("drive-")) {
                painter.drawRoundedRect(1,4,18,13,3,3);
                painter.setBrush(QColor("#365270"));
                painter.drawRoundedRect(2,10,16,6,2,2);
                painter.setBrush(QColor("#87e6bf"));
                painter.drawEllipse(13,12,2,2);
            } else {
                painter.drawRoundedRect(4,1,12,18,2,2);
            }
        }
        if (size) *size = pixmap.size();
        return pixmap;
    }
};

int main(int argc, char **argv) {
    if (qEnvironmentVariableIsSet("SORA_SAMPLE_HOME")) qputenv("HOME", qgetenv("SORA_SAMPLE_HOME"));
    QGuiApplication app(argc, argv);
    const int kind = app.arguments().value(1).toInt();
    if (kind < 0 || kind > 2) return 1;
    const QStringList names{"Hako", "Kagami", "Fude"};
    QGuiApplication::setDesktopFileName("sora-sample-" + QString::number(kind));
    qmlRegisterType<Hako>("Sora.Files", 1, 0, "HakoModel");
    QQuickView view;
    if (kind == 0) {
        QIcon::setFallbackThemeName("Adwaita");
        view.engine()->addImageProvider("places", new Icons);
    }
    view.setTitle(names[kind]);
    view.setFlags(Qt::Window | Qt::FramelessWindowHint);
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.rootContext()->setContextProperty("kind", kind);
    view.setSource(QUrl::fromLocalFile(app.applicationDirPath()+"/Sample.qml"));
    if (view.status() != QQuickView::Ready) return 2;
    view.show();
    return app.exec();
}
