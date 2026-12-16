#pragma once
// Accès rapide au son depuis l'îlot : sorties et entrées de la session (pactl,
// PipeWire), choix de l'appareil par défaut. Mêmes règles que Hibiki dans Musubi :
// ni moniteurs, ni entrées dont aucune prise n'est branchée (PipeWire les refuse).
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QVariantList>

class AudioDevices : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY devicesChanged)
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY devicesChanged)
    Q_PROPERTY(bool available READ available NOTIFY devicesChanged)
public:
    static QString run(const QStringList &args, bool *ok = nullptr) {
        QProcess p;  // langue de la session : noms des prises traduits par PipeWire
        p.start("pactl", args, QIODevice::ReadOnly);
        const bool done = p.waitForFinished(2000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
        if (!done) p.kill();
        if (ok) *ok = done;
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    }
    // Liste lisible : nom de la prise active (« HDMI / DisplayPort »), puis la carte.
    static QVariantList parse(const QByteArray &json, const QString &current) {
        QVariantList list;
        for (const auto &value : QJsonDocument::fromJson(json).array()) {
            const auto d = value.toObject();
            const QString name = d["name"].toString();
            if (name.isEmpty() || name.endsWith(".monitor")) continue;
            const auto ports = d["ports"].toArray();
            bool plugged = ports.isEmpty();
            QString port;
            for (const auto &p : ports) {
                const auto o = p.toObject();
                if (o["availability"].toString() != "not available") plugged = true;
                if (o["name"].toString() == d["active_port"].toString()) port = o["description"].toString();
            }
            if (!plugged) continue;
            const QString card = d["description"].toString(name);
            list << QVariantMap{{"name", name}, {"label", port.isEmpty() ? card : port},
                                {"detail", port.isEmpty() ? QString() : card}, {"active", name == current}};
        }
        return list;
    }
    Q_INVOKABLE bool isOpen() const { return shown; }
    QVariantList outputs() const { return sinks; }
    QVariantList inputs() const { return sources; }
    bool available() const { return reachable; }
    Q_INVOKABLE void toggle() { setOpen(!shown); }
    Q_INVOKABLE void close() { setOpen(false); }
    Q_INVOKABLE void refresh() {
        bool ok = false;
        const QString sink = run({"get-default-sink"}, &ok);
        reachable = ok;
        const QString source = ok ? run({"get-default-source"}) : QString();
        sinks = ok ? parse(run({"-f", "json", "list", "sinks"}).toUtf8(), sink) : QVariantList{};
        sources = ok ? parse(run({"-f", "json", "list", "sources"}).toUtf8(), source) : QVariantList{};
        emit devicesChanged();
    }
    // Les lectures en cours suivent le nouvel appareil par défaut (WirePlumber).
    Q_INVOKABLE bool choose(bool output, const QString &name) {
        const auto &list = output ? sinks : sources;
        const bool known = std::any_of(list.begin(), list.end(),
                                       [&](const QVariant &d) { return d.toMap()["name"] == name; });
        if (!known) return false;
        bool ok = false;
        run({output ? "set-default-sink" : "set-default-source", name}, &ok);
        refresh();
        emit chosen();
        return ok;
    }
signals:
    void openChanged();
    void devicesChanged();
    void chosen();
private:
    void setOpen(bool value) {
        if (value == shown) return;
        shown = value;
        if (shown) refresh();
        emit openChanged();
    }
    bool shown = false, reachable = false;
    QVariantList sinks, sources;
};
