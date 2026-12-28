#pragma once
// Réglages de session de l'étape 6 (Musubi en session Sora) :
// - Keyboard : dispositions du clavier (kxkbrc, relu par KWin) et répétition des touches
//   (kcminputrc, relu par KWin grâce à la notification KConfig) ;
// - Clock : fuseau horaire et heure automatique (systemd-timedated ; polkit demande le mot
//   de passe administrateur, d'où l'appel asynchrone) ;
// - Notices : notifications de mako (ne pas déranger, durée, couleurs de Sora).
#include "../common/soratokens.h"
#include <QDBusConnection>
#include <QDBusMetaType>
#include <QFileInfo>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QVariantMap>

namespace Preferences {
inline QString configPath(const QString &name) {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/" + name;
}
// Lecture et écriture minimales d'un fichier KConfig : seules les clés données changent,
// le reste (groupes [Libinput][…] de KWin, commentaires) est conservé tel quel.
inline QString readKConfig(const QString &file, const QString &group, const QString &key) {
    QFile f(configPath(file));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    QString current;
    for (const auto &raw : QString::fromUtf8(f.readAll()).split('\n')) {
        const QString line = raw.trimmed();
        if (line.startsWith('[')) current = line.mid(1, line.size() - 2);
        else if (current == group && line.section('=', 0, 0).trimmed() == key) return line.section('=', 1).trimmed();
    }
    return {};
}
inline bool writeKConfig(const QString &file, const QString &group, const QList<QPair<QString, QString>> &values) {
    QFile f(configPath(file));
    QStringList lines;
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) lines = QString::fromUtf8(f.readAll()).split('\n');
    f.close();
    while (!lines.isEmpty() && lines.last().isEmpty()) lines.removeLast();
    for (const auto &[key, value] : values) {
        int start = -1, end = lines.size(), found = -1;
        for (int i = 0; i < lines.size(); ++i) {
            const QString line = lines[i].trimmed();
            if (line.startsWith('[')) {
                if (start >= 0) { end = i; break; }
                if (line == "[" + group + "]") start = i;
            } else if (start >= 0 && line.section('=', 0, 0).trimmed() == key) found = i;
        }
        const QString entry = key + "=" + value;
        if (found >= 0) lines[found] = entry;
        else if (start >= 0) {
            while (end > start + 1 && lines[end - 1].trimmed().isEmpty()) --end;
            lines.insert(end, entry);
        } else {
            if (!lines.isEmpty()) lines << QString();
            lines << "[" + group + "]" << entry;
        }
    }
    QDir().mkpath(QFileInfo(configPath(file)).path());
    QSaveFile out(configPath(file));
    return out.open(QIODevice::WriteOnly) && out.write((lines.join('\n') + '\n').toUtf8()) >= 0 && out.commit();
}
// Signale à KWin (KConfigWatcher) qu'un groupe d'un fichier de configuration a changé.
using Changes = QMap<QString, QByteArrayList>;
inline void notifyKConfig(const QString &file, const QString &group, const QByteArrayList &keys) {
    static const bool registered = (qDBusRegisterMetaType<QByteArrayList>(), qDBusRegisterMetaType<Changes>(), true);
    Q_UNUSED(registered);
    auto m = QDBusMessage::createSignal("/" + file, "org.kde.kconfig.notify", "ConfigChanged");
    m << QVariant::fromValue(Changes{{group, keys}});
    QDBusConnection::sessionBus().send(m);
}
}

class Keyboard {
public:
    // Dispositions proposées : code XKB « disposition(variante) », nom français.
    static inline const QList<QPair<QString, QString>> catalog{
        {"fr", "Français (AZERTY)"},
        {"fr(oss)", "Français (AZERTY, variante étendue)"},
        {"fr(afnor)", "Français (AZERTY normalisé AFNOR)"},
        {"fr(bepo)", "Français (BÉPO)"},
        {"fr(bepo_afnor)", "Français (BÉPO AFNOR)"},
        {"fr(mac)", "Français (Mac)"},
        {"be", "Belge"},
        {"ch(fr)", "Suisse romand"},
        {"ca", "Français (Canada)"},
        {"us", "Anglais (États-Unis, QWERTY)"},
        {"us(intl)", "Anglais international (touches mortes)"},
        {"gb", "Anglais (Royaume-Uni)"},
        {"de", "Allemand"},
        {"es", "Espagnol"},
        {"it", "Italien"},
        {"pt", "Portugais"},
        {"br", "Portugais (Brésil)"},
        {"jp", "Japonais"},
        {"ru", "Russe"},
        {"ara", "Arabe"},
    };
    static inline const QList<int> delays{250, 400, 600};
    static inline const QList<int> rates{15, 25, 40};

    QVariantMap state() const {
        QVariantList choices;
        for (const auto &[code, label] : catalog) choices << QVariantMap{{"code", code}, {"label", label}};
        const auto list = layouts();
        const int delay = Preferences::readKConfig("kcminputrc", "Keyboard", "RepeatDelay").toInt();
        const int rate = Preferences::readKConfig("kcminputrc", "Keyboard", "RepeatRate").toInt();
        return {{"choices", choices}, {"primary", list.value(0)}, {"secondary", list.value(1)},
                {"delay", delay > 0 ? delay : 600}, {"rate", rate > 0 ? rate : 25}};
    }
    // Première disposition obligatoire, seconde facultative (vide).
    bool setLayouts(const QString &primary, const QString &secondary) {
        if (!known(primary) || (!secondary.isEmpty() && (!known(secondary) || secondary == primary))) return false;
        QStringList names, variants;
        for (const auto &code : QStringList{primary, secondary}) {
            if (code.isEmpty()) continue;
            const int open = code.indexOf('(');
            names << (open < 0 ? code : code.left(open));
            variants << (open < 0 ? QString() : code.mid(open + 1).chopped(1));
        }
        if (!Preferences::writeKConfig("kxkbrc", "Layout", {{"Use", "true"}, {"LayoutList", names.join(',')},
                                                           {"VariantList", variants.join(',')}}))
            return false;
        // KWin relit ses dispositions sur ce signal (comme après la page Clavier de Plasma).
        QDBusConnection::sessionBus().send(QDBusMessage::createSignal("/Layouts", "org.kde.keyboard", "reloadConfig"));
        return true;
    }
    bool setRepeat(int delay, int rate) {
        if (!delays.contains(delay) || !rates.contains(rate)) return false;
        if (!Preferences::writeKConfig("kcminputrc", "Keyboard", {{"KeyRepeat", "repeat"},
                {"RepeatDelay", QString::number(delay)}, {"RepeatRate", QString::number(rate)}}))
            return false;
        Preferences::notifyKConfig("kcminputrc", "Keyboard", {"KeyRepeat", "RepeatDelay", "RepeatRate"});
        return true;
    }
private:
    static bool known(const QString &code) {
        for (const auto &entry : catalog) if (entry.first == code) return true;
        return false;
    }
    // Liste de kxkbrc, au format « disposition(variante) » ; français par défaut.
    static QStringList layouts() {
        const auto names = Preferences::readKConfig("kxkbrc", "Layout", "LayoutList").split(',');
        const auto variants = Preferences::readKConfig("kxkbrc", "Layout", "VariantList").split(',');
        QStringList out;
        for (int i = 0; i < names.size(); ++i) {
            const QString v = variants.value(i).trimmed();
            out << (v.isEmpty() ? names[i].trimmed() : names[i].trimmed() + "(" + v + ")");
        }
        out.removeAll(QString());
        return out.isEmpty() ? QStringList{"fr"} : out;
    }
};

class Clock : public QObject {
    Q_OBJECT
public:
    QVariantMap state() const {
        return {{"timezone", property("Timezone").toString()}, {"ntp", property("NTP").toBool()},
                {"canNtp", property("CanNTP").toBool()}, {"synchronized", property("NTPSynchronized").toBool()},
                {"zones", zones()}};
    }
    bool busy() const { return waiting; }
    QString message() const { return feedback; }
    void clearMessage() { feedback.clear(); }
    bool setTimezone(const QString &zone) {
        if (!zones().contains(zone)) return false;
        call("SetTimezone", {zone, true});
        return true;
    }
    void setNtp(bool on) { call("SetNTP", {on, true}); }
signals:
    void changed();
private:
    bool waiting = false;
    QString feedback;
    static QVariant property(const QString &name) {
        auto m = QDBusMessage::createMethodCall("org.freedesktop.timedate1", "/org/freedesktop/timedate1",
                                                "org.freedesktop.DBus.Properties", "Get");
        m.setArguments({"org.freedesktop.timedate1", name});
        const auto reply = QDBusConnection::systemBus().call(m, QDBus::Block, 1500);
        return reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0).value<QDBusVariant>().variant() : QVariant();
    }
    static QStringList zones() {
        static QStringList cached;
        if (cached.isEmpty()) {
            auto m = QDBusMessage::createMethodCall("org.freedesktop.timedate1", "/org/freedesktop/timedate1",
                                                    "org.freedesktop.timedate1", "ListTimezones");
            const auto reply = QDBusConnection::systemBus().call(m, QDBus::Block, 3000);
            if (reply.type() == QDBusMessage::ReplyMessage) cached = reply.arguments().value(0).toStringList();
        }
        return cached;
    }
    // Asynchrone : l'agent polkit peut demander le mot de passe administrateur.
    void call(const QString &method, const QVariantList &args) {
        auto m = QDBusMessage::createMethodCall("org.freedesktop.timedate1", "/org/freedesktop/timedate1",
                                                "org.freedesktop.timedate1", method);
        m.setArguments(args);
        waiting = true;
        feedback.clear();
        auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(m, 120000), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
            w->deleteLater();
            waiting = false;
            if (w->isError()) {
                const QString name = w->error().name();
                feedback = name.contains("AccessDenied") || name.contains("Authorization")
                    ? "Changement refusé : le mot de passe administrateur est nécessaire."
                    : "Impossible de modifier la date et l’heure.";
                qInfo("SORA_CLOCK_ERROR %s", qPrintable(name));
            }
            emit changed();
        });
    }
};

class Notices : public QObject {
    Q_OBJECT
public:
    static inline const QList<int> timeouts{5, 10, 30, 0};  // secondes ; 0 : jusqu'au clic
    explicit Notices(bool dark) : dark(dark) {
        prefs.beginGroup("Notifications");
        quiet = prefs.value("doNotDisturb", false).toBool();
        seconds = prefs.value("timeout", 10).toInt();
        prefs.endGroup();
        if (!timeouts.contains(seconds)) seconds = 10;
        write();
        // mako démarre après le shell : le mode « ne pas déranger » est rétabli dès qu'il répond.
        retry.setInterval(2000);
        connect(&retry, &QTimer::timeout, this, [this] {
            if (applyMode() || ++attempts > 15) retry.stop();
        });
        if (quiet) retry.start();
    }
    QVariantMap state() const {
        return {{"doNotDisturb", quiet}, {"timeout", seconds}, {"managed", managed()}};
    }
    bool setDoNotDisturb(bool on) {
        quiet = on;
        save();
        return applyMode();
    }
    bool setTimeout(int value) {
        if (!timeouts.contains(value)) return false;
        seconds = value;
        save();
        return write();
    }
    void setDark(bool value) {
        dark = value;
        write();
    }
private:
    QSettings prefs{"Sora", "Desktop"};
    bool quiet = false, dark = true;
    int seconds = 10, attempts = 0;
    QTimer retry;
    static inline const QString marker = "# Fichier géré par Sora (Musubi, Notifications).";
    static QString path() { return Preferences::configPath("mako/config"); }
    // Un fichier mako écrit à la main n'est jamais remplacé.
    static bool managed() {
        QFile f(path());
        if (!f.exists()) return true;
        return f.open(QIODevice::ReadOnly) && f.readLine().trimmed() == marker.toUtf8();
    }
    void save() {
        prefs.beginGroup("Notifications");
        prefs.setValue("doNotDisturb", quiet);
        prefs.setValue("timeout", seconds);
        prefs.endGroup();
        prefs.sync();
    }
    bool write() const {
        if (!managed()) return false;
        QDir().mkpath(QFileInfo(path()).path());
        // Couleurs de Sora UI (ui/tokens/sora.json), au format #RRGGBBAA de mako.
        const auto &c = SoraTokens::colors(dark);
        auto mako = [](QRgb v, int alpha = -1) {
            if (alpha < 0 && qAlpha(v) == 255) return QString::asprintf("#%06x", v & 0xffffff);
            return QString::asprintf("#%06x%02x", v & 0xffffff, alpha < 0 ? qAlpha(v) : alpha);
        };
        const QString text = QStringList{
            marker,
            QString("font=%1 11").arg(SoraTokens::fontFamily),
            QString("background-color=%1").arg(mako(c.window, 0xf2)),
            QString("text-color=%1").arg(mako(c.text)),
            QString("border-color=%1").arg(mako(c.border)),
            QString("progress-color=over %1").arg(mako(c.accent).left(7)),
            "border-size=1",
            "border-radius=12",
            "padding=12,14",
            "margin=8",
            "outer-margin=56,8,0,0",  // sous la barre du haut de Sora
            "width=360",
            "max-icon-size=40",
            "icon-location=left",
            "max-history=50",  // historique du centre de contrôle (5 par défaut)
            QString("default-timeout=%1").arg(seconds * 1000),
            "",
            "[urgency=critical]",
            "default-timeout=0",
            QString("border-color=%1").arg(mako(SoraTokens::dark.warm).left(7)),
            "",
            "# Ne pas déranger : rien ne s'affiche, sauf l'urgent.",
            "[mode=do-not-disturb]",
            "invisible=1",
            "",
            "[mode=do-not-disturb urgency=critical]",
            "invisible=0",
            ""}.join('\n');
        QSaveFile file(path());
        if (!file.open(QIODevice::WriteOnly) || file.write(text.toUtf8()) < 0 || !file.commit()) return false;
        QProcess::startDetached("makoctl", {"reload"});
        return true;
    }
    bool applyMode() const {
        QProcess p;
        p.start("makoctl", {"mode", quiet ? "-a" : "-r", "do-not-disturb"});
        return p.waitForFinished(2000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
    }
};
