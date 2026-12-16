#include "connections.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDeadlineTimer>
#include <QRegularExpression>
#include <QThread>
#include <QVariantMap>
#include <algorithm>

typedef QMap<QString, QVariantMap> NMSettings;
Q_DECLARE_METATYPE(NMSettings)

namespace Connections {

QStringList terse(const QString &line) {
    QStringList fields{QString()};
    for (int i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) fields.last() += line[++i];
        else if (line[i] == ':') fields << QString();
        else fields.last() += line[i];
    }
    return fields;
}

QString security(const QString &value) {
    const QString s = value.trimmed();
    if (s.isEmpty() || s == "--") return "open";
    if (s.contains("802.1X") || s.contains("WEP")) return {};
    if (s.contains("OWE")) return "open";
    if (s.contains("WPA3") && !s.contains("WPA2") && !s.contains("WPA1")) return "sae";
    return "psk";
}

QVariantList nearby(const QString &scan, const QStringList &saved) {
    QMap<QString, QVariantMap> best;
    for (const auto &line : scan.split('\n', Qt::SkipEmptyParts)) {
        const auto f = terse(line);
        if (f.size() < 4) continue;
        const QString ssid = f[1];
        if (ssid.isEmpty() || saved.contains(ssid)) continue;
        const int signal = f[2].toInt();
        if (best.contains(ssid) && best[ssid]["signal"].toInt() >= signal) continue;
        const QString kind = security(f[3]);
        best[ssid] = QVariantMap{{"ssid", ssid}, {"signal", signal}, {"kind", kind},
                                 {"secure", kind == "psk" || kind == "sae"}, {"supported", !kind.isEmpty()}};
    }
    QVariantList list;
    for (const auto &row : best) list << row;
    std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap()["signal"].toInt() > b.toMap()["signal"].toInt();
    });
    return list.mid(0, 12);
}

QString checkPassword(const QString &kind, const QString &password) {
    if (kind == "open") return {};
    if (kind != "psk" && kind != "sae") return "Ce type de réseau n’est pas pris en charge.";
    static const QRegularExpression hex("^[0-9A-Fa-f]{64}$");
    if (kind == "psk" && (password.size() < 8 || (password.size() > 63 && !hex.match(password).hasMatch())))
        return "Le mot de passe d’un réseau Wi-Fi compte de 8 à 63 caractères.";
    if (password.isEmpty()) return "Saisissez le mot de passe du réseau.";
    return {};
}

namespace {
const QString nmService = "org.freedesktop.NetworkManager";
QString wifiDevice() {
    QDBusInterface nm(nmService, "/org/freedesktop/NetworkManager", nmService, QDBusConnection::systemBus());
    const QDBusReply<QList<QDBusObjectPath>> devices = nm.call("GetDevices");
    for (const auto &path : devices.value()) {
        QDBusInterface d(nmService, path.path(), nmService + ".Device", QDBusConnection::systemBus());
        if (d.property("DeviceType").toUInt() == 2 && d.property("Managed").toBool()) return path.path();
    }
    return {};
}
}

QString joinWifi(const QString &ssid, const QString &kind, const QString &password) {
    if (ssid.isEmpty()) return "Réseau inconnu.";
    if (const auto problem = checkPassword(kind, password); !problem.isEmpty()) return problem;
    qDBusRegisterMetaType<NMSettings>();
    const QString device = wifiDevice();
    if (device.isEmpty()) return "Aucune carte Wi-Fi disponible.";
    NMSettings settings;
    settings["connection"] = {{"id", ssid}, {"type", "802-11-wireless"}, {"autoconnect", true}};
    settings["802-11-wireless"] = {{"ssid", ssid.toUtf8()}, {"mode", "infrastructure"}};
    if (kind != "open")
        settings["802-11-wireless-security"] = {{"key-mgmt", kind == "sae" ? "sae" : "wpa-psk"}, {"psk", password}};
    QDBusInterface nm(nmService, "/org/freedesktop/NetworkManager", nmService, QDBusConnection::systemBus());
    const QDBusMessage reply = nm.call("AddAndActivateConnection", QVariant::fromValue(settings),
                                       QVariant::fromValue(QDBusObjectPath(device)),
                                       QVariant::fromValue(QDBusObjectPath("/")));
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        if (reply.errorName().contains("PermissionDenied") || reply.errorMessage().contains("authorized"))
            return "Connexion refusée par le système : autorisation manquante.";
        return "NetworkManager a refusé cette connexion.";
    }
    const QString profile = reply.arguments()[0].value<QDBusObjectPath>().path();
    const QString active = reply.arguments()[1].value<QDBusObjectPath>().path();
    // États d'une connexion active : 1 en cours, 2 établie, 3 et 4 en arrêt.
    QDeadlineTimer deadline(30000);
    uint state = 1;
    while (!deadline.hasExpired()) {
        QDBusInterface a(nmService, active, nmService + ".Connection.Active", QDBusConnection::systemBus());
        const QVariant value = a.isValid() ? a.property("State") : QVariant();
        state = value.isValid() ? value.toUInt() : 4;
        if (state != 1) break;
        QThread::msleep(250);
    }
    if (state == 2) return {};
    QDBusInterface(nmService, profile, nmService + ".Settings.Connection", QDBusConnection::systemBus()).call("Delete");
    return kind == "open" ? "Connexion impossible : réseau hors de portée ?"
                          : "Connexion impossible : mot de passe refusé ou réseau hors de portée.";
}

bool validAddress(const QString &address) {
    static const QRegularExpression mac("^([0-9A-F]{2}:){5}[0-9A-F]{2}$");
    return mac.match(address).hasMatch();
}

QVariantList nearbyBluetooth(const QString &devices, const QStringList &paired) {
    static const QRegularExpression unnamed("^([0-9A-F]{2}[-:]){5}[0-9A-F]{2}$");
    QVariantList list;
    for (const auto &line : devices.split('\n', Qt::SkipEmptyParts)) {
        if (!line.startsWith("Device ")) continue;
        const QString address = line.section(' ', 1, 1), name = line.section(' ', 2).trimmed();
        if (!validAddress(address) || paired.contains(address) || name.isEmpty() || unnamed.match(name).hasMatch()) continue;
        list << QVariantMap{{"id", address}, {"name", name}};
    }
    return list.mid(0, 15);
}
}
