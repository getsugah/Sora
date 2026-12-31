#pragma once
#include "../common/connectiontarget.h"
#include "../common/displaytarget.h"
#include "../common/inputtarget.h"
#include "desktop.h"
#include "devices.h"
#include "../common/soratheme.h"
#include "power.h"
#include "preferences.h"
#include "toolkits.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QFileInfo>
#include <QImageReader>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QSaveFile>

class SessionSettings : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Settings1")
    Q_PROPERTY(QString wallpaper READ wallpaper NOTIFY appearanceChanged)
    Q_PROPERTY(QUrl photo READ photo NOTIFY appearanceChanged)
    Q_PROPERTY(bool twelveHour READ twelveHour NOTIFY appearanceChanged)
    Q_PROPERTY(bool seconds READ seconds NOTIFY appearanceChanged)
    Q_PROPERTY(bool numbered READ numbered NOTIFY numberChanged)
    Q_PROPERTY(int number READ number NOTIFY numberChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QVariantMap madoOptions READ madoOptions NOTIFY madoChanged)
    QSettings config{"Sora", "Desktop"};
    Desktop &dock;
    Devices &devices;
    inline static const QStringList madoSensors{"madoCpu", "madoCpuTemperature", "madoGpu", "madoGpuTemperature", "madoRam", "madoPower"};
    // Activités (lecture en cours, progression des applications) : hors relevé matériel.
    inline static const QStringList madoActivities{"madoMedia", "madoProgress"};
    inline static const QList<int> madoIntervals{1, 2, 5, 10};
    QVariantMap madoConfig;
    void saveMado(const QString &key, const QVariant &value) {
        if (madoConfig.value(key) == value) return;
        config.setValue("Mado/" + key, value);
        config.sync();
        if (config.status() != QSettings::NoError) {
            report("Impossible d’enregistrer le réglage de Mado.");
            return;
        }
        madoConfig.insert(key, value);
        emit madoChanged();
    }
    QString scene = config.value("wallpaper", "night").toString();
    bool clock12 = config.value("twelveHour", false).toBool();
    bool tick = config.value("seconds", false).toBool();
    void saveAppearance() {
        config.setValue("wallpaper", scene);
        config.setValue("twelveHour", clock12);
        config.setValue("seconds", tick);
        config.sync();
        report(config.status() == QSettings::NoError ? QString() : "Impossible d’enregistrer ce choix.");
        emit appearanceChanged();
    }
    bool showNumber = config.value("showDesktopNumber", false).toBool();
    int current = 1;
    QString problem;
    SoraTheme shared;
    Power energy;
    Keyboard keys;
    Clock clock;
    Notices notices{shared.dark()};
public:
    QVariantMap notificationState() const { return notices.state(); }
private:
    // Applications KDE : le kdeglobals de la session (/usr/lib/sora/xdg) est Sora sombre.
    // En clair, ~/.config/kdeglobals reçoit les couleurs de SoraClair ; en sombre, elles en
    // sont retirées. Rien n'est touché si l'utilisateur a choisi un autre schéma.
    static void followKde(bool dark) {
        const QString path = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                             + "/kdeglobals";
        QStringList kept;
        QFile file(path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString group;
            for (const QString &line : QString::fromUtf8(file.readAll()).split('\n')) {
                if (line.startsWith('[')) group = line;
                if (group == "[General]" && line.startsWith("ColorScheme=")) {
                    if (!line.startsWith("ColorScheme=Sora")) return;
                    continue;
                }
                const bool colors = group.startsWith("[Colors:") || group.startsWith("[ColorEffects:") ||
                                    group == "[WM]";
                if (!colors) kept << line;
            }
            file.close();
        }
        while (!kept.isEmpty() && kept.last().trimmed().isEmpty()) kept.removeLast();
        if (!dark) {
            QFile scheme(QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                "color-schemes/SoraClair.colors"));
            if (!scheme.open(QIODevice::ReadOnly | QIODevice::Text)) return;
            QString group;
            QStringList colors;
            for (const QString &line : QString::fromUtf8(scheme.readAll()).split('\n')) {
                if (line.startsWith('[')) group = line;
                if (group.startsWith("[Colors:") || group.startsWith("[ColorEffects:") || group == "[WM]")
                    colors << line;
            }
            const int general = kept.indexOf("[General]");
            if (general >= 0) kept.insert(general + 1, "ColorScheme=SoraClair");
            else kept << "" << "[General]" << "ColorScheme=SoraClair";
            kept << "" << colors;
        }
        while (!kept.isEmpty() && kept.first().trimmed().isEmpty()) kept.removeFirst();
        if (kept.isEmpty() && !file.exists()) return;
        QSaveFile out(path);
        if (out.open(QIODevice::WriteOnly | QIODevice::Text)) {
            out.write((kept.join('\n') + '\n').toUtf8());
            out.commit();
        }
    }
    // Applications Qt (qt6ct) et GTK suivent le thème de Sora. qt6ct.conf n'est
    // modifié que s'il désigne une palette Sora : un choix personnel est conservé.
    static void followToolkits(bool dark) {
        const QString conf = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                             + "/qt6ct/qt6ct.conf";
        QFile file(conf);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
            file.close();
            bool changed = false;
            for (auto &line : lines) {
                if (!line.startsWith("color_scheme_path=")) continue;
                const QString from = dark ? "/Sora-clair.conf" : "/Sora-sombre.conf";
                if (!line.endsWith(from)) continue;
                line.chop(from.size());
                line += dark ? "/Sora-sombre.conf" : "/Sora-clair.conf";
                changed = true;
            }
            QSaveFile out(conf);
            if (changed && out.open(QIODevice::WriteOnly | QIODevice::Text)) {
                out.write(lines.join('\n').toUtf8());
                out.commit();
            }
        }
        followKde(dark);
        syncGtk(dark);
    }
    // Applications GTK : réduire, agrandir et fermer, comme la décoration Sora.
    // Seul le réglage par défaut de GNOME (fermer seul) est remplacé.
    void gtkButtons() {
        const QString gsettings = QStandardPaths::findExecutable("gsettings");
        if (gsettings.isEmpty()) return;
        auto *get = new QProcess(this);
        connect(get, &QProcess::finished, this, [get, gsettings] {
            const QString value = QString::fromUtf8(get->readAllStandardOutput()).trimmed();
            get->deleteLater();
            if (value == "'appmenu:close'" || value == "':close'")
                QProcess::startDetached(gsettings, {"set", "org.gnome.desktop.wm.preferences", "button-layout",
                                                    "appmenu:minimize,maximize,close"});
        });
        get->start(gsettings, {"get", "org.gnome.desktop.wm.preferences", "button-layout"});
    }
    void report(QString text) {
        problem = text;
        emit errorChanged();
    }
    // Fonds d'écran personnels : un dossier visible dans Images, rempli à la main
    // ou par « Ajouter une image » de Musubi (copie : l'original peut disparaître).
    static QString wallpaperDir() {
        return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/Fonds d'écran";
    }
    static bool imageName(const QString &name) {
        static const QStringList kinds{"jpg", "jpeg", "png", "webp", "avif", "jxl", "bmp", "gif", "tif", "tiff"};
        return kinds.contains(QFileInfo(name).suffix().toLower());
    }
    static QVariantList wallpapers() {
        QVariantList list;
        QDir dir(wallpaperDir());
        const auto files = dir.entryInfoList(QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase);
        for (const auto &file : files) {
            if (!imageName(file.fileName())) continue;
            list << file.absoluteFilePath();
            if (list.size() >= 200) break;
        }
        return list;
    }
    static QVariantMap scenePreviews() {
        QVariantMap map;
        for (const QString id : {"night", "dawn", "slate"})
            map[id] = QStandardPaths::locate(QStandardPaths::GenericDataLocation, "sora/wallpapers/" + id + ".png");
        return map;
    }
    bool addWallpaper(const QString &path) {
        const QFileInfo source(path);
        if (!source.isAbsolute() || !source.isFile() || !source.isReadable() || !QImageReader(path).canRead()) {
            report("Cette image ne peut pas être lue.");
            return false;
        }
        const QString folder = wallpaperDir();
        if (source.absolutePath() == folder) return SetWallpaper(source.absoluteFilePath());
        if (!QDir().mkpath(folder)) {
            report("Impossible de créer le dossier Fonds d’écran.");
            return false;
        }
        QString target = folder + "/" + source.fileName();
        for (int n = 2; QFileInfo::exists(target); ++n) {
            if (QFileInfo(target).size() == source.size()) return SetWallpaper(target);  // déjà ajoutée
            target = folder + "/" + source.completeBaseName() + " (" + QString::number(n) + ")." + source.suffix();
        }
        if (!QFile::copy(source.absoluteFilePath(), target)) {
            report("Impossible de copier cette image.");
            return false;
        }
        return SetWallpaper(target);
    }
public:
    QString wallpaper() const { return scene; }
    QUrl photo() const { return QDir::isAbsolutePath(scene) ? QUrl::fromLocalFile(scene) : QUrl(); }
    bool twelveHour() const { return clock12; }
    bool seconds() const { return tick; }
    QVariantMap madoOptions() const { return madoConfig; }
    SessionSettings(Desktop &desktop, Devices &hardware) : dock(desktop), devices(hardware) {
        for (const auto &key : madoSensors + madoActivities)
            madoConfig.insert(key, config.value("Mado/" + key, true).toBool());
        const int interval = config.value("Mado/madoInterval", 1).toInt();
        madoConfig.insert("madoInterval", madoIntervals.contains(interval) ? interval : 1);
        connect(&dock, &Desktop::saveFailed, this, [this] { report("Échec de l’enregistrement du dock."); });
        connect(&shared, &SoraTheme::darkChanged, this, [this] { followToolkits(shared.dark()); notices.setDark(shared.dark()); });
        followToolkits(shared.dark());  // à chaque ouverture : GTK et portail n'étaient réglés qu'à la bascule
        gtkButtons();
        QDir().mkpath(wallpaperDir());
    }
    Q_INVOKABLE void clockFormat(bool twelve, bool showSeconds) {
        clock12 = twelve;
        tick = showSeconds;
        saveAppearance();
    }
    Q_INVOKABLE void defaults() {
        scene = "night";
        clockFormat(false, false);
    }
    bool numbered() const { return showNumber; }
    int number() const { return current; }
    QString error() const { return problem; }
    SoraTheme *theme() { return &shared; }
    Q_INVOKABLE void setNumbered(bool value) {
        showNumber = value;
        config.setValue("showDesktopNumber", value);
        config.sync();
        emit numberChanged();
        if (config.status() != QSettings::NoError) report("Impossible de conserver ce choix dans le profil.");
    }
    Q_INVOKABLE bool openMusubi(QString id) {
        static const QStringList pages{"desktop", "connections", "bluetooth", "screens", "input", "sound", "power", "datetime", "notifications", "apps", "autostart"};
        if (!id.isEmpty() && !pages.contains(id)) return false;
        report({});
        dock.showHint({});
        QProcess process;
        auto env = QProcessEnvironment::systemEnvironment();
        env.remove("QT_WAYLAND_SHELL_INTEGRATION");
        env.remove("SORA_SAMPLE_HOME");
        process.setProcessEnvironment(env);
        process.setProgram(QStandardPaths::findExecutable("musubi"));
        if (!id.isEmpty()) process.setArguments({"--sora", id});
        if (!process.startDetached()) {
            report("Impossible d’ouvrir Musubi.");
            return false;
        }
        return true;
    }
public slots:
    bool SetWallpaper(QString value) {
        if (value != "night" && value != "dawn" && value != "slate") {
            const QFileInfo file(value);
            if (!file.isAbsolute() || !file.isFile() || !file.isReadable() ||
                !QImageReader(value).canRead()) return false;
        }
        scene = value;
        saveAppearance();
        return true;
    }
    // Session API used by Musubi. No arbitrary commands, paths or D-Bus names.
    QString Request(QString json) {
        const auto cmd = QJsonDocument::fromJson(json.toUtf8()).object();
        const auto key = cmd.value("key").toString();
        const auto val = cmd.value("value");
        const int index = cmd.value("index").toInt(-1);
        if (key != "read") { report({}); clock.clearMessage(); }
        if (key == "read") {}
        else if (key == "refresh") devices.refresh();
        else if (key == "wallpaper" && val.isString()) {
            if (!SetWallpaper(val.toString())) report("Cette image ne peut pas être lue.");
        }
        else if (key == "addWallpaper" && val.isString()) addWallpaper(val.toString());
        else if (key == "size" && val.toInt(-1) >= 0 && val.toInt(-1) <= 2)
            dock.customize(val.toInt(), dock.solid(), dock.indicators());
        else if (key == "solid" && val.isBool()) dock.customize(dock.dockSize(), val.toBool(), dock.indicators());
        else if (key == "indicators" && val.isBool()) dock.customize(dock.dockSize(), dock.solid(), val.toBool());
        else if (key == "numbered" && val.isBool()) setNumbered(val.toBool());
        else if (key == "seconds" && val.isBool()) clockFormat(clock12, val.toBool());
        else if (key == "twelve" && val.isBool()) clockFormat(val.toBool(), tick);
        else if (key == "resetDock") dock.resetDock();
        else if (key == "autoHide" && val.isBool()) dock.setAutoHide(val.toBool());
        else if (key == "launcherStyle" && val.isDouble()) { if (!dock.setLauncherStyle(val.toInt())) report("Réglage non reconnu."); }
        else if (key == "secondScreen" && val.isString()) { if (!dock.setSecondScreen(val.toString())) report("Réglage non reconnu."); }
        else if (madoSensors.contains(key) || madoActivities.contains(key)) {
            if (val.isBool()) saveMado(key, val.toBool());
            else report("Réglage de Mado non reconnu.");
        }
        else if (key == "madoInterval") {
            if (madoIntervals.contains(val.toInt(-1))) saveMado(key, val.toInt());
            else report("Fréquence de Mado non reconnue.");
        }
        else if (key == "defaults") defaults();
        else if (key == "dark" && val.isBool()) shared.setDark(val.toBool());
        else if (key == "profile" && val.isString()) { if (!energy.setProfile(val.toString())) report("Ce profil d’énergie n’est pas disponible."); }
        else if (key == "screenOff" && val.isDouble()) energy.setScreenOff(val.toInt());
        else if (key == "suspend" && val.isDouble()) energy.setSuspend(val.toInt());
        else if (key == "autolock" && val.isBool()) energy.setLock(val.toBool(), energy.state()["lockOnResume"].toBool());
        else if (key == "batterySaver" && val.isBool()) energy.setBatterySaver(val.toBool());
        else if (key == "chargeLimit" && val.isBool()) {
            const QString error = setChargeLimit(val.toBool());
            if (!error.isEmpty()) report(error);
        }
        else if (key == "lockOnResume" && val.isBool()) energy.setLock(energy.state()["autolock"].toBool(), val.toBool());
        else if (key == "keyboardLayouts" && val.isString()) {
            if (!keys.setLayouts(val.toString(), cmd.value("second").toString())) report("Disposition non reconnue.");
            devices.refresh();
        }
        else if (key == "keyRepeat" && val.isDouble()) {
            if (!keys.setRepeat(val.toInt(), cmd.value("rate").toInt())) report("Réglage non reconnu.");
        }
        else if (key == "timezone" && val.isString()) { if (!clock.setTimezone(val.toString())) report("Fuseau horaire inconnu."); }
        else if (key == "ntp" && val.isBool()) clock.setNtp(val.toBool());
        else if (key == "doNotDisturb" && val.isBool()) {
            if (!notices.setDoNotDisturb(val.toBool())) report("Notifications : appliqué au démarrage.");
        }
        else if (key == "noticeTimeout" && val.isDouble()) {
            if (!Notices::timeouts.contains(val.toInt())) report("Durée non reconnue.");
            else if (!notices.setTimeout(val.toInt())) report("Configuration de mako personnelle.");
        }
        else if (key == "confirm" && val.isBool()) devices.confirm(val.toBool());
        else if (devices.busy() || devices.remaining()) return "{}";
        // Les anciens clients envoient uniquement un indice.
        else if (cmd.contains("target") && !matchesConnection(devices.state(), cmd.toVariantMap()))
            report("La liste a changé. Vérifiez la sélection.");
        else if ((cmd.contains("pointerPath") || cmd.contains("layoutName")) && !matchesInput(devices.state(), cmd.toVariantMap()))
            report("Les périphériques ont changé. Vérifiez la sélection.");
        else if (cmd.contains("screenName") && !matchesDisplay(devices.state(), cmd.toVariantMap()))
            report("Les écrans ont changé. Vérifiez la sélection.");
        else if (key == "screenOption") {
            if (!devices.screenOption(index,cmd["option"].toString(),val.toString())) return "{}";
        }
        else if (key == "display" && val.isDouble()) devices.display(index, cmd.value("mode").toInt(-1), val.toDouble());
        else if (key == "layout") devices.layout(index);
        else if (key == "radio" && val.isBool() && cmd.value("wifi").isBool())
            devices.radio(cmd["wifi"].toBool(), val.toBool());
        else if (key == "connect" && val.isBool() && cmd.value("wifi").isBool())
            devices.connectDevice(cmd["wifi"].toBool(), index, val.toBool());
        else if (key == "editor" && val.isBool()) devices.editor(val.toBool());
        else if (key == "scan" && cmd.value("wifi").isBool()) devices.scan(cmd["wifi"].toBool());
        else if (key == "join" && index >= 0) devices.join(index, val.toString());
        else if (key == "forget" && index >= 0 && cmd.value("wifi").isBool()) devices.forget(cmd["wifi"].toBool(), index);
        else if (key == "pair" && index >= 0) devices.pair(index);
        else if ((key == "pointerAcceleration" && val.isDouble()) ||
                 (QStringList{"naturalScroll","leftHanded","tapToClick"}.contains(key) && val.isBool()))
            devices.pointer(index, key, val.toVariant());
        else return "{}";
        QVariantMap snapshot{{"wallpaper", scene}, {"numbered", showNumber}, {"seconds", tick},
            {"twelve", clock12}, {"dark", shared.dark()}, {"power", energy.state()}, {"keyboard", keys.state()}, {"clock", clock.state()},
            {"notifications", notices.state()}, {"size", dock.dockSize()}, {"solid", dock.solid()},
            {"indicators", dock.indicators()}, {"secondScreen", dock.secondScreen()}, {"autoHide", dock.autoHide()}, {"launcherStyle", dock.launcherStyle()}, {"hardware", devices.state()}, {"busy", devices.busy() || clock.busy()},
            {"remaining", devices.remaining()}, {"message", clock.message().isEmpty() ? devices.message() : clock.message()}, {"error", problem},
            {"mado", madoConfig}, {"wallpaperDir", wallpaperDir()}, {"wallpapers", wallpapers()}, {"scenes", scenePreviews()}};
        return QString::fromUtf8(QJsonDocument::fromVariant(snapshot).toJson(QJsonDocument::Compact));
    }
    void CurrentDesktop(int index) {
        if (index > 0 && current != index) {
            current = index;
            emit numberChanged();
        }
    }
signals:
    void appearanceChanged();
    void madoChanged();
    void numberChanged();
    void errorChanged();
};
