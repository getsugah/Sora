// Mode avion (radiostate.h) : faux /dev/rfkill par un tube nommé.
#include "radiostate.h"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <sys/stat.h>

class RadioStateTest : public QObject {
    Q_OBJECT
    static void send(int fd, quint32 idx, quint8 type, quint8 op, bool soft, bool hard = false) {
        unsigned char e[8];
        memcpy(e, &idx, 4);
        e[4] = type; e[5] = op; e[6] = soft; e[7] = hard;
        QCOMPARE(::write(fd, e, 8), ssize_t(8));
    }
private slots:
    void toggles() {
        QTemporaryDir dir;
        const QString path = dir.filePath("rfkill");
        QCOMPARE(mkfifo(path.toLocal8Bit().constData(), 0600), 0);
        const int w = ::open(path.toLocal8Bit().constData(), O_RDWR | O_NONBLOCK);
        QVERIFY(w >= 0);
        // État initial : Wi-Fi et Bluetooth allumés, plus une radio d'un autre type (ignorée).
        send(w, 0, 1, 0, false); send(w, 1, 2, 0, false); send(w, 2, 7, 0, true);
        RadioState radios(path);
        QVERIFY(!radios.airplane());
        QSignalSpy spy(&radios, &RadioState::airplaneChanged);
        // Wi-Fi seul coupé (centre de contrôle) : pas de mode avion.
        send(w, 0, 1, 2, true);
        QTest::qWait(600);
        QCOMPARE(spy.count(), 0);
        // Touche avion : le Bluetooth suit, puis une nouvelle radio apparaît déjà bloquée.
        send(w, 1, 2, 2, true); send(w, 3, 1, 0, false, true);
        QVERIFY(spy.wait(2000));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), true);
        QVERIFY(radios.airplane());
        // Second appui : tout revient, une seule annonce malgré plusieurs événements.
        send(w, 0, 1, 2, false); send(w, 1, 2, 2, false); send(w, 3, 1, 1, false);
        QVERIFY(spy.wait(2000));
        QTest::qWait(500);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), false);
        ::close(w);
    }
    void missing() {
        RadioState radios(QStringLiteral("/nonexistent/rfkill"));
        QVERIFY(!radios.airplane());
    }
};

QTEST_GUILESS_MAIN(RadioStateTest)
#include "radiostate-test.moc"
