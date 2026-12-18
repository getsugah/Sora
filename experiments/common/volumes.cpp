#include "volumes.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QLocale>
#include <QTimer>
#include <algorithm>

namespace {
const QString service = QStringLiteral("org.freedesktop.UDisks2");
const QString blockIf = service + ".Block", fsIf = service + ".Filesystem",
              partIf = service + ".Partition", driveIf = service + ".Drive";

QByteArrayList byteLists(const QVariant &v) {
    QByteArrayList out = v.canConvert<QDBusArgument>() ? qdbus_cast<QByteArrayList>(v.value<QDBusArgument>())
                                                       : v.value<QByteArrayList>();
    for (auto &s : out) while (s.endsWith('\0')) s.chop(1);
    return out;
}
QString objectPath(const QVariant &v) { return v.value<QDBusObjectPath>().path(); }

QStringList mountPoints(const Volumes::Interfaces &ifs) {
    QStringList out;
    for (const auto &m : byteLists(ifs.value(fsIf).value("MountPoints"))) out << QString::fromUtf8(m);
    return out;
}

bool systemMount(const QString &m) {
    static const QStringList fixed{"/", "/home", "/boot", "/efi", "/usr", "/var", "/srv", "/opt", "/tmp"};
    return fixed.contains(m) || m.startsWith("/boot/");
}

// Partitions techniques : jamais utiles à ouvrir.
bool technical(const QString &type) {
    static const QStringList types{
        "c12a7328-f81f-11d2-ba4b-00a0c93ec93b", "0xef",   // EFI
        "e3c9e316-0b5c-4db8-817d-f92df00215ae",           // réservée Microsoft
        "de94bba4-06d1-4d40-a16a-bfd50179d6ac", "0x27",   // récupération Windows
        "21686148-6449-6e6f-744e-656564454649"};          // amorçage BIOS
    return types.contains(type.toLower());
}

struct Candidate { QString id, drive, label; bool removable, mounted, automatic; QString target; };

QList<Candidate> candidates(const Volumes::Objects &objects) {
    QList<Candidate> out;
    for (auto it = objects.begin(); it != objects.end(); ++it) {
        const auto &ifs = it.value();
        if (!ifs.contains(blockIf) || !ifs.contains(fsIf)) continue;
        const auto block = ifs.value(blockIf);
        if (block.value("HintIgnore").toBool() || block.value("IdUsage").toString() != "filesystem") continue;
        const auto points = mountPoints(ifs);
        if (std::any_of(points.begin(), points.end(), systemMount)) continue;
        if (technical(ifs.value(partIf).value("Type").toString())) continue;
        const qulonglong size = block.value("Size").toULongLong();
        const bool removable = !block.value("HintSystem", true).toBool();
        QString label = block.value("IdLabel").toString();
        if (label.isEmpty()) label = block.value("HintName").toString();
        const bool mounted = !points.isEmpty();
        // Petites partitions sans nom (amorçage d'un autre système) : masquées tant que démontées.
        if (!mounted && (size < 100ull << 20 || (!removable && label.isEmpty() && size < 4ull << 30))) continue;
        if (label.isEmpty())
            label = "Volume de " + QLocale(QLocale::French).formattedDataSize(qint64(size), 0, QLocale::DataSizeSIFormat);
        out.append({it.key().path(), objectPath(block.value("Drive")), label, removable, mounted,
                    block.value("HintAuto").toBool(), mounted ? points.first() : QString()});
    }
    std::sort(out.begin(), out.end(), [](const Candidate &a, const Candidate &b) {
        if (a.removable != b.removable) return a.removable;
        return QString::localeAwareCompare(a.label, b.label) < 0;
    });
    return out;
}

QString reason(const QDBusMessage &reply, const QString &label, bool mounting) {
    const auto name = reply.errorName(), text = reply.errorMessage();
    if (name.contains("NotAuthorized")) return mounting ? "Montage non autorisé." : "Éjection non autorisée.";
    if (name.endsWith("DeviceBusy") || text.contains("target is busy"))
        return "« " + label + " » est encore utilisé par une application.";
    if (text.contains("hibernat", Qt::CaseInsensitive) || text.contains("unclean", Qt::CaseInsensitive))
        return "« " + label + " » : Windows n'a pas été arrêté complètement (démarrage rapide), volume laissé tel quel.";
    return (mounting ? "Impossible d'ouvrir « " : "Impossible d'éjecter « ") + label + " » : " + text;
}
}

Volumes::Volumes(bool automount, QObject *parent) : QObject(parent), automount(automount) {
    qDBusRegisterMetaType<QByteArrayList>();
    qDBusRegisterMetaType<Interfaces>();
    qDBusRegisterMetaType<Objects>();
    auto bus = QDBusConnection::systemBus();
    auto later = new QTimer(this);
    later->setSingleShot(true);
    later->setInterval(150);
    connect(later, &QTimer::timeout, this, &Volumes::refresh);
    // Toute apparition, disparition ou modification (montage) : relecture groupée.
    const auto root = QStringLiteral("/org/freedesktop/UDisks2");
    for (const char *signal : {"InterfacesAdded", "InterfacesRemoved"})
        bus.connect(service, root, "org.freedesktop.DBus.ObjectManager", signal, later, SLOT(start()));
    bus.connect(service, QString(), "org.freedesktop.DBus.Properties", "PropertiesChanged", later, SLOT(start()));
    refresh();
}

void Volumes::call(const QString &path, const QString &interface, const QString &method,
                   const QVariantList &args, std::function<void(const QDBusMessage &)> done) {
    auto message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(args);
    message.setInteractiveAuthorizationAllowed(true);
    // Délai long : l'agent polkit peut attendre le mot de passe.
    auto watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message, 300000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, done] {
        watcher->deleteLater();
        done(watcher->reply());
    });
}

void Volumes::refresh() {
    if (loading) { pending = true; return; }
    loading = true;
    call("/org/freedesktop/UDisks2", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects", {},
         [this](const QDBusMessage &reply) {
        loading = false;
        Objects objects;
        if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty())
            objects = qdbus_cast<Objects>(reply.arguments().first().value<QDBusArgument>());
        if (automount && !first)
            for (const auto &id : automountable(objects, known)) {
                auto options = QVariantMap{{"auth.no_user_interaction", true}};
                call(id, fsIf, "Mount", {options}, [](const QDBusMessage &) {});
            }
        first = false;
        known.clear();
        for (auto it = objects.begin(); it != objects.end(); ++it) known.insert(it.key().path());
        current = objects;
        const auto next = describe(objects);
        if (next != volumes) {
            volumes = next;
            emit changed();
        }
        if (pending) { pending = false; refresh(); }
    });
}

QVariantList Volumes::describe(const Objects &objects) {
    QVariantList out;
    for (const auto &c : candidates(objects))
        out.append(QVariantMap{{"id", c.id}, {"label", c.label}, {"target", c.target}, {"mounted", c.mounted},
                               {"removable", c.removable}, {"drive", c.drive},
                               {"icon", c.removable ? "drive-removable-media" : "drive-harddisk"}});
    return out;
}

QStringList Volumes::automountable(const Objects &objects, const QSet<QString> &known) {
    QStringList out;
    for (const auto &c : candidates(objects))
        if (c.removable && c.automatic && !c.mounted && !known.contains(c.id)) out << c.id;
    return out;
}

void Volumes::mount(const QString &id) {
    QVariantMap volume;
    for (const auto &v : volumes) if (v.toMap()["id"] == id) volume = v.toMap();
    if (volume.isEmpty()) return emit failed("Ce support n'est plus branché.");
    if (volume["mounted"].toBool()) return emit ready(id, volume["target"].toString());
    const auto label = volume["label"].toString();
    call(id, fsIf, "Mount", {QVariantMap{}}, [this, id, label](const QDBusMessage &reply) {
        if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty())
            emit ready(id, reply.arguments().first().toString());
        else emit failed(reason(reply, label, true));
    });
}

void Volumes::eject(const QString &id) {
    QString drive, label;
    for (const auto &v : volumes)
        if (v.toMap()["id"] == id) { drive = v.toMap()["drive"].toString(); label = v.toMap()["label"].toString(); }
    if (drive.isEmpty() || drive == "/") return emit failed("Ce support ne peut pas être éjecté.");
    // Systèmes de fichiers montés de ce support (toutes ses partitions), démontés un par un.
    auto mounted = std::make_shared<QStringList>();
    for (auto it = current.begin(); it != current.end(); ++it)
        if (objectPath(it.value().value(blockIf).value("Drive")) == drive && !mountPoints(it.value()).isEmpty())
            *mounted << it.key().path();
    const auto driveProps = current.value(QDBusObjectPath(drive)).value(driveIf);
    const QString finish = driveProps.value("CanPowerOff").toBool() ? "PowerOff"
                         : driveProps.value("Ejectable").toBool() ? "Eject" : QString();
    auto step = std::make_shared<std::function<void()>>();
    *step = [this, mounted, drive, finish, label, step] {
        if (!mounted->isEmpty()) {
            const auto next = mounted->takeFirst();
            return call(next, fsIf, "Unmount", {QVariantMap{}}, [this, step, label](const QDBusMessage &reply) {
                if (reply.type() == QDBusMessage::ErrorMessage) { *step = nullptr; return emit failed(reason(reply, label, false)); }
                (*step)();
            });
        }
        if (finish.isEmpty()) { *step = nullptr; return; }
        call(drive, driveIf, finish, {QVariantMap{}}, [this, step, label](const QDBusMessage &reply) {
            *step = nullptr;
            if (reply.type() == QDBusMessage::ErrorMessage) emit failed(reason(reply, label, false));
        });
    };
    (*step)();
}
