#include "mado.h"
#include "madosources.h"
#include <QDBusAbstractAdaptor>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QEventLoop>
#include <QTest>

// Lecteur MPRIS minimal : les deux interfaces lues par Mado.
class FakePlayer : public QObject {
    Q_OBJECT
};
class PlayerRoot : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(QString DesktopEntry READ desktopEntry)
public:
    explicit PlayerRoot(QObject *parent) : QDBusAbstractAdaptor(parent) {}
    QString desktopEntry() const { return "sora-lecteur"; }
};
class PlayerState : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ status)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
public:
    explicit PlayerState(QObject *parent) : QDBusAbstractAdaptor(parent) {}
    QString status() const { return playing; }
    QVariantMap metadata() const { return {{"xesam:title", title}, {"xesam:artist", QStringList{"Artiste"}}}; }
    QString playing = "Playing", title = "Morceau";
};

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

    // Progression (LauncherEntry) et lecture en cours (MPRIS), sans adaptation des applications.
    void sources() {
        QTemporaryDir data;
        QVERIFY(QDir(data.path()).mkpath("applications"));
        for (const auto &[id, name] : {std::pair{"sora-transfert", "Transfert"}, std::pair{"sora-lecteur", "Lecteur"}}) {
            QFile entry(data.path() + "/applications/" + id + ".desktop");
            QVERIFY(entry.open(QIODevice::WriteOnly));
            entry.write(QString("[Desktop Entry]\nType=Application\nName=%1\nExec=true\nIcon=folder\n").arg(name).toUtf8());
        }
        qputenv("XDG_DATA_HOME", data.path().toUtf8());
        qputenv("XDG_DATA_DIRS", data.path().toUtf8());

        Mado mado;
        MadoSources sources(mado);
        sources.configure(true, true);
        const auto app = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "app");
        auto update = [&](const QString &uri, const QVariantMap &properties) {
            auto signal = QDBusMessage::createSignal("/com/canonical/unity/launcherentry/1", "com.canonical.Unity.LauncherEntry", "Update");
            signal.setArguments({uri, properties});
            QVERIFY(app.send(signal));
        };
        update("application://sora-transfert.desktop", {{"progress", 0.25}, {"progress-visible", true}});
        QTRY_COMPARE(mado.activity().value("title").toString(), QString("Transfert"));
        QCOMPARE(mado.activity().value("progress").toDouble(), 0.25);
        update("application://sora-transfert.desktop", {{"count", 3}, {"count-visible", true}});
        update("application://sora-transfert.desktop", {{"progress", 0.5}});
        QTRY_COMPARE(mado.activity().value("progress").toDouble(), 0.5);
        update("application://inconnue.desktop", {{"progress", 0.9}, {"progress-visible", true}});
        update("application://sora-transfert.desktop", {{"progress-visible", false}});
        QTRY_VERIFY(mado.activity().isEmpty());

        FakePlayer player;
        new PlayerRoot(&player);
        auto *state = new PlayerState(&player);
        auto peer = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "player");
        QVERIFY(peer.registerObject("/org/mpris/MediaPlayer2", &player));
        QVERIFY(peer.registerService("org.mpris.MediaPlayer2.essai"));
        auto changed = [&] {
            auto signal = QDBusMessage::createSignal("/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "PropertiesChanged");
            signal.setArguments({QString("org.mpris.MediaPlayer2.Player"), QVariantMap{{"PlaybackStatus", state->playing}}, QStringList{}});
            QVERIFY(peer.send(signal));
        };
        changed();
        QTRY_COMPARE(mado.activity().value("title").toString(), QString("Morceau"));
        QCOMPARE(mado.activity().value("description").toString(), QString("Artiste"));
        QCOMPARE(mado.activity().value("caption").toString(), QString("Lecteur"));
        QCOMPARE(mado.activity().value("bar").toBool(), false);

        // Une progression passe devant l'annonce du morceau.
        update("application://sora-transfert.desktop", {{"progress", 0.1}, {"progress-visible", true}});
        QTRY_COMPARE(mado.activity().value("title").toString(), QString("Transfert"));
        update("application://sora-transfert.desktop", {{"progress-visible", false}});
        QTRY_COMPARE(mado.activity().value("title").toString(), QString("Morceau"));

        state->playing = "Paused";
        changed();
        QTRY_VERIFY(mado.activity().isEmpty());

        // Réglage coupé : plus aucune annonce.
        sources.configure(false, true);
        state->playing = "Playing";
        state->title = "Suivant";
        changed();
        QTest::qWait(300);
        QVERIFY(mado.activity().isEmpty());
        sources.configure(true, true);
        changed();
        QTRY_COMPARE(mado.activity().value("title").toString(), QString("Suivant"));

        // Lecteur fermé : l'annonce disparaît sans attendre.
        peer = QDBusConnection(QStringLiteral("aucune"));   // dernière référence : la connexion se ferme vraiment
        QDBusConnection::disconnectFromBus("player");
        QTRY_VERIFY(mado.activity().isEmpty());
    }
};

QTEST_GUILESS_MAIN(MadoTest)
#include "mado-test.moc"
