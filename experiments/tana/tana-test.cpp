// Tests de Tana sans réseau ni droits : autorisations Flatpak, sources APT, catalogue.
#include "catalog.h"
#include "flatpakapps.h"
#include "sources.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

class TanaTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void permissions() {
        const QByteArray metadata = "[Application]\nname=com.obsproject.Studio\n\n[Context]\nshared=network;ipc;\n"
                                    "sockets=x11;wayland;pulseaudio;\ndevices=all;\nfilesystems=xdg-videos;home:ro;xdg-run/pipewire-0;\n";
        auto list = Flatpak::describe(metadata);
        QStringList keys;
        for (const auto &v : list) keys << v.toMap()["key"].toString();
        QCOMPARE(keys, QStringList({"shared:network", "sockets:pulseaudio", "devices:all", "filesystems:home", "filesystems:xdg-videos"}));
        QCOMPARE(list[3].toMap()["detail"].toString(), QString("Lecture seule"));
        QVERIFY(list[3].toMap()["sensitive"].toBool());
        // Réglage de l'utilisateur : dossier personnel retiré, réseau retiré.
        list = Flatpak::describe(metadata, "[Context]\nfilesystems=!home;\nshared=!network;\n");
        for (const auto &v : list) {
            const auto m = v.toMap();
            if (m["key"] == "filesystems:home" || m["key"] == "shared:network") QVERIFY(!m["granted"].toBool());
            if (m["key"] == "devices:all") QVERIFY(m["granted"].toBool());
        }
        // Application sans accès aux fichiers, X11 seul.
        list = Flatpak::describe("[Context]\nsockets=x11;\n");
        QCOMPARE(list.first().toMap()["key"].toString(), QString("files:none"));
        QCOMPARE(list.last().toMap()["key"].toString(), QString("sockets:x11"));
    }
    // Retirer puis rétablir : l'exception disparaît (pas de « home » en lecture-écriture à la place de « home:ro »).
    void permissionRestore() {
        if (QStandardPaths::findExecutable("flatpak").isEmpty()) QSKIP("flatpak absent");
        QTemporaryDir data;
        qputenv("XDG_DATA_HOME", data.path().toUtf8());
        const QString app = "org.sora.TanaEssai", file = data.path() + "/flatpak/overrides/" + app;
        auto read = [&] { QFile f(file); return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString(); };
        QCOMPARE(Flatpak::setPermission(app, "filesystems:home", false), QString());
        QCOMPARE(Flatpak::setPermission(app, "shared:network", false), QString());
        QVERIFY(read().contains("!home") && read().contains("!network"));
        QCOMPARE(Flatpak::setPermission(app, "filesystems:home", true), QString());
        QVERIFY(!read().contains("home"));
        QVERIFY(read().contains("!network"));
        QCOMPARE(Flatpak::setPermission(app, "shared:network", true), QString());
        QVERIFY(!read().contains("network"));
        qunsetenv("XDG_DATA_HOME");
    }
    void sources() {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QDir d(root.path());
        QVERIFY(d.mkpath("etc/apt/sources.list.d") && d.mkpath("etc/apt/apt.conf.d") && d.mkpath("usr/bin"));
        auto write = [&](const QString &path, const QByteArray &text) {
            QFile f(d.filePath(path)); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(text);
        };
        write("etc/os-release", "ID=debian\nVERSION_CODENAME=trixie\n");
        write("etc/apt/sources.list", "deb http://deb.debian.org/debian/ trixie main\n# deb http://deb.debian.org/debian trixie-backports main\n");
        write("etc/apt/sources.list.d/extrepo_mozilla.sources", "Types: deb\nURIs: https://packages.mozilla.org/apt\nSuites: mozilla\nComponents: main\n");
        write("etc/apt/sources.list.d/extrepo_signal.sources", "Types: deb\nURIs: https://updates.signal.org/desktop/apt\nSuites: xenial\nComponents: main\nEnabled: no\n");
        write("etc/apt/sources.list.d/vendor.list", "deb [arch=amd64 signed-by=/usr/share/keyrings/x.gpg] https://dl.example.com/linux stable main\n");
        auto s = Sources::read(root.path());
        QCOMPARE(s.codename, QString("trixie"));
        QVERIFY(!s.backports && !s.securityAuto);
        bool mozilla = false, signal = true;
        for (const auto &r : s.repos) { if (r.name == "mozilla") mozilla = r.enabled; if (r.name == "signal") signal = r.enabled; }
        QVERIFY(mozilla && !signal);
        QCOMPARE(s.custom.size(), 1);
        QCOMPARE(s.custom.first().uri, QString("https://dl.example.com/linux"));
        QCOMPARE(s.custom.first().file, QString("/etc/apt/sources.list.d/vendor.list"));
        write("etc/apt/sources.list.d/sora-backports.sources", "Types: deb\nURIs: http://deb.debian.org/debian\nSuites: trixie-backports\nComponents: main\n");
        write("etc/apt/apt.conf.d/20auto-upgrades", "APT::Periodic::Unattended-Upgrade \"1\";\n");
        write("usr/bin/unattended-upgrade", "");
        s = Sources::read(root.path());
        QVERIFY(s.backports && s.securityAuto && s.custom.size() == 1);
        write("etc/apt/sources.list.d/steam-stable.list", "deb [arch=amd64,i386 signed-by=/usr/share/keyrings/steam.gpg] https://repo.steampowered.com/steam/ stable steam\n");
        s = Sources::read(root.path());
        QCOMPARE(s.custom.size(), 1);
        bool managed = false;
        for (const auto &r : s.repos) if (r.name == "steam") managed = r.enabled && r.managed;
        QVERIFY(managed);
        write("etc/apt/sources.list.d/extrepo_steam.sources", "Types: deb\nURIs: http://repo.steampowered.com/steam/\nSuites: stable\n");
        for (const auto &r : Sources::read(root.path()).repos) if (r.name == "steam") QVERIFY(r.enabled && !r.managed);
        QVERIFY(Sources::validLine("deb [signed-by=/usr/share/keyrings/a.gpg] https://example.org/apt stable main"));
        QVERIFY(!Sources::validLine("deb file:/tmp ./"));
        QVERIFY(!Sources::validLine("deb https://a b c\ndeb https://evil x y"));
        QVERIFY(!Sources::validLine("rm -rf /"));
    }
    void catalogRules() {
        Catalog::App app;
        app.id = "org.example.Video"; app.name = "Vidéo"; app.categories = {"AudioVideo", "Player"};
        app.offers << Catalog::Offer{"debian", {}, {}, {"video"}, "1.0", false};
        QCOMPARE(Catalog::recommended(app, true), QString("debian"));
        app.offers << Catalog::Offer{"flathub", "app/org.example.Video/x86_64/stable", "flathub", {}, "2.0", false};
        QCOMPARE(Catalog::recommended(app, true), QString("flathub"));
        QCOMPARE(Catalog::recommended(app, false), QString("debian"));
        app.offers[0].installed = true;
        QCOMPARE(Catalog::recommended(app, true), QString("debian"));
        app.offers[0].installed = false;
        app.categories << "System";
        QCOMPARE(Catalog::recommended(app, true), QString("debian"));
        // Dépôt Sora : conseillé, et traité comme un paquet APT.
        Catalog::App own;
        own.offers << Catalog::Offer{"sora", {}, {}, {"kura"}, {}, false};
        QCOMPARE(Catalog::recommended(own, true), QString("sora"));
        QVERIFY(own.packaged() && own.packaged()->packages == QStringList{"kura"});
        QCOMPARE(Catalog::summary(own, false)["origins"].toStringList(), QStringList{"sora"});
        QVERIFY(Catalog::details(own, true)["windowless"].toBool());
        const auto &cats = Catalog::categories();
        QCOMPARE(cats.size(), 7);
        Catalog::App game; game.categories = {"Game", "StrategyGame"};
        QVERIFY(Catalog::inCategory(game, cats[1]) && Catalog::inCategory(game, cats[1], "Stratégie") && !Catalog::inCategory(game, cats[1], "Action"));
        // Liste par source, filtrée par rubrique.
        own.categories = {"Network", "System"};
        QVERIFY(Catalog::inOrigin(own, "sora") && !Catalog::inOrigin(own, "debian"));
        QVERIFY(Catalog::inOrigin(own, "sora", "Internet") && Catalog::inOrigin(own, "sora", "Outils") && !Catalog::inOrigin(own, "sora", "Jeux"));
        Catalog::Data data;
        for (const auto &[id, name] : {std::pair{"a", "Krita"}, {"b", "Kdenlive"}, {"c", "Okular"}}) {
            Catalog::App a; a.id = id; a.name = name; a.summary = "outil"; data.index.insert(id, int(data.apps.size())); data.apps << a;
        }
        QCOMPARE(Catalog::search(data, "k").size(), 3);
        QCOMPARE(Catalog::search(data, "kr").first(), 0);
        QCOMPARE(Catalog::licenseText("LicenseRef-proprietary"), QString("Propriétaire"));
    }
    void realCatalog() {
        // Catalogue réel de la machine, s'il existe (Kaji : Debian + Flathub).
        const auto data = Catalog::load();
        if (data.apps.size() < 100) QSKIP("Pas de métadonnées AppStream sur cette machine.");
        const auto it = data.index.constFind("org.gimp.GIMP");
        QVERIFY(it != data.index.cend());
        const auto &gimp = data.apps[*it];
        QVERIFY(gimp.offer("debian") && gimp.offer("debian")->packages.contains("gimp"));
        if (gimp.offer("flathub")) QCOMPARE(gimp.offer("flathub")->ref, QString("app/org.gimp.GIMP/x86_64/stable"));
        QVERIFY(!gimp.icon.isEmpty() && !gimp.description.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TanaTest)
#include "tana-test.moc"
