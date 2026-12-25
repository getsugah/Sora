// Centre de contrôle, ouvert depuis l'îlot de droite : Wi-Fi, Bluetooth, ne pas déranger,
// Zen, volume, luminosité, profil d'énergie et lecture en cours (MPRIS).
// Réseau, Bluetooth, notifications et énergie passent par la même API que Musubi
// (SessionSettings::Request) : mêmes vérifications, aucune commande arbitraire.
#pragma once
#include "settings.h"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QDBusVariant>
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
public:
    ControlCenter(SessionSettings &s, Devices &d) : settings(s), devices(d) {
        poll.setInterval(6000);
        connect(&poll, &QTimer::timeout, &devices, &Devices::refresh);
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
    }
    bool isOpen() const { return shown; }
    QString page() const { return current; }
    QVariantMap state() const { return data; }
    QVariantMap media() const { return playing; }
    int brightness() const { return level; }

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
    void setPage(const QString &value) {
        static const QStringList pages{"", "wifi", "bluetooth", "son", "calendrier", "tomo"};
        if (!pages.contains(value) || value == current) return;
        current = value;
        if (value == "wifi") scan();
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
    // Essais : état affiché, en JSON.
    QString describe() const {
        const auto &hw = data.value("hardware").toMap();
        QVariantMap map{{"open", shown}, {"page", current}, {"media", playing}, {"brightness", level},
                        {"doNotDisturb", data.value("notifications").toMap().value("doNotDisturb")},
                        {"hardware", hw}, {"busy", data.value("busy")},
                        {"profile", data.value("power").toMap().value("profile")}};
        return QString::fromUtf8(QJsonDocument::fromVariant(map).toJson(QJsonDocument::Compact));
    }

private slots:
    void mediaPoke() { if (shown) mediaDelay.start(); }
    void nameOwnerChanged(const QString &name, const QString &, const QString &) {
        if (shown && name.startsWith("org.mpris.MediaPlayer2.")) mediaDelay.start();
    }

signals:
    void openChanged();
    void stateChanged();
    void mediaChanged();
    void brightnessChanged();

private:
    void apply(const QString &json) {
        data = QJsonDocument::fromJson(json.toUtf8()).toVariant().toMap();
        emit stateChanged();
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
    void readBrightness() {
        const QDir dir(testing ? backlight : QStringLiteral("/sys/class/backlight"));
        if (!testing) {
            const auto entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
            backlight = entries.isEmpty() ? QString() : dir.filePath(entries.first());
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
    QString current;
    bool shown = false, scanPending = false;
    QTimer poll, mediaDelay;
    // SORA_BACKLIGHT_DIR (essais) : dossier imitant /sys/class/backlight/<nom>, écrit directement.
    const bool testing = qEnvironmentVariableIsSet("SORA_BACKLIGHT_DIR");
    QString backlight = qEnvironmentVariable("SORA_BACKLIGHT_DIR");
    int maxLevel = 0, level = -1;
};
