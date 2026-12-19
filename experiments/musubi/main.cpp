#include "hibiki.h"
#include "tools.h"
#include "gameshift.h"
#include "gaming.h"
#include "backup.h"
#include "maintenance.h"
#include "drivers.h"
#include "hashi.h"
#include "sharing.h"
#include "peripheralsettings.h"
#include "bootsettings.h"
#include "services.h"
#include "printsettings.h"
#include "disksettings.h"
#include "xdgsettings.h"
#include "clocktext.h"
#include "../common/inputtarget.h"
#include "../common/displaytarget.h"
#include "../panel/audiodevices.h"
#include "../common/connectiontarget.h"
#include "../common/hakopreferences.h"
#include "../common/sorathemeqml.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDir>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QProcess>
#include <QQmlContext>
#include <QQuickView>
#include <QStorageInfo>
#include <QTimer>
#include <unistd.h>

static QString legacy() {
    return QCoreApplication::applicationDirPath() + "/musubi-gtk";
}

static QString field(const QString &path, const QString &prefix = {}) {
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        for (;;) {
            auto line = f.readLine();
            if (line.isEmpty()) break;
            if (line.startsWith(prefix.toUtf8())) return QString::fromUtf8(line).section(':', -1).simplified();
        }
    }
    return {};
}

static QVariantMap machine() {
    const auto disk = QStorageInfo::root();
    auto gib = [](qint64 bytes) { return QString::number(bytes / 1073741824., 'f', 1).replace('.', ',') + " Gio"; };
    auto ram = [&](QString key) { return gib(field("/proc/meminfo", key).section(' ', 0, 0).toLongLong() * 1024); };
    auto cpu = field("/proc/cpuinfo", "model name");
    if (cpu.isEmpty()) cpu = QSysInfo::currentCpuArchitecture();
    QStringList graphics;
    const QDir drm("/sys/class/drm");
    for (const auto &card : drm.entryList({"card[0-9]", "card[0-9][0-9]"}, QDir::Dirs)) {
        const auto device = drm.filePath(card + "/device/");
        auto name = field(device + "product_name");
        if (name.isEmpty()) name = QFileInfo(device + "driver").symLinkTarget().section('/', -1);
        const auto memory = field(device + "mem_info_vram_total").toLongLong();
        if (name == "amdgpu") name = "AMD Radeon";
        if (memory) name += " · " + gib(memory);
        if (!name.isEmpty()) graphics << name;
    }
    return {{"host", QSysInfo::machineHostName()}, {"os", QSysInfo::prettyProductName()},
            {"kernel", QSysInfo::kernelVersion()}, {"board", field("/sys/class/dmi/id/board_name")},
            {"cpu", cpu}, {"gpu", graphics.join(", ")}, {"memory", ram("MemAvailable:") + " libres sur " + ram("MemTotal:")},
            {"disk", gib(disk.bytesAvailable()) + " libres sur " + gib(disk.bytesTotal())}};
}

class Center : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool singleClick READ singleClick NOTIFY preferencesChanged)
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool pending READ pending NOTIFY changed)
public:
    bool singleClick() const { return HakoPreferences::singleClick(); }
    QVariantMap state() const { return snapshot; }
    QString error() const { return problem; }
    bool pending() const { return waiting; }

    Q_INVOKABLE QString localImage(const QUrl &url) const { return url.isLocalFile() && url.host().isEmpty() ? url.toLocalFile() : QString(); }
    Q_INVOKABLE QUrl imageUrl(const QString &path) const { return QUrl::fromLocalFile(path); }
    Q_INVOKABLE QVariantMap localClock(const QString &zone, bool twelve, bool seconds) const {
        return clockText(QDateTime::currentDateTimeUtc(), zone, twelve, seconds);
    }
    Q_INVOKABLE void clickMode(bool single) {
        problem = HakoPreferences::setSingleClick(single) ? QString() : "Impossible d’enregistrer le réglage de Hako.";
        emit preferencesChanged();
        emit changed();
    }
    Q_INVOKABLE void open(const QString &mode, const QString &id) {
        QStringList args;
        if (!id.isEmpty()) args << mode << id;
        if (!QProcess::startDetached(legacy(), args)) {
            problem = "Impossible d’ouvrir les réglages complémentaires.";
            emit changed();
        }
    }
    Q_INVOKABLE void request(const QVariantMap &command) {
        if (waiting) return;
        waiting = true;
        emit changed();
        // La session reçoit des indices. Relire la liste avant toute action ciblée,
        // notamment après la saisie d’un mot de passe ou une confirmation.
        if (command.contains("index"))
            dispatch({{"key", "read"}}, command);
        else
            dispatch(command);
    }
private:
    void dispatch(const QVariantMap &command, const QVariantMap &next = {}) {
        auto msg = QDBusMessage::createMethodCall("org.sora.Settings1", "/org/sora/Settings", "org.sora.Settings1", "Request");
        msg << QString::fromUtf8(QJsonDocument::fromVariant(command).toJson(QJsonDocument::Compact));
        auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg, 4000), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, next] {
            QDBusPendingReply<QString> reply = *call;
            call->deleteLater();
            snapshot = QJsonDocument::fromJson(reply.value().toUtf8()).toVariant().toMap();
            problem = reply.isError() ? "Session Sora inaccessible." : snapshot.isEmpty()
                    ? "Réglage indisponible." : snapshot.value("error").toString();
            if (!next.isEmpty() && !snapshot.isEmpty()) {
                const auto hw = snapshot.value("hardware").toMap();
                const bool valid = next.contains("screenName") ? matchesDisplay(hw, next)
                    : next.contains("pointerPath") || next.contains("layoutName") ? matchesInput(hw, next)
                    : matchesConnection(hw, next);
                if (!snapshot.value("busy").toBool() && !snapshot.value("remaining").toInt()
                    && valid) {
                    dispatch(next);
                    return;
                }
                problem = "Liste modifiée ou opération en cours. Vérifiez la sélection.";
            }
            waiting = false;
            emit changed();
        });
    }
signals:
    void preferencesChanged();
    void changed();
private:
    bool waiting = false;
    QString problem;
    QVariantMap snapshot;
};

int main(int argc, char **argv) {
    // Conserver les modules autonomes et les liens encore gérés par GTK.
    const QStringList routes{"desktop", "notifications", "hako", "power", "home", "machine", "connections", "bluetooth", "sound", "screens", "input", "datetime", "apps", "autostart", "kura", "inku", "services", "hajime", "sobi", "tsunagu", "hashi", "kudo", "mamori", "kaeru", "gaming", "gameshift", "profiles", "history", "modules", "about"};
    QString route = "home";
    QStringList outgoing;
    if (argc > 1) {
        const auto flag = QString::fromLocal8Bit(argv[1]);
        if (argc >= 3 && (flag == "--envoyer" || flag == "--send")) {
            route = "hashi";
            for (int i = 2; i < argc; ++i) {
                const auto file = QFileInfo(QFile::decodeName(argv[i])).canonicalFilePath();
                if (file.isEmpty()) return 2;
                outgoing << file;
            }
        } else if (argc == 3 && flag == "--module" && QStringList{"hashi","gameshift","gaming","mamori","kaeru","kudo","services","kura","sobi","hajime","tsunagu","inku"}.contains(QString::fromLocal8Bit(argv[2]))) route = QString::fromLocal8Bit(argv[2]);
        else if (argc == 3 && flag == "--module" && QString::fromLocal8Bit(argv[2]) == "hibiki") route = "sound";
        else if (argc == 3 && flag == "--sora" && routes.contains(QString::fromLocal8Bit(argv[2])))
            route = QString::fromLocal8Bit(argv[2]);
        else {
            const auto path = QFileInfo(QFileInfo("/proc/self/exe").symLinkTarget()).absolutePath() + "/musubi-gtk";
            execv(QFile::encodeName(path).constData(), argv);
            return 127;
        }
    }
    QGuiApplication app(argc, argv);
    app.setApplicationName("Musubi");
    app.setDesktopFileName("org.musubi.Musubi");
    Center center;
    DiskSettings disks;
    PrintSettings printing;
    SystemServices systemServices;
    BootSettings boot;
    PeripheralSettings peripherals;
    Sharing sharing;
    Hashi hashi(outgoing);
    Drivers drivers;
    Maintenance maintenance;
    Backup backup;
    Gaming gaming;
    GameShift gameShift;
    Hibiki hibiki;
    Tools tools;
    SessionServices sessionServices;
    XdgSettings appSettings;
    AudioDevices soundDevices;
    SoraTheme theme;
    QQuickView view;
    const auto dir = app.applicationDirPath();
    const bool installed = QFileInfo::exists(dir + "/Musubi.qml");
    view.engine()->addImportPath(installed ? dir + "/ui" : QStringLiteral(SORA_UI_DIR));
    attachSoraTheme(view.engine(), &theme);
    auto *ctx = view.rootContext();
    ctx->setContextProperty("hibikiApi", &hibiki);
    ctx->setContextProperty("toolsApi", &tools);
    ctx->setContextProperty("gameShiftApi", &gameShift);
    ctx->setContextProperty("gamingApi", &gaming);
    ctx->setContextProperty("backupApi", &backup);
    ctx->setContextProperty("maintenanceApi", &maintenance);
    ctx->setContextProperty("driverApi", &drivers);
    ctx->setContextProperty("hashiApi", &hashi);
    ctx->setContextProperty("sharingApi", &sharing);
    ctx->setContextProperty("peripheralApi", &peripherals);
    ctx->setContextProperty("bootApi", &boot);
    ctx->setContextProperty("systemServices", &systemServices);
    ctx->setContextProperty("sessionServices", &sessionServices);
    ctx->setContextProperty("printApi", &printing);
    ctx->setContextProperty("diskApi", &disks);
    ctx->setContextProperty("appSettings", &appSettings);
    ctx->setContextProperty("soundDevices", &soundDevices);
    ctx->setContextProperty("centerApi", &center);
    ctx->setContextProperty("machine", machine());
    ctx->setContextProperty("initialPage", route);
    ctx->setContextProperty("landscape", QUrl::fromLocalFile(installed ? "/usr/share/sora/wallpapers/night.png"
        : MUSUBI_SOURCE_DIR "/../../scripts/kvm/share/sora/wallpapers/night.png"));
    QObject::connect(&view, &QWindow::activeChanged, &center, [&] {
        if (view.isActive()) emit center.preferencesChanged();
    });
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setTitle("Musubi");
    view.setSource(QUrl::fromLocalFile(installed ? dir + "/Musubi.qml" : MUSUBI_SOURCE_DIR "/Musubi.qml"));
    if (view.status() != QQuickView::Ready) return 3;
    view.setMinimumSize({780, 540});
    view.resize(1120, 760);
    view.show();
    if (qEnvironmentVariableIsSet("MUSUBI_QT_CAPTURE"))
        QTimer::singleShot(route == "hajime" ? 4000 : route == "services" ? 2400 : 600, &app, [&] { app.exit(view.grabWindow().save(qEnvironmentVariable("MUSUBI_QT_CAPTURE")) ? 0 : 4); });
    return app.exec();
}
#include "main.moc"
