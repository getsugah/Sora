#pragma once
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QRegularExpression>
#include <QNetworkInterface>
#include <QQueue>

class QuickStatus : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString user READ user CONSTANT)
    Q_PROPERTY(QString network READ network NOTIFY changed)
    Q_PROPERTY(QString networkIcon READ networkIcon NOTIFY changed)
    Q_PROPERTY(QString battery READ battery NOTIFY changed)
    Q_PROPERTY(int volume READ volume NOTIFY changed)
    Q_PROPERTY(bool muted READ muted NOTIFY changed)
    Q_PROPERTY(QString sound READ sound NOTIFY changed)
    const bool native;
    QProcess audio;
    QTimer poll, timeout;
    QQueue<QStringList> commands;
    bool reading = false, silent = false;
    int level = -1;
    QString link, icon, charge;

    void next() {
        if (audio.state()!=QProcess::NotRunning || commands.isEmpty()) return;
        auto args = commands.dequeue();
        reading = args.first()=="get-volume";
        timeout.start(1500);
        audio.start("wpctl",args,QIODevice::ReadOnly);
    }
    void readStatus() {
        link = "Hors connexion";
        icon = "network-offline-symbolic";
        for (const auto &iface : QNetworkInterface::allInterfaces()) {
            if (!(iface.flags() & QNetworkInterface::IsRunning) || iface.flags() & QNetworkInterface::IsLoopBack) continue;
            bool address = false;
            for (const auto &entry : iface.addressEntries())
                if (entry.ip().isGlobal()) address = true;
            if (!address) continue;
            if (iface.type()==QNetworkInterface::Wifi) {
                link = "Wi-Fi connecté";
                icon = "network-wireless-symbolic";
                break;
            }
            if (iface.type()==QNetworkInterface::Ethernet && !iface.name().startsWith("virbr")
                && !iface.name().startsWith("docker") && !iface.name().startsWith("veth")) {
                link = "Ethernet connecté";
                icon = "network-wired-symbolic";
            }
        }
        charge.clear();
        QDir power("/sys/class/power_supply");
        for (const auto &entry : power.entryList({"BAT*"},QDir::Dirs)) {
            QFile f(power.filePath(entry + "/capacity"));
            if (f.open(QIODevice::ReadOnly)) { charge = QString::number(f.readLine().toInt()) + " %"; break; }
        }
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
                timeout.stop(); commands.clear(); level = -1; emit changed();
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
        if (direction==0) commands.enqueue({"set-mute","@DEFAULT_AUDIO_SINK@","toggle"});
        else commands.enqueue({"set-volume","-l","1.0","@DEFAULT_AUDIO_SINK@",direction>0?"5%+":"5%-"});
        commands.enqueue({"get-volume","@DEFAULT_AUDIO_SINK@"});
        next();
    }
signals:
    void changed();
};
