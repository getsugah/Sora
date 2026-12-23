#include "mado.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QEventLoop>
#include <QTest>

class MadoTest : public QObject {
    Q_OBJECT

private slots:
    void activityLifecycle() {
        Mado mado;
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerObject("/Mado", &mado, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerService("org.sora.Probe"));
        const auto first = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "first");
        const auto second = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "second");

        auto request = [](const QDBusConnection &peer, const QString &method, const QVariantList &args) {
            auto msg = QDBusMessage::createMethodCall("org.sora.Probe", "/Mado", "org.sora.Mado1", method);
            msg.setArguments(args);
            QEventLoop loop;
            QDBusPendingCallWatcher pending(peer.asyncCall(msg, 3000));
            connect(&pending, &QDBusPendingCallWatcher::finished, &loop, &QEventLoop::quit);
            if (!pending.isFinished()) loop.exec();
            return QDBusPendingReply<bool>(pending);
        };
        const QString appId = "org.sora.Demo", id = "transfer", other = "other";
        QVariantMap fields{{"title", "Premier"}, {"progress", -1.0}, {"details", QStringList{"Un fichier"}}};
        auto publish = [&](const QDBusConnection &peer, const QString &key) {
            return request(peer, "Publish", {appId, key, fields});
        };

        QVERIFY(publish(first, id).value());
        QCOMPARE(mado.activity().value("details").toStringList(), QStringList{"Un fichier"});
        QVERIFY(!request(second, "Close", {appId, id}).value());
        fields["title"] = "Second";
        QVERIFY(publish(second, id).value());
        QCOMPARE(mado.activity().value("title").toString(), "Premier");

        fields["title"] = "Premier actualisé";
        fields["progress"] = 0.6;
        QVERIFY(publish(first, id).value());
        QCOMPARE(mado.activity().value("title").toString(), "Premier actualisé");
        QCOMPARE(mado.activity().value("progress").toDouble(), 0.6);
        fields["progress"] = 1.1;
        const auto invalid = publish(first, id);
        QVERIFY(invalid.isValid());
        QVERIFY(!invalid.value());
        QCOMPARE(mado.activity().value("progress").toDouble(), 0.6);

        fields = {{"title", "Prioritaire"}, {"priority", 10}, {"ttl", 1u}};
        QVERIFY(publish(second, other).value());
        QCOMPARE(mado.activity().value("title").toString(), "Prioritaire");
        QTRY_COMPARE_WITH_TIMEOUT(mado.activity().value("title").toString(), QString("Premier actualisé"), 2500);
        QVERIFY(request(first, "Close", {appId, id}).value());
        QCOMPARE(mado.activity().value("title").toString(), "Second");
        QVERIFY(request(second, "Close", {appId, id}).value());
        QVERIFY(mado.activity().isEmpty());
    }
};

QTEST_GUILESS_MAIN(MadoTest)
#include "mado-test.moc"
