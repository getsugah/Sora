// Surfaces du shell par écran.
// Écran principal (priorité 1 dans KScreen, sinon premier écran de Qt) : fond, îlots, dock.
// Autres écrans, selon Desktop::secondScreen : "dock" (défaut), "all" (dock et îlots) ou "none"
// (fond seul). Quand plusieurs docks existent, chacun ne montre que les fenêtres de son écran
// (propriété de contexte perScreen). Les fenêtres surgissantes (applications, session, son,
// info-bulle) s'ouvrent sur le dernier écran touché par le pointeur (place()).
#pragma once
#include "desktop.h"
#include <QGuiApplication>
#include <QJSValue>
#include <QJsonDocument>
#include <QQuickItem>
#include <QPointer>
#include <QProcess>
#include <QQmlContext>
#include <QQuickView>
#include <QScreen>
#include <functional>
#include <map>

class Outputs : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.OutputTest")
public:
    // before : contexte et moteur QML avant chargement ; after : branchements une fois chargé.
    using Hook = std::function<void(QQuickView &, const QString &kind)>;
    Outputs(Desktop &desktop, QObject &bridge, QString path, Hook before, Hook after)
        : desktop(desktop), bridge(bridge), path(std::move(path)), before(std::move(before)), after(std::move(after)) {
        connect(qApp, &QGuiApplication::screenAdded, this, [this] { rebuild(); queryMain(); });
        connect(qApp, &QGuiApplication::screenRemoved, this, [this](QScreen *gone) {
            if (auto it = outputs.find(gone); it != outputs.end()) { drop(it->second); outputs.erase(it); }
            rebuild();
            queryMain();
        });
        connect(&desktop, &Desktop::preferencesChanged, this, [this] { rebuild(); });
    }
    // Avant les objets de session (déclarés plus tôt dans main) que les vues utilisent.
    ~Outputs() override {
        for (auto &[s, o] : outputs)
            for (auto *view : {o.background.data(), o.top.data(), o.dock.data()}) delete view;
    }
    // Faux si une surface de l'écran principal ne se charge pas.
    bool start() {
        queryMain();
        return rebuild();
    }
    // Relit l'écran principal (après un changement dans la page Écrans).
    void queryMain() {
        if (query.state() != QProcess::NotRunning) return;
        query.disconnect();
        connect(&query, &QProcess::finished, this, [this] {
            const auto outs = QJsonDocument::fromJson(query.readAllStandardOutput()).toVariant().toMap()["outputs"].toList();
            QString name;
            for (const auto &o : outs) {
                const auto row = o.toMap();
                if (row["enabled"].toBool() && row["priority"].toInt() == 1) name = row["name"].toString();
            }
            if (name != mainName) { mainName = name; rebuild(); }
        });
        query.start("kscreen-doctor", {"-j"});
    }
    QScreen *main() const {
        for (auto *s : QGuiApplication::screens()) if (s->name() == mainName) return s;
        return QGuiApplication::primaryScreen();
    }
    void place(QWindow &window) const { move(window, last ? last.data() : main()); }
    void placeMain(QWindow &window) const { move(window, main()); }
    int docks() const {
        int n = 0;
        for (const auto &[s, o] : outputs) n += !!o.dock;
        return n;
    }

public slots:
    // Essais (--selftest) : surfaces et nombre de fenêtres du dock, par écran.
    QString describe() const {
        QVariantMap map;
        for (const auto &[s, o] : outputs) {
            int windows = -1, icons = -1;
            bool hidden = false;
            if (o.dock && o.dock->rootObject()) {
                hidden = o.dock->rootObject()->property("hidden").toBool();
                icons = o.dock->rootObject()->property("count").toInt();
                const auto value = o.dock->rootObject()->property("windows");
                windows = value.canConvert<QJSValue>() ? value.value<QJSValue>().property("length").toInt()
                                                       : value.toList().size();
            }
            map[s->name()] = QVariantMap{{"main", s == main()}, {"background", !!o.background},
                                         {"top", !!o.top}, {"dock", !!o.dock}, {"windows", windows},
                                         {"icons", icons}, {"hidden", hidden},
                                         {"mask", o.dock ? !o.dock->mask().isEmpty() : false}};
        }
        return QString::fromUtf8(QJsonDocument::fromVariant(map).toJson(QJsonDocument::Compact));
    }
    // Essais : comme si le pointeur venait de passer sur cet écran.
    bool touch(const QString &name) {
        for (auto *s : QGuiApplication::screens()) if (s->name() == name) { last = s; return true; }
        return false;
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::Enter || event->type() == QEvent::MouseButtonPress)
            if (auto *w = qobject_cast<QWindow *>(watched)) last = w->screen();
        return false;
    }

private:
    struct Surfaces { QPointer<QQuickView> background, top, dock; };
    Desktop &desktop;
    QObject &bridge;
    QString path;
    Hook before, after;
    std::map<QScreen *, Surfaces> outputs;
    QString mainName;
    QPointer<QScreen> last;
    QProcess query;

    // À sa création, Qt rattache la fenêtre à l'écran qui contient le centre de sa géométrie ;
    // une fenêtre vide placée au coin de l'écran a son centre sur l'écran voisin. Taille 2×2 :
    // le centre reste sur l'écran voulu, QML fixe ensuite la vraie taille.
    static void pin(QWindow &window, QScreen *screen) {
        window.setScreen(screen);
        if (window.width() < 2 || window.height() < 2) window.setGeometry(QRect(screen->geometry().topLeft(), QSize(2, 2)));
        else window.setPosition(screen->geometry().topLeft());
    }
    static void move(QWindow &window, QScreen *screen) {
        if (!screen || window.screen() == screen) return;
        // Une surface Layer Shell choisit son écran à sa création : changer d'écran fenêtre cachée.
        const bool shown = window.isVisible();
        if (shown) window.hide();
        pin(window, screen);
        if (shown) window.show();
    }
    static void drop(Surfaces &o) {
        for (auto *view : {o.background.data(), o.top.data(), o.dock.data()})
            if (view) { view->hide(); view->deleteLater(); }
        o = {};
    }
    bool ensure(QPointer<QQuickView> &view, bool wanted, QScreen *screen, const QString &kind) {
        if (!wanted) {
            if (view) { view->hide(); view->deleteLater(); view = nullptr; }
            return true;
        }
        if (view) return true;
        using W = LayerShellQt::Window;
        auto *v = new QQuickView;
        pin(*v, screen);
        if (kind == "dock") v->rootContext()->setContextProperty("perScreen", false);
        before(*v, kind);
        v->installEventFilter(this);
        const auto all = W::Anchors(W::AnchorTop) | W::AnchorBottom | W::AnchorLeft | W::AnchorRight;
        bool ok;
        if (kind == "background")
            ok = surface(*v, desktop, bridge, path + "Background.qml", "sora-wallpaper", W::LayerBackground, all, -1);
        else if (kind == "top")
            ok = surface(*v, desktop, bridge, path + "Top.qml", "sora-top", W::LayerTop,
                         W::Anchors(W::AnchorTop) | W::AnchorLeft | W::AnchorRight, 56);
        else
            ok = surface(*v, desktop, bridge, path + "Minato.qml", "sora-minato", W::LayerTop, W::AnchorBottom, 84);
        if (!ok) { v->deleteLater(); return false; }
        view = v;
        if (kind == "dock") follow(*v);
        after(*v, kind);
        return true;
    }
    // Dock masqué : aucune place réservée, et seule une bande de 2 px au bas de l'écran reçoit
    // le pointeur (QWindow::setMask = région d'entrée Wayland) pour le faire revenir.
    void follow(QQuickView &v) {
        connect(v.rootObject(), SIGNAL(hiddenChanged()), this, SLOT(dockChanged()));
        connect(&v, &QWindow::widthChanged, this, &Outputs::dockChanged);
        connect(&v, &QWindow::heightChanged, this, &Outputs::dockChanged);
        shape(v);
    }
    void shape(QQuickView &v) {
        LayerShellQt::Window::get(&v)->setExclusiveZone(desktop.autoHide() ? 0 : 84);
        const bool hidden = v.rootObject() && v.rootObject()->property("hidden").toBool();
        v.setMask(hidden ? QRegion(0, v.height() - 2, v.width(), 2) : QRegion());
    }
private slots:
    void dockChanged() {
        for (auto &[s, o] : outputs)
            if (o.dock && (sender() == o.dock || sender() == o.dock->rootObject())) shape(*o.dock);
    }
private:
    bool rebuild() {
        QScreen *primary = main();
        const QString mode = desktop.secondScreen();
        bool ok = true;
        for (auto *s : QGuiApplication::screens()) {
            const bool isMain = s == primary;
            auto &o = outputs[s];
            const bool good = ensure(o.background, true, s, "background") &&
                              ensure(o.top, isMain || mode == "all", s, "top") &&
                              ensure(o.dock, isMain || mode != "none", s, "dock");
            if (isMain) ok = good;
        }
        const bool split = docks() > 1;
        for (auto &[s, o] : outputs)
            if (o.dock) { o.dock->rootContext()->setContextProperty("perScreen", split); shape(*o.dock); }
        return ok;
    }
};
