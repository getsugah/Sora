#pragma once
#include "modulesettings.h"
#include <QRegularExpression>

namespace Services {
// Une commande doit correspondre exactement à une action du dernier relevé.
inline bool allowed(const QVariantList &rows, QString verb, QString unit) {
    static const QStringList verbs{"start","stop","restart","enable","disable"};
    if (!verbs.contains(verb) || !unit.endsWith(".service") || unit.startsWith('-') || unit.contains('/')) return false;
    for (const auto &entry : rows) {
        const auto row = entry.toMap();
        auto actions = row.value("more").toList();
        actions << row.value("action");
        for (const auto &a : actions)
            if (a.toMap().value("item") == verb && a.toMap().value("value") == unit) return true;
    }
    return false;
}

inline QVariantMap session(const QVariantList &files, const QVariantList &units) {
    QMap<QString,QString> states;
    QMap<QString,QVariantMap> loaded;
    for (const auto &v : files) {
        const auto f = v.toMap();
        const auto name = f.value("unit_file").toString();
        if (f.value("state") != "alias") states[name] = f.value("state").toString();
    }
    for (const auto &v : units) {
        const auto u = v.toMap();
        const auto name = u.value("unit").toString();
        if (u.value("load") == "not-found") continue;
        loaded[name] = u;
        if (!states.contains(name)) states[name] = "";
    }
    QVariantList simple, all;
    int count = 0, failures = 0;
    for (auto i = states.cbegin(); i != states.cend(); ++i) {
        const QString name = i.key(), mode = i.value();
        if (!name.endsWith(".service")) continue;
        const auto u = loaded.value(name);
        const auto status = u.value("active").toString();
        const bool active = status == "active", failed = status == "failed";
        count += active;
        failures += failed;
        const bool autoStart = mode == "enabled";
        const bool fixed = name.startsWith("dbus") || name.startsWith("sora-") ||
            name.startsWith("systemd-") || name.startsWith("kwin") || name.startsWith("xdg-") ||
            name.startsWith("dconf.") || name.endsWith("@.service") || mode.startsWith("masked") ||
            mode == "generated" || mode == "bad" || mode == "transient";
        const QString launch = autoStart ? "à la connexion" : mode == "disabled" ? "lancement automatique désactivé" :
            mode.startsWith("masked") ? "masqué" : mode == "generated" ? "démarrage XDG" : mode;
        const QString state = failed ? "En échec" : active ? "Actif" : status.isEmpty() || status == "inactive" ? "Inactif" : status;
        const QString title = u.value("description", name.chopped(8)).toString();
        QVariantMap row{{"title",title},{"subtitle",name + " · " + state + (launch.isEmpty() ? "" : " · " + launch)},
                        {"health",failed ? "error" : active ? "good" : "neutral"}};
        auto action = [&](QString verb, QString label) {
            return QVariantMap{{"item",verb},{"value",name},{"label",label}};
        };
        if (!fixed) {
            QVariantList more;
            if (autoStart || mode == "disabled")
                more << action(autoStart ? "disable" : "enable", autoStart ? "Retirer du démarrage" : "Lancer à la connexion");
            if (active && u.value("sub") == "running") {
                row["action"] = action("stop","Arrêter");
                more << action("restart","Redémarrer");
            } else if (failed || status == "inactive" || status.isEmpty()) row["action"] = action("start","Démarrer");
            row["more"] = more;
        }
        all << row;
        if (failed || (!fixed && (active || autoStart || mode == "disabled"))) simple << row;
    }
    return {{"summary", QVariantMap{{"value",QString("%1 actifs · %2 en échec").arg(count).arg(failures)}}},
            {"services",QVariantMap{{"rows",simple}}},{"all_services",QVariantMap{{"rows",all}}}};
}
}

class SystemServices : public ModuleSettings {
    Q_OBJECT
public:
    SystemServices() : ModuleSettings("services") {}
    Q_INVOKABLE void apply(QString verb, QString unit) {
        if (running) return;
        for (const auto &key : {"all_services","services"}) {
            if (Services::allowed(snapshot.value(key).toMap().value("rows").toList(),verb,unit)) {
                feedback.clear();
                start({"run",module,verb,unit},true);
                return;
            }
        }
        feedback = "Action indisponible. Actualisez la liste.";
        emit changed();
    }
};

class SessionServices : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap items READ items NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    enum Step { Idle, Files, Units, Action };
    Step step = Idle;
    QProcess process;
    QTimer timeout;
    QVariantList files;
    QVariantMap snapshot;
    QString feedback;
    void run(Step next, QStringList args) {
        step = next;
        process.start("/usr/bin/systemctl", QStringList{"--user","--no-pager"} + args);
        timeout.start(45000);
        emit changed();
    }
    void read() { run(Files, {"list-unit-files","--type=service","--output=json"}); }
    void fail(QString text) {
        timeout.stop();
        step = Idle;
        feedback = text;
        snapshot.clear();
        emit changed();
    }
public:
    SessionServices() {
        timeout.setSingleShot(true);
        connect(&timeout,&QTimer::timeout,&process,&QProcess::kill);
        connect(&process,&QProcess::errorOccurred,this,[this](QProcess::ProcessError e){
            if (e == QProcess::FailedToStart) fail("systemctl indisponible.");
        });
        connect(&process,&QProcess::finished,this,[this](int code,QProcess::ExitStatus exit){
            timeout.stop();
            const auto output = process.readAllStandardOutput();
            const auto error = QString::fromUtf8(process.readAllStandardError()).trimmed();
            const bool ok = code == 0 && exit == QProcess::NormalExit;
            if (step == Action) {
                feedback = ok ? "Service de session mis à jour." : error.isEmpty() ? "Action interrompue. Vérifiez l’état du service." : error;
                return read();
            }
            const auto data = QJsonDocument::fromJson(output);
            if (!ok || !data.isArray()) return fail(error.isEmpty() ? "Session systemd inaccessible." : error);
            if (step == Files) {
                files = data.toVariant().toList();
                return run(Units, {"list-units","--all","--type=service","--output=json"});
            }
            snapshot = Services::session(files,data.toVariant().toList());
            step = Idle;
            emit changed();
        });
    }
    QVariantMap items() const { return snapshot; }
    QString message() const { return feedback; }
    bool busy() const { return step != Idle; }
    Q_INVOKABLE void refresh() {
        if (busy()) return;
        feedback.clear();
        read();
    }
    Q_INVOKABLE void apply(QString verb,QString unit) {
        if (busy()) return;
        if (!Services::allowed(snapshot.value("all_services").toMap().value("rows").toList(),verb,unit)) {
            feedback = "Action indisponible. Actualisez la liste.";
            emit changed();
            return;
        }
        feedback.clear();
        run(Action,{verb,"--",unit});
    }
signals:
    void changed();
};
