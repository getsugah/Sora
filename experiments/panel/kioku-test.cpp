// Essais de la partie pure de Kioku (kiokucore.h) : appariement, écrans, géométrie, fichier.
#include "kiokucore.h"
#include <QtTest>

using namespace Kioku;

namespace {
// Deux écrans comme chez Getsugah : DP-1 2560×1440 à gauche, DP-2 1920×1080 à droite,
// zone utile sous la barre du haut (56 px).
QList<Screen> twoScreens() {
    return {{"DP-1", "AOC", "Q27G2", "111", QRect(0, 56, 2560, 1384)},
            {"DP-2", "Dell", "S2421", "222", QRect(2560, 56, 1920, 1024)}};
}
const QString big = "AOC|Q27G2|111", small = "Dell|S2421|222";

Live live(const QString &id, const QString &app, const QString &screen, QRect frame, int order) {
    Live w;
    w.id = id; w.app = app; w.screen = screen; w.frame = frame; w.order = order;
    return w;
}
}

class KiokuTest : public QObject {
    Q_OBJECT
private slots:
    void screenKeys() {
        const auto s = twoScreens();
        QCOMPARE(screenKey(s[0], s), big);
        // Deux écrans du même modèle sans numéro de série : le connecteur départage.
        QList<Screen> twins{{"DP-1", "AOC", "Q27G2", "", QRect(0, 0, 100, 100)}, {"DP-2", "AOC", "Q27G2", "", QRect(100, 0, 100, 100)}};
        QCOMPARE(screenKey(twins[0], twins), QString("connecteur:DP-1"));
        QCOMPARE(screenKey(twins[1], twins), QString("connecteur:DP-2"));
        // Écran sans informations : connecteur.
        QList<Screen> bare{{"Virtual-1", "", "", "", QRect(0, 0, 100, 100)}};
        QCOMPARE(screenKey(bare[0], bare), QString("connecteur:Virtual-1"));
    }

    void rememberSkipsMinimized() {
        auto a = live("{a}", "org.sora.Kotoba", big, QRect(10, 60, 800, 600), 3);
        auto b = live("{b}", "firefox-esr", small, QRect(2600, 60, 900, 700), 1);
        auto c = live("{c}", "org.sora.Hako", small, QRect(2700, 80, 600, 500), 2);
        c.minimized = true;
        const auto saved = remember({a, b, c}, twoScreens());
        QCOMPARE(saved.size(), 2);
        QCOMPARE(saved[0].app, QString("firefox-esr"));  // ordre d'empilement, renuméroté
        QCOMPARE(saved[1].order, 1);
        QCOMPARE(saved[1].lastId, QString("{a}"));
    }

    // Deux terminaux mémorisés, deux présents : chacun retrouve sa place par l'identifiant.
    void twoWindowsSameApp() {
        auto t1 = live("{t1}", "org.sora.Kotoba", big, QRect(0, 56, 1280, 1384), 0);
        auto t2 = live("{t2}", "org.sora.Kotoba", big, QRect(1280, 56, 1280, 1384), 1);
        Memory m{"1", "Bidouille", remember({t1, t2}, twoScreens())};
        // Les deux fenêtres ont été échangées depuis.
        t1.frame = QRect(1280, 56, 1280, 1384);
        t2.frame = QRect(0, 56, 1280, 1384);
        const auto plan = recall(m, {t1, t2}, twoScreens(), {}, big);
        QCOMPARE(plan.moves.size(), 2);
        for (const auto &mv : plan.moves) {
            if (mv.id == "{t1}") QCOMPARE(mv.frame, QRect(0, 56, 1280, 1384));
            else QCOMPARE(mv.frame, QRect(1280, 56, 1280, 1384));
        }
        // Après un redémarrage (identifiants perdus), même application, même écran : appariées
        // par ordre d'empilement, sans doublon.
        for (auto &w : m.windows) w.lastId.clear();
        const auto again = recall(m, {live("{x}", "org.sora.Kotoba", big, QRect(5, 60, 400, 300), 0),
                                      live("{y}", "org.sora.Kotoba", big, QRect(50, 90, 400, 300), 1)}, twoScreens(), {}, big);
        QCOMPARE(again.moves.size(), 2);
        QVERIFY(again.moves[0].id != again.moves[1].id);
        QCOMPARE(again.activate, again.moves.last().id);
    }

    void missingWindow() {
        auto f = live("{f}", "firefox-esr", small, QRect(2560, 56, 960, 1024), 0);
        auto h = live("{h}", "org.sora.Hako", small, QRect(3520, 56, 960, 1024), 1);
        Memory m{"1", "Bidouille", remember({f, h}, twoScreens())};
        const auto plan = recall(m, {f}, twoScreens(), {}, big);
        QCOMPARE(plan.moves.size(), 1);
        QCOMPARE(plan.missing, QStringList{"org.sora.Hako"});
    }

    // Une fenêtre passée sur l'autre écran revient ; les étrangères sont réduites.
    void windowMovedBack() {
        auto f = live("{f}", "firefox-esr", small, QRect(2560, 56, 960, 1024), 0);
        Memory m{"1", "Jeu", remember({f}, twoScreens())};
        f.screen = big;
        f.frame = QRect(100, 100, 960, 1024);
        auto other = live("{o}", "org.sora.Kagami", small, QRect(2600, 100, 800, 600), 1);
        const auto plan = recall(m, {f, other}, twoScreens(), {}, big);
        QCOMPARE(plan.moves.size(), 1);
        QCOMPARE(plan.moves[0].frame, QRect(2560, 56, 960, 1024));
        QCOMPARE(plan.minimize, QStringList{"{o}"});
    }

    // Plein écran sur DP-1 : l'écran est ignoré, ses fenêtres ne bougent pas, le jeu garde le focus.
    void fullscreenProtected() {
        auto t = live("{t}", "org.sora.Kotoba", big, QRect(0, 56, 1280, 1384), 0);
        auto f = live("{f}", "firefox-esr", small, QRect(2560, 56, 960, 1024), 1);
        Memory m{"1", "Bidouille", remember({t, f}, twoScreens())};
        auto game = live("{g}", "steam_app_1", big, QRect(0, 0, 2560, 1440), 5);
        game.fullscreen = true;
        t.frame = QRect(200, 200, 600, 400);
        f.frame = QRect(3000, 300, 500, 400);
        auto other = live("{o}", "org.sora.Kagami", small, QRect(2600, 100, 800, 600), 2);
        const auto plan = recall(m, {t, f, game, other}, twoScreens(), {}, big);
        QCOMPARE(plan.skipped, QStringList{big});
        QCOMPARE(plan.moves.size(), 1);
        QCOMPARE(plan.moves[0].id, QString("{f}"));
        QVERIFY(!plan.minimize.contains("{g}") && !plan.minimize.contains("{t}"));
        QCOMPARE(plan.minimize, QStringList{"{o}"});
        QVERIFY(plan.activate.isEmpty());
        // Rappel de cet écran seulement : rien à faire.
        QVERIFY(recall(m, {t, f, game}, twoScreens(), big, big).nothing);
    }

    // Rappel d'un seul écran : aucune fenêtre de l'autre écran n'est touchée.
    void singleScreen() {
        auto t = live("{t}", "org.sora.Kotoba", big, QRect(0, 56, 1280, 1384), 0);
        auto f = live("{f}", "firefox-esr", small, QRect(2560, 56, 960, 1024), 1);
        Memory m{"1", "Bidouille", remember({t, f}, twoScreens())};
        auto other = live("{o}", "org.sora.Kagami", big, QRect(10, 100, 800, 600), 2);
        f.frame = QRect(3000, 300, 500, 400);
        const auto plan = recall(m, {t, f, other}, twoScreens(), small, big);
        QCOMPARE(plan.moves.size(), 1);
        QCOMPARE(plan.moves[0].id, QString("{f}"));
        QVERIFY(plan.minimize.isEmpty());
        // Une activité sans fenêtre sur cet écran : rien.
        Memory onlyBig{"2", "Quotidien", remember({t}, twoScreens())};
        QVERIFY(recall(onlyBig, {t, f}, twoScreens(), small, big).nothing);
    }

    // Écran débranché : ses fenêtres vont sur l'écran principal ; « Mettre à jour » les garde.
    void absentScreen() {
        auto t = live("{t}", "org.sora.Kotoba", big, QRect(0, 56, 1280, 1384), 0);
        auto f = live("{f}", "firefox-esr", small, QRect(2560, 56, 960, 1024), 1);
        Memory m{"1", "Bidouille", remember({t, f}, twoScreens())};
        const QList<Screen> one{twoScreens()[0]};
        f.screen = big;
        const auto plan = recall(m, {t, f}, one, {}, big);
        QCOMPARE(plan.moves.size(), 2);
        for (const auto &mv : plan.moves) QVERIFY(QRect(0, 56, 2560, 1384).intersects(mv.frame));
        const auto updated = update(m.windows, {t}, one);
        QCOMPARE(updated.size(), 2);
        bool kept = false;
        for (const auto &w : updated) kept |= w.screen == small && w.frame == QRect(2560, 56, 960, 1024);
        QVERIFY(kept);
    }

    // Définition changée : proportions ; barre de titre toujours atteignable.
    void resolutionChange() {
        Saved s{"firefox-esr", big, {}, QRect(1280, 56, 1280, 1384), QRect(0, 56, 2560, 1384), 0, false, false};
        QCOMPARE(place(s, QRect(0, 56, 2560, 1384)), QRect(1280, 56, 1280, 1384));
        QCOMPARE(place(s, QRect(0, 56, 1920, 1024)), QRect(960, 56, 960, 1024));
        Saved off{"x", big, {}, QRect(-3000, -500, 800, 600), QRect(0, 56, 2560, 1384), 0, false, false};
        const QRect r = place(off, QRect(0, 56, 2560, 1384));
        QVERIFY(r.x() + r.width() >= 64 && r.top() >= 56);  // 64 px de barre de titre visibles
    }

    void file() {
        QList<Memory> out;
        QVERIFY(!load("", out));                          // absent ou vide
        QVERIFY(!load("{ pas du json", out));             // abîmé
        QVERIFY(!load(R"({"version": 9, "memories": []})", out));  // version inconnue
        const QString name = "Jeu « \"spécial\" » \\ été";
        Saved w{"firefox-esr", small, "{f}", QRect(2560, 56, 960, 1024), QRect(2560, 56, 1920, 1024), 0, true, false};
        QVERIFY(load(save({Memory{"a1", name, {w}}}), out));
        QCOMPARE(out.size(), 1);
        QCOMPARE(out[0].name, name);
        QCOMPARE(out[0].windows[0].frame, w.frame);
        QVERIFY(out[0].windows[0].maximized);
        QVERIFY(out[0].windows[0].lastId.isEmpty());  // identifiant de session non conservé
        QVERIFY(!save({Memory{"a1", name, {w}}}).contains("{f}"));
    }
};

QTEST_GUILESS_MAIN(KiokuTest)
#include "kioku-test.moc"
