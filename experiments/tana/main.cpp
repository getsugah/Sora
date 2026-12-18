// tana                    logithèque
// tana FICHIER.deb        installer un paquet téléchargé (ouvert depuis Hako)
// tana --updates          ouvrir directement les mises à jour
// tana --check            vérification quotidienne (minuteur systemd de l'utilisateur) :
//                         notification s'il y a des mises à jour, Flathub mis à jour si demandé
#include "tana.h"
#include "debian.h"
#include "../common/sorathemeqml.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

// Notification quotidienne ; vrai si elle a été envoyée (le processus attend alors un clic).
static uint notify(int count, int security) {
    QSettings settings("Sora", "Tana");
    if (!count || !settings.value("notify", true).toBool()) return 0;
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    if (settings.value("notified").toString() == today) return 0;
    settings.setValue("notified", today);
    const QString title = count > 1 ? QString("%1 mises à jour disponibles").arg(count) : QString("Une mise à jour disponible");
    const QString body = security ? (security > 1 ? QString("Dont %1 correctifs de sécurité.").arg(security) : QString("Dont un correctif de sécurité."))
                                  : QString("À installer depuis Tana.");
    auto message = QDBusMessage::createMethodCall("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                                  "org.freedesktop.Notifications", "Notify");
    message << QString("Tana") << uint(0) << QString("org.sora.Tana") << title << body << QStringList{"default", "Voir"}
            << QVariantMap{{"desktop-entry", "org.sora.Tana"}} << int(-1);
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 5000);
    return reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty() ? reply.arguments().first().toUInt() : 0;
}

// Attend le clic sur la notification (ou sa fermeture) pour ouvrir les mises à jour.
class NotificationWatch : public QObject {
    Q_OBJECT
public:
    explicit NotificationWatch(uint id) : id(id) {
        auto bus = QDBusConnection::sessionBus();
        const QString service = "org.freedesktop.Notifications", path = "/org/freedesktop/Notifications";
        bus.connect(service, path, service, "ActionInvoked", this, SLOT(invoked(uint, QString)));
        bus.connect(service, path, service, "NotificationClosed", this, SLOT(closed(uint, uint)));
    }
public Q_SLOTS:
    void invoked(uint which, const QString &) {
        if (which != id) return;
        // Sous le minuteur systemd, un processus fils serait tué avec le service : unité à part.
        const QString self = QCoreApplication::applicationFilePath();
        if (qEnvironmentVariableIsSet("INVOCATION_ID") && !QStandardPaths::findExecutable("systemd-run").isEmpty())
            QProcess::startDetached("systemd-run", {"--user", "--collect", "--quiet", self, "--updates"});
        else QProcess::startDetached(self, {"--updates"});
        QCoreApplication::quit();
    }
    void closed(uint which, uint) { if (which == id) QTimer::singleShot(500, qApp, &QCoreApplication::quit); }
private:
    uint id;
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Tana");
    app.setOrganizationName("Sora");
    app.setDesktopFileName("org.sora.Tana");

    QString deb, page = "discover";
    bool check = false;
    for (const QString &arg : app.arguments().mid(1)) {
        if (arg == "--check") check = true;
        else if (arg == "--updates") page = "updates";
        else if (!arg.startsWith('-')) {
            const QUrl url(arg);
            deb = QFileInfo(url.isLocalFile() ? url.toLocalFile() : arg).absoluteFilePath();
        }
    }

    Debian::setInteractive(!check);
    Tana tana;
    if (check) {
        tana.backgroundCheck([&app](int count, int security) {
            const uint id = notify(count, security);
            if (!id) { app.quit(); return; }
            new NotificationWatch(id);
            app.setProperty("waiting", true);
            QTimer::singleShot(4 * 3600 * 1000, &app, &QCoreApplication::quit);   // notification ignorée
        });
        QTimer::singleShot(15 * 60 * 1000, &app, [&app] { if (!app.property("waiting").toBool()) app.quit(); });
        return app.exec();
    }

    QQuickView view;
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    QString ui = qEnvironmentVariable("SORA_UI_PATH");
    if (ui.isEmpty()) ui = QFileInfo::exists(app.applicationDirPath() + "/ui/Sora/UI/qmldir") ? app.applicationDirPath() + "/ui"
                                                                                            : QStringLiteral(SORA_UI_DIR);
    view.engine()->addImportPath(ui);
    SoraTheme theme;
    attachSoraTheme(view.engine(), &theme);
    view.rootContext()->setContextProperty("tana", &tana);
    view.rootContext()->setContextProperty("startPage", page);
    view.rootContext()->setContextProperty("testFlags", qEnvironmentVariable("TANA_TEST"));
    const QString qml = QFileInfo::exists(app.applicationDirPath() + "/Tana.qml") ? app.applicationDirPath() + "/Tana.qml"
                                                                                  : QStringLiteral(TANA_SOURCE_DIR "/Tana.qml");
    view.setSource(QUrl::fromLocalFile(qml));
    if (view.status() != QQuickView::Ready) return 3;
    QSize size(1120, 760);
    if (qEnvironmentVariableIsSet("TANA_SIZE")) {
        const auto wh = qEnvironmentVariable("TANA_SIZE").split('x');
        size = QSize(wh.value(0).toInt(), wh.value(1).toInt());
    }
    view.resize(size);
    view.setMinimumSize(QSize(760, 520));
    view.show();
    tana.start();
    if (!deb.isEmpty()) tana.openDeb(deb);

    if (qEnvironmentVariableIsSet("TANA_CAPTURE")) {
        const int delay = qEnvironmentVariableIsSet("TANA_DELAY") ? qEnvironmentVariableIntValue("TANA_DELAY") : 6000;
        QTimer::singleShot(delay, &app, [&] { app.exit(view.grabWindow().save(qEnvironmentVariable("TANA_CAPTURE")) ? 0 : 3); });
    }
    return app.exec();
}

#include "main.moc"
