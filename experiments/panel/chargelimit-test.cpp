// Limite de charge (chargelimit.h et sora-charge-limit) sur de faux arbres /sys.
#include "chargelimit.h"
#include <QTemporaryDir>
#include <QTest>

class ChargeLimitTest : public QObject {
    Q_OBJECT
    static void put(const QString &path, const QByteArray &value) {
        QDir().mkpath(QFileInfo(path).path());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(value + "\n");
    }
    static QByteArray get(const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll().trimmed() : QByteArray();
    }
private slots:
    void init() { qputenv("SORA_CHARGE_LIMIT_HELPER", SORA_CHARGE_LIMIT_SCRIPT); }
    void absent() {
        QTemporaryDir root;
        qputenv("SORA_CHARGE_LIMIT_ROOT", root.path().toLocal8Bit());
        put(root.filePath("class/power_supply/BAT0/capacity"), "50");
        QVERIFY(readChargeLimit().file.isEmpty());
        QVERIFY(!setChargeLimit(true).isEmpty());
    }
    void ideapad() {
        QTemporaryDir root;
        qputenv("SORA_CHARGE_LIMIT_ROOT", root.path().toLocal8Bit());
        const QString file = root.filePath("bus/platform/drivers/ideapad_acpi/VPC2004:00/conservation_mode");
        put(file, "0");
        QCOMPARE(readChargeLimit().level, 60);
        QVERIFY(!readChargeLimit().on);
        QCOMPARE(setChargeLimit(true), QString());
        QCOMPARE(get(file), QByteArray("1"));
        QVERIFY(readChargeLimit().on);
        QCOMPARE(setChargeLimit(false), QString());
        QCOMPARE(get(file), QByteArray("0"));
    }
    void threshold() {
        QTemporaryDir root;
        qputenv("SORA_CHARGE_LIMIT_ROOT", root.path().toLocal8Bit());
        const QString file = root.filePath("class/power_supply/BAT0/charge_control_end_threshold");
        put(file, "100");
        QCOMPARE(readChargeLimit().level, 80);
        QVERIFY(!readChargeLimit().on);
        QCOMPARE(setChargeLimit(true), QString());
        QCOMPARE(get(file), QByteArray("80"));
        QVERIFY(readChargeLimit().on);
        QCOMPARE(setChargeLimit(false), QString());
        QCOMPARE(get(file), QByteArray("100"));
    }
};

QTEST_GUILESS_MAIN(ChargeLimitTest)
#include "chargelimit-test.moc"
