#include <QQuickItem>
#include "status.h"
#include "desktop.h"
#include "settings.h"
#include "devices.h"
#include "applications.h"
#include "windowtracker.h"
#include <QQmlEngine>
#include <QIcon>
#include <QScreen>
#include <LayerShellQt/Shell>
#include <LayerShellQt/Window>
#include <QtDBus>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include "../common/sorathemeqml.h"
#include "audiodevices.h"
#include "outputs.h"
#include "dockmenu.h"
#include "tray.h"
#include "snap.h"
#include "kioku.h"
#include "karakuri.h"
#include "clipboard.h"
#include "controlcenter.h"
#include "hoshi.h"
#include "keystate.h"
#include "radiostate.h"
#include "specialkeys.h"
#include "mado.h"
#include "tomo.h"
#include "madomonitor.h"
#include "madosources.h"
#include "polkitagent.h"
#include "volumes.h"

class Bridge : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Probe")
    Q_PROPERTY(QString snapshot READ snapshot NOTIFY changed)
    Q_PROPERTY(bool native READ native NOTIFY changed)
    QDBusMessage pending;
    WindowTracker *tracker = nullptr;
    QTimer expiry;
    QString data = "[]";
    QString queued;
public:
    Bridge() {
        expiry.setSingleShot(true);
        connect(&expiry, &QTimer::timeout, this, [this]{ activate({}); });
    }
    // Suivi natif prioritaire ; le pont par script KWin reste le secours.
    void useTracker(WindowTracker *t) {
        tracker = t;
        connect(t, &WindowTracker::snapshotChanged, this, &Bridge::changed);
        connect(t, &WindowTracker::availableChanged, this, &Bridge::changed);
    }
    bool native() const { return tracker && tracker->available(); }
    QString snapshot() const { return native() ? tracker->snapshot() : data; }
    // Réduire n'existe qu'en mode natif ; sinon, activer comme avant.
    Q_INVOKABLE void minimize(QString id) {
        if (!(native() && tracker->minimize(id))) activate(id);
    }
    Q_INVOKABLE void activate(QString id) {
        if (native() && id != "stop" && !id.isEmpty() && tracker->activate(id)) return;
        if (!expiry.isActive()) {
            queued = id;
            return;
        }
        expiry.stop();
        QDBusConnection::sessionBus().send(pending.createReply(QVariant(id)));
    }
signals:
    void changed();
public slots:
    void finish() { activate("stop"); }
    void activateWindow(QString id) { activate(id); }
    void minimizeWindow(QString id) { minimize(id); }
    void closeWindow(QString id) { if (native()) tracker->close(id); }
    void shutdown() { QTimer::singleShot(0, qApp, &QCoreApplication::quit); }
    void publish(QString json) {
        if (json == data) return;
        data = json;
        if (native()) return;
        emit changed();
    }
    // KWin scripts initiate D-Bus calls. Reply when the panel has a request.
    QString next() {
        if (!queued.isEmpty()) return std::exchange(queued, QString());
        setDelayedReply(true);
        pending = message();
        expiry.start(15000);
        return {};
    }
};

// Seule action Zen exposée au raccourci global (script KWin launcher.js).
class ZenControl : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Zen")
    Desktop &desktop;
public:
    explicit ZenControl(Desktop &d) : desktop(d) {}
public slots:
    void toggle() { desktop.toggleZen(); }
};

class VolumeControl : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Volume")
    QuickStatus &status;
public:
    explicit VolumeControl(QuickStatus &s) : status(s) {}
public slots:
    void increase() { status.adjust(1); }
    void decrease() { status.adjust(-1); }
    void toggleMute() { status.adjust(0); }
};

// Appelé par l'effet soraoverview à l'ouverture et à la fermeture de la vue des fenêtres.
class OverviewControl : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Overview")
    Desktop &desktop;
public:
    explicit OverviewControl(Desktop &d) : desktop(d) {}
public slots:
    void shown(bool value) { desktop.setOverview(value); }
    // « abscisse x y » en texte : DBusCall de KWin ne transmet pas les nombres de QML en entiers.
    void dock(const QString &request) {
        const QStringList v = request.split(' ');
        if (v.size() == 3) emit desktop.dockRequested(v[0].toInt(), v[1].toInt(), v[2].toInt());
    }
};

int main(int argc, char **argv) {
    LayerShellQt::Shell::useLayerShell();
    QGuiApplication app(argc, argv);
    if (argc < 2) return 2;
    Bridge bridge;
    WindowTracker tracker;
    bridge.useTracker(&tracker);
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerObject("/Panel", &bridge, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties)
        || !bus.registerService("org.sora.Probe")) return 3;
    if (app.arguments().contains("--desktop")) {
        using W = LayerShellQt::Window;
        Desktop desktop;
        Applications apps;
        Devices devices;
        SessionSettings settings(desktop, devices);
        if (!bus.registerService("org.sora.Settings1") ||
            !bus.registerObject("/org/sora/Settings", &settings, QDBusConnection::ExportAllSlots)) return 5;
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/SettingsTest", &settings, QDBusConnection::ExportAllInvokables | QDBusConnection::ExportAllProperties)) return 5;
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/DeviceTest", &devices, QDBusConnection::ExportAllProperties)) return 5;
        QIcon::setFallbackThemeName("Adwaita");
        if (!bus.registerObject("/Applications", &apps, QDBusConnection::ExportAllSlots)) return 5;
        ZenControl zenControl(desktop);
        if (!bus.registerObject("/Zen", &zenControl, QDBusConnection::ExportAllSlots)) return 5;
        OverviewControl overviewControl(desktop);
        if (!bus.registerObject("/Overview", &overviewControl, QDBusConnection::ExportAllSlots)) return 5;
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/AppTest", &apps, QDBusConnection::ExportAllInvokables | QDBusConnection::ExportAllProperties)) return 5;
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/Test", &desktop, QDBusConnection::ExportAllInvokables | QDBusConnection::ExportAllProperties)) return 5;
        QuickStatus status(desktop.nativeSession());
        VolumeControl volumeControl(status);
        if (!bus.registerObject("/Volume", &volumeControl, QDBusConnection::ExportAllSlots)) return 5;
        AudioDevices audio;
        ControlCenter control(settings, devices);
        if (!bus.registerObject("/ControlCenter", &control, QDBusConnection::ExportAllSlots)) return 5;
        QObject::connect(&audio, &AudioDevices::chosen, &status, &QuickStatus::reread);
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/AudioTest", &audio, QDBusConnection::ExportAllInvokables | QDBusConnection::ExportAllProperties)) return 5;
        DockMenu dockMenu;
        Tray tray;
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/TrayTest", &tray, QDBusConnection::ExportAllSlots)) return 5;
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/DockMenuTest", &dockMenu, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties)) return 5;
        Mado mado;
        MadoMonitor madoMonitor;
        MadoSources madoSources(mado);
        auto configureMado = [&] {
            auto options = settings.madoOptions();
            madoSources.configure(options.take("madoMedia").toBool(), options.take("madoProgress").toBool());
            madoMonitor.configure(options);
        };
        QObject::connect(&settings, &SessionSettings::madoChanged, &madoMonitor, configureMado);
        configureMado();
        if (!bus.registerObject("/Mado", &mado, QDBusConnection::ExportAllSlots)) return 5;
        // Tomo : tuile du centre de contrôle, et application active pour son capteur facultatif.
        TomoLink tomo;
        ActiveApplication activeApplication;
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/TomoTest", &tomo, QDBusConnection::ExportAllInvokables | QDBusConnection::ExportAllProperties)) return 5;
        if (!bus.registerObject("/ActiveApplication", &activeApplication, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) return 5;
        QObject::connect(&bridge, &Bridge::changed, &activeApplication, [&] { activeApplication.update(bridge.snapshot()); });
        activeApplication.update(bridge.snapshot());
        Snap snap;
        if (!bus.registerObject("/Snap", &snap, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties)) return 5;
        KiokuMemories kioku([&apps](const QString &app, bool another) { return apps.reopen(app, another); });
        if (!bus.registerObject("/Kioku", &kioku, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties)) return 5;
        // Dossiers automatisés : progression dans l'îlot du haut (Mado).
        KarakuriFolders karakuri([&mado](const QVariantMap &fields) { mado.setLocal("karakuri", fields, 10); });
        if (!bus.registerObject("/Karakuri", &karakuri, QDBusConnection::ExportAllSlots)) return 5;
        Clipboard clipboard;
        if (!bus.registerObject("/Clipboard", &clipboard, QDBusConnection::ExportAllSlots)) return 5;
        // Clés et disques amovibles montés au branchement (UDisks2), visibles dans Hako.
        Volumes automount(!app.arguments().contains("--selftest"));
        // Avant les vues : détruit après elles (la vue de Hoshi le lit jusqu'à sa fermeture).
        Hoshi hoshi(apps, desktop, settings, clipboard);
        if (!bus.registerObject("/Hoshi", &hoshi, QDBusConnection::ExportAllSlots)) return 5;
        // Agent polkit : avant les vues, sa fenêtre le lit jusqu'à la fin.
        PolkitAgent polkit;
        QQuickView hint, launcher, menu, zen, controlView, dockMenuView, snapView, clipboardView, hoshiView, polkitView;
        // Sora UI et thème partagé pour chaque surface (un moteur QML par vue).
        auto prepare = [&](QQuickView &view) {
            view.engine()->addImportPath(qEnvironmentVariable("SORA_UI_PATH", QStringLiteral(SORA_UI_DIR)));
            attachSoraTheme(view.engine(), settings.theme());
        };
        for (auto *view : {&hint, &launcher, &menu, &zen, &controlView, &dockMenuView, &snapView, &clipboardView, &hoshiView, &polkitView}) prepare(*view);
        launcher.rootContext()->setContextProperty("apps", &apps);
        launcher.engine()->addImageProvider("apps", apps.icons());
        QObject::connect(&settings, &SessionSettings::errorChanged, &desktop, [&] {
            if (settings.error().isEmpty()) return;
            desktop.showHint(settings.error());
            QTimer::singleShot(3500, &desktop, [&] { desktop.showHint({}); });
        });
        const QString path = QCoreApplication::applicationDirPath() + "/";
        const auto all = W::Anchors(W::AnchorTop) | W::AnchorBottom | W::AnchorLeft | W::AnchorRight;
        // Fond, îlots et dock : une surface par écran (outputs.h).
        auto before = [&](QQuickView &view, const QString &kind) {
            prepare(view);
            auto *context = view.rootContext();
            context->setContextProperty("sessionSettings", &settings);
            if (kind == "background") return;
            context->setContextProperty("dockMenu", &dockMenu);
            context->setContextProperty("apps", &apps);
            view.engine()->addImageProvider("apps", apps.icons());
            if (kind == "top") {
                context->setContextProperty("mado", &mado);
                context->setContextProperty("madoMonitor", &madoMonitor);
                context->setContextProperty("tray", &tray);
                view.engine()->addImageProvider("tray", tray.icons());
                context->setContextProperty("quickStatus", &status);
                context->setContextProperty("control", &control);
            }
        };
        auto after = [&](QQuickView &view, const QString &kind) {
            if (kind != "top") return;
            // Seuls les îlots reçoivent les clics ; le reste de la barre laisse passer.
            QPointer<QQuickView> top(&view);
            QPointer<QQuickItem> island = view.rootObject()->findChild<QQuickItem *>("madoIsland");
            auto updateMask = [top, island, &desktop] {
                if (!top || !top->rootObject()) return;
                const int width = top->rootObject()->property("rightWidth").toInt();
                auto mask = QRegion(16, 10, top->rootObject()->property("leftWidth").toInt(), 36) |
                            QRegion(top->width()-16-width, 10, width, 36);
                if (island && island->isVisible() && !desktop.zen()) {
                    const QRectF bounds(island->x(), island->y(), island->width(), island->height());
                    mask |= bounds.toAlignedRect();
                }
                if (top->mask() != mask) top->setMask(mask);
            };
            if (island) {
                for (auto signal : {&QQuickItem::xChanged, &QQuickItem::widthChanged, &QQuickItem::heightChanged,
                                    &QQuickItem::visibleChanged})
                    QObject::connect(island.data(), signal, &view, updateMask);
                QObject::connect(&desktop, &Desktop::zenChanged, &view, updateMask);
            }
            QObject::connect(&settings, &SessionSettings::appearanceChanged, &view, updateMask);
            QObject::connect(&settings, &SessionSettings::numberChanged, &view, updateMask);
            QObject::connect(&bridge, &Bridge::changed, &view, updateMask);
            QObject::connect(&view, &QWindow::widthChanged, &view, updateMask);
            QObject::connect(&status, &QuickStatus::changed, &view, updateMask);
            QObject::connect(&tray, &Tray::changed, &view, [updateMask] { QTimer::singleShot(0, updateMask); });
            updateMask();
        };
        Outputs outputs(desktop, bridge, path, before, after);
        if (!outputs.start()) return 4;
        QQuickView osd;
        prepare(osd);
        osd.setColor(Qt::transparent);
        osd.setFlag(Qt::WindowTransparentForInput);
        auto osdLayer = W::get(&osd);
        osdLayer->setScope("utility");
        osdLayer->setLayer(W::LayerOverlay);
        osdLayer->setAnchors(W::AnchorBottom);
        osdLayer->setMargins(QMargins(0, 0, 0, 96));
        osdLayer->setExclusiveZone(-1);
        osdLayer->setKeyboardInteractivity(W::KeyboardInteractivityNone);
        osd.setSource(QUrl::fromLocalFile(path + "StatusOsd.qml"));
        QTimer osdExpiry;
        osdExpiry.setSingleShot(true);
        QObject::connect(&osdExpiry, &QTimer::timeout, &osd, &QQuickView::hide);
        auto showOsd = [&](const QString &label, const QString &indicator, int level, bool muted,
                           const QString &glyph = QStringLiteral("sound")) {
            auto *card = osd.rootObject();
            if (!card) return;
            card->setProperty("label", label);
            card->setProperty("indicator", indicator);
            card->setProperty("level", level);
            card->setProperty("muted", muted);
            card->setProperty("glyph", glyph);
            outputs.place(osd);
            osd.show();
            osdExpiry.start(1150);
        };
        QObject::connect(&status, &QuickStatus::volumeAdjusted, &osd, [&](int level, bool muted) {
            showOsd(QStringLiteral("Volume"), {}, level, muted);
        });
        QObject::connect(&control, &ControlCenter::brightnessAdjusted, &osd, [&](int level) {
            showOsd(QStringLiteral("Luminosité"), {}, level, false, QStringLiteral("brightness"));
        });
        // Touche avion des portables : le noyau bascule les radios, le shell l'annonce.
        RadioState radios;
        QObject::connect(&radios, &RadioState::airplaneChanged, &osd, [&](bool on) {
            showOsd(on ? QStringLiteral("Mode avion activé") : QStringLiteral("Mode avion désactivé"), {}, -1, false,
                    QStringLiteral("airplane"));
        });
        // F6 des IdeaPad et Yoga : le micrologiciel bloque le pavé tactile, le shell l'annonce.
        SpecialKeys specialKeys;
        QObject::connect(&specialKeys, &SpecialKeys::touchpadChanged, &osd, [&](bool on) {
            showOsd(on ? QStringLiteral("Pavé tactile activé") : QStringLiteral("Pavé tactile désactivé"), {}, -1, false,
                    QStringLiteral("touchpad"));
        });
        KeyState keyState;
        QObject::connect(&keyState, &KeyState::lockChanged, &osd, [&](bool numeric, bool locked) {
            const auto key = numeric ? QStringLiteral("Verr. Num") : QStringLiteral("Verr. Maj");
            showOsd(key + (locked ? QStringLiteral(" activé") : QStringLiteral(" désactivé")),
                    numeric ? QStringLiteral("123") : QStringLiteral("A"), -1, false);
        });
        if (app.arguments().contains("--selftest") &&
            !bus.registerObject("/OutputTest", &outputs, QDBusConnection::ExportAllSlots)) return 5;
        // Écran principal changé dans la page Écrans : relire la priorité KScreen.
        // Seulement si la liste des écrans a changé : chaque lecture lance kscreen-doctor.
        QVariant knownScreens;
        QObject::connect(&devices, &Devices::changed, &outputs, [&] {
            if (devices.busy()) return;
            const QVariant now = devices.state().value("screens");
            if (now == knownScreens) return;
            knownScreens = now;
            outputs.queryMain();
        });
        // KWin 6.3 donne le type « normal » à toute portée inconnue, et son effet Échelle agrandit
        // alors la surface plein écran depuis le centre : les menus arrivaient en biais. « utility »
        // n'est animé ni par Échelle ni par le fondu des menus ; seule reste l'animation de Sora.
        static const QString popupScope = QStringLiteral("utility");
        auto aboveDock = [&](QQuickView &view, const QString &name, const QString &file,
                             W::KeyboardInteractivity keyboard) {
            view.rootContext()->setContextProperty("desktop", &desktop);
            view.setColor(Qt::transparent);
            auto popup = W::get(&view);
            popup->setScope(popupScope);
            popup->setLayer(W::LayerTop);
            const bool upper = name == "sora-session";
            // Menu des applications : tout l'écran, transparent hors de son contenu (un clic y
            // ferme le menu) ; le style (plein écran, panneau, compact) est dessiné en QML.
            const bool cover = name == "sora-applications";
            popup->setAnchors(cover ? W::Anchors(W::AnchorTop) | W::AnchorBottom | W::AnchorLeft | W::AnchorRight
                              : upper ? W::Anchors(W::AnchorTop) | W::AnchorRight : W::Anchors(W::AnchorBottom));
            popup->setExclusiveZone(cover ? -1 : 0);
            if (cover) view.setResizeMode(QQuickView::SizeRootObjectToView);
            // Dock masqué automatiquement : il ne réserve plus sa place, la marge la reprend.
            auto margins = [&desktop, popup, upper, cover] {
                popup->setMargins(cover ? QMargins() : upper ? QMargins(0, 0, 16, 0) : QMargins(0, 0, 0, desktop.autoHide() ? 92 : 8));
            };
            margins();
            QObject::connect(&desktop, &Desktop::preferencesChanged, &view, margins);
            popup->setKeyboardInteractivity(keyboard);
            view.setSource(QUrl::fromLocalFile(path + file));
            return view.status() == QQuickView::Ready;
        };
        if (!aboveDock(launcher, "sora-applications", "Launcher.qml", W::KeyboardInteractivityExclusive)) return 4;
        QObject::connect(&apps, &Applications::openedChanged, &launcher, [&] {
            if (apps.opened()) { desktop.showHint({}); outputs.place(launcher); }
            launcher.setVisible(apps.opened());
        });
        menu.rootContext()->setContextProperty("quickStatus", &status);
        menu.rootContext()->setContextProperty("sessionSettings", &settings);
        if (!aboveDock(menu, "sora-session", "SessionMenu.qml", W::KeyboardInteractivityExclusive)) return 4;
        QObject::connect(&desktop, &Desktop::sessionChanged, &menu, [&] {
            if (desktop.sessionOpen()) { apps.close(); outputs.place(menu); }
            menu.setVisible(desktop.sessionOpen());
        });
        QObject::connect(&apps, &Applications::openedChanged, &menu, [&] {
            if (apps.opened() && desktop.sessionOpen()) desktop.toggleSession();
        });
        // Centre de contrôle : surface transparente sur tout l'écran (un clic hors du panneau
        // le ferme), panneau sous l'îlot de droite, clavier exclusif (Échap, Tab).
        for (auto [name, object] : std::initializer_list<std::pair<const char *, QObject *>>{
                 {"quickStatus", &status}, {"sessionSettings", &settings}, {"audio", &audio},
                 {"control", &control}, {"desktop", &desktop}, {"tomo", &tomo}, {"apps", &apps}})
            controlView.rootContext()->setContextProperty(name, object);
        controlView.setColor(Qt::transparent);
        controlView.setResizeMode(QQuickView::SizeRootObjectToView);
        {
            auto layer = W::get(&controlView);
            layer->setScope(popupScope);  // sora-control
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(all);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityExclusive);
            controlView.setSource(QUrl::fromLocalFile(path + "ControlCenter.qml"));
            if (controlView.status() != QQuickView::Ready) return 4;
        }
        QObject::connect(&control, &ControlCenter::openChanged, &controlView, [&] {
            if (control.isOpen() && !controlView.isVisible()) {
                desktop.showHint({});
                apps.close();
                if (desktop.sessionOpen()) desktop.toggleSession();
                audio.refresh();
                outputs.place(controlView);
            }
            controlView.setVisible(control.isOpen());
        });
        QObject::connect(&desktop, &Desktop::sessionChanged, &control, [&] { if (desktop.sessionOpen()) control.close(); });
        QObject::connect(&apps, &Applications::openedChanged, &control, [&] { if (apps.opened()) control.close(); });
        QObject::connect(&desktop, &Desktop::zenChanged, &control, [&] { if (desktop.zen()) control.close(); });
        QObject::connect(&desktop, &Desktop::overviewChanged, &control, &ControlCenter::close);
        hint.setFlag(Qt::WindowTransparentForInput);
        if (!aboveDock(hint, "sora-minato-hint", "DockHint.qml", W::KeyboardInteractivityNone)) return 4;
        W::get(&hint)->setAnchors(W::Anchors(W::AnchorBottom) | W::AnchorLeft | W::AnchorRight);
        hint.setResizeMode(QQuickView::SizeRootObjectToView);
        QObject::connect(&desktop, &Desktop::hintChanged, &hint, [&] {
            if (!desktop.hint().isEmpty() && !hint.isVisible()) outputs.place(hint);
            hint.setVisible(!desktop.hint().isEmpty());
        });
        // Menu du dock : surface transparente sur tout l'écran (un clic hors du menu le ferme),
        // au-dessus du dock, clavier exclusif pour Échap et les flèches.
        dockMenuView.rootContext()->setContextProperty("dockMenu", &dockMenu);
        dockMenuView.rootContext()->setContextProperty("apps", &apps);
        dockMenuView.rootContext()->setContextProperty("bridge", &bridge);
        dockMenuView.rootContext()->setContextProperty("desktop", &desktop);
        dockMenuView.rootContext()->setContextProperty("tray", &tray);
        dockMenuView.rootContext()->setContextProperty("kioku", &kioku);
        dockMenuView.engine()->addImageProvider("apps", apps.icons());
        dockMenuView.setColor(Qt::transparent);
        dockMenuView.setResizeMode(QQuickView::SizeRootObjectToView);
        {
            auto layer = W::get(&dockMenuView);
            layer->setScope(popupScope);  // sora-dock-menu
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(all);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityExclusive);
            dockMenuView.setSource(QUrl::fromLocalFile(path + "DockMenu.qml"));
            if (dockMenuView.status() != QQuickView::Ready) return 4;
        }
        QObject::connect(&dockMenu, &DockMenu::changed, &dockMenuView, [&] {
            if (dockMenu.isOpen()) {
                desktop.showHint({});
                apps.close();
                control.close();
                if (desktop.sessionOpen()) desktop.toggleSession();
                outputs.place(dockMenuView);
            }
            dockMenuView.setVisible(dockMenu.isOpen());
        });
        QObject::connect(&apps, &Applications::openedChanged, &dockMenu, [&] { if (apps.opened()) dockMenu.close(); });
        QObject::connect(&desktop, &Desktop::sessionChanged, &dockMenu, [&] { if (desktop.sessionOpen()) dockMenu.close(); });
        QObject::connect(&desktop, &Desktop::zenChanged, &dockMenu, &DockMenu::close);
        QObject::connect(&desktop, &Desktop::overviewChanged, &dockMenu, &DockMenu::close);
        QObject::connect(&control, &ControlCenter::openChanged, &dockMenu, [&] { if (control.isOpen()) dockMenu.close(); });
        // Dispositions depuis le bouton agrandir : sous le pointeur, sans prendre le clavier
        // (la fenêtre visée garde le focus) ; marges comptées depuis le bord de l'écran.
        snapView.rootContext()->setContextProperty("snap", &snap);
        snapView.setColor(Qt::transparent);
        {
            auto layer = W::get(&snapView);
            layer->setScope(popupScope);  // sora-snap
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(W::Anchors(W::AnchorTop) | W::AnchorLeft);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityNone);
            snapView.setSource(QUrl::fromLocalFile(path + "SnapMenu.qml"));
            if (snapView.status() != QQuickView::Ready) return 4;
        }
        QObject::connect(&snap, &Snap::changed, &snapView, [&] {
            if (!snap.isOpen()) return snapView.hide();
            QScreen *screen = QGuiApplication::screenAt(snap.point());
            if (!screen) screen = outputs.main();
            outputs.touch(screen->name());
            outputs.place(snapView);
            const QRect area = screen->geometry();
            const int w = snapView.width(), h = snapView.height();
            const int x = std::clamp(snap.point().x() - w / 2, area.left() + 8, std::max(area.left() + 8, area.right() - w - 8));
            int y = snap.point().y() + 18;
            if (y + h > area.bottom() - 8) y = snap.point().y() - 18 - h;
            snap.setMenuPos({x, y});
            W::get(&snapView)->setMargins(QMargins(x - area.left(), y - area.top(), 0, 0));
            snapView.show();
        });
        QObject::connect(&apps, &Applications::openedChanged, &snap, [&] { if (apps.opened()) snap.close(); });
        QObject::connect(&dockMenu, &DockMenu::changed, &snap, [&] { if (dockMenu.isOpen()) snap.close(); });
        QObject::connect(&desktop, &Desktop::zenChanged, &snap, &Snap::close);
        QObject::connect(&desktop, &Desktop::overviewChanged, &snap, &Snap::close);
        // Presse-papiers (Super+V, script launcher.js) : centré sur l'écran du pointeur, clavier exclusif.
        clipboardView.rootContext()->setContextProperty("clipboard", &clipboard);
        clipboardView.engine()->addImageProvider("clip", clipboard.images());
        clipboardView.setColor(Qt::transparent);
        {
            auto layer = W::get(&clipboardView);
            layer->setScope(popupScope);  // sora-clipboard
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(W::Anchors());
            layer->setExclusiveZone(0);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityExclusive);
            clipboardView.setSource(QUrl::fromLocalFile(path + "ClipboardPanel.qml"));
            if (clipboardView.status() != QQuickView::Ready) return 4;
        }
        QObject::connect(&clipboard, &Clipboard::openChanged, &clipboardView, [&] {
            if (clipboard.isOpen()) {
                desktop.showHint({});
                apps.close();
                control.close();
                dockMenu.close();
                snap.close();
                if (desktop.sessionOpen()) desktop.toggleSession();
                outputs.place(clipboardView);
            }
            clipboardView.setVisible(clipboard.isOpen());
        });
        QObject::connect(&clipboard, &Clipboard::copied, &desktop, [&] {
            desktop.showHint(QStringLiteral("Copié"));
            QTimer::singleShot(1500, &desktop, [&] { if (desktop.hint() == QStringLiteral("Copié")) desktop.showHint({}); });
        });
        QObject::connect(&apps, &Applications::openedChanged, &clipboard, [&] { if (apps.opened()) clipboard.close(); });
        QObject::connect(&dockMenu, &DockMenu::changed, &clipboard, [&] { if (dockMenu.isOpen()) clipboard.close(); });
        QObject::connect(&desktop, &Desktop::sessionChanged, &clipboard, [&] { if (desktop.sessionOpen()) clipboard.close(); });
        QObject::connect(&control, &ControlCenter::openChanged, &clipboard, [&] { if (control.isOpen()) clipboard.close(); });
        QObject::connect(&desktop, &Desktop::zenChanged, &clipboard, &Clipboard::close);
        QObject::connect(&desktop, &Desktop::overviewChanged, &clipboard, &Clipboard::close);
        // Hoshi (Super+Espace, frappe dans la vue Super) : surface plein écran transparente,
        // un clic à côté ferme ; clavier exclusif.
        hoshiView.rootContext()->setContextProperty("hoshi", &hoshi);
        hoshiView.engine()->addImageProvider("apps", apps.icons());
        hoshiView.setColor(Qt::transparent);
        hoshiView.setResizeMode(QQuickView::SizeRootObjectToView);
        {
            auto layer = W::get(&hoshiView);
            layer->setScope(popupScope);  // sora-hoshi
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(all);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityExclusive);
            hoshiView.setSource(QUrl::fromLocalFile(path + "Hoshi.qml"));
            if (hoshiView.status() != QQuickView::Ready) return 4;
        }
        QObject::connect(&apps, &Applications::findRequested, &hoshi, &Hoshi::show);
        QObject::connect(&hoshi, &Hoshi::openChanged, &hoshiView, [&] {
            if (hoshi.isOpen() && !hoshiView.isVisible()) {
                desktop.showHint({});
                apps.close();
                control.close();
                dockMenu.close();
                snap.close();
                clipboard.close();
                if (desktop.sessionOpen()) desktop.toggleSession();
                outputs.place(hoshiView);
            }
            hoshiView.setVisible(hoshi.isOpen());
        });
        QObject::connect(&hoshi, &Hoshi::failed, &desktop, [&](const QString &message) {
            desktop.showHint(message);
            QTimer::singleShot(3000, &desktop, [&] { desktop.showHint({}); });
        });
        QObject::connect(&apps, &Applications::openedChanged, &hoshi, [&] { if (apps.opened()) hoshi.close(); });
        QObject::connect(&control, &ControlCenter::openChanged, &hoshi, [&] { if (control.isOpen()) hoshi.close(); });
        QObject::connect(&dockMenu, &DockMenu::changed, &hoshi, [&] { if (dockMenu.isOpen()) hoshi.close(); });
        QObject::connect(&clipboard, &Clipboard::openChanged, &hoshi, [&] { if (clipboard.isOpen()) hoshi.close(); });
        QObject::connect(&desktop, &Desktop::sessionChanged, &hoshi, [&] { if (desktop.sessionOpen()) hoshi.close(); });
        QObject::connect(&desktop, &Desktop::zenChanged, &hoshi, [&] { if (desktop.zen()) hoshi.close(); });
        // Demandes d'autorisation administrateur (polkit) : au-dessus de tout, clavier exclusif,
        // sur l'écran de la souris. Le mot de passe va à polkit-agent-helper, jamais vérifié ici.
        polkitView.rootContext()->setContextProperty("polkit", &polkit);
        polkitView.engine()->addImageProvider("apps", apps.icons());
        polkitView.setColor(Qt::transparent);
        polkitView.setResizeMode(QQuickView::SizeRootObjectToView);
        {
            auto layer = W::get(&polkitView);
            layer->setScope(popupScope);  // sora-polkit
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(all);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityExclusive);
            polkitView.setSource(QUrl::fromLocalFile(path + "PolkitDialog.qml"));
            if (polkitView.status() != QQuickView::Ready) return 4;
        }
        QObject::connect(&polkit, &PolkitAgent::changed, &polkitView, [&] {
            if (polkit.isOpen() && !polkitView.isVisible()) {
                desktop.showHint({});
                apps.close();
                control.close();
                dockMenu.close();
                snap.close();
                clipboard.close();
                hoshi.close();
                if (desktop.sessionOpen()) desktop.toggleSession();
                outputs.place(polkitView);
                polkitView.show();
                polkitView.requestActivate();
            } else if (!polkit.isOpen() && polkitView.isVisible()) polkitView.hide();
        });
        if (!app.arguments().contains("--selftest")) polkit.start();
        // Zen : couche au-dessus de tout, clavier exclusif pour en sortir.
        zen.rootContext()->setContextProperty("sessionSettings", &settings);
        zen.rootContext()->setContextProperty("desktop", &desktop);
        zen.setColor(Qt::transparent);
        {
            auto layer = W::get(&zen);
            layer->setScope("sora-zen");
            layer->setLayer(W::LayerOverlay);
            layer->setAnchors(all);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityExclusive);
            zen.setSource(QUrl::fromLocalFile(path + "Zen.qml"));
            if (zen.status() != QQuickView::Ready) return 4;
        }
        QTimer zenHide;
        zenHide.setSingleShot(true);
        QObject::connect(&zenHide, &QTimer::timeout, &zen, [&] { if (!desktop.zen()) zen.hide(); });
        QObject::connect(&desktop, &Desktop::zenChanged, &zen, [&] {
            if (desktop.zen()) { apps.close(); zenHide.stop(); outputs.placeMain(zen); zen.show(); }
            else zenHide.start(500);  // après le fondu de sortie
        });
        return app.exec();
    }
    QQuickView view;
    view.rootContext()->setContextProperty("bridge", &bridge);
    view.rootContext()->setContextProperty("testing", app.arguments().contains("--test"));
    view.setColor(Qt::transparent);
    using Layer = LayerShellQt::Window;
    auto panel = Layer::get(&view);
    panel->setScope("sora-probe");
    panel->setAnchors(Layer::AnchorBottom);
    panel->setLayer(Layer::LayerTop);
    panel->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);
    panel->setExclusiveZone(64);
    view.setSource(QUrl::fromLocalFile(argv[1]));
    if (view.status() != QQuickView::Ready) return 4;
    view.show();
    return app.exec();
}
#include "main.moc"
