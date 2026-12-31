#pragma once
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QRegularExpression>
#include <QNetworkInterface>
#include <QQueue>
#include "battery.h"

class QuickStatus : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString user READ user CONSTANT)
    Q_PROPERTY(QString network READ network NOTIFY changed)
    Q_PROPERTY(QString networkIcon READ networkIcon NOTIFY changed)
    Q_PROPERTY(QString battery READ battery NOTIFY changed)
    // "charging", "discharging", "full" ou "idle" (branchée sans charger) ; vide sans batterie.
    Q_PROPERTY(QString batteryState READ batteryState NOTIFY changed)
    Q_PROPERTY(int volume READ volume NOTIFY changed)
    Q_PROPERTY(bool muted READ muted NOTIFY changed)
    Q_PROPERTY(QString sound READ sound NOTIFY changed)
    const bool native;
    QProcess audio;
    QTimer poll, timeout;
    QQueue<QStringList> commands;
    bool reading = false, silent = false, volumeFeedback = false;
    int level = -1;
    QString link, icon, charge, chargeState;

    void next() {
        if (audio.state()!=QProcess::NotRunning || commands.isEmpty()) return;
        auto args = commands.dequeue();
        reading = args.first()=="get-volume";
        timeout.start(1500);
        audio.start("wpctl",args,QIODevice::ReadOnly);
    }
    // Interface de la route par défaut (métrique la plus basse, IPv4 puis IPv6) : celle qui sert vraiment.
    static QString defaultRoute() {
        QString best; quint64 metric = ~0ull;
        QFile v4("/proc/net/route");
        if (v4.open(QIODevice::ReadOnly)) {
            v4.readLine();
            while (!v4.atEnd()) {
                const auto f = QString::fromLatin1(v4.readLine()).split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                if (f.size() < 7 || f[1] != "00000000" || !(f[3].toUInt(nullptr,16) & 1)) continue;
                if (f[6].toULongLong() < metric) { metric = f[6].toULongLong(); best = f[0]; }
            }
        }
        if (!best.isEmpty()) return best;
        QFile v6("/proc/net/ipv6_route");
        if (v6.open(QIODevice::ReadOnly)) {
            while (!v6.atEnd()) {
                const auto f = QString::fromLatin1(v6.readLine()).split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                if (f.size() < 10 || f[1] != "00" || f[9] == "lo" || f[0] != QString(32,'0')) continue;
                if (f[5].toULongLong(nullptr,16) < metric) { metric = f[5].toULongLong(nullptr,16); best = f[9]; }
            }
        }
        return best;
    }
    void readStatus() {
        link = "Hors connexion";
        icon = "network-offline-symbolic";
        const QString route = defaultRoute();
        bool wifi = false, wired = false, routeWifi = false, routeWired = false;
        for (const auto &iface : QNetworkInterface::allInterfaces()) {
            if (!(iface.flags() & QNetworkInterface::IsRunning) || iface.flags() & QNetworkInterface::IsLoopBack) continue;
            bool address = false;
            for (const auto &entry : iface.addressEntries())
                if (entry.ip().isGlobal()) address = true;
            if (!address) continue;
            if (iface.type()==QNetworkInterface::Wifi) {
                wifi = true; if (iface.name()==route) routeWifi = true;
            } else if (iface.type()==QNetworkInterface::Ethernet && !iface.name().startsWith("virbr")
                && !iface.name().startsWith("docker") && !iface.name().startsWith("veth")) {
                wired = true; if (iface.name()==route) routeWired = true;
            }
        }
        // Sans route identifiée, le filaire passe avant (priorité habituelle de NetworkManager).
        const bool useWired = routeWired || (!routeWifi && wired);
        if (useWired) {
            link = wifi ? "Ethernet connecté · Wi-Fi en secours" : "Ethernet connecté";
            icon = "network-wired-symbolic";
        } else if (wifi) {
            link = wired ? "Wi-Fi connecté · Ethernet en secours" : "Wi-Fi connecté";
            icon = "network-wireless-symbolic";
        }
        const QVariantMap cell = readBattery();
        charge = cell.isEmpty() ? QString() : QString::number(cell["percent"].toInt()) + " %";
        chargeState = cell.value("state").toString();
        if (native && audio.state()==QProcess::NotRunning && commands.isEmpty()) {
            commands.enqueue({"get-volume","@DEFAULT_AUDIO_SINK@"});
            next();
        }
        emit changed();
    }
public:
    // SORA_VOLUME_TEST (check.sh, faux wpctl) : volume lu et réglé hors d'une vraie session.
    explicit QuickStatus(bool active): native(active || qEnvironmentVariableIsSet("SORA_VOLUME_TEST")) {
        timeout.setSingleShot(true);
        connect(&timeout,&QTimer::timeout,&audio,&QProcess::kill);
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("LC_ALL","C");
        audio.setProcessEnvironment(env);
        connect(&audio,&QProcess::errorOccurred,this,[this](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart) {
                timeout.stop(); commands.clear(); level = -1; volumeFeedback = false; emit changed();
            }
        });
        connect(&audio,&QProcess::finished,this,[this](int code,QProcess::ExitStatus) {
            timeout.stop();
            auto out = QString::fromUtf8(audio.readAllStandardOutput());
            audio.readAllStandardError();
            if (reading) {
                auto match = QRegularExpression("Volume: ([0-9.]+)").match(out);
                level = !code && match.hasMatch() ? qRound(100*match.captured(1).toDouble()) : -1;
                silent = level >= 0 && out.contains("MUTED");
                emit changed();
                if (volumeFeedback && commands.isEmpty()) {
                    volumeFeedback = false;
                    if (level >= 0) emit volumeAdjusted(level, silent);
                }
            }
            next();
        });
        connect(&poll,&QTimer::timeout,this,&QuickStatus::readStatus);
        poll.start(4000);
        readStatus();
    }
    QString user() const { return qEnvironmentVariable("USER"); }
    QString network() const { return link; }
    QString networkIcon() const { return icon; }
    QString battery() const { return charge; }
    QString batteryState() const { return chargeState; }
    int volume() const { return level; }
    bool muted() const { return silent; }
    QString sound() const { return level < 0 ? "Son indisponible" : silent ? "Son coupé" : QString::number(level) + " %"; }
    // Appareil de sortie changé : relire son volume.
    Q_INVOKABLE void reread() {
        if (!native || commands.size() > 10) return;
        commands.enqueue({"get-volume","@DEFAULT_AUDIO_SINK@"});
        next();
    }
    // Curseur du centre de contrôle : seule la dernière position demandée attend son tour.
    Q_INVOKABLE void setVolume(int percent) {
        if (!native || level < 0) return;
        percent = std::clamp(percent, 0, 100);
        commands.removeIf([](const QStringList &c) {
            return c.first() == "get-volume" || (c.first() == "set-volume" && c.value(1) != "-l");
        });
        if (silent) commands.enqueue({"set-mute","@DEFAULT_AUDIO_SINK@","0"});
        commands.enqueue({"set-volume","@DEFAULT_AUDIO_SINK@",QString::number(percent) + "%"});
        commands.enqueue({"get-volume","@DEFAULT_AUDIO_SINK@"});
        next();
    }
    Q_INVOKABLE void adjust(int direction) {
        if (!native || level < 0 || commands.size()>10) return;
        volumeFeedback = true;
        if (direction==0) commands.enqueue({"set-mute","@DEFAULT_AUDIO_SINK@","toggle"});
        else commands.enqueue({"set-volume","-l","1.0","@DEFAULT_AUDIO_SINK@",direction>0?"5%+":"5%-"});
        commands.enqueue({"get-volume","@DEFAULT_AUDIO_SINK@"});
        next();
    }
signals:
    void changed();
    void volumeAdjusted(int level, bool muted);
};
