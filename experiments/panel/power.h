#pragma once
// Énergie de la session Sora :
// - profil d'énergie manuel (power-profiles-daemon, D-Bus système) ;
// - extinction de l'écran et mise en veille après inactivité (KIdleTime, détection
//   d'inactivité de KWin, qui respecte les applications qui l'empêchent) ;
// - verrouillage automatique : verrou d'écran de KWin (kscreenlockerrc), aligné sur
//   l'extinction de l'écran, et au réveil ;
// - inactivité signalée à logind (IdleHint de la session) après 5 minutes, ou à l'extinction de
//   l'écran si elle vient avant : lue par les services de la session (Tomo). logind n'en fait rien
//   lui-même tant que IdleAction vaut « ignore » (défaut Debian).
// SORA_IDLE_UNIT_MS (tests) remplace la minute par une durée plus courte.
#include <KIdleTime>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDir>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QVariantMap>

class Power : public QObject {
    Q_OBJECT
public:
    static inline const QList<int> screenChoices{2, 5, 10, 15, 30, 0};
    static inline const QList<int> suspendChoices{15, 30, 60, 120, 0};
    static inline const QStringList profileNames{"power-saver", "balanced", "performance"};

    Power() {
        load();
        connect(KIdleTime::instance(), &KIdleTime::timeoutReached, this, [this](int id) {
            if (id == hintTimer) setIdleHint(true);
            if (id == screenTimer) screenOff();
            else if (id == suspendTimer) suspend();
        });
        connect(KIdleTime::instance(), &KIdleTime::resumingFromIdle, this, [this] {
            if (idleHint) setIdleHint(false);
            if (dark) setScreens(true);
        });
        setIdleHint(false);  // une marque laissée par un shell précédent
        arm();
    }
    QVariantMap state() const {
        QVariantMap s{{"screenOff", screenMinutes}, {"suspend", suspendMinutes}, {"autolock", autolock},
                      {"lockOnResume", lockOnResume}, {"canSuspend", canSuspend()}};
        const auto ppd = profiles();
        s["profiles"] = ppd.value("profiles");
        s["profile"] = ppd.value("active");
        s["degraded"] = ppd.value("degraded");
        return s;
    }
    bool setProfile(const QString &name) {
        if (!profileNames.contains(name) || !profiles().value("profiles").toStringList().contains(name)) return false;
        auto m = QDBusMessage::createMethodCall(ppdService, ppdPath, "org.freedesktop.DBus.Properties", "Set");
        m.setArguments({ppdService, "ActiveProfile", QVariant::fromValue(QDBusVariant(name))});
        return QDBusConnection::systemBus().call(m, QDBus::Block, 3000).type() == QDBusMessage::ReplyMessage;
    }
    bool setScreenOff(int minutes) {
        if (!screenChoices.contains(minutes)) return false;
        screenMinutes = minutes;
        if (dark) setScreens(true);  // un nouveau délai repart d'un écran allumé
        return save();
    }
    bool setSuspend(int minutes) {
        if (!suspendChoices.contains(minutes)) return false;
        suspendMinutes = minutes;
        return save();
    }
    bool setLock(bool screen, bool resume) {
        autolock = screen;
        lockOnResume = resume;
        return save();
    }
private:
    static inline const QString ppdService = "org.freedesktop.UPower.PowerProfiles";
    static inline const QString ppdPath = "/org/freedesktop/UPower/PowerProfiles";
    QSettings config{"Sora", "Desktop"};
    static constexpr int idleHintMinutes = 5;
    int screenMinutes = 10, suspendMinutes = 0, screenTimer = -1, suspendTimer = -1, hintTimer = -1;
    bool autolock = true, lockOnResume = true, dark = false, idleHint = false;

    static int unit() {
        const int test = qEnvironmentVariableIntValue("SORA_IDLE_UNIT_MS");
        return test > 0 ? test : 60000;
    }
    void load() {
        config.beginGroup("Power");
        screenMinutes = config.value("screenOff", 10).toInt();
        suspendMinutes = config.value("suspend", 0).toInt();
        autolock = config.value("autolock", true).toBool();
        lockOnResume = config.value("lockOnResume", true).toBool();
        config.endGroup();
        if (!screenChoices.contains(screenMinutes)) screenMinutes = 10;
        if (!suspendChoices.contains(suspendMinutes)) suspendMinutes = 0;
        writeLocker();
    }
    bool save() {
        config.beginGroup("Power");
        config.setValue("screenOff", screenMinutes);
        config.setValue("suspend", suspendMinutes);
        config.setValue("autolock", autolock);
        config.setValue("lockOnResume", lockOnResume);
        config.endGroup();
        config.sync();
        arm();
        return config.status() == QSettings::NoError && writeLocker();
    }
    void arm() {
        auto *idle = KIdleTime::instance();
        idle->removeAllIdleTimeouts();
        hintTimer = idle->addIdleTimeout((screenMinutes ? qMin(idleHintMinutes, screenMinutes) : idleHintMinutes) * unit());
        screenTimer = screenMinutes ? idle->addIdleTimeout(screenMinutes * unit()) : -1;
        suspendTimer = suspendMinutes && canSuspend() ? idle->addIdleTimeout(suspendMinutes * unit()) : -1;
    }
    // Verrou d'écran de KWin : verrouille quand l'écran s'éteint (même délai), et au réveil.
    bool writeLocker() const {
        const QString path = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/kscreenlockerrc";
        QSettings locker(path, QSettings::IniFormat);
        locker.beginGroup("Daemon");
        locker.setValue("Autolock", autolock && screenMinutes > 0);
        locker.setValue("Timeout", qMax(1, screenMinutes));
        locker.setValue("LockOnResume", lockOnResume);
        locker.endGroup();
        locker.sync();
        // KWin relit sa configuration de verrouillage.
        QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall(
            "org.freedesktop.ScreenSaver", "/ScreenSaver", "org.kde.screensaver", "configure"), QDBus::NoBlock);
        return locker.status() == QSettings::NoError;
    }
    // IdleHint de la session logind de l'appelant (le shell tourne dans la session graphique).
    void setIdleHint(bool on) {
        idleHint = on;
        if (on) KIdleTime::instance()->catchNextResumeEvent();
        qInfo("SORA_IDLE hint %s", on ? "true" : "false");
        auto m = QDBusMessage::createMethodCall("org.freedesktop.login1", "/org/freedesktop/login1/session/auto",
                                                "org.freedesktop.login1.Session", "SetIdleHint");
        m.setArguments({on});
        QDBusConnection::systemBus().call(m, QDBus::NoBlock);
    }
    void screenOff() {
        dark = true;
        KIdleTime::instance()->catchNextResumeEvent();
        setScreens(false);
        qInfo("SORA_IDLE screen-off");
        emit idleAction("screen-off");
    }
    void setScreens(bool on) {
        // En test, le KWin imbriqué ne redessine plus après un cycle DPMS : journal seulement.
        const bool test = qEnvironmentVariableIsSet("SORA_IDLE_UNIT_MS") && !qEnvironmentVariableIsSet("SORA_IDLE_DPMS");
        if ((!on || dark) && !test) QProcess::startDetached("kscreen-doctor", {"--dpms", on ? "on" : "off"});
        if (on && dark) qInfo("SORA_IDLE resume");
        if (on) dark = false;
    }
    void suspend() {
        if (lockOnResume) {
            QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall(
                "org.freedesktop.ScreenSaver", "/ScreenSaver", "org.freedesktop.ScreenSaver", "Lock"), QDBus::Block, 2000);
        }
        qInfo("SORA_IDLE suspend");
        emit idleAction("suspend");
        if (qEnvironmentVariableIsSet("SORA_IDLE_UNIT_MS")) return;  // jamais de vraie veille en test
        auto m = QDBusMessage::createMethodCall("org.freedesktop.login1", "/org/freedesktop/login1",
                                                "org.freedesktop.login1.Manager", "Suspend");
        m.setArguments({false});
        QDBusConnection::systemBus().call(m, QDBus::NoBlock);
    }
    static bool canSuspend() {
        auto m = QDBusMessage::createMethodCall("org.freedesktop.login1", "/org/freedesktop/login1",
                                                "org.freedesktop.login1.Manager", "CanSuspend");
        const auto reply = QDBusConnection::systemBus().call(m, QDBus::Block, 1500);
        return reply.type() == QDBusMessage::ReplyMessage && reply.arguments().value(0).toString() == "yes";
    }
    static QVariant ppdProperty(const QString &name) {
        auto m = QDBusMessage::createMethodCall(ppdService, ppdPath, "org.freedesktop.DBus.Properties", "Get");
        m.setArguments({ppdService, name});
        const auto reply = QDBusConnection::systemBus().call(m, QDBus::Block, 1500);
        if (reply.type() != QDBusMessage::ReplyMessage) return {};
        return reply.arguments().value(0).value<QDBusVariant>().variant();
    }
    static QVariantMap profiles() {
        const QVariant list = ppdProperty("Profiles");
        if (!list.isValid()) return {};
        QStringList names;
        const QDBusArgument arg = list.value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            QVariantMap entry;
            arg >> entry;
            names << entry.value("Profile").toString();
        }
        arg.endArray();
        return {{"profiles", names}, {"active", ppdProperty("ActiveProfile").toString()},
                {"degraded", ppdProperty("PerformanceDegraded").toString()}};
    }
signals:
    void idleAction(const QString &what);
};
