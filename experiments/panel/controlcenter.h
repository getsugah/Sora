// Centre de contrôle, ouvert depuis l'îlot de droite : Wi-Fi, Bluetooth, ne pas déranger,
// Zen, volume, luminosité, profil d'énergie et lecture en cours (MPRIS) ; page Notifications
// (icône « ne pas déranger » de l'îlot) : historique de mako (fr.emersion.Mako).
// Réseau, Bluetooth, notifications et énergie passent par la même API que Musubi
// (SessionSettings::Request) : mêmes vérifications, aucune commande arbitraire.
#pragma once
#include "settings.h"
#include "battery.h"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDateTime>
#include <QMap>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

class ControlCenter : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.ControlCenter")
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    // "" (page principale), "wifi", "bluetooth", "son" ou "calendrier" (clic sur la date).
    Q_PROPERTY(QString page READ page NOTIFY openChanged)
    Q_PROPERTY(QVariantMap state READ state NOTIFY stateChanged)
    // title, artist, art (file:// seulement), playing, canNext, canPrevious, player ; vide sans lecteur.
    Q_PROPERTY(QVariantMap media READ media NOTIFY mediaChanged)
    // Rétroéclairage en pour cent, -1 sans écran à rétroéclairage réglable.
    Q_PROPERTY(int brightness READ brightness NOTIFY brightnessChanged)
    // Page Batterie : percent, state, watts, minutes, health, cycles (battery.h) ; vide sans batterie.
    Q_PROPERTY(QVariantMap battery READ battery NOTIFY batteryChanged)
    // « Ne pas déranger », connu même centre fermé (icône de la barre du haut).
    Q_PROPERTY(bool quiet READ quiet NOTIFY quietChanged)
    // Notifications affichées puis passées (mako), la plus récente d'abord :
    // id, app, summary, body, time (hh:mm, vide si inconnue), current.
    Q_PROPERTY(QVariantList notifications READ notifications NOTIFY notificationsChanged)
public:
    ControlCenter(SessionSettings &s, Devices &d) : settings(s), devices(d) {
        poll.setInterval(6000);
        connect(&poll, &QTimer::timeout, &devices, &Devices::refreshRadios);
        connect(&poll, &QTimer::timeout, this, [this] { if (current == "batterie") readBattery(); });
        connect(&devices, &Devices::changed, this, [this] {
            if (!shown) return;
            readState();
            if (scanPending && !devices.busy()) scan();
        });
        mediaDelay.setSingleShot(true);
        mediaDelay.setInterval(120);
        connect(&mediaDelay, &QTimer::timeout, this, &ControlCenter::readMedia);
        auto bus = QDBusConnection::sessionBus();
        bus.connect({}, "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "PropertiesChanged",
                    this, SLOT(mediaPoke()));
        bus.connect("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameOwnerChanged",
                    this, SLOT(nameOwnerChanged(QString,QString,QString)));
        readBrightness();
        // Heure des notifications : mako ne la garde pas ; le shell note leur fermeture.
        bus.connect("org.freedesktop.Notifications", "/org/freedesktop/Notifications", "org.freedesktop.Notifications",
                    "NotificationClosed", this, SLOT(noticeClosed(uint,uint)));
        quietNow = settings.notificationState().value("doNotDisturb").toBool();
    }
    bool isOpen() const { return shown; }
    bool quiet() const { return quietNow; }
    QVariantList notifications() const { return history; }
    QString page() const { return current; }
    QVariantMap state() const { return data; }
    QVariantMap media() const { return playing; }
    int brightness() const { return level; }
    QVariantMap battery() const { return cell; }

public slots:
    // Réseau, Bluetooth, ne pas déranger, profil : même requête JSON que Musubi.
    void request(const QString &json) {
        const QString reply = settings.Request(json);
        if (reply != "{}") apply(reply);
    }
    void setBrightness(int percent) {
        if (level < 0) return;
        percent = std::clamp(percent, 1, 100);
        const int value = std::max(1, (maxLevel * percent + 50) / 100);
        if (testing) {
            QFile f(backlight + "/brightness");
            if (f.open(QIODevice::WriteOnly)) f.write(QByteArray::number(value) + "\n");
        } else {
            // logind autorise la session active sans droits particuliers.
            auto m = QDBusMessage::createMethodCall("org.freedesktop.login1", "/org/freedesktop/login1/session/auto",
                                                   "org.freedesktop.login1.Session", "SetBrightness");
            m.setArguments({QStringLiteral("backlight"), QFileInfo(backlight).fileName(), uint(value)});
            QDBusConnection::systemBus().asyncCall(m);
        }
        if (level != percent) { level = percent; emit brightnessChanged(); }
    }
    // Touches de luminosité (launcher.js) : pas de 5 %, relu d'abord (réglé ailleurs entre-temps).
    void brightnessUp() { stepBrightness(1); }
    // Super+P (touche « projection » des portables, comme sous Windows) : page Écrans de Musubi.
    void openScreens() { close(); settings.openMusubi(QStringLiteral("screens")); }
    void brightnessDown() { stepBrightness(-1); }
    void setPage(const QString &value) {
        static const QStringList pages{"", "wifi", "bluetooth", "son", "calendrier", "tomo", "notifications", "batterie"};
        if (!pages.contains(value) || value == current) return;
        current = value;
        if (value == "wifi") scan();
        if (value == "notifications") readNotifications();
        if (value == "batterie") readBattery();
        emit openChanged();
    }
    void toggle() { shown ? close() : show({}); }
    void show(const QString &value) {
        current.clear();
        if (!shown) {
            shown = true;
            readState();
            readMedia();
            readBrightness();
            devices.refresh();
            poll.start();
        }
        setPage(value);
        emit openChanged();
    }
    void close() {
        if (!shown) return;
        shown = false;
        poll.stop();
        emit openChanged();
    }
    // PlayPause, Next ou Previous, envoyé au lecteur affiché.
    void mediaCommand(const QString &what) {
        if (!QStringList{"PlayPause", "Next", "Previous"}.contains(what) || playing.isEmpty()) return;
        QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(
            playing["player"].toString(), "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player", what));
    }
    // Historique vidé : les notifications affichées sont fermées, les passées masquées.
    void clearNotifications() {
        for (const auto &n : std::as_const(history)) clearedUpTo = std::max(clearedUpTo, n.toMap().value("id").toUInt());
        QDBusConnection::sessionBus().asyncCall(makoCall("DismissNotifications", {QVariantMap{{"all", true}}}));
        history.clear();
        emit notificationsChanged();
    }
    // Clic sur une notification encore affichée : son action par défaut.
    void activateNotification(uint id) {
        QDBusConnection::sessionBus().asyncCall(makoCall("InvokeAction", {id, QStringLiteral("default")}));
    }
    // Essais : état affiché, en JSON.
    QString describe() const {
        const auto &hw = data.value("hardware").toMap();
        QVariantMap map{{"open", shown}, {"page", current}, {"media", playing}, {"brightness", level}, {"battery", cell},
                        {"doNotDisturb", data.value("notifications").toMap().value("doNotDisturb")},
                        {"hardware", hw}, {"busy", data.value("busy")},
                        {"profile", data.value("power").toMap().value("profile")}, {"quiet", quietNow}};
        QStringList notices;
        for (const auto &n : history) notices << n.toMap().value("summary").toString();
        map["notifications"] = notices;
        return QString::fromUtf8(QJsonDocument::fromVariant(map).toJson(QJsonDocument::Compact));
    }

private slots:
    void mediaPoke() { if (shown) mediaDelay.start(); }
    void noticeClosed(uint id, uint) {
        // mako relancé : numérotation repartie de 1.
        if (id < lastClosed && lastClosed - id > 1000) { seen.clear(); clearedUpTo = 0; }
        lastClosed = id;
        if (!seen.contains(id)) seen.insert(id, QDateTime::currentDateTime());
        if (seen.size() > 200) seen.erase(seen.begin());
        if (shown && current == "notifications") readNotifications();
    }
    void nameOwnerChanged(const QString &name, const QString &, const QString &) {
        if (shown && name.startsWith("org.mpris.MediaPlayer2.")) mediaDelay.start();
    }

signals:
    void openChanged();
    void stateChanged();
    void mediaChanged();
    void brightnessChanged();
    void brightnessAdjusted(int level);
    void batteryChanged();
    void quietChanged();
    void notificationsChanged();

private:
    void apply(const QString &json) {
        data = QJsonDocument::fromJson(json.toUtf8()).toVariant().toMap();
        emit stateChanged();
        const QVariant q = data.value("notifications").toMap().value("doNotDisturb");
        if (q.isValid() && q.toBool() != quietNow) { quietNow = q.toBool(); emit quietChanged(); }
    }
    static QDBusMessage makoCall(const QString &method, const QVariantList &args = {}) {
        auto m = QDBusMessage::createMethodCall("org.freedesktop.Notifications", "/fr/emersion/Mako", "fr.emersion.Mako", method);
        m.setArguments(args);
        return m;
    }
    QVariantList makoList(const QString &method, bool currentOnes) {
        const QDBusMessage reply = QDBusConnection::sessionBus().call(makoCall(method), QDBus::Block, 800);
        QVariantList out;
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) return out;
        const auto arg = reply.arguments().first().value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            QVariantMap raw;
            arg >> raw;
            auto text = [&](const char *key) {
                QVariant v = raw.value(key);
                if (v.canConvert<QDBusVariant>()) v = v.value<QDBusVariant>().variant();
                return v.toString();
            };
            QVariant idv = raw.value("id");
            if (idv.canConvert<QDBusVariant>()) idv = idv.value<QDBusVariant>().variant();
            const uint id = idv.toUInt();
            if (id <= clearedUpTo) continue;
            if (currentOnes && !seen.contains(id)) seen.insert(id, QDateTime::currentDateTime());
            const QString icon = text("app-icon");
            out << QVariantMap{{"id", id}, {"app", text("app-name")}, {"summary", text("summary")},
                               {"body", text("body")}, {"current", currentOnes},
                               {"image", icon.startsWith("file://") ? icon : QString()},
                               {"time", seen.contains(id) ? seen[id].toString("hh:mm") : QString()}};
        }
        arg.endArray();
        return out;
    }
    void readNotifications() {
        QVariantList all = makoList("ListNotifications", true) + makoList("ListHistory", false);
        std::sort(all.begin(), all.end(), [](const QVariant &a, const QVariant &b) {
            return a.toMap().value("id").toUInt() > b.toMap().value("id").toUInt();
        });
        if (all == history) return;
        history = all;
        emit notificationsChanged();
    }
    void readState() { apply(settings.Request(R"({"key":"read"})")); }
    // Recherche des réseaux à l'ouverture de la page Wi-Fi, après la lecture en cours.
    void scan() {
        scanPending = devices.busy();
        if (!scanPending) request(R"({"key":"scan","wifi":true})");
    }

    static QVariantMap properties(const QString &service, const QString &iface) {
        auto m = QDBusMessage::createMethodCall(service, "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "GetAll");
        m.setArguments({iface});
        const QDBusReply<QVariantMap> reply = QDBusConnection::sessionBus().call(m, QDBus::Block, 400);
        return reply.isValid() ? reply.value() : QVariantMap{};
    }
    // Lecteur affiché : celui qui joue, sinon le premier en pause avec un titre.
    void readMedia() {
        QVariantMap best;
        const auto names = QDBusConnection::sessionBus().interface()->registeredServiceNames().value();
        for (const auto &name : names) {
            if (!name.startsWith("org.mpris.MediaPlayer2.")) continue;
            const auto p = properties(name, "org.mpris.MediaPlayer2.Player");
            const QString status = p.value("PlaybackStatus").toString();
            if (status != "Playing" && status != "Paused") continue;
            QVariantMap meta;
            const QVariant raw = p.value("Metadata");
            if (raw.canConvert<QDBusArgument>()) meta = qdbus_cast<QVariantMap>(raw.value<QDBusArgument>());
            else meta = raw.toMap();
            const QString title = meta.value("xesam:title").toString();
            if (title.isEmpty()) continue;
            QVariant artists = meta.value("xesam:artist");
            if (artists.canConvert<QDBusArgument>()) artists = qdbus_cast<QStringList>(artists.value<QDBusArgument>());
            const QUrl art(meta.value("mpris:artUrl").toString());
            QVariantMap row{{"player", name}, {"title", title}, {"artist", artists.toStringList().join(", ")},
                            {"art", art.isLocalFile() ? art.toString() : QString()},
                            {"playing", status == "Playing"},
                            {"canNext", p.value("CanGoNext").toBool()}, {"canPrevious", p.value("CanGoPrevious").toBool()}};
            if (status == "Playing") { best = row; break; }
            if (best.isEmpty()) best = row;
        }
        if (best == playing) return;
        playing = best;
        emit mediaChanged();
    }
    void readBattery() {
        const QVariantMap now = ::readBattery();
        if (now != cell) { cell = now; emit batteryChanged(); }
    }
    void stepBrightness(int direction) {
        readBrightness();
        if (level < 0) return;
        // Multiples de 5, et pas de 2 sous 10 %, où l'œil distingue mieux les écarts.
        const int next = direction > 0 ? (level < 10 ? level + 2 : (level / 5 + 1) * 5)
                                       : (level <= 10 ? level - 2 : ((level + 4) / 5 - 1) * 5);
        setBrightness(std::clamp(next, 1, 100));
        emit brightnessAdjusted(level);
    }
    void readBrightness() {
        const QDir dir(testing ? backlight : QStringLiteral("/sys/class/backlight"));
        if (!testing) {
            // Plusieurs réglages possibles (acpi_video0 et intel_backlight…) : ordre du noyau,
            // firmware puis platform puis raw, comme les autres bureaux.
            backlight.clear();
            int best = 99;
            for (const auto &entry : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
                QFile type(dir.filePath(entry + "/type"));
                const QByteArray kind = type.open(QIODevice::ReadOnly) ? type.readAll().trimmed() : QByteArray();
                const int rank = kind == "firmware" ? 0 : kind == "platform" ? 1 : kind == "raw" ? 2 : 3;
                if (rank < best) { best = rank; backlight = dir.filePath(entry); }
            }
        }
        auto read = [this](const char *file) {
            QFile f(backlight + "/" + file);
            return f.open(QIODevice::ReadOnly) ? f.readAll().trimmed().toInt() : 0;
        };
        maxLevel = backlight.isEmpty() ? 0 : read("max_brightness");
        const int value = maxLevel > 0 ? std::clamp((read("brightness") * 100 + maxLevel / 2) / maxLevel, 0, 100) : -1;
        if (value != level) { level = value; emit brightnessChanged(); }
    }

    SessionSettings &settings;
    Devices &devices;
    QVariantMap data, playing;
    QVariantList history;
    QMap<uint, QDateTime> seen;
    uint clearedUpTo = 0, lastClosed = 0;
    bool quietNow = false;
    QString current;
    bool shown = false, scanPending = false;
    QTimer poll, mediaDelay;
    // SORA_BACKLIGHT_DIR (essais) : dossier imitant /sys/class/backlight/<nom>, écrit directement.
    const bool testing = qEnvironmentVariableIsSet("SORA_BACKLIGHT_DIR");
    QString backlight = qEnvironmentVariable("SORA_BACKLIGHT_DIR");
    int maxLevel = 0, level = -1;
    QVariantMap cell;   // page Batterie
};
