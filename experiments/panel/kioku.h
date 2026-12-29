// Kioku (記憶) : activités, lot 1 (docs/KIOKU.md). Mémorise les fenêtres du bureau courant,
// les rappelle sur un écran ou sur tous, protège les écrans en plein écran, annule le dernier
// rappel et rouvre les applications manquantes (sauf les jeux).
// Lecture et placement par scripts KWin éphémères (Snap::runScript) ; le calcul est fait ici
// par kiokucore.h. Objet /Kioku du service org.sora.Probe, interface org.sora.Kioku.
#pragma once
#include "kiokucore.h"
#include "snap.h"
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <QtDBus>
#include <functional>

class KiokuMemories : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Kioku")
    // [{id, name, screens: [connecteurs où l'activité a des fenêtres]}], dans l'ordre choisi.
    Q_PROPERTY(QVariantList memories READ memoryList NOTIFY memoriesChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoChanged)
    // Écrans protégés par un plein écran, lus à l'ouverture du menu : [{screen, app, id}].
    Q_PROPERTY(QVariantList fullscreen READ fullscreenList NOTIFY fullscreenChanged)
public:
    // reopen(appId, another) : rouvre une application (Applications::reopen).
    explicit KiokuMemories(std::function<bool(const QString &, bool)> reopen) : reopen(std::move(reopen)) {
        load();
        watch.setInterval(1500);
        connect(&watch, &QTimer::timeout, this, [this] { read([this](const State &s) { placeLaunched(s); }); });
    }
    QVariantList memoryList() const {
        QVariantList out;
        for (const auto &m : memories) {
            QStringList screens;
            for (const auto &w : m.windows) if (!screens.contains(w.screen)) screens << w.screen;
            out << QVariantMap{{"id", m.id}, {"name", m.name}, {"screens", screens}, {"windows", m.windows.size()}};
        }
        return out;
    }
    bool canUndo() const { return !undo.moves.isEmpty(); }
    QVariantList fullscreenList() const { return protectedScreens; }

public slots:
    void Save(const QString &name) {
        const QString clean = name.trimmed().left(60);
        if (clean.isEmpty()) return;
        read([this, clean](const State &s) {
            Kioku::Memory m{QUuid::createUuid().toString(QUuid::WithoutBraces), clean, Kioku::remember(s.windows, s.screens)};
            memories << m;
            store();
            qInfo("SORA_KIOKU saved %s %lld", qUtf8Printable(m.id), qint64(m.windows.size()));
        });
    }
    void Update(const QString &id) {
        read([this, id](const State &s) {
            for (auto &m : memories) if (m.id == id) {
                m.windows = Kioku::update(m.windows, s.windows, s.screens);
                store();
                qInfo("SORA_KIOKU updated %s %lld", qUtf8Printable(id), qint64(m.windows.size()));
            }
        });
    }
    void Rename(const QString &id, const QString &name) {
        const QString clean = name.trimmed().left(60);
        if (clean.isEmpty()) return;
        for (auto &m : memories) if (m.id == id) m.name = clean;
        store();
    }
    void Remove(const QString &id) {
        memories.erase(std::remove_if(memories.begin(), memories.end(), [&](const Kioku::Memory &m) { return m.id == id; }),
                       memories.end());
        store();
    }
    // Déplace une activité (ordre du menu).
    void Move(const QString &id, int position) {
        for (int i = 0; i < memories.size(); ++i) if (memories[i].id == id) {
            memories.move(i, qBound(0, position, int(memories.size()) - 1));
            store();
            return;
        }
    }
    // screen : connecteur de l'écran (dock cliqué), vide pour tous les écrans.
    void Recall(const QString &id, const QString &screen) {
        const auto it = std::find_if(memories.cbegin(), memories.cend(), [&](const Kioku::Memory &m) { return m.id == id; });
        if (it == memories.cend()) return;
        const Kioku::Memory memory = *it;
        launching.clear();
        watch.stop();
        read([this, memory, screen](const State &s) {
            const QString scope = screen.isEmpty() ? QString() : s.keyOf.value(screen);
            if (!screen.isEmpty() && scope.isEmpty()) return;
            const auto plan = Kioku::recall(memory, s.windows, s.screens, scope, s.primary);
            if (plan.nothing) {
                const bool allSkipped = !plan.skipped.isEmpty();
                qInfo("SORA_KIOKU nothing %s", allSkipped ? "fullscreen" : "empty");
                notify(memory.name + (allSkipped ? " : écran en plein écran, rien n'a changé" : " : aucune fenêtre pour cet écran"));
                return;
            }
            // Annulation : état d'avant des fenêtres touchées, dans l'ordre d'empilement.
            undo = {};
            QSet<QString> touched;
            for (const auto &m : plan.moves) touched << m.id;
            for (const auto &id : plan.minimize) touched << id;
            for (const auto &w : s.windows) if (touched.contains(w.id))
                undo.moves << Kioku::Move{w.id, w.frame, w.maximized, w.fullscreen, w.order};
            for (const auto &w : s.windows) if (touched.contains(w.id) && w.minimized) undo.minimize << w.id;
            std::sort(undo.moves.begin(), undo.moves.end(), [](const auto &a, const auto &b) { return a.order < b.order; });
            undo.activate = s.active;
            emit undoChanged();
            apply(plan, "recall");
            qInfo("SORA_KIOKU recalled moved %lld minimized %lld missing %lld skipped %lld",
                  qint64(plan.moves.size()), qint64(plan.minimize.size()), qint64(plan.missing.size()),
                  qint64(plan.skipped.size()));
            // Applications manquantes : rouvertes (lot 1, docs/KIOKU.md §13), puis placées.
            QStringList failed;
            QHash<QString, int> present;
            for (const auto &w : s.windows) ++present[w.app];
            for (const auto &app : plan.missing) {
                const bool another = present.value(app) > 0;
                if (reopen(app, another)) {
                    ++present[app];
                    launching << Launch{app, QDateTime::currentMSecsSinceEpoch() + 20000};
                } else if (!failed.contains(app)) {
                    failed << app;
                }
            }
            if (!launching.isEmpty()) {
                target = memory;
                targetScope = scope;
                known.clear();
                for (const auto &w : s.windows) known << w.id;
                watch.start();
            }
            if (!failed.isEmpty()) notify(memory.name + " : " + failed.join(", ") + " introuvable");
        });
    }
    void Undo() {
        if (undo.moves.isEmpty()) return;
        launching.clear();
        watch.stop();
        apply(undo, "undo");
        undo = {};
        emit undoChanged();
        qInfo("SORA_KIOKU undone");
    }
    // Réduit la fenêtre en plein écran d'un écran (connecteur), sur demande seulement.
    void Reduce(const QString &screen) {
        for (const auto &v : std::as_const(protectedScreens)) {
            const auto f = v.toMap();
            if (screen.isEmpty() || f["screen"].toString() == screen) {
                Kioku::Plan p;
                p.minimize << f["id"].toString();
                apply(p, "reduce");
            }
        }
        protectedScreens.clear();
        emit fullscreenChanged();
    }
    // Relit les plein écran (ouverture du menu du dock).
    void Refresh() {
        read([](const State &) {});
    }
    // Essais : activités et dernière lecture, en JSON.
    QString Describe() const {
        QJsonArray list;
        for (const auto &m : memories) {
            QJsonArray windows;
            for (const auto &w : m.windows)
                windows << QJsonObject{{"app", w.app}, {"screen", w.screen}, {"frame", Kioku::rectJson(w.frame)}};
            list << QJsonObject{{"id", m.id}, {"name", m.name}, {"windows", windows}};
        }
        return QString::fromUtf8(QJsonDocument(QJsonObject{{"memories", list}, {"canUndo", canUndo()},
                                                           {"launching", int(launching.size())}}).toJson(QJsonDocument::Compact));
    }
    // Réponse du script de lecture.
    void state(const QString &token, const QString &json) {
        const auto it = pending.find(token.toUInt());
        if (it == pending.end()) return;  // réponse ancienne ou abandonnée
        auto done = it->second;
        pending.erase(it);
        done(parse(json));
    }

signals:
    void memoriesChanged();
    void undoChanged();
    void fullscreenChanged();

private:
    struct State {
        QList<Kioku::Screen> screens;
        QList<Kioku::Live> windows;
        QHash<QString, QString> keyOf;  // connecteur → clé
        QString primary, active;
    };
    struct Launch { QString app; qint64 until; };
    std::function<bool(const QString &, bool)> reopen;
    QList<Kioku::Memory> memories;
    Kioku::Plan undo;
    QVariantList protectedScreens;
    std::map<uint, std::function<void(const State &)>> pending;
    uint token = 0;
    QTimer watch;
    QList<Launch> launching;
    Kioku::Memory target;
    QString targetScope;
    QSet<QString> known;

    static QString path() {
        return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/Sora/Kioku.json";
    }
    void load() {
        QFile f(path());
        if (!f.exists()) return;
        if (!f.open(QIODevice::ReadOnly) || !Kioku::load(f.readAll(), memories)) {
            f.close();
            // Illisible : mis de côté, jamais écrasé.
            const QString aside = path() + ".illisible-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
            QFile::rename(path(), aside);
            qWarning("SORA_KIOKU fichier illisible, mis de côté : %s", qUtf8Printable(aside));
            memories.clear();
        }
    }
    void store() {
        QDir().mkpath(QFileInfo(path()).path());
        QSaveFile f(path());
        if (!f.open(QIODevice::WriteOnly) || f.write(Kioku::save(memories)) < 0 || !f.commit())
            qWarning("SORA_KIOKU écriture impossible : %s", qUtf8Printable(path()));
        emit memoriesChanged();
    }
    void notify(const QString &body) {
        QDBusInterface n("org.freedesktop.Notifications", "/org/freedesktop/Notifications", "org.freedesktop.Notifications");
        n.asyncCall("Notify", "Activités", uint(0), "", "Activités", body, QStringList{},
                    QVariantMap{{"desktop-entry", "org.sora.Shell"}}, -1);
    }

    // Lecture de l'état par un script KWin ; réponse par state(). Sans réponse en 2 s : abandon.
    void read(std::function<void(const State &)> done) {
        const uint t = ++token;
        pending[t] = std::move(done);
        QTimer::singleShot(2000, this, [this, t] {
            if (pending.erase(t)) qWarning("SORA_KIOKU pas de réponse de KWin (%u)", t);
        });
        Snap::runScript("sora-kioku-read", QStringLiteral(R"JS(
const token = "%1";
const desk = workspace.currentDesktop;
const screens = workspace.screens.map(o => {
    const a = workspace.clientArea(KWin.MaximizeArea, o, desk);
    return {connector: o.name, manufacturer: o.manufacturer || "", model: o.model || "", serial: o.serialNumber || "",
            x: a.x, y: a.y, w: a.width, h: a.height};
});
const order = workspace.stackingOrder;
const waiting = new Set();
for (const w of order) if (w.modal && w.transientFor) waiting.add(w.transientFor.internalId.toString());
// Hako, Kagami et Fude se présentent sous leur nom d'essai : fiche .desktop réelle.
const alias = {"sora-sample-0": "org.sora.Hako", "sora-sample-1": "org.sora.Kagami", "sora-sample-2": "org.sora.Fude"};
const windows = [];
order.forEach((w, i) => {
    if (!w.normalWindow || w.skipTaskbar || w.dialog || w.transient || w.resourceClass === "sora-probe") return;
    if (!w.onAllDesktops && !w.desktops.some(d => d.id === desk.id)) return;
    const g = w.frameGeometry, id = w.internalId.toString();
    windows.push({id: id, app: alias[w.desktopFileName || w.resourceClass] || w.desktopFileName || w.resourceClass, screen: w.output ? w.output.name : "",
                  x: g.x, y: g.y, w: g.width, h: g.height, order: i, minimized: w.minimized,
                  maximized: w.maximizeMode === 3, fullscreen: w.fullScreen, keepAbove: w.keepAbove,
                  modal: waiting.has(id)});
});
const active = workspace.activeWindow ? workspace.activeWindow.internalId.toString() : "";
// Écran principal : le premier de KWin (priorité de kscreen).
callDBus("org.sora.Probe", "/Kioku", "org.sora.Kioku", "state", token,
         JSON.stringify({screens: screens, windows: windows, active: active, primary: screens.length ? screens[0].connector : ""}));
)JS").arg(t));
    }
    State parse(const QString &json) {
        State s;
        const auto doc = QJsonDocument::fromJson(json.toUtf8()).object();
        for (const auto &v : doc["screens"].toArray()) {
            const auto o = v.toObject();
            s.screens << Kioku::Screen{o["connector"].toString(), o["manufacturer"].toString(), o["model"].toString(),
                                       o["serial"].toString(), QRect(o["x"].toInt(), o["y"].toInt(), o["w"].toInt(), o["h"].toInt())};
        }
        for (const auto &sc : s.screens) s.keyOf[sc.connector] = Kioku::screenKey(sc, s.screens);
        s.primary = s.keyOf.value(doc["primary"].toString());
        s.active = doc["active"].toString();
        protectedScreens.clear();
        for (const auto &v : doc["windows"].toArray()) {
            const auto o = v.toObject();
            Kioku::Live w;
            w.id = o["id"].toString();
            w.app = o["app"].toString();
            w.screen = s.keyOf.value(o["screen"].toString());
            w.frame = QRect(o["x"].toInt(), o["y"].toInt(), o["w"].toInt(), o["h"].toInt());
            w.order = o["order"].toInt();
            w.minimized = o["minimized"].toBool();
            w.maximized = o["maximized"].toBool();
            w.fullscreen = o["fullscreen"].toBool();
            w.keepAbove = o["keepAbove"].toBool();
            w.modal = o["modal"].toBool();
            s.windows << w;
            if (w.fullscreen && !w.minimized)
                protectedScreens << QVariantMap{{"screen", o["screen"].toString()}, {"app", w.app}, {"id", w.id}};
        }
        emit fullscreenChanged();
        return s;
    }
    // Placement par un seul script : sortir de la réduction, placer, rétablir l'état et l'ordre,
    // réduire les autres, activer. Données en JSON (identifiants et rectangles seulement).
    void apply(const Kioku::Plan &plan, const char *why) {
        QJsonArray moves, minimize;
        for (const auto &m : plan.moves)
            moves << QJsonObject{{"id", m.id}, {"x", m.frame.x()}, {"y", m.frame.y()}, {"w", m.frame.width()},
                                 {"h", m.frame.height()}, {"maximized", m.maximized}, {"fullscreen", m.fullscreen}};
        for (const auto &id : plan.minimize) minimize << id;
        const QString data = QString::fromUtf8(QJsonDocument(QJsonObject{
            {"moves", moves}, {"minimize", minimize}, {"activate", plan.activate}}).toJson(QJsonDocument::Compact));
        Snap::runScript("sora-kioku-apply", QStringLiteral(R"JS(
const plan = %1;
const byId = {};
for (const w of workspace.windowList()) byId[w.internalId.toString()] = w;
for (const m of plan.moves) {
    const w = byId[m.id];
    if (!w) continue;
    if (w.fullScreen && !m.fullscreen) w.fullScreen = false;
    if (w.minimized) w.minimized = false;
    if (w.maximizeMode) w.setMaximize(false, false);
    w.frameGeometry = {x: m.x, y: m.y, width: m.w, height: m.h};
    if (m.maximized) w.setMaximize(true, true);
    if (m.fullscreen) w.fullScreen = true;
    workspace.raiseWindow(w);
}
for (const id of plan.minimize) if (byId[id] && !byId[id].minimized) byId[id].minimized = true;
if (plan.activate && byId[plan.activate] && !byId[plan.activate].minimized) workspace.activeWindow = byId[plan.activate];
print("SORA_KIOKU applied %2");
)JS").arg(data, QString::fromLatin1(why)));
    }
    // Fenêtres rouvertes : placées dès qu'elles paraissent (20 s au plus par application).
    void placeLaunched(const State &s) {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        launching.erase(std::remove_if(launching.begin(), launching.end(), [now](const Launch &l) { return l.until < now; }),
                        launching.end());
        QList<Kioku::Live> fresh;
        for (const auto &w : s.windows) if (!known.contains(w.id)) fresh << w;
        Kioku::Plan plan;
        for (const auto &w : fresh) {
            const auto l = std::find_if(launching.begin(), launching.end(), [&](const Launch &x) { return x.app == w.app; });
            if (l == launching.end()) continue;
            known << w.id;
            launching.erase(l);
            // La place de la fenêtre manquante : même appariement, réduit à cette fenêtre.
            Kioku::Memory one = target;
            const auto p = Kioku::recall(one, QList<Kioku::Live>{w} + others(s, w), s.screens, targetScope, s.primary);
            for (const auto &m : p.moves) if (m.id == w.id) plan.moves << m;
        }
        if (!plan.moves.isEmpty()) {
            if (s.active.isEmpty() || !std::any_of(s.windows.begin(), s.windows.end(), [](const Kioku::Live &x) { return x.fullscreen && !x.minimized; }))
                plan.activate = plan.moves.last().id;
            apply(plan, "launched");
        }
        if (launching.isEmpty()) watch.stop();
    }
    // Fenêtres déjà placées de la même application : elles gardent leur place mémorisée.
    static QList<Kioku::Live> others(const State &s, const Kioku::Live &w) {
        QList<Kioku::Live> out;
        for (const auto &x : s.windows) if (x.id != w.id && x.app == w.app) out << x;
        return out;
    }
};
