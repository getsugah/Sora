#pragma once
#include "applications.h"
#include <QDBusConnection>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusMessage>
#include <QGuiApplication>
#include <QNetworkInformation>
#include <QFileInfo>
#include <QProcess>
#include <QQmlContext>
#include <QQuickView>
#include <QTimer>
#include <QSettings>
#include <LayerShellQt/Window>

// Test API is exported only with --selftest.
class Desktop : public QObject {
    bool calm = false;
    bool overviewShown = false;
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.DesktopTest")
    Q_PROPERTY(bool nativeSession READ nativeSession CONSTANT)
    Q_PROPERTY(bool sessionOpen READ sessionOpen NOTIFY sessionChanged)
    bool menuOpen = false;
    Q_PROPERTY(bool connected READ connected NOTIFY networkChanged)
    Q_PROPERTY(int dockSize READ dockSize NOTIFY preferencesChanged)
    Q_PROPERTY(bool solid READ solid NOTIFY preferencesChanged)
    Q_PROPERTY(bool indicators READ indicators NOTIFY preferencesChanged)
    Q_PROPERTY(QString secondScreen READ secondScreen NOTIFY preferencesChanged)
    Q_PROPERTY(bool autoHide READ autoHide NOTIFY preferencesChanged)
    // Menu des applications : 0 plein écran, 1 panneau, 2 compact.
    Q_PROPERTY(int launcherStyle READ launcherStyle NOTIFY preferencesChanged)
    Q_PROPERTY(QString hint READ hint NOTIFY hintChanged)
    Q_PROPERTY(int hintX READ hintX NOTIFY hintChanged)
    Q_PROPERTY(bool zen READ zen NOTIFY zenChanged)
    // Vue des fenêtres affichée (signalée par l'effet soraoverview) : le dock se montre.
    Q_PROPERTY(bool overview READ overviewOpen NOTIFY overviewChanged)
    QSettings settings{"Sora", "Minato"};
    int size = qBound(0, settings.value("size", 1).toInt(), 2);
    bool opaque = settings.value("solid", false).toBool();
    bool dots = settings.value("indicators", true).toBool();
    QString others = settings.value("secondScreen", "dock").toString();
    bool hiding = settings.value("autoHide", true).toBool();
    int menuStyle = qBound(0, settings.value("launcherStyle", 0).toInt(), 2);
    QString tooltip;
    int tooltipX = -1;
    QProcess samples[3];
public:
    Desktop() {
        QNetworkInformation::loadDefaultBackend();
        if (auto info = QNetworkInformation::instance())
            connect(info, &QNetworkInformation::reachabilityChanged, this, &Desktop::networkChanged);
    }
    ~Desktop() override {
        for (auto &p : samples) {
            if (p.state() == QProcess::NotRunning) continue;
            p.terminate();
            if (!p.waitForFinished(800)) { p.kill(); p.waitForFinished(800); }
        }
    }
    bool connected() const {
        auto info = QNetworkInformation::instance();
        return info && info->reachability() == QNetworkInformation::Reachability::Online;
    }
    int dockSize() const { return size; }
    bool solid() const { return opaque; }
    bool indicators() const { return dots; }
    // Autres écrans que le principal : "dock", "all" (dock et îlots) ou "none".
    QString secondScreen() const { return QStringList{"dock","all","none"}.contains(others) ? others : "dock"; }
    bool setSecondScreen(const QString &value) {
        if (!QStringList{"dock","all","none"}.contains(value)) return false;
        others = value;
        settings.setValue("secondScreen", value);
        settings.sync();
        emit preferencesChanged();
        return true;
    }
    // Masquage intelligent : le dock s'efface quand une fenêtre passe dessous et ne réserve
    // plus de place ; il revient au bord bas de l'écran.
    bool autoHide() const { return hiding; }
    void setAutoHide(bool value) {
        hiding = value;
        settings.setValue("autoHide", value);
        settings.sync();
        emit preferencesChanged();
    }
    int launcherStyle() const { return menuStyle; }
    bool setLauncherStyle(int value) {
        if (value < 0 || value > 2) return false;
        menuStyle = value;
        settings.setValue("launcherStyle", value);
        settings.sync();
        emit preferencesChanged();
        return true;
    }
    QString hint() const { return tooltip; }
    int hintX() const { return tooltipX; }
    // x : centre de l'icône nommée, depuis le bord gauche de son écran ; -1 : message au centre.
    Q_INVOKABLE void showHint(QString text, int x = -1) {
        if (tooltip == text && (text.isEmpty() || tooltipX == x)) return;
        tooltip = text;
        if (!text.isEmpty()) tooltipX = x;
        emit hintChanged();
    }
    Q_INVOKABLE void customize(int value, bool background, bool markers) {
        if (value < 0 || value > 2) return;
        size = value;
        opaque = background;
        dots = markers;
        settings.setValue("size", size);
        settings.setValue("solid", opaque);
        settings.setValue("indicators", dots);
        settings.sync();
        emit preferencesChanged();
        if (settings.status() != QSettings::NoError) emit saveFailed();
    }
    Q_INVOKABLE void resetDock() { customize(1, false, true); }
    Q_INVOKABLE void launch(int index) {
        if (index < 0 || index >= 3) return;
        // Only the shell uses Layer Shell. Demo windows need regular xdg-shell roles.
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.remove("QT_WAYLAND_SHELL_INTEGRATION");
        // Kagami et Fude : les applications réelles (Fude est à instance unique).
        const QString fude = QCoreApplication::applicationDirPath() + "/fude";
        const QString kagami = QCoreApplication::applicationDirPath() + "/kagami";
        const QString real = index == 2 ? fude : index == 1 ? kagami : QString();
        if (!real.isEmpty() && QFileInfo(real).isExecutable()) {
            QProcess process;
            process.setProgram(real);
            process.setProcessEnvironment(environment);
            qint64 pid = 0;
            if (process.startDetached(&pid)) moveToAppScope(index == 2 ? "org.sora.Fude" : "org.sora.Kagami", pid);
            return;
        }
        if (samples[index].state() != QProcess::NotRunning) return;
        samples[index].setProcessEnvironment(environment);
        samples[index].start(QCoreApplication::applicationDirPath()+"/sora-sample",
                             {QString::number(index)});
    }
    Q_INVOKABLE void overview() {
        showHint({});
        auto bus = QDBusConnection::sessionBus();
        auto request = [](QString action) {
            auto msg = QDBusMessage::createMethodCall("org.kde.KWin", "/Effects",
                                                       "org.kde.kwin.Effects", action);
            msg << QStringLiteral("soraoverview");
            return msg;
        };
        bus.asyncCall(request("unloadEffect"));
        QTimer::singleShot(100, this, [bus,request] { bus.asyncCall(request("loadEffect")); });
    }
    bool nativeSession() const {
        return QCoreApplication::arguments().contains("--session") &&
               !QCoreApplication::arguments().contains("--selftest");
    }
    bool sessionOpen() const { return menuOpen; }
    bool overviewOpen() const { return overviewShown; }
    void setOverview(bool shown) { if (overviewShown != shown) { overviewShown = shown; emit overviewChanged(); } }
    bool zen() const { return calm; }
    // Zen : le paysage seul, sans fenêtres, dock ni îlots.
    Q_INVOKABLE void toggleZen() {
        calm = !calm;
        if (calm && menuOpen) toggleSession();
        if (calm) showHint({});
        emit zenChanged();
    }
    Q_INVOKABLE void toggleSession() {
        menuOpen = !menuOpen;
        emit sessionChanged();
    }
    Q_INVOKABLE void sessionAction(QString action) {
        if (!menuOpen || !nativeSession()) return;
        toggleSession();
        systemAction(action);
    }
    // Menu de session et Hoshi : verrouiller, se déconnecter, mettre en veille, redémarrer, éteindre.
    void systemAction(const QString &action) {
        if (!nativeSession()) return;
        if (action == "logout") return leave();
        const bool lock = action == "lock";
        if (!lock && action != "poweroff" && action != "reboot" && action != "suspend") return;
        auto bus = lock ? QDBusConnection::sessionBus() : QDBusConnection::systemBus();
        auto msg = lock ? QDBusMessage::createMethodCall("org.freedesktop.ScreenSaver", "/ScreenSaver",
                "org.freedesktop.ScreenSaver", "Lock") :
            QDBusMessage::createMethodCall("org.freedesktop.login1", "/org/freedesktop/login1",
                "org.freedesktop.login1.Manager", action == "poweroff" ? "PowerOff" : action == "suspend" ? "Suspend" : "Reboot");
        if (!lock) msg << true;
        auto reply = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
        connect(reply, &QDBusPendingCallWatcher::finished, this, [this,reply] {
            if (reply->isError()) {
                showHint("Action indisponible ou refusée");
                QTimer::singleShot(3500, this, [this] { showHint({}); });
            }
            reply->deleteLater();
        });
    }
    Q_INVOKABLE void leave() { QCoreApplication::quit(); }
signals:
    void sessionChanged();
    void networkChanged();
    void preferencesChanged();
    void saveFailed();
    void hintChanged();
    void zenChanged();
    void overviewChanged();
    // Clic sur une icône du dock dans la vue des fenêtres (l'effet n'en montre qu'une image) :
    // abscisse du clic dans le dock et un point de l'écran concerné (un dock par écran).
    void dockRequested(int offset, int x, int y);
};

inline bool surface(QQuickView &view, Desktop &desktop, QObject &bridge,
                    const QString &source, const QString &scope,
                    LayerShellQt::Window::Layer layer, LayerShellQt::Window::Anchors anchors,
                    int zone) {
    auto *context = view.rootContext();
    context->setContextProperty("desktop", &desktop);
    context->setContextProperty("bridge", &bridge);
    view.setColor(Qt::transparent);
    auto panel = LayerShellQt::Window::get(&view);
    panel->setScope(scope);
    panel->setLayer(layer);
    panel->setAnchors(anchors);
    panel->setExclusiveZone(zone);
    panel->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    view.setSource(QUrl::fromLocalFile(source));
    if (view.status() != QQuickView::Ready) return false;
    view.show();
    return true;
}
