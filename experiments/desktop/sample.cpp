#include "hako.h"
#include "appimage.h"
#include "../common/sorathemeqml.h"
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QIcon>
#include <QPainter>
#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <QTimer>
#include <QFileInfo>
#include <QUrl>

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
    // Même action que « Ajouter aux applications » dans Hako, en ligne de commande.
    if (argc == 3 && QByteArray(argv[1]) == "--integrate") {
        QString name;
        const auto error = AppImage::integrate(QString::fromLocal8Bit(argv[2]), &name);
        if (!error.isEmpty()) { qCritical("%s", qPrintable(error)); return 1; }
        printf("%s\n", qPrintable(name));
        return 0;
    }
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
    // Sora UI : SORA_UI_PATH prioritaire, sinon les sources (compilation de développement).
    view.engine()->addImportPath(qEnvironmentVariable("SORA_UI_PATH", QStringLiteral(SORA_UI_DIR)));
    SoraTheme theme;
    attachSoraTheme(view.engine(), &theme);
    view.rootContext()->setContextProperty("kind", kind);
    // Hako : dossier à ouvrir (chemin ou URI file://, comme %U). Un fichier ouvre son dossier.
    QString start;
    if (kind == 0 && app.arguments().size() > 2) {
        const QString arg = app.arguments().at(2);
        const QUrl url(arg);
        start = url.isLocalFile() ? url.toLocalFile() : arg;
        const QFileInfo info(start);
        start = info.isDir() ? info.absoluteFilePath() : info.exists() ? info.absolutePath() : QString();
    }
    view.rootContext()->setContextProperty("startPath", start);
    view.setSource(QUrl::fromLocalFile(app.applicationDirPath()+"/Sample.qml"));
    if (view.status() != QQuickView::Ready) return 2;
    if (qEnvironmentVariableIsSet("SORA_SAMPLE_LIGHT"))
        view.engine()->singletonInstance<QObject *>("Sora.UI", "Theme")->setProperty("dark", false);
    view.show();
    // Capture de contrôle hors écran : SORA_SAMPLE_CAPTURE=fichier.png
    if (qEnvironmentVariableIsSet("SORA_SAMPLE_CAPTURE")) {
        if (qEnvironmentVariableIsSet("SORA_SAMPLE_SIZE")) {
            const auto wh = qEnvironmentVariable("SORA_SAMPLE_SIZE").split('x');
            view.resize(wh.value(0).toInt(), wh.value(1).toInt());
        }
        QTimer::singleShot(2500, &app, [&] {
            app.exit(view.grabWindow().save(qEnvironmentVariable("SORA_SAMPLE_CAPTURE")) ? 0 : 3);
        });
    }
    return app.exec();
}
