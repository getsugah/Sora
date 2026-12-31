// Lecture de la batterie (battery.h) sur de faux dossiers power_supply.
#include "battery.h"
#include <QTemporaryDir>
#include <QTest>

class BatteryTest : public QObject {
    Q_OBJECT
    QTemporaryDir root;
    void cell(const QString &name, const QMap<QString, QString> &files) {
        QDir().mkpath(root.filePath(name));
        for (auto it = files.begin(); it != files.end(); ++it) {
            QFile f(root.filePath(name + "/" + it.key()));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(it.value().toLatin1() + "\n");
        }
    }
private slots:
    void init() { QVERIFY(root.isValid()); QDir(root.path()).removeRecursively(); QDir().mkpath(root.path()); }
    void none() {
        cell("AC", {{"online", "1"}});
        QVERIFY(readBattery(root.path()).isEmpty());
    }
    void energy() {   // énergie en µWh, puissance en µW (cas courant des portables Intel)
        cell("BAT0", {{"present", "1"}, {"capacity", "62"}, {"status", "Discharging"}, {"energy_now", "18600000"},
                      {"energy_full", "30000000"}, {"energy_full_design", "40000000"}, {"power_now", "7440000"},
                      {"cycle_count", "312"}});
        const auto b = readBattery(root.path());
        QCOMPARE(b["percent"].toInt(), 62);
        QCOMPARE(b["state"].toString(), QString("discharging"));
        QCOMPARE(b["watts"].toDouble(), 7.4);
        QCOMPARE(b["minutes"].toInt(), 150);   // 18,6 Wh / 7,44 W = 2 h 30
        QCOMPARE(b["health"].toInt(), 75);
        QCOMPARE(b["cycles"].toInt(), 312);
    }
    void charge() {   // charge en µAh et courant en µA, convertis par la tension
        cell("BAT1", {{"capacity", "40"}, {"status", "Charging"}, {"voltage_now", "12000000"}, {"charge_now", "1000000"},
                      {"charge_full", "2500000"}, {"charge_full_design", "2500000"}, {"current_now", "1500000"},
                      {"cycle_count", "0"}});
        const auto b = readBattery(root.path());
        QCOMPARE(b["state"].toString(), QString("charging"));
        QCOMPARE(b["watts"].toDouble(), 18.0);
        QCOMPARE(b["minutes"].toInt(), 60);    // 18 Wh manquants à 18 W
        QCOMPARE(b["health"].toInt(), 100);
        QCOMPARE(b["cycles"].toInt(), -1);     // 0 : non renseigné par le contrôleur
    }
    void idle() {   // limite de charge atteinte : branchée sans charger, pas d'estimation
        cell("BAT0", {{"capacity", "60"}, {"status", "Not charging"}, {"energy_now", "18000000"}, {"power_now", "0"}});
        const auto b = readBattery(root.path());
        QCOMPARE(b["state"].toString(), QString("idle"));
        QCOMPARE(b["minutes"].toInt(), -1);
        QCOMPARE(b["watts"].toDouble(), -1.0);
        QCOMPARE(b["health"].toInt(), -1);
    }
    void absent() {
        cell("BAT0", {{"present", "0"}, {"capacity", "0"}});
        QVERIFY(readBattery(root.path()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(BatteryTest)
#include "battery-test.moc"
