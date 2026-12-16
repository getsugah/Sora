// Suivi natif des fenêtres par org_kde_plasma_window_management (KWayland).
// KWin n'accorde ce protocole qu'aux clients dont le fichier .desktop déclare
// X-KDE-Wayland-Interfaces (voir docs/KWIN.md). Sans cet accès, available reste
// faux et le shell retombe sur l'ancien pont par script KWin.
#pragma once
#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QtDBus>
#include <algorithm>

class WindowTracker : public QObject {
    Q_OBJECT
    using PlasmaWindow = KWayland::Client::PlasmaWindow;
    KWayland::Client::Registry registry;
    KWayland::Client::PlasmaWindowManagement *management = nullptr;
    QList<QPointer<PlasmaWindow>> windows;
    QString currentDesktop;
    QString json = "[]";
    bool ready = false;

public:
    explicit WindowTracker(QObject *parent = nullptr) : QObject(parent) {
        if (!QGuiApplication::platformName().startsWith("wayland")) return;
        auto *connection = KWayland::Client::ConnectionThread::fromApplication(this);
        if (!connection) return;
        connect(&registry, &KWayland::Client::Registry::plasmaWindowManagementAnnounced, this,
                [this](quint32 name, quint32 version) {
            management = registry.createPlasmaWindowManagement(name, version, this);
            connect(management, &KWayland::Client::PlasmaWindowManagement::windowCreated, this, &WindowTracker::track);
            for (auto *w : management->windows()) track(w);
            ready = true;
            emit availableChanged();
            publish();
        });
        registry.create(connection);
        registry.setup();
        // Bureau courant : exposé par KWin sur le bus de session.
        QDBusInterface desktops("org.kde.KWin", "/VirtualDesktopManager", "org.kde.KWin.VirtualDesktopManager");
        currentDesktop = desktops.property("current").toString();
        QDBusConnection::sessionBus().connect("org.kde.KWin", "/VirtualDesktopManager",
            "org.kde.KWin.VirtualDesktopManager", "currentChanged", this, SLOT(desktopChanged(QString)));
    }
    bool available() const { return ready; }
    QString snapshot() const { return json; }

    // Active une fenêtre par son identifiant ; la sort de la réduction au besoin.
    bool activate(const QString &id) {
        for (const auto &w : std::as_const(windows)) {
            if (w && QString::fromUtf8(w->uuid()) == id) {
                if (w->isMinimized()) w->requestToggleMinimized();
                w->requestActivate();
                return true;
            }
        }
        return false;
    }

    // Demande la fermeture (comme le bouton de la fenêtre).
    bool close(const QString &id) {
        for (const auto &w : std::as_const(windows))
            if (w && QString::fromUtf8(w->uuid()) == id) { w->requestClose(); return true; }
        return false;
    }
    // Réduit la fenêtre (clic sur l'application déjà active dans le dock).
    bool minimize(const QString &id) {
        for (const auto &w : std::as_const(windows)) {
            if (w && QString::fromUtf8(w->uuid()) == id) {
                if (!w->isMinimized()) w->requestToggleMinimized();
                return true;
            }
        }
        return false;
    }

signals:
    void availableChanged();
    void snapshotChanged();

private slots:
    void desktopChanged(const QString &id) {
        currentDesktop = id;
        publish();
    }

private:
    void track(PlasmaWindow *w) {
        windows.append(w);
        for (auto signal : {&PlasmaWindow::titleChanged, &PlasmaWindow::appIdChanged, &PlasmaWindow::activeChanged,
                            &PlasmaWindow::skipTaskbarChanged, &PlasmaWindow::onAllDesktopsChanged,
                            &PlasmaWindow::minimizedChanged, &PlasmaWindow::geometryChanged})
            connect(w, signal, this, &WindowTracker::publish);
        connect(w, &PlasmaWindow::plasmaVirtualDesktopEntered, this, &WindowTracker::publish);
        connect(w, &PlasmaWindow::plasmaVirtualDesktopLeft, this, &WindowTracker::publish);
        connect(w, &PlasmaWindow::unmapped, this, [this, w] {
            windows.removeAll(w);
            publish();
        });
        publish();
    }
    bool visibleHere(const PlasmaWindow *w) const {
        const auto desktops = w->plasmaVirtualDesktops();
        return w->isOnAllDesktops() || desktops.isEmpty() || currentDesktop.isEmpty() || desktops.contains(currentDesktop);
    }
    // Même format que l'ancien pont : id, name (identifiant d'application), title, active,
    // plus rect [x, y, largeur, hauteur] pour le dock de chaque écran.
    void publish() {
        QList<QJsonObject> rows;
        for (const auto &w : std::as_const(windows)) {
            if (!w || !w->isValid() || w->skipTaskbar() || !visibleHere(w)) continue;
            rows.append({{"id", QString::fromUtf8(w->uuid())}, {"name", w->appId()},
                         {"title", w->title()}, {"active", w->isActive()}, {"reduced", w->isMinimized()},
                         {"rect", QJsonArray{w->geometry().x(), w->geometry().y(),
                                             w->geometry().width(), w->geometry().height()}}});
        }
        std::sort(rows.begin(), rows.end(), [](const QJsonObject &a, const QJsonObject &b) {
            return a["id"].toString() < b["id"].toString();
        });
        QJsonArray array;
        for (const auto &row : rows) array.append(row);
        const auto next = QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
        if (next == json) return;
        json = next;
        emit snapshotChanged();
    }
};
