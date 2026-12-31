#pragma once
// Énergie de la session Sora :
// - profil d'énergie manuel (power-profiles-daemon, D-Bus système) ;
// - extinction de l'écran et mise en veille après inactivité (KIdleTime : inactivité du clavier et
//   de la souris seulement, il ignore les applications qui l'empêchent) ;
// - demandes « écran allumé » des applications (vidéo dans Firefox ou Chromium, présentation) :
//   org.freedesktop.ScreenSaver.Inhibit, que le verrou d'écran de KWin relaie au service
//   org.kde.Solid.PowerManagement.PolicyAgent (PowerDevil sous Plasma, fourni ici), ainsi que
//   org.freedesktop.PowerManagement.Inhibit et les verrous « idle » de logind (systemd-inhibit).
//   Tant qu'une demande tient, ni extinction, ni veille, ni marque d'inactivité ; le décompte
//   repart de zéro quand la dernière est levée ;
// - verrouillage automatique : verrou d'écran de KWin (kscreenlockerrc), aligné sur
//   l'extinction de l'écran, et au réveil ;
// - inactivité signalée à logind (IdleHint de la session) après 5 minutes, ou à l'extinction de
//   l'écran si elle vient avant : lue par les services de la session (Tomo). logind n'en fait rien
//   lui-même tant que IdleAction vaut « ignore » (défaut Debian).
// - batterie : profil « économie » pris tout seul au débranchement, profil précédent rendu au
//   rebranchement (s'il n'a pas été changé entre-temps) ; limite de charge (chargelimit.h).
// SORA_IDLE_UNIT_MS (tests) remplace la minute par une durée plus courte.
#include "battery.h"
#include "chargelimit.h"
#include <KIdleTime>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QDBusMetaType>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDir>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QVariantMap>

// Demandes « écran allumé » reçues par D-Bus, levées aussi quand leur auteur quitte le bus.
class Inhibitions : public QObject {
    Q_OBJECT
public:
    Inhibitions() {
        watch.setConnection(QDBusConnection::sessionBus());
        watch.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
        connect(&watch, &QDBusServiceWatcher::serviceUnregistered, this, [this](const QString &owner) {
            watch.removeWatchedService(owner);
            for (auto it = held.begin(); it != held.end();) {
                if (it->owner == owner) {
                    qInfo("SORA_IDLE uninhibit %u (parti)", it.key());
                    it = held.erase(it);
                } else ++it;
            }
            emit changed();
        });
    }
    bool active() const { return !held.isEmpty(); }
    QStringList apps() const {
        QStringList out;
        for (const auto &h : held) if (!out.contains(h.app)) out << h.app;
        return out;
    }
    uint add(const QString &owner, const QString &app, const QString &reason) {
        const uint cookie = ++last;
        held.insert(cookie, {owner, app.isEmpty() ? owner : app});
        if (!owner.isEmpty()) watch.addWatchedService(owner);
        qInfo("SORA_IDLE inhibit %u %s : %s", cookie, qUtf8Printable(app), qUtf8Printable(reason));
        emit changed();
        return cookie;
    }
    void release(uint cookie) {
        if (!held.remove(cookie)) return;
        qInfo("SORA_IDLE uninhibit %u", cookie);
        emit changed();
    }
signals:
    void changed();
private:
    struct Hold { QString owner, app; };
    QHash<uint, Hold> held;
    uint last = 0;
    QDBusServiceWatcher watch;
};

// Interface de PowerDevil, appelée par le verrou d'écran de KWin pour chaque
// org.freedesktop.ScreenSaver.Inhibit (l'appelant vu ici est KWin ; il lève la demande au départ
// de l'application).
class InhibitAgent : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.Solid.PowerManagement.PolicyAgent")
public:
    explicit InhibitAgent(Inhibitions &list) : list(list) {}
public slots:
    uint AddInhibition(uint, const QString &app, const QString &reason) {
        return list.add(calledFromDBus() ? message().service() : QString(), app, reason);
    }
    void ReleaseInhibition(uint cookie) { list.release(cookie); }
private:
    Inhibitions &list;
};

// Interface freedesktop historique, utilisée par certains lecteurs.
class PowerInhibit : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.PowerManagement.Inhibit")
public:
    explicit PowerInhibit(Inhibitions &list) : list(list) {}
public slots:
    uint Inhibit(const QString &app, const QString &reason) {
        return list.add(calledFromDBus() ? message().service() : QString(), app, reason);
    }
    void UnInhibit(uint cookie) { list.release(cookie); }
    bool HasInhibit() const { return list.active(); }
private:
    Inhibitions &list;
};

class Power : public QObject {
    Q_OBJECT
public:
    static inline const QList<int> screenChoices{2, 5, 10, 15, 30, 0};
    static inline const QList<int> suspendChoices{15, 30, 60, 120, 0};
    static inline const QStringList profileNames{"power-saver", "balanced", "performance"};

    Power() {
        load();
        auto bus = QDBusConnection::sessionBus();
        if (bus.registerObject("/org/kde/Solid/PowerManagement/PolicyAgent", &agent, QDBusConnection::ExportAllSlots))
            bus.registerService("org.kde.Solid.PowerManagement.PolicyAgent");
        if (bus.registerObject("/org/freedesktop/PowerManagement/Inhibit", &fdoInhibit, QDBusConnection::ExportAllSlots))
            bus.registerService("org.freedesktop.PowerManagement.Inhibit");
        // Une demande en cours suspend les actions d'inactivité ; à sa levée, le décompte repart.
        held.setInterval(30000);
        connect(&held, &QTimer::timeout, this, &Power::recheck);
        connect(&inhibitions, &Inhibitions::changed, this, [this] { if (held.isActive()) recheck(); });
        connect(KIdleTime::instance(), &KIdleTime::timeoutReached, this, [this](int id) {
            if (inhibited()) {
                if (!held.isActive()) qInfo("SORA_IDLE held");
                held.start();
                return;
            }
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
        // Branchement lu toutes les 15 s (quelques fichiers de /sys), seulement s'il y a une batterie.
        if (!readBattery().isEmpty()) {
            batteryWatch.setInterval(15000);
            connect(&batteryWatch, &QTimer::timeout, this, &Power::checkBattery);
            batteryWatch.start();
            QTimer::singleShot(0, this, &Power::checkBattery);
        }
    }
    QVariantMap state() const {
        QVariantMap s{{"screenOff", screenMinutes}, {"suspend", suspendMinutes}, {"autolock", autolock},
                      {"lockOnResume", lockOnResume}, {"canSuspend", canSuspend()}};
        const auto ppd = profiles();
        s["profiles"] = ppd.value("profiles");
        s["profile"] = ppd.value("active");
        s["degraded"] = ppd.value("degraded");
        s["inhibitedBy"] = inhibitions.apps();
        s["battery"] = readBattery();
        s["batterySaver"] = batterySaver;
        const ChargeLimit limit = readChargeLimit();
        if (!limit.file.isEmpty()) { s["chargeLimit"] = limit.on; s["chargeLevel"] = limit.level; }
        return s;
    }
    bool setBatterySaver(bool on) {
        batterySaver = on;
        if (on && onBattery == 1) { onBattery = -1; checkBattery(); }  // débranché : appliqué tout de suite
        return save();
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
    Inhibitions inhibitions;
    InhibitAgent agent{inhibitions};
    PowerInhibit fdoInhibit{inhibitions};
    QTimer held, batteryWatch;
    bool batterySaver = true;
    int onBattery = -1;        // -1 : pas encore lu
    QString restoreProfile;    // profil à rendre au rebranchement (gardé si le shell redémarre)

    void checkBattery() {
        const int now = readBattery().value("state").toString() == "discharging" ? 1 : 0;
        if (now == onBattery) return;
        onBattery = now;
        const QString active = profiles().value("active").toString();
        if (now && batterySaver && restoreProfile.isEmpty() && !active.isEmpty() && active != "power-saver") {
            if (setProfile("power-saver")) {
                restoreProfile = active;
                qInfo("SORA_POWER batterie : économie (avant : %s)", qUtf8Printable(active));
                save();
            }
        } else if (!now && !restoreProfile.isEmpty()) {
            if (active == "power-saver") setProfile(restoreProfile);
            qInfo("SORA_POWER secteur : %s", qUtf8Printable(active == "power-saver" ? restoreProfile : active));
            restoreProfile.clear();
            save();
        }
    }

    bool inhibited() const { return inhibitions.active() || logindIdleBlocked(); }
    void recheck() {
        if (inhibited()) return;
        held.stop();
        qInfo("SORA_IDLE released");
        arm();  // nouvelles notifications d'inactivité : le décompte repart de maintenant
    }
    // Verrous « idle » de logind (systemd-inhibit --what=idle --mode=block).
    static bool logindIdleBlocked() {
        auto m = QDBusMessage::createMethodCall("org.freedesktop.login1", "/org/freedesktop/login1",
                                                "org.freedesktop.login1.Manager", "ListInhibitors");
        const auto reply = QDBusConnection::systemBus().call(m, QDBus::Block, 1500);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) return false;
        const QDBusArgument arg = reply.arguments().first().value<QDBusArgument>();
        bool blocked = false;
        arg.beginArray();
        while (!arg.atEnd()) {
            QString what, who, why, mode;
            uint uid = 0, pid = 0;
            arg.beginStructure();
            arg >> what >> who >> why >> mode >> uid >> pid;
            arg.endStructure();
            if (mode == "block" && what.split(':').contains("idle")) blocked = true;
        }
        arg.endArray();
        return blocked;
    }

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
        batterySaver = config.value("batterySaver", true).toBool();
        restoreProfile = config.value("restoreProfile").toString();
        config.endGroup();
        if (!profileNames.contains(restoreProfile)) restoreProfile.clear();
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
        config.setValue("batterySaver", batterySaver);
        if (restoreProfile.isEmpty()) config.remove("restoreProfile");
        else config.setValue("restoreProfile", restoreProfile);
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
