// Tests de Myaku : lecture des fichiers du noyau, regroupement, relevé réel, interface.
#include "monitor.h"
#include "../common/sorathemeqml.h"
#include <QElapsedTimer>
#include <QProcess>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTest>

class MyakuTest : public QObject {
    Q_OBJECT
private slots:
    void stat() {
        const auto t = Parse::stat("cpu  100 0 50 800 50 0 0 0 0 0\ncpu0 60 0 20 400 20 0 0 0 0 0\ncpu1 40 0 30 400 30 0 0 0 0 0\nintr 1\n");
        QCOMPARE(t.size(), 3);
        QCOMPARE(t[0].total, 1000u);
        QCOMPARE(t[0].idle, 850u);
    }
    void procStat() {
        Parse::ProcStat s;
        // Nom avec espaces et parenthèses.
        QVERIFY(Parse::procStat("4410 (Isolated (Web) Co) S 4182 4182 0 0 -1 0 0 0 0 0 120 30 0 0 20 0 27 0 9001 0 0", &s));
        QCOMPARE(s.comm, QString("Isolated (Web) Co"));
        QCOMPARE(s.ppid, 4182);
        QCOMPARE(s.ticks, 150u);
        QCOMPARE(s.threads, 27);
        QCOMPARE(s.start, 9001u);
    }
    void meminfo() {
        const auto m = Parse::meminfo("MemTotal:       32000000 kB\nMemAvailable:   16000000 kB\nHugePages_Total:       0\n");
        QCOMPARE(m.value("MemTotal"), 32000000LL * 1024);
        QCOMPARE(m.value("HugePages_Total"), 0LL);
    }
    void cgroup() {
        QCOMPARE(Parse::appFromCgroup("0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-sora-org.sora.Hako-4242.scope\n"), QString("org.sora.Hako"));
        QCOMPARE(Parse::appFromCgroup("0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-flatpak-com.github.tchx84.Flatseal-12345.scope\n"),
                 QString("com.github.tchx84.Flatseal"));
        QCOMPARE(Parse::appFromCgroup("0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-gnome-firefox\\x2desr-777.scope\n"), QString("firefox-esr"));
        QCOMPARE(Parse::appFromCgroup("0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-org.kde.kate@a1b2c3.service\n"), QString("org.kde.kate"));
        QCOMPARE(Parse::appFromCgroup("0::/user.slice/user-1000.slice/user@1000.service/session.slice/sora-shell.service\n"), QString());
        QCOMPARE(Parse::appFromCgroup("0::/init.scope\n"), QString());
        QCOMPARE(Parse::appFromCgroup("0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-blueman@autostart.service\n"), QString());
    }
    void fdinfo() {
        const auto c = Parse::fdinfo("pos:\t0\nflags:\t02100002\ndrm-driver:\tamdgpu\ndrm-client-id:\t12\ndrm-memory-vram:\t415236 KiB\n"
                                     "drm-memory-gtt: \t10240 KiB\ndrm-engine-gfx:\t154598160 ns\ndrm-engine-compute:\t3289327 ns\n"
                                     "drm-engine-capacity-gfx:\t1\n");
        QVERIFY(c.valid);
        QCOMPARE(c.driver, QByteArray("amdgpu"));
        QCOMPARE(c.id, 12u);
        QCOMPARE(c.vram, 415236LL * 1024);
        QCOMPARE(c.engines.value("gfx"), 154598160u);
        QCOMPARE(c.engines.value("compute"), 3289327u);
        QVERIFY(!c.engines.contains("capacity-gfx"));
        QVERIFY(!Parse::fdinfo("pos:\t0\nflags:\t02\n").valid);
    }
    void diskstats() {
        const auto d = Parse::diskstats("   8       0 sda 1000 5 80000 300 500 2 40000 700 0 900 1000 0 0 0 0\n 259 0 nvme0n1 10 0 160 1 0 0 0 0 0 2 1\n");
        QCOMPARE(d.value("sda").readSectors, 80000u);
        QCOMPARE(d.value("sda").writeSectors, 40000u);
        QCOMPARE(d.value("sda").ios, 1500u);
        QCOMPARE(d.value("sda").busyTicks, 1000u);
        QCOMPARE(d.value("sda").ioTicks, 900u);
        QCOMPARE(d.value("nvme0n1").readSectors, 160u);
        QVERIFY(!Parse::diskstats(" 7 0 loop0 1 2 3\n").contains("loop0"));   // ligne incomplète : ignorée
    }
    void dmi() {
        // Extrait du relevé du PC de Getsugah (numéros de série retirés par myaku-hwinfo).
        const QByteArray text =
            "Handle 0x0040, DMI type 4, 48 bytes\nProcessor Information\n\tSocket Designation: AM5\n\tCurrent Speed: 4200 MHz\n\n"
            "Handle 0x0012, DMI type 16, 23 bytes\nPhysical Memory Array\n\tMaximum Capacity: 128 GB\n\tNumber Of Devices: 4\n\n"
            "Handle 0x0014, DMI type 17, 92 bytes\nMemory Device\n\tSize: No Module Installed\n\tType: Unknown\n\n"
            "Handle 0x0015, DMI type 17, 92 bytes\nMemory Device\n\tSize: 16 GB\n\tForm Factor: DIMM\n\tType: DDR5\n\tSpeed: 6000 MT/s\n"
            "\tManufacturer: CORSAIR\n\tPart Number: CMK32GX5M2E6000Z36\n\tConfigured Memory Speed: 6000 MT/s\n\n"
            "Handle 0x0016, DMI type 17, 92 bytes\nMemory Device\n\tSize: No Module Installed\n\n"
            "Handle 0x0017, DMI type 17, 92 bytes\nMemory Device\n\tSize: 16 GB\n\tForm Factor: DIMM\n\tType: DDR5\n\tSpeed: 6000 MT/s\n"
            "\tManufacturer: CORSAIR\n\tPart Number: CMK32GX5M2E6000Z36\n";
        const auto d = Parse::dmi(text);
        QCOMPARE(d.slotCount, 4);
        QCOMPARE(d.modules.size(), 2);
        QCOMPARE(d.modules[0].size, 16LL << 30);
        QCOMPARE(d.modules[0].type, QString("DDR5"));
        QCOMPARE(d.modules[0].speed, QString("6000 MT/s"));
        QCOMPARE(d.modules[1].part, QString("CMK32GX5M2E6000Z36"));
        QCOMPARE(d.maxCapacity, QString("128 GB"));
        QCOMPARE(d.socket, QString("AM5"));
        QCOMPARE(d.baseSpeed, QString("4200 MHz"));
    }
    void smart() {
        const auto n = Parse::smart(R"({"smart_status":{"passed":true},"power_on_time":{"hours":6412},"temperature":{"current":41},
                                        "nvme_smart_health_information_log":{"percentage_used":11}})");
        QVERIFY(n.valid);
        QVERIFY(n.passed);
        QCOMPARE(n.used, 11);
        QCOMPARE(n.hours, 6412);
        QCOMPARE(n.temperature, 41);
        const auto a = Parse::smart(R"({"smart_status":{"passed":false},"ata_smart_attributes":{"table":[{"id":231,"value":96}]}})");
        QVERIFY(!a.passed);
        QCOMPARE(a.used, 4);
        const auto s = Parse::smart(R"({"smart_status":{"passed":true},"ata_device_statistics":{"pages":[{"table":[
                                        {"name":"Percentage Used Endurance Indicator","value":7}]}]}})");
        QCOMPARE(s.used, 7);
        QVERIFY(!Parse::smart("").valid);
    }
    void formats() {
        const QString sp(QChar(0xA0));
        QCOMPARE(Parse::bytes(14.6 * (1LL << 30)), "14,6" + sp + "Go");
        QCOMPARE(Parse::bytes(640.0 * (1 << 20)), "640" + sp + "Mo");
        QCOMPARE(Parse::size(960197124096.0), "960" + sp + "Go");
        QCOMPARE(Parse::rate(42e6), "42" + sp + "Mo/s");
        QCOMPARE(Parse::bytes(3.0 * (1LL << 30)), "3" + sp + "Go");
        QCOMPARE(Parse::bytes(412.0 * (1 << 20)), "412" + sp + "Mo");
        QCOMPARE(Parse::rate(3.4e6), "3,4" + sp + "Mo/s");
        QCOMPARE(Parse::percent(38.2), "38" + sp + "%");
        QCOMPARE(Parse::duration(44260), QString("12:17:40"));
        QCOMPARE(Parse::duration(2 * 86400 + 3661), QString("2 j 01:01:01"));
        QCOMPARE(Parse::niceCeiling(3.2e6), 5e6);
        QCOMPARE(Parse::niceCeiling(1.1e7), 2e7);
    }
    void rowModel() {
        RowModel m({"key", "v"}, "key");
        m.setRows({{{"key", "a"}, {"v", 1}}, {{"key", "b"}, {"v", 2}}, {{"key", "c"}, {"v", 3}}});
        QCOMPARE(m.count(), 3);
        QSignalSpy moved(&m, &QAbstractItemModel::rowsMoved), removed(&m, &QAbstractItemModel::rowsRemoved),
            inserted(&m, &QAbstractItemModel::rowsInserted), changed(&m, &QAbstractItemModel::dataChanged);
        m.setRows({{{"key", "c"}, {"v", 3}}, {{"key", "a"}, {"v", 5}}, {{"key", "d"}, {"v", 4}}});
        QCOMPARE(m.count(), 3);
        QCOMPARE(m.get(0).value("key").toString(), QString("c"));
        QCOMPARE(m.get(1).value("v").toInt(), 5);
        QCOMPARE(m.get(2).value("key").toString(), QString("d"));
        QCOMPARE(removed.count(), 1);
        QCOMPARE(inserted.count(), 1);
        QVERIFY(moved.count() >= 1);
        QCOMPARE(changed.count(), 1);
    }
    // Relevé réel sur la machine de test : un processus enfant consomme du processeur
    // et doit apparaître avec son nom, sa consommation et dans « Système » ou une application.
    void liveSample() {
        Monitor m;
        QProcess busy;
        busy.start("sh", {"-c", "while :; do :; done"});
        QVERIFY(busy.waitForStarted());
        m.sample();
        QTest::qWait(1100);
        QElapsedTimer t;
        t.start();
        m.sample();
        const qint64 cost = t.elapsed();
        qInfo() << "relevé complet en" << cost << "ms," << m.processes()->count() << "processus";
        QVERIFY(cost < 400);
        bool found = false;
        for (const auto &row : m.processes()->all())
            if (row.value("pid").toInt() == busy.processId()) {
                found = true;
                QVERIFY2(row.value("cpu").toDouble() > 100.0 / QThread::idealThreadCount() * 0.5, qPrintable(row.value("cpuText").toString()));
            }
        busy.kill();
        busy.waitForFinished();
        QVERIFY(found);
        const QVariantList res = m.resources();
        QVERIFY(res.size() >= 2);
        QCOMPARE(res[0].toMap().value("key").toString(), QString("cpu"));
        QCOMPARE(res[0].toMap().value("values").toList().size(), 60);
        QVERIFY(res[0].toMap().value("cores").toList().size() == QThread::idealThreadCount());
        QCOMPARE(res[1].toMap().value("key").toString(), QString("memory"));
        for (const QVariant &v : res) {
            const auto r = v.toMap();
            QVERIFY2(r.value("live").toList().size() == 6, qPrintable(r.value("key").toString()));
            QVERIFY(r.value("specs").toList().size() % 2 == 0);
        }
        QVERIFY(m.appSort() == "cpu");
        // La ligne Système existe et reste en dernier.
        QVERIFY(m.apps()->count() >= 1);
        QCOMPARE(m.apps()->get(m.apps()->count() - 1).value("key").toString(), QString("system"));
        QVERIFY(!m.endApp("system").isEmpty());
        QVERIFY(!m.endProcess(1).isEmpty());   // init : autre compte
        QVERIFY(!m.endProcess(int(QCoreApplication::applicationPid())).isEmpty());   // soi-même
    }
    // Arrêt d'un processus : SIGTERM ignoré → SIGKILL après 2 s.
    void endProcess() {
        Monitor m;
        QProcess stubborn;
        stubborn.start("sh", {"-c", "trap '' TERM; while :; do sleep 0.1; done"});
        QVERIFY(stubborn.waitForStarted());
        QTest::qWait(200);
        m.sample();
        QCOMPARE(m.endProcess(int(stubborn.processId())), QString());
        // Le minuteur du SIGKILL a besoin de la boucle d'événements (pas de waitForFinished).
        QTest::qWait(1000);
        QCOMPARE(stubborn.state(), QProcess::Running);
        QTRY_COMPARE_WITH_TIMEOUT(stubborn.state(), QProcess::NotRunning, 3000);
    }
    // Relevés dans le fil séparé : les mises à jour arrivent dans le fil principal.
    void threaded() {
        auto *m = new Monitor;
        QSignalSpy spy(m, &Monitor::updated);
        m->start(150);
        QTRY_VERIFY_WITH_TIMEOUT(spy.count() >= 3, 3000);
        QVERIFY(m->processes()->count() > 0);
        m->sortProcesses("name");
        QTRY_COMPARE(m->processSort(), QString("name"));
        delete m;   // arrêt propre du fil
    }
    void interface() {
        Monitor m;
        QQuickView view;
        view.engine()->addImportPath(SORA_UI_DIR);
        SoraTheme theme;
        attachSoraTheme(view.engine(), &theme);
        view.rootContext()->setContextProperty("monitor", &m);
        view.rootContext()->setContextProperty("testFlags", QString());
        m.sample();
        view.setSource(QUrl::fromLocalFile(MYAKU_SOURCE_DIR "/Myaku.qml"));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.resize(1160, 740);
        view.show();
        QQuickItem *root = view.rootObject();
        for (int page = 0; page < 3; ++page) {
            root->setProperty("page", page);
            m.sample();
            QTest::qWait(50);
        }
        for (const QVariant &v : m.resources()) {
            root->setProperty("page", 0);
            root->setProperty("resKey", v.toMap().value("key"));
            QTest::qWait(20);
        }
        QVERIFY(view.status() == QQuickView::Ready);
    }
};

QTEST_MAIN(MyakuTest)
#include "myaku-test.moc"
