#pragma once
// Page Son du centre de contrôle : sorties et entrées de la session (pactl,
// PipeWire), choix de l'appareil par défaut. Mêmes règles que Hibiki dans Musubi :
// ni moniteurs, ni entrées dont aucune prise n'est branchée (PipeWire les refuse).
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QObject>
#include <QProcess>
#include <QVariantList>

class AudioDevices : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY devicesChanged)
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY devicesChanged)
    Q_PROPERTY(bool available READ available NOTIFY devicesChanged)
public:
    AudioDevices() {
        connect(&test, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            if (code || status != QProcess::NormalExit) emit testFailed();
        });
    }
    static QString run(const QStringList &args, bool *ok = nullptr) {
        QProcess p;  // langue de la session : noms des prises traduits par PipeWire
        p.start("pactl", args, QIODevice::ReadOnly);
        const bool done = p.waitForFinished(2000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
        if (!done) p.kill();
        if (ok) *ok = done;
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    }
    // L’index PipeWire change aux reconnexions. Distinguer aussi les prises d’une même carte.
    static QString aliasKey(const QString &name, const QString &port) {
        return "names/" + QString::fromLatin1((name.toUtf8() + '\0' + port.toUtf8()).toHex());
    }
    static QString product(const QJsonObject &d) {
        const auto props = d["properties"].toObject();
        auto clean = [](QJsonValue v) {
            const auto s = v.toString().simplified();
            return s == "(null)" ? QString() : s;
        };
        QString nick = clean(props["node.nick"]);
        QString model = clean(props["device.product.name"]);
        if (d["name"].toString().contains(".usb-") && !model.isEmpty()) {
            auto vendor = clean(props["device.vendor.name"]).section(',', 0, 0);
            vendor.remove(QRegularExpression(" (Corp|Inc|Ltd)[.]?$"));
            return vendor.isEmpty() || model.startsWith(vendor, Qt::CaseInsensitive) ? model : vendor + " " + model;
        }
        for (auto v : {nick, clean(d["description"]), model, clean(props["alsa.name"])})
            if (!v.isEmpty()) return v;
        return d["name"].toString();
    }
    static QVariantList parse(const QByteArray &json, const QString &current) {
        QVariantList list;
        QSettings prefs("Sora", "Audio");
        prefs.sync();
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
            const auto key = aliasKey(name, d["active_port"].toString());
            const QString alias = prefs.value(key).toString();
            const QString card = product(d);
            const auto volume = d["volume"].toObject();
            int percent = 0;
            for (const auto &channel : volume)
                percent = qMax(percent, qRound(channel.toObject()["value"].toDouble() * 100 / 65536));
            QStringList details;
            if (!alias.isEmpty()) details << card;
            if (!port.isEmpty() && port != card) details << port;
            list << QVariantMap{{"name", name}, {"label", alias.isEmpty() ? card : alias},
                                {"alias", alias}, {"original", card}, {"aliasKey", key},
                                {"volume", percent}, {"muted", d["mute"].toBool()},
                                {"detail", details.join(" · ")}, {"active", name == current}};
        }
        return list;
    }
    QVariantList outputs() const { return sinks; }
    QVariantList inputs() const { return sources; }
    bool available() const { return reachable; }
    Q_INVOKABLE void refresh() {
        bool ok = false;
        const QString sink = run({"get-default-sink"}, &ok);
        reachable = ok;
        const QString source = ok ? run({"get-default-source"}) : QString();
        sinks = ok ? parse(run({"-f", "json", "list", "sinks"}).toUtf8(), sink) : QVariantList{};
        sources = ok ? parse(run({"-f", "json", "list", "sources"}).toUtf8(), source) : QVariantList{};
        emit devicesChanged();
    }
    QVariantMap device(bool output, const QString &name) const {
        for (const auto &entry : output ? sinks : sources)
            if (entry.toMap().value("name").toString() == name) return entry.toMap();
        return {};
    }
    Q_INVOKABLE bool renameDevice(bool output, const QString &name, const QString &key, QString label) {
        if (key.isEmpty() || device(output, name).value("aliasKey").toString() != key) return false;
        label = label.simplified();
        if (label.size() > 64) return false;
        QSettings prefs("Sora", "Audio");
        if (label.isEmpty()) prefs.remove(key);
        else prefs.setValue(key, label);
        prefs.sync();
        refresh();
        return prefs.status() == QSettings::NoError;
    }
    Q_INVOKABLE bool setLevel(bool output, const QString &name, int percent) {
        if (percent < 0 || percent > 150) return false;
        return change(output, name, "volume", QString::number(percent) + "%");
    }
    Q_INVOKABLE bool setMuted(bool output, const QString &name, bool mute) {
        return change(output, name, "mute", mute ? "1" : "0");
    }
    Q_INVOKABLE bool playTest(const QString &name) {
        if (device(true, name).isEmpty() || test.state() != QProcess::NotRunning) return false;
        const QString file = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                    "sounds/freedesktop/stereo/audio-volume-change.oga");
        if (file.isEmpty()) return false;
        test.start("paplay", {"--device=" + name, "--volume=45000", file});
        return test.waitForStarted(500);
    }
    // Les lectures en cours suivent le nouvel appareil par défaut (WirePlumber).
    Q_INVOKABLE bool choose(bool output, const QString &name) {
        if (device(output, name).isEmpty()) return false;
        bool ok = false;
        run({output ? "set-default-sink" : "set-default-source", name}, &ok);
        refresh();
        emit chosen();
        return ok;
    }
signals:
    void devicesChanged();
    void chosen();
    void testFailed();
private:
    QProcess test;
    bool change(bool output, const QString &name, const QString &action, const QString &value) {
        if (device(output, name).isEmpty()) return false;
        bool ok = false;
        run({(output ? "set-sink-" : "set-source-") + action, name, value}, &ok);
        refresh();
        return ok;
    }
    bool reachable = false;
    QVariantList sinks, sources;
};
