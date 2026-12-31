#include "devices.h"
#include "displayoptions.h"
#include "connections.h"
#include <QThread>
#include <QDeadlineTimer>
#include <QtDBus>
#include <QProcess>
#include <QDir>
#include <QFutureWatcher>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QtConcurrentRun>

namespace {
struct Result { bool ok; QString text; };
QProcessEnvironment environment() {
    auto env = QProcessEnvironment::systemEnvironment();
    env.remove("QT_WAYLAND_SHELL_INTEGRATION");
    env.insert("LC_ALL", "C.UTF-8");
    return env;
}
Result command(QString program, QStringList args, int timeout = 3000) {
    QProcess p;
    p.setProcessEnvironment(environment());
    p.start(program, args, QIODevice::ReadOnly);
    if (!p.waitForStarted(1200)) return {};
    if (!p.waitForFinished(timeout)) {
        p.kill();
        p.waitForFinished(1000);
        return {};
    }
    return {p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0,
            QString::fromUtf8(p.readAllStandardOutput()).trimmed()};
}

// Commande longue arrêtée dès qu'un de ces mots apparaît (association Bluetooth).
Result until(QString program, QStringList args, QStringList words, int timeout) {
    QProcess p;
    p.setProcessEnvironment(environment());
    p.setProcessChannelMode(QProcess::MergedChannels);
    p.start(program, args, QIODevice::ReadOnly);
    if (!p.waitForStarted(1200)) return {};
    QString text;
    QDeadlineTimer deadline(timeout);
    while (!deadline.hasExpired()) {
        const bool finished = p.waitForFinished(200);
        text += QString::fromUtf8(p.readAll());
        for (const auto &word : words)
            if (text.contains(word)) {
                p.kill();
                p.waitForFinished(1000);
                return {true, text};
            }
        if (finished) break;
    }
    p.kill();
    p.waitForFinished(1000);
    return {false, text};
}

QDBusMessage call(QString service, QString path, QString iface, QString method, QVariantList args = {}) {
    auto request = QDBusMessage::createMethodCall(service, path, iface, method);
    request.setArguments(args);
    return QDBusConnection::sessionBus().call(request, QDBus::Block, 1000);
}
QDBusMessage keyboard(QString method, QVariantList args = {}) {
    return call("org.kde.keyboard", "/Layouts", "org.kde.KeyboardLayouts", method, args);
}
const QString input = "/org/kde/KWin/InputDevice";
const QString props = "org.freedesktop.DBus.Properties";
const QString device = "org.kde.KWin.InputDevice";
QVariantList pointers() {
    QVariantList list;
    QDBusReply<QDBusVariant> names = call("org.kde.KWin", input, props, "Get",
                                          {"org.kde.KWin.InputDeviceManager","devicesSysNames"});
    for (const auto &name : names.value().variant().toStringList()) {
        const auto path = input + "/" + name;
        QDBusReply<QVariantMap> reply = call("org.kde.KWin", path, props, "GetAll", {device});
        const auto map = reply.value();
        if (!map.value("pointer").toBool() && !map.value("touchpad").toBool()) continue;
        QVariantMap row{{"path",path},{"name",map.value("name")}};
        for (const auto key : {"pointerAcceleration","leftHanded","naturalScroll","tapToClick"}) {
            const QString feature(key);
            const auto capability = "supports" + feature.left(1).toUpper() + feature.mid(1);
            if (map.contains(feature) && (map.value(capability).toBool() ||
                (feature == "tapToClick" && map.value("tapFingerCount").toInt() > 0)))
                row[feature] = map.value(feature);
        }
        if (row.size() > 2) list.append(row);
    }
    return list;
}
QVariantList screens() {
    QVariantList list;
    const auto json = command("kscreen-doctor", {"-j"});
    if (!json.ok) return list;
    auto outputs = QJsonDocument::fromJson(json.text.toUtf8()).toVariant().toMap()["outputs"].toList();
    const auto details = command("kscreen-doctor", {"-o"});
    const auto caps = DisplayOptions::capabilities(details.text);
    for (const auto &out : outputs) {
        auto row = out.toMap();
        row.insert(caps.value(row["name"].toString()).toMap());
        if (row.value("enabled").toBool() && row.value("connected").toBool()) list << row;
    }
    return list;
}
// Sans « previous » : tout est relu. Avec : écrans et pointeurs repris tels quels (rafraîchissement
// périodique du centre de contrôle, qui n'en a pas besoin : kscreen-doctor coûte un processus Qt).
QVariantMap readDevices(const QVariantMap *previous = nullptr) {
    QVariantMap result;
    result["screens"] = previous ? previous->value("screens") : QVariant(screens());
    result["pointers"] = previous ? previous->value("pointers") : QVariant(pointers());
    QStringList layouts;
    const auto reply = keyboard("getLayoutsList");
    if (reply.type() == QDBusMessage::ReplyMessage && reply.signature() == "a(sss)") {
        const auto args = reply.arguments().first().value<QDBusArgument>();
        args.beginArray();
        while (!args.atEnd()) {
            QString code, shortName, description;
            args.beginStructure(); args >> code >> shortName >> description; args.endStructure();
            layouts << (description.isEmpty() ? code : description);
        }
        args.endArray();
    }
    result["layouts"] = layouts;
    result["layout"] = QDBusReply<uint>(keyboard("getLayout")).value();
    const auto nm = command("nmcli", {"-t","-f","TYPE,STATE","device"});
    const bool wifi = nm.ok && nm.text.split('\n').indexOf(QRegularExpression("^wifi:.*")) >= 0;
    result["nm"] = nm.ok;
    result["wired"] = nm.text.contains("ethernet:connected");
    result["wifi"] = wifi;
    result["wifiEditor"] = !QStandardPaths::findExecutable("nm-connection-editor").isEmpty();
    if (wifi) {
        result["wifiOn"] = command("nmcli", {"radio","wifi"}).text == "enabled";
        const auto connections = command("nmcli", {"-t","-e","no","-f","UUID,TYPE,NAME","connection","show"});
        const auto active = command("nmcli", {"-t","-f","UUID","connection","show","--active"}).text.split('\n');
        QVariantList rows;
        QStringList saved;
        for (const auto &line : connections.text.split('\n')) {
            if (line.section(':',1,1) != "802-11-wireless") continue;
            const auto uuid = line.section(':',0,0);
            saved << line.section(':',2);
            rows.append(QVariantMap{{"id",uuid},{"name",line.section(':',2)},{"connected",active.contains(uuid)}});
        }
        result["networks"] = rows;
        if (result["wifiOn"].toBool()) {
            const auto scan = command("nmcli", {"-t","-e","yes","-f","IN-USE,SSID,SIGNAL,SECURITY","device","wifi","list","--rescan","no"});
            result["available"] = Connections::nearby(scan.text, saved);
        }
    }
    result["btEditor"] = !QStandardPaths::findExecutable("blueman-manager").isEmpty();
    const bool adapter = !QDir("/sys/class/bluetooth").entryList({"hci[0-9]*"}, QDir::Dirs).isEmpty();
    const auto bt = adapter ? command("bluetoothctl", {"show"}) : Result{};
    result["bt"] = bt.ok && bt.text.contains("Powered:");
    if (result["bt"].toBool()) {
        result["btOn"] = bt.text.contains("Powered: yes");
        const auto paired = command("bluetoothctl", {"devices","Paired"});
        const auto connected = command("bluetoothctl", {"devices","Connected"});
        QVariantList rows;
        for (const auto &line : paired.text.split('\n')) {
            if (!line.startsWith("Device ")) continue;
            const auto address = line.section(' ',1,1);
            rows.append(QVariantMap{{"id",address},{"name",line.section(' ',2)},
                                    {"connected",connected.text.contains(address)}});
        }
        result["paired"] = rows;
        QStringList addresses;
        for (const auto &row : rows) addresses << row.toMap()["id"].toString();
        if (result["btOn"].toBool())
            result["nearby"] = Connections::nearbyBluetooth(command("bluetoothctl", {"devices"}).text, addresses);
    }
    return result;
}

QStringList displayArgs(const QVariantMap &screen, QString mode, double scale) {
    const auto prefix = "output." + screen.value("name").toString() + ".";
    return {prefix + "mode." + mode, prefix + "scale." + QString::number(scale)};
}
bool apply(const QStringList &args) {
    if (!command("kscreen-doctor", args).ok) return false;
    return DisplayOptions::matches(screens(), args);
}
}

Devices::Devices() {
    timer.setInterval(1000);
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer, &QTimer::timeout, this, [this] {
        if (seconds <= 1) confirm(false);
        else { --seconds; emit changed(); }
    });
}
void Devices::run(std::function<bool()> task, QString success, std::shared_ptr<QString> reason, bool full) {
    if (running || seconds) return;
    running = true;
    feedback.clear();
    emit changed();
    auto job = new QFutureWatcher<QPair<bool,QVariantMap>>(this);
    connect(job, &QFutureWatcherBase::finished, this, [this,job,success,reason] {
        auto result = job->result();
        job->deleteLater();
        data = result.second;
        running = false;
        feedback = result.first ? success : reason && !reason->isEmpty() ? *reason :
                   "Modification impossible. Vérifiez le matériel et vos autorisations.";
        if (!previous.isEmpty()) {
            if (result.first) { seconds = 15; timer.start(); }
            else previous.clear();
        }
        emit changed();
    });
    job->setFuture(QtConcurrent::run([task, current = data, displayOnly = !previous.isEmpty(),
                                      quick = !full && !data.isEmpty()]() mutable {
        const bool ok = task();
        if (displayOnly) current["screens"] = screens();
        else current = quick ? readDevices(&current) : readDevices();
        return qMakePair(ok, current);
    }));
}
void Devices::refresh() { run([] { return true; }); }
void Devices::refreshRadios() { run([] { return true; }, {}, {}, false); }
void Devices::radio(bool wifi, bool enabled) {
    if (!data.value(wifi ? "wifi" : "bt").toBool()) return;
    run([=] {
        const QString value = enabled ? "on" : "off";
        return wifi ? command("nmcli", {"radio","wifi",value}).ok :
                      command("bluetoothctl", {"power",value}).ok;
    });
}
void Devices::connectDevice(bool wifi, int index, bool connect) {
    const auto id = data.value(wifi ? "networks" : "paired").toList().value(index).toMap()["id"].toString();
    if (id.isEmpty()) return;
    run([=] {
        if (wifi) return command("nmcli", {"-w","12","connection",connect ? "up" : "down","uuid",id},15000).ok;
        const auto reply = command("bluetoothctl", {connect ? "connect" : "disconnect",id},15000);
        return reply.ok && !reply.text.contains("Failed");
    });
}
void Devices::scan(bool wifi) {
    if (!data.value(wifi ? "wifiOn" : "btOn").toBool()) return;
    run([=] {
        if (wifi) {
            const bool ok = command("nmcli", {"device","wifi","rescan"}).ok;
            QThread::sleep(4);  // les résultats arrivent après la demande
            return ok;
        }
        return command("bluetoothctl", {"--timeout","10","scan","on"}, 14000).ok;
    }, wifi ? "Recherche des réseaux terminée." : "Recherche des appareils terminée.");
}
void Devices::join(int index, QString password) {
    const auto row = data.value("available").toList().value(index).toMap();
    if (row.isEmpty()) return;
    auto reason = std::make_shared<QString>();
    const QString ssid = row["ssid"].toString(), kind = row["kind"].toString();
    run([=] {
        *reason = Connections::joinWifi(ssid, kind, password);
        return reason->isEmpty();
    }, "Connecté à « " + ssid + " ».", reason);
}
void Devices::forget(bool wifi, int index) {
    const auto id = data.value(wifi ? "networks" : "paired").toList().value(index).toMap()["id"].toString();
    if (id.isEmpty() || (!wifi && !Connections::validAddress(id))) return;
    run([=] {
        return wifi ? command("nmcli", {"connection","delete","uuid",id}, 8000).ok
                    : command("bluetoothctl", {"remove",id}, 8000).ok;
    }, wifi ? "Réseau oublié." : "Appareil oublié.");
}
void Devices::pair(int index) {
    const auto id = data.value("nearby").toList().value(index).toMap()["id"].toString();
    if (!Connections::validAddress(id)) return;
    auto reason = std::make_shared<QString>();
    run([=] {
        // Agent sans saisie : casques, manettes, souris. Un clavier qui demande un code échoue.
        const auto paired = until("bluetoothctl", {"--agent","NoInputNoOutput","--timeout","30","pair",id},
                                  {"Pairing successful","AlreadyExists","Failed to pair"}, 34000);
        if (!paired.text.contains("Pairing successful") && !paired.text.contains("AlreadyExists")) {
            *reason = "Association impossible : mettez l’appareil en mode association et réessayez.";
            return false;
        }
        command("bluetoothctl", {"trust",id}, 5000);
        command("bluetoothctl", {"--timeout","15","connect",id}, 18000);
        return true;
    }, "Appareil associé.", reason);
}
void Devices::editor(bool wifi) {
    QProcess p;
    p.setProgram(wifi ? "nm-connection-editor" : "blueman-manager");
    if (!p.startDetached()) { feedback = "L’outil de configuration est absent."; emit changed(); }
}
void Devices::layout(int index) {
    if (index < 0 || index >= data.value("layouts").toStringList().size()) return;
    run([=] { return QDBusReply<bool>(keyboard("setLayout", {uint(index)})).value(); });
}
void Devices::pointer(int index, QString key, QVariant value) {
    const auto row = data.value("pointers").toList().value(index).toMap();
    if (!row.contains(key) || key == "path" || key == "name") return;
    if (key == "pointerAcceleration") value = qBound(-1.,value.toDouble(),1.);
    else value = value.toBool();
    run([=] {
        return call("org.kde.KWin", row.value("path").toString(), props, "Set",
                    {device,key,QVariant::fromValue(QDBusVariant(value))}).type() == QDBusMessage::ReplyMessage;
    });
}
void Devices::display(int output, int mode, double scale) {
    if (running || seconds) return;
    auto row = data.value("screens").toList().value(output).toMap();
    if (scale != row["scale"].toDouble() && !QList<double>{1,1.25,1.5,1.75,2}.contains(scale)) return;
    auto choice = row["modes"].toList().value(mode).toMap();
    if (choice.isEmpty()) return;
    auto next = displayArgs(row, choice["id"].toString(), scale);
    auto old = displayArgs(row, row["currentModeId"].toString(), row["scale"].toDouble());
    // Les autres écrans suivent la nouvelle taille ; positions actuelles gardées pour l'annulation.
    const auto outputs = data.value("screens").toList();
    const auto positions = DisplayOptions::realign(outputs, output, choice["size"].toMap(), scale);
    if (!positions.isEmpty()) {
        next << positions;
        for (const auto &out : outputs)
            old << DisplayOptions::prefix(out.toMap()) + "position." + DisplayOptions::position(out.toMap());
    }
    tryDisplay(next, old);
}
bool Devices::screenOption(int output, QString key, QString value) {
    using namespace DisplayOptions;
    if (running || seconds) return false;
    const auto outputs = data.value("screens").toList();
    const auto row = outputs.value(output).toMap();
    if (row.isEmpty()) return false;
    QStringList next, old;
    if (key == "arrange") {
        if (value != "horizontal" && value != "vertical") return false;
        next = arrange(outputs, output, value == "vertical");
        if (next.isEmpty()) return false;
        for (const auto &out : outputs)
            old << prefix(out.toMap()) + "position." + position(out.toMap());
    } else {
        const QMap<QString,QStringList> allowed{
            {"rotation",{"none","left","right","inverted"}},
            {"priority",{"1"}}, {"vrrpolicy",{"automatic","never","always"}},
            {"hdr",{"enable","disable"}}, {"wcg",{"enable","disable"}}
        };
        const auto prior = DisplayOptions::property(row,key);
        if (!allowed.value(key).contains(value) || prior.isEmpty() ||
            (key == "priority" && prior.toInt() < 1)) return false;
        const auto start = prefix(row) + key + ".";
        next << start + value;
        old << start + prior;
        // HDR can also switch the color gamut.
        if (key == "hdr" && row.contains("wcg")) old << prefix(row) + "wcg." + DisplayOptions::property(row,"wcg");
    }
    tryDisplay(next, old);
    return true;
}
void Devices::tryDisplay(QStringList next, QStringList old) {
    previous = old;
    run([=] {
        if (apply(next)) return true;
        apply(old);
        return false;
    });
}
void Devices::confirm(bool keep) {
    if (!seconds) return;
    seconds = 0;
    timer.stop();
    const auto old = previous;
    previous.clear();
    if (!keep) run([old] { return apply(old); }, "Affichage précédent rétabli.");
    else { feedback = "Affichage conservé."; emit changed(); }
}
