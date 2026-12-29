// Kioku (記憶) : activités (docs/KIOKU.md). Partie pure, sans KWin ni D-Bus, testée par
// kioku-test : écrans, fenêtres mémorisées, appariement avec les fenêtres présentes,
// géométrie de destination, plan d'un rappel, lecture et écriture du fichier.
// Dans le code, une activité est une « Memory » (« activity » désigne déjà Mado).
#pragma once
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QRect>
#include <QSet>
#include <QString>
#include <QStringList>
#include <algorithm>

namespace Kioku {

// Écran tel que KWin le décrit (connecteur, fabricant, modèle, numéro de série, zone utile).
struct Screen {
    QString connector, manufacturer, model, serial;
    QRect area;  // zone utile (sans la barre du haut)
};

// Clé stable d'un écran : fabricant|modèle|série si connue et unique parmi les écrans
// présents, sinon le connecteur (deux écrans identiques sans numéro de série).
inline QString screenKey(const Screen &s, const QList<Screen> &all) {
    const QString hw = s.manufacturer + "|" + s.model + "|" + s.serial;
    if (s.serial.isEmpty() && s.model.isEmpty()) return "connecteur:" + s.connector;
    int same = 0;
    for (const auto &o : all) same += (o.manufacturer + "|" + o.model + "|" + o.serial) == hw;
    return same > 1 ? "connecteur:" + s.connector : hw;
}

// Fenêtre présente (lue par le script KWin).
struct Live {
    QString id, app, screen;  // identifiant interne KWin, application, clé d'écran
    QRect frame;
    int order = 0;            // ordre d'empilement (0 : le plus bas)
    bool minimized = false, maximized = false, fullscreen = false, keepAbove = false, modal = false;
};

// Fenêtre mémorisée. Pas de titre (vie privée : noms de pages et de fichiers).
struct Saved {
    QString app, screen, lastId;  // lastId : identifiant KWin, valable dans la session seulement
    QRect frame;                  // pixels d'origine (coordonnées globales)
    QRect area;                   // zone utile de l'écran au moment de l'enregistrement
    int order = 0;
    bool maximized = false, fullscreen = false;
};

struct Memory {
    QString id, name;
    QList<Saved> windows;
};

// Fenêtres prises en compte : celles du bureau courant, non réduites (choix fait par le script).
inline QList<Saved> remember(const QList<Live> &live, const QList<Screen> &screens) {
    QHash<QString, QRect> areas;
    for (const auto &s : screens) areas[screenKey(s, screens)] = s.area;
    QList<Saved> out;
    for (const auto &w : live) {
        if (w.minimized || w.app.isEmpty() || !areas.contains(w.screen)) continue;
        out << Saved{w.app, w.screen, w.id, w.frame, areas[w.screen], w.order, w.maximized, w.fullscreen};
    }
    std::sort(out.begin(), out.end(), [](const Saved &a, const Saved &b) { return a.order < b.order; });
    for (int i = 0; i < out.size(); ++i) out[i].order = i;
    return out;
}

// « Mettre à jour » : les fenêtres des écrans absents gardent ce qui était mémorisé.
inline QList<Saved> update(const QList<Saved> &before, const QList<Live> &live, const QList<Screen> &screens) {
    QList<Saved> out = remember(live, screens);
    QSet<QString> present;
    for (const auto &s : screens) present << screenKey(s, screens);
    for (const auto &w : before) if (!present.contains(w.screen)) out << w;
    return out;
}

// Géométrie de destination : pixels d'origine si la zone utile n'a pas changé de taille,
// sinon proportions ; barre de titre toujours atteignable.
inline QRect place(const Saved &w, const QRect &area) {
    QRect r;
    if (w.area.size() == area.size()) {
        r = w.frame.translated(area.topLeft() - w.area.topLeft());
    } else {
        const double sx = double(area.width()) / qMax(1, w.area.width());
        const double sy = double(area.height()) / qMax(1, w.area.height());
        r = QRect(area.x() + qRound((w.frame.x() - w.area.x()) * sx), area.y() + qRound((w.frame.y() - w.area.y()) * sy),
                  qRound(w.frame.width() * sx), qRound(w.frame.height() * sy));
    }
    r.setWidth(qBound(160, r.width(), area.width()));
    r.setHeight(qBound(120, r.height(), area.height()));
    const int margin = 64;  // part de la barre de titre qui reste visible
    r.moveLeft(qBound(area.left() - r.width() + margin, r.x(), area.right() - margin));
    r.moveTop(qBound(area.top(), r.y(), area.bottom() - 40));
    return r;
}

struct Move {
    QString id;      // fenêtre présente
    QRect frame;
    bool maximized = false, fullscreen = false;
    int order = 0;   // ordre voulu (0 : le plus bas)
};

struct Plan {
    QList<Move> moves;          // dans l'ordre d'empilement voulu
    QStringList minimize;       // fenêtres ordinaires des écrans visés, étrangères à l'activité
    QStringList missing;        // applications introuvables (une entrée par fenêtre)
    QStringList skipped;        // écrans ignorés : une fenêtre y est en plein écran
    QString activate;           // fenêtre à activer ; vide si un écran a été ignoré
    bool nothing = false;       // tous les écrans visés ignorés, ou rien de mémorisé pour eux
};

// Plan d'un rappel. scope : clé de l'écran visé, ou vide pour tous les écrans.
// primary : clé de l'écran principal, qui reçoit les fenêtres des écrans absents.
inline Plan recall(const Memory &m, const QList<Live> &live, const QList<Screen> &screens,
                   const QString &scope, const QString &primary) {
    Plan plan;
    QHash<QString, QRect> areas;
    for (const auto &s : screens) areas[screenKey(s, screens)] = s.area;
    QSet<QString> targets;
    for (auto it = areas.cbegin(); it != areas.cend(); ++it) if (scope.isEmpty() || it.key() == scope) targets << it.key();
    // 1. Écrans protégés : une fenêtre visible y est en plein écran (un jeu, une vidéo).
    QSet<QString> skipped;
    for (const auto &w : live) if (w.fullscreen && !w.minimized && targets.contains(w.screen)) skipped << w.screen;
    for (const auto &s : skipped) plan.skipped << s;
    plan.skipped.sort();
    // Écran de destination d'une fenêtre mémorisée (écran absent : l'écran principal).
    auto destination = [&](const Saved &w) { return areas.contains(w.screen) ? w.screen : primary; };
    QList<int> wanted;  // fenêtres mémorisées à rappeler
    for (int i = 0; i < m.windows.size(); ++i) {
        const QString d = destination(m.windows[i]);
        if (targets.contains(d) && !skipped.contains(d) && areas.contains(d)) wanted << i;
    }
    if (wanted.isEmpty()) { plan.nothing = true; return plan; }
    // Candidates : fenêtres des écrans visés non ignorés, et fenêtres réduites (invisibles,
    // les rappeler ne change rien de visible ailleurs). Jamais celles d'un écran ignoré.
    QList<int> candidates;
    for (int j = 0; j < live.size(); ++j) {
        const auto &w = live[j];
        if (skipped.contains(w.screen)) continue;
        if (w.minimized || targets.contains(w.screen)) candidates << j;
    }
    QHash<int, int> assigned;  // mémorisée → présente
    QSet<int> taken;
    // 2. Appariement par priorité : identifiant KWin, même application sur le même écran,
    // même application ailleurs ; à égalité, l'ordre d'empilement.
    auto pass = [&](auto accepts) {
        QList<int> todo = wanted;
        std::sort(todo.begin(), todo.end(), [&](int a, int b) { return m.windows[a].order > m.windows[b].order; });
        for (int i : todo) {
            if (assigned.contains(i)) continue;
            int best = -1;
            for (int j : candidates) {
                if (taken.contains(j) || !accepts(m.windows[i], live[j])) continue;
                if (best < 0 || live[j].order > live[best].order) best = j;
            }
            if (best >= 0) { assigned[i] = best; taken << best; }
        }
    };
    pass([](const Saved &s, const Live &l) { return !s.lastId.isEmpty() && s.lastId == l.id && s.app == l.app; });
    pass([&](const Saved &s, const Live &l) { return s.app == l.app && destination(s) == l.screen; });
    pass([](const Saved &s, const Live &l) { return s.app == l.app; });
    for (int i : wanted) {
        if (!assigned.contains(i)) { plan.missing << m.windows[i].app; continue; }
        const Saved &s = m.windows[i];
        const QString d = destination(s);
        plan.moves << Move{live[assigned[i]].id, place(s, areas[d]), s.maximized, s.fullscreen, s.order};
    }
    std::sort(plan.moves.begin(), plan.moves.end(), [](const Move &a, const Move &b) { return a.order < b.order; });
    // 3. Les autres fenêtres ordinaires des écrans visés sont réduites (jamais fermées), sauf
    // « conserver au-dessus » et celles qui attendent une réponse (dialogue modal).
    for (int j = 0; j < live.size(); ++j) {
        const auto &w = live[j];
        if (taken.contains(j) || w.minimized || w.keepAbove || w.modal) continue;
        if (targets.contains(w.screen) && !skipped.contains(w.screen)) plan.minimize << w.id;
    }
    // 4. Le jeu garde le focus si un écran a été ignoré.
    if (plan.skipped.isEmpty() && !plan.moves.isEmpty()) plan.activate = plan.moves.last().id;
    return plan;
}

// ── Fichier ~/.config/Sora/Kioku.json ────────────────────────────────────────
inline QJsonObject rectJson(const QRect &r) { return {{"x", r.x()}, {"y", r.y()}, {"w", r.width()}, {"h", r.height()}}; }
inline QRect rectFrom(const QJsonObject &o) { return QRect(o["x"].toInt(), o["y"].toInt(), o["w"].toInt(), o["h"].toInt()); }

inline QByteArray save(const QList<Memory> &memories) {
    QJsonArray list;
    for (const auto &m : memories) {
        QJsonArray windows;
        for (const auto &w : m.windows)
            windows << QJsonObject{{"app", w.app}, {"screen", w.screen}, {"frame", rectJson(w.frame)},
                                   {"area", rectJson(w.area)}, {"order", w.order},
                                   {"maximized", w.maximized}, {"fullscreen", w.fullscreen}};
        list << QJsonObject{{"id", m.id}, {"name", m.name}, {"windows", windows}};
    }
    return QJsonDocument(QJsonObject{{"version", 1}, {"memories", list}}).toJson(QJsonDocument::Indented);
}

// Faux si le contenu est illisible ou d'une version inconnue (le fichier est alors mis de côté).
inline bool load(const QByteArray &data, QList<Memory> &out) {
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject() || doc["version"].toInt() != 1) return false;
    out.clear();
    for (const auto &v : doc["memories"].toArray()) {
        const auto o = v.toObject();
        Memory m{o["id"].toString(), o["name"].toString(), {}};
        if (m.id.isEmpty()) continue;
        for (const auto &wv : o["windows"].toArray()) {
            const auto w = wv.toObject();
            m.windows << Saved{w["app"].toString(), w["screen"].toString(), {}, rectFrom(w["frame"].toObject()),
                               rectFrom(w["area"].toObject()), w["order"].toInt(), w["maximized"].toBool(),
                               w["fullscreen"].toBool()};
        }
        out << m;
    }
    return true;
}

}  // namespace Kioku
