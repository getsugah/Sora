// Touches spéciales (specialkeys.h) : faux périphérique d'entrée par un tube nommé.
#include "specialkeys.h"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <sys/stat.h>

class SpecialKeysTest : public QObject {
    Q_OBJECT
    static void key(int fd, int code, int value) {
        input_event e{};
        e.type = EV_KEY; e.code = code; e.value = value;
        input_event sync{};
        QCOMPARE(::write(fd, &e, sizeof e), ssize_t(sizeof e));
        QCOMPARE(::write(fd, &sync, sizeof sync), ssize_t(sizeof sync));
    }
private slots:
    void touchpad() {
        QTemporaryDir dir;
        const QString path = dir.filePath("event");
        QCOMPARE(mkfifo(path.toLocal8Bit().constData(), 0600), 0);
        const int w = ::open(path.toLocal8Bit().constData(), O_RDWR | O_NONBLOCK);
        QVERIFY(w >= 0);
        qputenv("SORA_SPECIAL_KEYS", path.toLocal8Bit());
        SpecialKeys keys;
        QSignalSpy spy(&keys, &SpecialKeys::touchpadChanged);
        key(w, KEY_TOUCHPAD_OFF, 1); key(w, KEY_TOUCHPAD_OFF, 0);   // relâchement ignoré
        QVERIFY(spy.wait(2000));
        QCOMPARE(spy.takeFirst().at(0).toBool(), false);
        key(w, KEY_RFKILL, 1);                                      // autre touche ignorée
        key(w, KEY_TOUCHPAD_ON, 1);
        QVERIFY(spy.wait(2000));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), true);
        ::close(w);
    }
};

QTEST_GUILESS_MAIN(SpecialKeysTest)
#include "specialkeys-test.moc"
