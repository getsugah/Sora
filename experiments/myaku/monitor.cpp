// GLib avant Qt : ses en-têtes emploient « signals », mot réservé par Qt.
#include <gio/gdesktopappinfo.h>
#include "monitor.h"
#include <QtEndian>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkInterface>
#include <QCoreApplication>
#include <QPointer>
#include <QRegularExpression>
#include <QSysInfo>
#include <algorithm>
#include <dirent.h>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <QStorageInfo>
#include <sys/statvfs.h>
#include <unistd.h>
#ifdef MYAKU_AMDGPU
#include <amdgpu.h>
#include <amdgpu_drm.h>
#include <fcntl.h>
#endif

namespace {
constexpr int Samples = 60;
// Processus du bureau dont l'arrêt fermerait la session ou laisserait l'écran vide.
bool vital(const QString &comm) {
    static const QSet<QString> names{"kwin_wayland", "kwin_wayland_wrapper", "Xwayland", "sora-probe", "sora-session", "systemd", "dbus-daemon", "dbus-broker"};
    return names.contains(comm);
}

// Lecture directe (open/read) : bien plus légère que QFile pour des centaines de petits fichiers /proc.
QByteArray readFile(const QString &path, qint64 max = 1 << 20) {
    const int fd = ::open(QFile::encodeName(path).constData(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return {};
    QByteArray out;
    char buffer[8192];
    ssize_t n;
    while (out.size() < max && (n = ::read(fd, buffer, sizeof buffer)) > 0) out.append(buffer, n);
    ::close(fd);
    if (out.size() > max) out.truncate(max);
    return out;
}
QStringList listDir(const char *path) {
    QStringList out;
    if (DIR *d = opendir(path)) {
        while (const dirent *e = readdir(d))
            if (e->d_name[0] != '.') out << QString::fromLatin1(e->d_name);
        closedir(d);
    }
    return out;
}
QString linkTarget(const QString &path) {
    char buffer[4096];
    const ssize_t n = readlink(QFile::encodeName(path).constData(), buffer, sizeof buffer - 1);
    return n > 0 ? QString::fromUtf8(buffer, int(n)) : QString();
}
QString readLine(const QString &path) { return QString::fromUtf8(readFile(path, 4096)).trimmed(); }
qint64 readNumber(const QString &path, qint64 fallback = -1) {
    bool ok = false;
    const qint64 v = readLine(path).toLongLong(&ok);
    return ok ? v : fallback;
}
QString userName(uint uid) {
    static QHash<uint, QString> cache;
    if (auto it = cache.constFind(uid); it != cache.constEnd()) return *it;
    const passwd *pw = getpwuid(uid);
    const QString name = pw ? QString::fromLocal8Bit(pw->pw_name) : QString::number(uid);
    cache.insert(uid, name);
    return name;
}
QString nbsp(const QString &s) { return QString(s).replace(' ', QChar(0xA0)); }
QString mhz(double v) { return Parse::number(v, 0) + QChar(0xA0) + "MHz"; }
QString ghz(double khz) { return Parse::number(khz / 1e6, 2) + QChar(0xA0) + "GHz"; }
QString celsius(double v) { return v < 0 ? QStringLiteral("—") : Parse::number(v, 0) + QChar(0xA0) + "°C"; }
// Lien PCIe « 16.0 GT/s PCIe » + largeur → « PCIe 4.0 ×16 ».
QString pcieLink(const QString &device) {
    const QString speed = readLine(device + "/current_link_speed");
    const QString width = readLine(device + "/current_link_width");
    if (speed.isEmpty()) return {};
    const double gt = speed.split(' ').value(0).toDouble();
    const int gen = gt >= 60 ? 6 : gt >= 30 ? 5 : gt >= 15 ? 4 : gt >= 7 ? 3 : gt >= 4 ? 2 : 1;
    return QString("PCIe %1.0").arg(gen) + (width.isEmpty() || width == "0" ? QString() : QString(" ×%1").arg(width));
}
// Capteur hwmon d'un périphérique (premier hwmonN sous le dossier).
QString hwmonOf(const QString &dir) {
    for (const QString &base : {dir + "/hwmon", dir}) {
        const auto entries = QDir(base).entryList({"hwmon*"}, QDir::Dirs);
        if (!entries.isEmpty()) return base + "/" + entries.first();
    }
    return {};
}
QString shortVendor(QString v) {
    v.remove(QRegularExpression("\\[.*\\]|,? (Inc|Ltd|Co|Corporation|Corp|Semiconductor|Technology)\\.?", QRegularExpression::CaseInsensitiveOption));
    return v.split(' ', Qt::SkipEmptyParts).value(0);
}
}

void Sampler::History::push(double x, double y) {
    a.append(x);
    b.append(y);
    while (a.size() > Samples) a.removeFirst();
    while (b.size() > Samples) b.removeFirst();
}

Sampler::Sampler(std::function<void(std::shared_ptr<Snapshot>)> deliver) : deliver(std::move(deliver)) {
    myUid = getuid();
    hz = sysconf(_SC_CLK_TCK);
    ncpu = qMax(1, int(sysconf(_SC_NPROCESSORS_ONLN)));
    clock.start();
    loadStatic();
    loadApps();
    scanDisks();
    scanNetworks();
    connect(&timer, &QTimer::timeout, this, &Sampler::sample);
}

void Sampler::start(int intervalMs) {
    timer.start(intervalMs);
}

void Sampler::send() {
    if (deliver) deliver(std::make_shared<Snapshot>(snap));
}

// ---------------------------------------------------------------- données fixes

void Sampler::loadStatic() {
    for (const QByteArray &line : readFile("/proc/stat").split('\n'))
        if (line.startsWith("btime ")) bootTime = line.mid(6).toLongLong();

    // Processeur : modèle, cœurs, caches, fréquences, virtualisation.
    const QByteArray cpuinfo = readFile("/proc/cpuinfo");
    QSet<QString> cores;
    QString physical, flags;
    for (const QByteArray &raw : cpuinfo.split('\n')) {
        const QString line = QString::fromUtf8(raw);
        const int colon = line.indexOf(':');
        if (colon < 0) continue;
        const QString key = line.left(colon).trimmed(), value = line.mid(colon + 1).trimmed();
        if (key == "model name" && cpuModel.isEmpty()) cpuModel = value;
        else if (key == "physical id") physical = value;
        else if (key == "core id") cores.insert(physical + ":" + value);
        else if (key == "flags" && flags.isEmpty()) flags = value;
    }
    cpuModel.remove(QRegularExpression(" (\\d+-Core|Eight-Core|Six-Core|Quad-Core) Processor$"));
    cpuModel.remove(QRegularExpression(" Processor$"));
    cpuModel.remove(QRegularExpression("\\(R\\)|\\(TM\\)|\\(tm\\)"));
    cpuModel = cpuModel.simplified();

    dmi = Parse::dmi(readFile("/run/sora/hardware/dmi.txt"));

    QVariantList specs;
    auto spec = [&](const QString &label, const QString &value) {
        if (!value.isEmpty()) specs << label << value;
    };
    if (!dmi.baseSpeed.isEmpty())
        spec("Fréquence de base", ghz(dmi.baseSpeed.split(' ').value(0).toDouble() * 1000));
    const qint64 maxFreq = readNumber("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq");
    if (maxFreq > 0) spec("Fréquence maximale", ghz(maxFreq));
    if (!cores.isEmpty()) spec("Cœurs", QString::number(cores.size()));
    spec("Processeurs logiques", QString::number(ncpu));
    // Caches : taille par instance × nombre d'instances (processeurs partageant chaque cache).
    QHash<int, qint64> cache;
    for (const QString &index : QDir("/sys/devices/system/cpu/cpu0/cache").entryList({"index*"}, QDir::Dirs)) {
        const QString dir = "/sys/devices/system/cpu/cpu0/cache/" + index;
        const int level = int(readNumber(dir + "/level", 0));
        QString sizeText = readLine(dir + "/size");
        qint64 size = sizeText.left(sizeText.size() - 1).toLongLong();
        if (sizeText.endsWith('K')) size *= 1024;
        else if (sizeText.endsWith('M')) size *= 1024 * 1024;
        // Nombre de processeurs partageant ce cache (liste « 0,8 » ou « 0-15 »).
        int sharing = 0;
        for (const QString &part : readLine(dir + "/shared_cpu_list").split(',', Qt::SkipEmptyParts)) {
            const auto r = part.split('-');
            sharing += r.size() == 2 ? r[1].toInt() - r[0].toInt() + 1 : 1;
        }
        if (level > 0 && size > 0) cache[level] += size * qMax(1, ncpu / qMax(1, sharing));
    }
    for (int level = 1; level <= 3; ++level)
        if (cache.value(level)) {
            QString text = Parse::bytes(cache[level]);
            if (level == 3 && cpuModel.contains("X3D")) text += " (3D V-Cache)";
            spec(QString("Cache L%1").arg(level), text);
        }
    const bool vt = flags.split(' ').contains("svm") || flags.split(' ').contains("vmx");
    if (vt) spec("Virtualisation", QString(flags.contains("svm") ? "AMD-V" : "VT-x") + (QFileInfo::exists("/dev/kvm") ? " activée" : ""));
    spec("Support", dmi.socket);
    const QString vendor = shortVendor(readLine("/sys/class/dmi/id/board_vendor"));
    const QString board = readLine("/sys/class/dmi/id/board_name");
    if (!board.isEmpty()) spec("Carte mère", (vendor.isEmpty() ? QString() : vendor + " ") + board);
    cpuSpecs = specs;

    // Capteurs : température du processeur.
    for (const QString &h : QDir("/sys/class/hwmon").entryList({"hwmon*"}, QDir::Dirs | QDir::System)) {
        const QString dir = "/sys/class/hwmon/" + h;
        const QString name = readLine(dir + "/name");
        if (name == "k10temp" || name == "zenpower" || name == "coretemp") {
            QString best = dir + "/temp1_input";
            for (int i = 1; i < 10; ++i) {
                const QString label = readLine(dir + QString("/temp%1_label").arg(i));
                if (label == "Tctl" || label == "Tdie" || label.startsWith("Package id")) { best = dir + QString("/temp%1_input").arg(i); break; }
            }
            cpuTempPath = best;
            break;
        }
        if (name == "cpu_thermal" || (name == "acpitz" && cpuTempPath.isEmpty())) cpuTempPath = dir + "/temp1_input";
    }

    // Carte graphique : la première carte DRM avec un périphérique (amdgpu de préférence).
    for (const QString &card : QDir("/sys/class/drm").entryList({"card*"}, QDir::Dirs | QDir::System)) {
        if (card.contains('-')) continue;
        const QString device = QFileInfo("/sys/class/drm/" + card + "/device").canonicalFilePath();
        if (device.isEmpty()) continue;
        const QString driver = QFileInfo(device + "/driver").canonicalFilePath().section('/', -1);
        if (gpuDevice.isEmpty() || driver == "amdgpu") {
            gpuDevice = device;
            gpuDriver = driver;
            if (driver == "amdgpu") break;
        }
    }
    if (!gpuDevice.isEmpty()) {
        gpuAmd = gpuDriver == "amdgpu";
        gpuHwmon = hwmonOf(gpuDevice);
        vramTotal = readNumber(gpuDevice + "/mem_info_vram_total");
        // Nom commercial par le pilote, sinon base PCI d'udev (« Navi 32 [Radeon RX 7700 XT / 7800 XT] »).
#ifdef MYAKU_AMDGPU
        if (gpuAmd) {
            const auto render = QDir(gpuDevice + "/drm").entryList({"renderD*"}, QDir::Dirs);
            if (!render.isEmpty()) {
                const int fd = open(("/dev/dri/" + render.first()).toLocal8Bit().constData(), O_RDWR | O_CLOEXEC);
                uint32_t major = 0, minor = 0;
                amdgpu_device_handle dev = nullptr;
                if (fd >= 0 && amdgpu_device_initialize(fd, &major, &minor, &dev) == 0) {
                    if (const char *n = amdgpu_get_marketing_name(dev)) gpuName = QString::fromUtf8(n);
                    drm_amdgpu_info_device info{};
                    if (amdgpu_query_info(dev, AMDGPU_INFO_DEV_INFO, sizeof(info), &info) == 0) {
                        static const QHash<int, QString> types{{AMDGPU_VRAM_TYPE_GDDR5, "GDDR5"}, {AMDGPU_VRAM_TYPE_HBM, "HBM"},
                            {AMDGPU_VRAM_TYPE_DDR3, "DDR3"}, {AMDGPU_VRAM_TYPE_DDR4, "DDR4"}, {AMDGPU_VRAM_TYPE_GDDR6, "GDDR6"},
                            {AMDGPU_VRAM_TYPE_DDR5, "DDR5"}, {AMDGPU_VRAM_TYPE_LPDDR4, "LPDDR4"}, {AMDGPU_VRAM_TYPE_LPDDR5, "LPDDR5"}};
                        gpuMemoryType = types.value(int(info.vram_type));
                        gpuMaxClock = info.max_engine_clock / 1000.0;
                    }
                    amdgpu_device_deinitialize(dev);
                }
                if (fd >= 0) close(fd);
            }
        }
#endif
        if (gpuName.isEmpty()) {
            const auto props = Parse::udev(readFile("/run/udev/data/+pci:" + gpuDevice.section('/', -1)));
            QString model = props.value("ID_MODEL_FROM_DATABASE");
            const QRegularExpressionMatch m = QRegularExpression("\\[(.+)\\]").match(model);
            if (m.hasMatch()) model = m.captured(1);
            const QString vendorName = shortVendor(props.value("ID_VENDOR_FROM_DATABASE"));
            if (!model.isEmpty()) gpuName = (vendorName == "Advanced" ? "AMD" : vendorName) + " " + model;
        }
        // Moteurs : un graphique par famille. Sur les Radeon à VCN 4 et plus, décodage et
        // encodage passent par la même file (« enc ») : une seule courbe « Vidéo ».
        if (gpuAmd) {
            const bool unified = readNumber(gpuDevice + "/ip_discovery/die/0/UVD/0/major", 0) >= 4;
            engines = {{"3D", {"gfx"}}, {"Calcul", {"compute"}}};
            if (unified) engines.append(Engine{"Vidéo", {"dec", "enc", "dec_1", "enc_1", "jpeg"}});
            else {
                engines.append(Engine{"Décodage vidéo", {"dec", "dec_1", "jpeg"}});
                engines.append(Engine{"Encodage vidéo", {"enc", "enc_1"}});
            }
            engines.append(Engine{"Copie", {"dma"}});
        } else if (gpuDriver == "i915" || gpuDriver == "xe") {
            engines = {{"3D", {"render", "rcs"}}, {"Calcul", {"compute", "ccs"}}, {"Vidéo", {"video", "vcs"}}, {"Copie", {"copy", "bcs"}}};
        } else {
            engines = {{"3D", {"gfx", "render"}}};
        }
    }
}

void Sampler::setGl(const QString &renderer, const QString &version) {
    // « 4.6 (Compatibility Profile) Mesa 25.0.7-2 » → OpenGL 4.6, Mesa 25.0.7.
    glVersion = version.section(' ', 0, 0);
    const QRegularExpressionMatch m = QRegularExpression("Mesa ([0-9.]+)").match(version);
    if (m.hasMatch()) mesaVersion = m.captured(1);
    if (gpuName.isEmpty() && !renderer.isEmpty()) gpuName = renderer.section(" (", 0, 0);
}

// Fiches .desktop : nom, icône, exécutable, pour reconnaître les applications.
void Sampler::loadApps() {
    static const QSet<QString> generic{"env", "sh", "bash", "dash", "flatpak", "python", "python3", "java", "sudo", "pkexec",
                                       "xdg-open", "gio", "perl", "exec", "systemd-run", "gtk-launch", "kioclient", "kde-open"};
    GList *all = g_app_info_get_all();
    for (GList *it = all; it; it = it->next) {
        GAppInfo *info = G_APP_INFO(it->data);
        if (!G_IS_DESKTOP_APP_INFO(info)) continue;
        App app;
        app.id = QString::fromUtf8(g_app_info_get_id(info));
        if (app.id.endsWith(".desktop")) app.id.chop(8);
        app.name = QString::fromUtf8(g_app_info_get_name(info));
        if (GIcon *icon = g_app_info_get_icon(info)) {
            gchar *text = g_icon_to_string(icon);
            if (text) app.icon = QString::fromUtf8(text);
            g_free(text);
        }
        const bool shown = g_app_info_should_show(info);
        if (!appsById.contains(app.id.toLower()) || shown) appsById.insert(app.id.toLower(), app);
        const QString exe = QFileInfo(QString::fromUtf8(g_app_info_get_executable(info))).fileName();
        // Fiches cachées (shell, services) : jamais une application à part entière.
        if (!exe.isEmpty() && !generic.contains(exe) && shown) appsByExe.insert(exe, app);
    }
    g_list_free_full(all, g_object_unref);
    // Exécutables réels derrière des scripts de lancement connus.
    if (appsByExe.contains("firefox-esr")) appsByExe.insert("firefox-bin", appsByExe["firefox-esr"]);
    if (appsByExe.contains("steam")) appsByExe.insert("steamwebhelper", appsByExe["steam"]);
}

// ---------------------------------------------------------------- disques et réseau

void Sampler::scanDisks() {
    // Montages : source → points de montage ; partitions d'échange.
    QHash<QString, QStringList> mounts;
    for (const QByteArray &line : readFile("/proc/self/mountinfo").split('\n')) {
        const int sep = line.indexOf(" - ");
        if (sep < 0) continue;
        const auto left = line.left(sep).split(' '), right = line.mid(sep + 3).split(' ');
        if (left.size() < 5 || right.size() < 2) continue;
        QString source = QString::fromUtf8(right[1]);
        if (!source.startsWith("/dev/")) continue;
        source = QFileInfo(source).canonicalFilePath().section('/', -1);
        const QString point = QString::fromUtf8(left[4]).replace("\\040", " ");
        if (!mounts[source].contains(point)) mounts[source].append(point);
    }
    QSet<QString> swaps;
    for (const QByteArray &line : readFile("/proc/swaps").split('\n').mid(1)) {
        const QString dev = QString::fromUtf8(line.split(' ').value(0));
        if (dev.startsWith("/dev/")) swaps.insert(QFileInfo(dev).canonicalFilePath().section('/', -1));
    }
    // Volumes chiffrés ou logiques : dm-N → partitions sous-jacentes.
    for (const QString &dm : QDir("/sys/block").entryList({"dm-*"}, QDir::Dirs | QDir::System))
        for (const QString &slave : QDir("/sys/block/" + dm + "/slaves").entryList(QDir::Dirs | QDir::System | QDir::NoDotAndDotDot)) {
            mounts[slave] += mounts.value(dm);
            if (swaps.contains(dm)) swaps.insert(slave);
        }

    const QHash<QString, Disk> previous = [&] {
        QHash<QString, Disk> h;
        for (const Disk &d : std::as_const(disks)) h.insert(d.dev, d);
        return h;
    }();
    QList<Disk> next;
    static const QRegularExpression skip("^(loop|ram|zram|sr|fd|dm-|md|nbd|zd)");
    for (const QString &dev : QDir("/sys/block").entryList(QDir::Dirs | QDir::System | QDir::NoDotAndDotDot)) {
        if (skip.match(dev).hasMatch()) continue;
        const QString sys = "/sys/block/" + dev;
        Disk d = previous.value(dev);
        d.dev = dev;
        d.capacity = readNumber(sys + "/size", 0) * 512.0;
        if (d.capacity <= 0) continue;
        const auto props = Parse::udev(readFile("/run/udev/data/b" + readLine(sys + "/dev")));
        const bool usb = props.value("ID_BUS") == "usb";
        d.removable = readNumber(sys + "/removable", 0) == 1 || usb;
        d.model = props.value("ID_MODEL").replace('_', ' ');
        if (d.model.isEmpty()) d.model = readLine(sys + "/device/model");
        if (dev.startsWith("nvme")) d.kind = "SSD NVMe";
        else if (dev.startsWith("mmcblk")) d.kind = "Carte mémoire";
        else if (usb) d.kind = readNumber(sys + "/queue/rotational", 0) ? "Disque USB" : (d.removable ? "Clé USB" : "Disque USB");
        else if (readNumber(sys + "/queue/rotational", 0)) d.kind = "Disque dur";
        else d.kind = "SSD SATA";
        // Partitions (ou le disque lui-même s'il n'en a pas).
        QStringList parts;
        for (const QString &p : QDir(sys).entryList({dev + "*"}, QDir::Dirs | QDir::System))
            if (QFileInfo::exists(sys + "/" + p + "/partition")) parts << p;
        if (parts.isEmpty()) parts << dev;
        d.mountPoints.clear();
        d.rootDisk = false;
        QString label, fstype;
        double biggest = -1;
        bool swap = false;
        for (const QString &p : std::as_const(parts)) {
            const QString psys = p == dev ? sys : sys + "/" + p;
            const auto pp = Parse::udev(readFile("/run/udev/data/b" + readLine(psys + "/dev")));
            const double psize = readNumber(psys + "/size", 0) * 512.0;
            const QString type = pp.value("ID_FS_TYPE");
            if (type == "swap" || swaps.contains(p)) { swap = true; continue; }
            if (psize > biggest && !type.isEmpty() && type != "vfat") {
                biggest = psize;
                fstype = type;
                if (!pp.value("ID_FS_LABEL").isEmpty()) label = pp.value("ID_FS_LABEL");
            }
            for (const QString &m : mounts.value(p)) {
                if (m == "/") d.rootDisk = true;
                if (!d.mountPoints.contains(m)) d.mountPoints << m;
            }
        }
        d.fstype = fstype == "crypto_LUKS" ? "chiffré (LUKS)" : fstype;
        d.name = d.rootDisk ? "Système" : !label.isEmpty() ? label
               : d.kind == "Clé USB" ? "Clé USB" : "Disque de " + Parse::size(d.capacity);
        QStringList shown;
        for (const QString &m : std::as_const(d.mountPoints))
            if (!m.startsWith("/boot") || d.mountPoints.size() == 1) shown << m;
        if (swap) shown << "échange";
        d.mounts = shown.join(", ");
        // Température : hwmon du contrôleur NVMe ou drivetemp pour SATA.
        const QString device = QFileInfo(sys + "/device").canonicalFilePath();
        QString hw = hwmonOf(device);
        if (hw.isEmpty() && dev.startsWith("nvme")) hw = hwmonOf(QFileInfo(device).path());
        d.tempPath = hw.isEmpty() ? QString() : hw + "/temp1_input";
        d.tempLimit = hw.isEmpty() ? 0 : qMax(readNumber(hw + "/temp1_max", 0), readNumber(hw + "/temp1_crit", 0)) / 1000.0;
        if (d.tempLimit <= 0 || d.tempLimit > 120) d.tempLimit = 0;
        d.link = dev.startsWith("nvme") ? pcieLink(QFileInfo(device + "/device").canonicalFilePath()) : QString();
        d.smart = Parse::smart(readFile("/run/sora/hardware/smart-" + dev + ".json"));
        next.append(d);
    }
    std::stable_sort(next.begin(), next.end(), [](const Disk &a, const Disk &b) {
        if (a.rootDisk != b.rootDisk) return a.rootDisk;
        if (a.removable != b.removable) return !a.removable;
        return a.dev < b.dev;
    });
    disks = next;
}

void Sampler::scanNetworks() {
    const QHash<QString, Net> previous = [&] {
        QHash<QString, Net> h;
        for (const Net &n : std::as_const(nets)) h.insert(n.iface, n);
        return h;
    }();
    QList<Net> next;
    for (const QString &iface : QDir("/sys/class/net").entryList(QDir::Dirs | QDir::System | QDir::NoDotAndDotDot)) {
        const QString sys = "/sys/class/net/" + iface;
        const bool wireless = QFileInfo::exists(sys + "/wireless") || QFileInfo::exists(sys + "/phy80211");
        if (!QFileInfo::exists(sys + "/device") && !wireless) continue;   // interfaces virtuelles
        Net n = previous.value(iface);
        n.iface = iface;
        n.wireless = wireless;
        const auto props = Parse::udev(readFile("/run/udev/data/n" + readLine(sys + "/ifindex")));
        QString model = props.value("ID_MODEL_FROM_DATABASE");
        model.remove(QRegularExpression("\\[.*\\]|\\(.*\\)| Controller| Network Connection")).replace("Ethernet", "").replace(" Adapter", "");
        const QString vendor = shortVendor(props.value("ID_VENDOR_FROM_DATABASE"));
        n.model = (vendor.isEmpty() ? QString() : vendor + " ") + model.simplified();
        next.append(n);
    }
    std::stable_sort(next.begin(), next.end(), [](const Net &a, const Net &b) {
        if (a.wireless != b.wireless) return !a.wireless;
        return a.iface < b.iface;
    });
    int wired = 0, wifi = 0;
    for (const Net &n : next) (n.wireless ? wifi : wired)++;
    int w = 0, e = 0;
    for (Net &n : next)
        n.name = n.wireless ? (wifi > 1 ? QString("Wi-Fi %1").arg(++w) : "Wi-Fi") : (wired > 1 ? QString("Ethernet %1").arg(++e) : "Ethernet");
    nets = next;
}

// ---------------------------------------------------------------- relevés

void Sampler::sample() {
    const qint64 now = clock.nsecsElapsed();
    const double dt = lastNs < 0 ? 0 : (now - lastNs) / 1e9;
    lastNs = now;
    if (tick > 0 && tick % 5 == 0) { scanDisks(); scanNetworks(); }
    sampleCpu();
    sampleMemory();
    sampleProcesses(dt);
    sampleGpu(dt);
    sampleDisks(dt);
    sampleNetworks(dt);
    ++tick;
    publish();
    send();
}

void Sampler::sampleCpu() {
    const auto times = Parse::stat(readFile("/proc/stat"));
    coreUsage.clear();
    if (prevCpu.size() == times.size()) {
        for (int i = 0; i < times.size(); ++i) {
            const double total = double(times[i].total - prevCpu[i].total), idle = double(times[i].idle - prevCpu[i].idle);
            const double u = total > 0 ? qBound(0.0, 1 - idle / total, 1.0) : 0;
            if (i == 0) cpuUsage = u;
            else coreUsage.append(u);
        }
    } else {
        for (int i = 1; i < times.size(); ++i) coreUsage.append(0);
    }
    prevCpu = times;
    double sum = 0;
    int n = 0;
    for (int i = 0; i < ncpu; ++i) {
        const qint64 f = readNumber(QString("/sys/devices/system/cpu/cpu%1/cpufreq/scaling_cur_freq").arg(i));
        if (f > 0) { sum += f; ++n; }
    }
    cpuFreq = n ? sum / n : 0;
    cpuTemp = cpuTempPath.isEmpty() ? -1 : readNumber(cpuTempPath, -1000) / 1000.0;
    history["cpu"].push(cpuUsage);
}

void Sampler::sampleMemory() {
    mem = Parse::meminfo(readFile("/proc/meminfo"));
    const double total = mem.value("MemTotal");
    const double used = total - mem.value("MemAvailable");
    history["memory"].push(total > 0 ? used / total : 0);
}

QString Sampler::resolveGroup(int pid, int depth) {
    if (const auto it = procs.constFind(pid); it == procs.constEnd() || depth > 40) return "system";
    const Proc &p = procs[pid];
    if (!p.group.isEmpty()) return p.group;
    // Composants du bureau : toujours dans Système, même s'ils lancent des programmes.
    static const QSet<QString> desktop{"kwin_wayland", "kwin_wayland_wrapper", "Xwayland", "sora-probe", "sora-session", "systemd"};
    QString g;
    if (desktop.contains(p.comm) || desktop.contains(QFileInfo(p.exe).fileName())) g = "system";
    else if (!p.cgroupApp.isEmpty()) g = "app:" + p.cgroupApp.toLower();
    else if (appsByExe.contains(QFileInfo(p.exe).fileName())) g = "app:" + appsByExe[QFileInfo(p.exe).fileName()].id.toLower();
    else if (appsByExe.contains(p.comm)) g = "app:" + appsByExe[p.comm].id.toLower();
    else if (p.ppid > 1 && p.uid == myUid) g = resolveGroup(p.ppid, depth + 1);
    else g = "system";
    procs[pid].group = g;
    return g;
}

void Sampler::sampleProcesses(double dt) {
    QSet<int> alive;
    QSet<quint64> clientsSeen;
    QHash<quint64, QHash<QByteArray, quint64>> drmNext;
    QHash<QString, double> engineDelta;
    processCount = threadCount = 0;
    const long page = sysconf(_SC_PAGESIZE);
    const auto entries = listDir("/proc");
    for (const QString &name : entries) {
        bool ok = false;
        const int pid = name.toInt(&ok);
        if (!ok) continue;
        const QString dir = "/proc/" + name;
        Parse::ProcStat st;
        if (!Parse::procStat(readFile(dir + "/stat", 4096), &st)) continue;
        alive.insert(pid);
        ++processCount;
        threadCount += st.threads;
        Proc &p = procs[pid];
        const bool fresh = p.pid != pid || p.start != st.start;
        if (fresh) {
            p = Proc{};
            p.pid = pid;
            p.start = st.start;
            p.ticks = st.ticks;
            p.kernel = pid == 2 || st.ppid == 2;
            if (!p.kernel) {
                const QByteArray cmd = readFile(dir + "/cmdline", 8192);
                p.command = QString::fromUtf8(cmd).replace(QChar(0), ' ').trimmed();
                p.exe = linkTarget(dir + "/exe");
                p.cgroupApp = Parse::appFromCgroup(readFile(dir + "/cgroup", 4096));
            }
        }
        p.ppid = st.ppid;
        p.threads = st.threads;
        p.comm = st.comm;
        p.group.clear();
        if (p.kernel) continue;
        // Compte lu une fois ; mémoire par statm (résidente moins partagée ≈ mémoire propre).
        if (fresh) p.uid = Parse::procStatus(readFile(dir + "/status", 8192)).uid;
        const auto statm = readFile(dir + "/statm", 256).split(' ');
        p.memory = qMax(0LL, statm.value(1).toLongLong() - statm.value(2).toLongLong()) * page;
        p.cpu = !fresh && dt > 0 ? qMax(0.0, double(st.ticks - p.ticks) / (dt * hz * ncpu) * 100) : 0;
        p.ticks = st.ticks;
        p.disk = 0;
        p.gpu = 0;
        p.vram = 0;
        if (p.uid != myUid) continue;   // io et fdinfo illisibles pour les autres comptes
        quint64 r = 0, w = 0;
        Parse::procIo(readFile(dir + "/io", 4096), &r, &w);
        if (!fresh && dt > 0 && r >= p.read && w >= p.written) p.disk = (r - p.read + w - p.written) / dt;
        p.read = r;
        p.written = w;
        // Clients DRM : liste des descripteurs revue toutes les 5 s (lecture coûteuse).
        if (fresh || tick - p.fdScan >= 5) {
            p.fdScan = tick;
            p.drmFds.clear();
            const QString fdDir = dir + "/fd";
            for (const QString &fd : listDir(QFile::encodeName(fdDir).constData()))
                if (linkTarget(fdDir + "/" + fd).startsWith("/dev/dri/")) p.drmFds << fd.toInt();
        }
        QHash<QString, double> mine;
        for (int fd : std::as_const(p.drmFds)) {
            const Parse::DrmClient c = Parse::fdinfo(readFile(dir + "/fdinfo/" + QString::number(fd), 8192));
            if (!c.valid || clientsSeen.contains(c.id)) continue;
            clientsSeen.insert(c.id);
            p.vram += c.vram;
            drmNext.insert(c.id, c.engines);
            const auto prev = drmPrev.constFind(c.id);
            if (prev == drmPrev.constEnd() || dt <= 0) continue;
            for (auto e = c.engines.constBegin(); e != c.engines.constEnd(); ++e) {
                const quint64 before = prev->value(e.key(), e.value());
                if (e.value() < before) continue;
                const double d = double(e.value() - before);
                for (const Engine &eng : std::as_const(engines))
                    if (eng.keys.contains(QString::fromLatin1(e.key()))) { mine[eng.label] += d; engineDelta[eng.label] += d; }
            }
        }
        for (double d : std::as_const(mine)) p.gpu = qMax(p.gpu, qMin(100.0, d / (dt * 1e9) * 100));
    }
    drmPrev = drmNext;
    for (auto it = procs.begin(); it != procs.end();) it = alive.contains(it.key()) ? std::next(it) : procs.erase(it);
    engineNow.clear();
    for (const Engine &eng : std::as_const(engines)) {
        const double v = dt > 0 ? qMin(100.0, engineDelta.value(eng.label) / (dt * 1e9) * 100) : 0;
        engineNow.insert(eng.label, v);
        engineHistory[eng.label].push(v / 100);
    }
    for (auto it = procs.begin(); it != procs.end(); ++it) resolveGroup(it.key(), 0);
}

void Sampler::sampleGpu(double) {
    if (gpuDevice.isEmpty()) return;
    gpuBusy = readNumber(gpuDevice + "/gpu_busy_percent", -1);
    // Comme le Gestionnaire des tâches : la carte est aussi occupée que son moteur le plus chargé
    // (gpu_busy_percent ne compte que le rendu 3D, pas la vidéo ni la copie).
    if (!engineNow.isEmpty()) gpuBusy = qMax(gpuBusy, *std::max_element(engineNow.constBegin(), engineNow.constEnd()));
    vramUsed = readNumber(gpuDevice + "/mem_info_vram_used");
    history["gpu"].push(gpuBusy < 0 ? 0 : gpuBusy / 100, vramTotal > 0 && vramUsed >= 0 ? double(vramUsed) / vramTotal : 0);
}

void Sampler::sampleDisks(double dt) {
    const auto stats = Parse::diskstats(readFile("/proc/diskstats"));
    for (Disk &d : disks) {
        const Parse::DiskStat s = stats.value(d.dev);
        if (d.hasLast && dt > 0) {
            d.readRate = (s.readSectors - d.last.readSectors) * 512.0 / dt;
            d.writeRate = (s.writeSectors - d.last.writeSectors) * 512.0 / dt;
            d.activity = qBound(0.0, (s.ioTicks - d.last.ioTicks) / (dt * 1000) * 100, 100.0);
            const double ios = double(s.ios - d.last.ios);
            d.response = ios > 0 ? (s.busyTicks - d.last.busyTicks) / ios : 0;
        }
        d.last = s;
        d.hasLast = true;
        history["disk:" + d.dev].push(d.readRate, d.writeRate);
    }
}

void Sampler::sampleNetworks(double dt) {
    for (Net &n : nets) {
        const QString sys = "/sys/class/net/" + n.iface + "/statistics/";
        const quint64 rx = quint64(readNumber(sys + "rx_bytes", 0)), tx = quint64(readNumber(sys + "tx_bytes", 0));
        if (n.hasLast && dt > 0 && rx >= n.rx && tx >= n.tx) {
            n.rxRate = (rx - n.rx) / dt;
            n.txRate = (tx - n.tx) / dt;
        }
        n.rx = rx;
        n.tx = tx;
        n.hasLast = true;
        history["net:" + n.iface].push(n.rxRate, n.txRate);
        // Wi-Fi : réseau, signal et débit par NetworkManager, toutes les 5 s.
        if (n.wireless && tick % 5 == 0) {
            n.ssid.clear();
            n.signal = -1;
            QDBusInterface nm("org.freedesktop.NetworkManager", "/org/freedesktop/NetworkManager",
                              "org.freedesktop.NetworkManager", QDBusConnection::systemBus());
            const QDBusReply<QDBusObjectPath> device = nm.call("GetDeviceByIpIface", n.iface);
            if (!device.isValid()) continue;
            QDBusInterface wifi("org.freedesktop.NetworkManager", device.value().path(),
                                "org.freedesktop.NetworkManager.Device.Wireless", QDBusConnection::systemBus());
            n.bitrate = wifi.property("Bitrate").toInt();
            const auto ap = wifi.property("ActiveAccessPoint").value<QDBusObjectPath>();
            if (ap.path().isEmpty() || ap.path() == "/") continue;
            QDBusInterface point("org.freedesktop.NetworkManager", ap.path(), "org.freedesktop.NetworkManager.AccessPoint",
                                 QDBusConnection::systemBus());
            n.ssid = QString::fromUtf8(point.property("Ssid").toByteArray());
            n.signal = point.property("Strength").toInt();
            n.frequency = point.property("Frequency").toInt();
        }
    }
}

// ---------------------------------------------------------------- publication

QVariantList Sampler::normalized(const QList<double> &values, double scale) const {
    QVariantList out;
    // Courbe toujours longue de 60 points : le début est vide tant que l'historique se remplit.
    for (int i = int(values.size()); i < Samples; ++i) out << -1.0;   // pas encore mesuré : non dessiné
    for (double v : values) out << (scale > 0 ? qBound(0.0, v / scale, 1.0) : 0.0);
    return out;
}

QVariantMap Sampler::cpuResource() const {
    QVariantList cores;
    for (double c : coreUsage) cores << c;
    const qint64 uptime = qint64(QString::fromLatin1(readFile("/proc/uptime", 64)).section(' ', 0, 0).toDouble());
    const bool hot = cpuTemp >= 90;
    return {{"key", "cpu"}, {"kind", "cpu"}, {"name", "Processeur"},
            {"sub", cpuModel.section(' ', 1)}, {"model", cpuModel},
            {"line", nbsp(Parse::percent(cpuUsage * 100)) + "  " + (cpuFreq > 0 ? nbsp(ghz(cpuFreq)) : QString())},
            {"curveLabel", "Utilisation"}, {"scale", "100 %"}, {"extra", "cores"}, {"cores", cores},
            {"values", normalized(history.value("cpu").a, 1)},
            {"live", QVariantList{QVariantList{"Utilisation", Parse::percent(cpuUsage * 100)},
                                  QVariantList{"Fréquence", cpuFreq > 0 ? ghz(cpuFreq) : "—"},
                                  QVariantList{"Température", celsius(cpuTemp), hot},
                                  QVariantList{"Processus", Parse::number(processCount, 0)},
                                  QVariantList{"Fils d'exécution", Parse::number(threadCount, 0)},
                                  QVariantList{"Allumé depuis", Parse::duration(uptime)}}},
            {"specs", cpuSpecs}};
}

QVariantMap Sampler::memoryResource() const {
    const double total = mem.value("MemTotal"), avail = mem.value("MemAvailable"), free = mem.value("MemFree");
    const double used = total - avail;
    const double cache = qMax(0.0, double(mem.value("Cached") + mem.value("SReclaimable") + mem.value("Buffers") - mem.value("Shmem")));
    const double swapTotal = mem.value("SwapTotal"), swapUsed = swapTotal - mem.value("SwapFree");
    // Taille installée (barrettes) si connue, sinon arrondi au Go supérieur de MemTotal.
    qint64 installed = 0;
    for (const auto &m : dmi.modules) installed += m.size;
    const QString totalText = Parse::bytes(installed ? double(installed) : std::ceil(total / (1 << 30)) * (1 << 30));
    const QString type = dmi.modules.isEmpty() ? QString() : dmi.modules.first().type;
    QVariantList specs;
    auto spec = [&](const QString &label, const QString &value) {
        if (!value.isEmpty()) specs << label << value;
    };
    if (!dmi.modules.isEmpty()) {
        const auto &m = dmi.modules.first();
        spec("Type", m.type);
        spec("Vitesse", m.speed);
        spec("Emplacements", QString("%1 sur %2 utilisés").arg(dmi.modules.size()).arg(dmi.slotCount));
        bool same = true;
        for (const auto &o : dmi.modules) same &= o.size == m.size && o.part == m.part;
        spec("Barrettes", same ? QString("%1 × %2").arg(dmi.modules.size()).arg(Parse::bytes(m.size)) + (m.maker.isEmpty() ? QString() : " " + shortVendor(m.maker)) : QString());
        spec("Référence", m.part);
        spec("Format", m.form);
        spec("Capacité maximale", QString(dmi.maxCapacity).replace("GB", "Go").replace("TB", "To"));
    }
    if (swapTotal > 0) spec("Échange", Parse::bytes(swapTotal));
    else spec("Échange", "aucun");
    return {{"key", "memory"}, {"kind", "mem"}, {"name", "Mémoire"},
            {"sub", type.isEmpty() ? totalText : type + " · " + totalText}, {"model", type.isEmpty() ? totalText : totalText + " " + type},
            {"line", nbsp(Parse::bytes(used)) + " / " + nbsp(totalText) + " (" + nbsp(Parse::percent(total > 0 ? used / total * 100 : 0)) + ")"},
            {"curveLabel", "Utilisation"}, {"scale", totalText}, {"extra", "mem"},
            {"values", normalized(history.value("memory").a, 1)},
            {"parts", QVariantList{QVariantList{"Applications " + Parse::bytes(used), total > 0 ? used / total : 0, "main"},
                                   QVariantList{"Cache " + Parse::bytes(cache) + " (libérable)", total > 0 ? qMin(cache, avail - free) / total : 0, "soft"},
                                   QVariantList{"Libre " + Parse::bytes(free), total > 0 ? free / total : 0, "none"}}},
            {"live", QVariantList{QVariantList{"Utilisée", Parse::bytes(used)}, QVariantList{"Disponible", Parse::bytes(avail)},
                                  QVariantList{"Cache", Parse::bytes(cache)},
                                  QVariantList{"Échange utilisé", swapTotal > 0 ? Parse::bytes(swapUsed) + " / " + Parse::bytes(swapTotal) : "—",
                                               swapTotal > 0 && swapUsed / swapTotal > 0.5},
                                  QVariantList{"Mémoire partagée", Parse::bytes(mem.value("Shmem"))},
                                  QVariantList{"Tampons", Parse::bytes(mem.value("Buffers"))}}},
            {"specs", specs}};
}

QVariantMap Sampler::gpuResource() const {
    auto value = [&](const QString &file, double div) { return gpuHwmon.isEmpty() ? -1.0 : readNumber(gpuHwmon + "/" + file, -1) / div; };
    const double edge = value("temp1_input", 1000), junction = value("temp2_input", 1000), memTemp = value("temp3_input", 1000);
    const double fan = value("fan1_input", 1);
    double power = value("power1_average", 1e6);
    if (power < 0) power = value("power1_input", 1e6);
    const double cap = value("power1_cap", 1e6);
    const double sclk = value("freq1_input", 1e6), mclk = value("freq2_input", 1e6);
    double sclkMax = gpuMaxClock;
    const auto levels = QString::fromUtf8(readFile(gpuDevice + "/pp_dpm_sclk")).split('\n', Qt::SkipEmptyParts);
    for (const QString &l : levels) sclkMax = qMax(sclkMax, l.section(' ', 1, 1).remove("Mhz", Qt::CaseInsensitive).toDouble());

    QVariantList engineList;
    for (const Engine &e : engines)
        engineList << QVariantMap{{"label", e.label}, {"value", Parse::percent(engineNow.value(e.label))}, {"values", normalized(engineHistory.value(e.label).a, 1)}};
    const QString vram = vramTotal > 0 && vramUsed >= 0 ? Parse::bytes(vramUsed) + " / " + Parse::bytes(vramTotal) : "—";
    QVariantList specs;
    auto spec = [&](const QString &label, const QString &v) {
        if (!v.isEmpty()) specs << label << v;
    };
    // 0 MHz : carte en veille profonde (GFXOFF).
    if (sclk >= 0) spec("Fréquence graphique", (sclk > 0 ? mhz(sclk) : QString("au repos")) + (sclkMax > 0 ? " (max. " + Parse::number(sclkMax, 0) + QChar(0xA0) + "MHz)" : QString()));
    if (mclk >= 0) spec("Fréquence mémoire", mhz(mclk));
    if (vramTotal > 0) spec("Mémoire", Parse::bytes(vramTotal) + (gpuMemoryType.isEmpty() ? QString() : " " + gpuMemoryType));
    spec("Bus", pcieLink(gpuDevice));
    spec("Pilote", gpuDriver.isEmpty() ? QString() : gpuDriver + " (noyau " + QSysInfo::kernelVersion().section('.', 0, 1) + ")");
    spec("Mesa", mesaVersion);
    spec("OpenGL", glVersion);
    const bool hot = junction >= 100 || edge >= 90;
    QVariantList live{QVariantList{"Utilisation", gpuBusy < 0 ? "—" : Parse::percent(gpuBusy)}, QVariantList{"Mémoire vidéo", vram},
                      QVariantList{"Température", celsius(edge), edge >= 90}, QVariantList{junction >= 0 ? "Point chaud" : "Mémoire", junction >= 0 ? celsius(junction) : celsius(memTemp), junction >= 100},
                      QVariantList{"Ventilateur", fan < 0 ? "—" : fan == 0 ? "arrêté" : Parse::number(fan, 0) + QChar(0xA0) + "tr/min"},
                      QVariantList{"Consommation", power < 0 ? "—" : Parse::number(power, 0) + (cap > 0 ? " / " + Parse::number(cap, 0) : QString()) + QChar(0xA0) + "W"}};
    QString name = gpuName.isEmpty() ? "Carte graphique" : gpuName;
    return {{"key", "gpu"}, {"kind", "gpu"}, {"name", "Carte graphique"}, {"sub", QString(name).remove(QRegularExpression("^(AMD|NVIDIA|Intel\\(R\\)|Intel) "))},
            {"model", name}, {"line", (gpuBusy < 0 ? QString("—") : nbsp(Parse::percent(gpuBusy))) + (edge >= 0 ? "  " + nbsp(celsius(edge)) : QString())},
            {"extra", engines.size() > 1 ? "engines" : ""}, {"engines", engineList}, {"curveLabel", "Utilisation"}, {"scale", "100 %"},
            {"values", normalized(history.value("gpu").a, 1)}, {"values2", normalized(history.value("gpu").b, 1)},
            {"legend", QVariantList{"Utilisation", "Mémoire vidéo"}},
            {"parts", vramTotal > 0 && vramUsed >= 0 ? QVariantList{QVariantList{"Mémoire vidéo " + Parse::bytes(vramUsed), double(vramUsed) / vramTotal, "main"},
                                                                     QVariantList{"Libre " + Parse::bytes(vramTotal - vramUsed), 1 - double(vramUsed) / vramTotal, "none"}}
                                                      : QVariantList{}},
            {"live", live}, {"specs", specs}, {"hot", hot}};
}

QVariantMap Sampler::diskResource(const Disk &d) const {
    const History h = history.value("disk:" + d.dev);
    double peak = 0;
    for (double v : h.a) peak = qMax(peak, v);
    for (double v : h.b) peak = qMax(peak, v);
    const double scale = Parse::niceCeiling(qMax(peak, 1e6));
    // Espace : systèmes de fichiers montés (sans doublons de sous-volumes btrfs).
    double fsTotal = 0, fsFree = 0;
    QSet<QString> seen;
    for (const QString &m : d.mountPoints) {
        struct statvfs s {};
        if (statvfs(QFile::encodeName(m).constData(), &s) != 0) continue;
        // Par partition : f_fsid diffère d'un sous-volume btrfs à l'autre, l'espace serait compté plusieurs fois.
        const QString id = QString::fromUtf8(QStorageInfo(m).device());
        if (seen.contains(id)) continue;
        seen.insert(id);
        fsTotal += double(s.f_blocks) * s.f_frsize;
        fsFree += double(s.f_bavail) * s.f_frsize;
    }
    const bool mounted = fsTotal > 0;
    double temp = diskTemp.value(d.dev, -1);
    if (temp < 0 && d.smart.temperature > 0) temp = d.smart.temperature;
    const double limit = d.tempLimit > 0 ? d.tempLimit : d.kind == "SSD NVMe" ? 80 : 60;
    const bool hot = temp >= limit - 10;
    QVariantList specs;
    auto spec = [&](const QString &label, const QString &v) {
        if (!v.isEmpty()) specs << label << v;
    };
    spec("Type", d.kind + (d.link.isEmpty() ? QString() : " (" + d.link + ")"));
    spec("Capacité", Parse::size(d.capacity));
    spec("Modèle", d.model);
    if (mounted) spec("Utilisé", Parse::size(fsTotal - fsFree) + " (" + Parse::percent((fsTotal - fsFree) / fsTotal * 100) + ")");
    spec("Système de fichiers", d.fstype);
    spec("Contient", d.mounts.isEmpty() ? "non monté" : d.mounts);
    if (d.smart.valid) spec("Santé", d.smart.passed ? "bonne" : "défaillante");
    if (d.smart.used >= 0) spec("Usure", Parse::percent(d.smart.used));
    if (d.smart.hours >= 0) spec("Heures d'utilisation", Parse::number(d.smart.hours, 0) + QChar(0xA0) + "h");
    if (temp >= 0) spec("Limite de température", celsius(limit));
    QString line = mounted ? "Lecture " + nbsp(Parse::rate(d.readRate)) : nbsp(Parse::rate(d.readRate)) + "  (non monté)";
    return {{"key", "disk:" + d.dev}, {"kind", "disk"}, {"name", d.name}, {"sub", d.kind + " · " + Parse::size(d.capacity)},
            {"model", d.model.isEmpty() ? Parse::size(d.capacity) : d.model}, {"line", line},
            {"curveLabel", "Débit"}, {"scale", Parse::rate(scale)}, {"extra", ""}, {"legend", QVariantList{"Lecture", "Écriture"}},
            {"values", normalized(h.a, scale)}, {"values2", normalized(h.b, scale)},
            {"live", QVariantList{QVariantList{"Activité", Parse::percent(d.activity)},
                                  QVariantList{"Temps de réponse", d.response > 0 ? Parse::number(d.response, d.response < 10 ? 1 : 0) + QChar(0xA0) + "ms" : "—"},
                                  QVariantList{"Température", celsius(temp), hot},
                                  QVariantList{"Lecture", Parse::rate(d.readRate)}, QVariantList{"Écriture", Parse::rate(d.writeRate)},
                                  QVariantList{"Espace libre", mounted ? Parse::size(fsFree) : "—"}}},
            {"specs", specs}, {"hot", hot}};
}

QVariantMap Sampler::netResource(const Net &n) const {
    const History h = history.value("net:" + n.iface);
    double peak = 0;
    for (double v : h.a) peak = qMax(peak, v);
    for (double v : h.b) peak = qMax(peak, v);
    const double scale = Parse::niceCeiling(qMax(peak, 1e5));
    const QString sys = "/sys/class/net/" + n.iface;
    const bool up = readLine(sys + "/operstate") == "up";
    const qint64 speed = up ? readNumber(sys + "/speed", -1) : -1;
    const QString linkText = n.wireless ? (n.bitrate > 0 ? Parse::number(n.bitrate / 1000.0, 0) + QChar(0xA0) + "Mbit/s" : QString())
                           : speed >= 1000 ? Parse::number(speed / 1000.0, speed % 1000 ? 1 : 0) + QChar(0xA0) + "Gbit/s"
                           : speed > 0 ? QString::number(speed) + QChar(0xA0) + "Mbit/s" : QString();
    // Adresses, passerelle, DNS.
    QString ipv4, ipv6, ipv6Local;
    for (const QNetworkAddressEntry &e : QNetworkInterface::interfaceFromName(n.iface).addressEntries()) {
        const QHostAddress a = e.ip();
        if (a.protocol() == QAbstractSocket::IPv4Protocol && ipv4.isEmpty()) ipv4 = a.toString();
        else if (a.protocol() == QAbstractSocket::IPv6Protocol) {
            if (a.isLinkLocal()) { if (ipv6Local.isEmpty()) ipv6Local = a.toString().section('%', 0, 0); }
            else if (ipv6.isEmpty()) ipv6 = a.toString();
        }
    }
    QString gateway;
    bool defaultRoute = false;
    for (const QByteArray &line : readFile("/proc/net/route").split('\n').mid(1)) {
        const auto f = line.simplified().split(' ');
        if (f.size() < 3 || QString::fromUtf8(f[0]) != n.iface || f[1] != "00000000") continue;
        defaultRoute = true;
        const quint32 g = f[2].toUInt(nullptr, 16);
        gateway = QHostAddress(qFromBigEndian(g)).toString();
    }
    QStringList dns;
    for (const QByteArray &line : readFile("/etc/resolv.conf").split('\n'))
        if (line.startsWith("nameserver ")) dns << QString::fromUtf8(line.mid(11).trimmed());

    QVariantList specs;
    auto spec = [&](const QString &label, const QString &v) {
        if (!v.isEmpty()) specs << label << v;
    };
    spec("Interface", n.iface);
    spec("Adaptateur", n.model);
    if (n.wireless) {
        spec("Réseau", n.ssid);
        if (n.frequency > 0) spec("Bande", n.frequency >= 5925 ? "6 GHz" : n.frequency >= 4900 ? "5 GHz" : "2,4 GHz");
    }
    spec("Adresse IPv4", ipv4);
    spec("Passerelle", gateway);
    spec("Adresse IPv6", ipv6.isEmpty() ? ipv6Local : ipv6);
    if (up) spec("DNS", dns.mid(0, 2).join(", "));
    if (!n.wireless && up) {
        const QString duplex = readLine(sys + "/duplex");
        spec("Duplex", duplex == "full" ? "intégral" : duplex == "half" ? "semi" : QString());
    }
    spec("Route par défaut", defaultRoute ? "oui" : "non");
    const QString state = up ? QString() : n.wireless ? "Déconnecté" : "Câble débranché";
    QVariantList live{QVariantList{"Réception", up ? Parse::rate(n.rxRate) : "—"}, QVariantList{"Envoi", up ? Parse::rate(n.txRate) : "—"},
                      QVariantList{"Reçu depuis l'allumage", Parse::size(double(n.rx))}, QVariantList{"Envoyé", Parse::size(double(n.tx))},
                      QVariantList{"Liaison", linkText.isEmpty() ? "—" : linkText},
                      n.wireless ? QVariantList{"Signal", n.signal >= 0 ? Parse::percent(n.signal) : "—"}
                                 : QVariantList{"Connexions TCP", Parse::number(connections, 0)}};
    QString sub = n.wireless ? (n.ssid.isEmpty() ? "Wi-Fi" : "Wi-Fi · " + n.ssid) : (linkText.isEmpty() ? "Filaire" : "Filaire · " + linkText);
    return {{"key", "net:" + n.iface}, {"kind", "net"}, {"name", n.name}, {"sub", sub}, {"model", n.model},
            {"line", up ? "↓ " + nbsp(Parse::rate(n.rxRate)) + "  ↑ " + nbsp(Parse::rate(n.txRate)) : state},
            {"curveLabel", "Débit"}, {"scale", Parse::rate(scale)}, {"extra", ""}, {"legend", QVariantList{"Réception", "Envoi"}},
            {"values", normalized(h.a, scale)}, {"values2", normalized(h.b, scale)}, {"live", live}, {"specs", specs}};
}

QString Sampler::processCategory(const Proc &p) const {
    static const QSet<QString> desktop{"kwin_wayland", "Xwayland", "sora-probe", "sora-session", "sora-greeter", "kwin_wayland_wr",
                                       "mako", "xdg-desktop-por", "lxqt-policykit-", "at-spi-bus-laun", "at-spi2-registr", "kglobalacceld"};
    static const QSet<QString> sound{"pipewire", "pipewire-pulse", "wireplumber", "pulseaudio"};
    if (p.group.startsWith("app:")) {
        const auto app = appsById.value(p.group.mid(4));
        return app.name.isEmpty() ? p.group.mid(4) : app.name;
    }
    if (desktop.contains(p.comm) || p.comm.startsWith("sora-") || p.comm.startsWith("xdg-")) return "Bureau Sora";
    if (sound.contains(p.comm)) return "Son";
    if (p.uid == 0) return "Service système";
    if (p.uid != myUid) return "Service";
    return "Session";
}

void Sampler::publishApps() {
    struct Row {
        QString key, name, icon;
        double cpu = 0, gpu = 0, disk = 0;
        qint64 memory = 0;
        int count = 0;
        bool system = false;
    };
    QHash<QString, Row> rows;
    QSet<QString> self;   // application de Myaku lui-même : pas de fermeture forcée d'ici
    snap.targets.clear();
    const double totalMem = mem.value("MemTotal");
    for (const Proc &p : std::as_const(procs)) {
        if (p.kernel) continue;
        const bool sys = !p.group.startsWith("app:");
        const QString key = sys ? "system" : p.group;
        Row &r = rows[key];
        if (r.key.isEmpty()) {
            r.key = key;
            r.system = sys;
            if (sys) r.name = "Système";
            else {
                const App app = appsById.value(p.group.mid(4));
                r.name = app.name.isEmpty() ? p.group.mid(4).section('.', -1) : app.name;
                r.icon = app.icon;
            }
        }
        r.cpu += p.cpu;
        r.memory += p.memory;
        r.gpu = qMin(100.0, r.gpu + p.gpu);
        r.disk += p.disk;
        ++r.count;
        if (p.uid == myUid && p.pid != getpid()) snap.targets[key] << qMakePair(p.pid, p.start);
        if (p.pid == getpid()) self.insert(key);
    }
    QList<Row> list = rows.values();
    const QString filter = appFilter.toLower();
    QList<QVariantMap> out;
    auto num = [&](const Row &r) -> double {
        return appKey == "memory" ? double(r.memory) : appKey == "gpu" ? r.gpu : appKey == "disk" ? r.disk : r.cpu;
    };
    std::sort(list.begin(), list.end(), [&](const Row &a, const Row &b) {
        if (appKey == "name") return a.name.localeAwareCompare(b.name) < 0;
        const double x = num(a), y = num(b);
        if (x != y) return x > y;
        return a.name.localeAwareCompare(b.name) < 0;
    });
    snap.top.clear();
    double best = -1;
    for (const Row &r : std::as_const(list)) {
        if (r.system) continue;
        const double score = r.cpu + (totalMem > 0 ? r.memory / totalMem * 100 : 0) * 0.5 + r.gpu * 0.5;
        // Seulement une consommation qui compte : 5 % du processeur, 10 % de la mémoire ou de la carte.
        const bool notable = r.cpu >= 5 || (totalMem > 0 && r.memory / totalMem >= 0.1) || r.gpu >= 10;
        if (notable && score > best) {
            best = score;
            snap.top = {{"key", r.key}, {"name", r.name}, {"icon", r.icon}, {"cpu", Parse::percent(r.cpu)}, {"memory", Parse::bytes(r.memory)}};
        }
    }
    // Système toujours en dernier (repliée), quel que soit le tri.
    std::stable_partition(list.begin(), list.end(), [](const Row &r) { return !r.system; });
    for (const Row &r : std::as_const(list)) {
        if (!filter.isEmpty() && !r.name.toLower().contains(filter)) continue;
        out << QVariantMap{{"key", r.key}, {"name", r.name}, {"icon", r.icon}, {"system", r.system},
                           {"sub", r.system ? QString("Bureau Sora, services et noyau · %1 processus").arg(r.count)
                                            : r.count > 1 ? QString("%1 processus").arg(r.count) : QString("1 processus")},
                           {"cpu", r.cpu}, {"cpuText", Parse::percent(r.cpu)},
                           {"memory", double(r.memory)}, {"memoryText", Parse::bytes(r.memory)},
                           {"gpu", r.gpu}, {"gpuText", gpuDevice.isEmpty() ? "—" : Parse::percent(r.gpu)},
                           {"disk", r.disk}, {"diskText", r.disk < 1000 ? QString("—") : Parse::rate(r.disk)}, {"mine", !r.system && !self.contains(r.key)}};
    }
    snap.apps = out;
}

void Sampler::publishProcesses() {
    QList<const Proc *> list;
    const QString filter = procFilter.toLower();
    QHash<const Proc *, QString> app;
    for (const Proc &p : std::as_const(procs)) {
        if (p.kernel) continue;
        const QString category = processCategory(p);
        if (!filter.isEmpty() && !p.comm.toLower().contains(filter) && !category.toLower().contains(filter)
            && QString::number(p.pid) != filter) continue;
        app.insert(&p, category);
        list << &p;
    }
    auto name = [](const Proc *p) {
        // comm est tronqué à 15 caractères : nom de l'exécutable si plus complet.
        const QString exe = QFileInfo(p->exe).fileName();
        return p->comm.size() == 15 && exe.startsWith(p->comm) ? exe : p->comm;
    };
    auto num = [&](const Proc *p) -> double {
        return procKey == "cpu" ? p->cpu : procKey == "gpu" ? p->gpu : procKey == "disk" ? p->disk : procKey == "pid" ? -p->pid : double(p->memory);
    };
    std::sort(list.begin(), list.end(), [&](const Proc *a, const Proc *b) {
        if (procKey == "name") return name(a).localeAwareCompare(name(b)) < 0;
        if (procKey == "user") return userName(a->uid) < userName(b->uid);
        const double x = num(a), y = num(b);
        if (x != y) return x > y;
        return a->pid < b->pid;
    });
    QList<QVariantMap> out;
    for (const Proc *p : std::as_const(list))
        out << QVariantMap{{"key", QString::number(p->pid)}, {"pid", p->pid}, {"name", name(p)}, {"app", app.value(p)},
                           {"user", userName(p->uid)}, {"mine", p->uid == myUid}, {"locked", vital(p->comm) || p->pid == getpid()},
                           {"cpu", p->cpu}, {"cpuText", Parse::number(p->cpu, 1) + QChar(0xA0) + "%"},
                           {"memory", double(p->memory)}, {"memoryText", Parse::bytes(p->memory)},
                           {"gpu", p->gpu}, {"gpuText", p->gpu > 0 ? Parse::percent(p->gpu) : QString("—")},
                           {"disk", p->disk}, {"diskText", p->disk < 1000 ? QString("—") : Parse::rate(p->disk)}};
    snap.processes = out;
}

void Sampler::publish() {
    publishApps();
    publishProcesses();
    // Lectures lentes (connexions TCP, température des disques) toutes les 5 s.
    if (tick % 5 == 1) {
        // Connexions TCP ouvertes (« TCP: inuse N ») : /proc/net/tcp ferait parcourir au noyau toute sa table.
        connections = 0;
        for (const char *file : {"/proc/net/sockstat", "/proc/net/sockstat6"})
            for (const QByteArray &line : readFile(file, 4096).split('\n'))
                if (line.startsWith("TCP: ") || line.startsWith("TCP6: ")) connections += line.split(' ').value(2).toInt();
        for (const Disk &d : std::as_const(disks))
            diskTemp.insert(d.dev, d.tempPath.isEmpty() ? -1 : readNumber(d.tempPath, -1000) / 1000.0);
    }
    QVariantList list{cpuResource(), memoryResource()};
    if (!gpuDevice.isEmpty()) list << gpuResource();
    for (const Disk &d : std::as_const(disks)) list << diskResource(d);
    for (const Net &n : std::as_const(nets)) list << netResource(n);
    snap.resources = list;
}

// ---------------------------------------------------------------- actions

namespace {
// SIGTERM, puis SIGKILL après 2 s pour ceux qui restent (même processus : même date de départ).
void terminate(const QList<QPair<int, quint64>> &targets) {
    for (const auto &t : targets) kill(t.first, SIGTERM);
    QTimer::singleShot(2000, [targets] {
        for (const auto &t : targets) {
            Parse::ProcStat st;
            if (Parse::procStat(readFile(QString("/proc/%1/stat").arg(t.first), 4096), &st) && st.start == t.second && st.state != 'Z')
                kill(t.first, SIGKILL);
        }
    });
}
}

QString Monitor::endApp(const QString &key) {
    if (key == "system") return "Le système ne peut pas être fermé d'ici.";
    const auto targets = current.targets.value(key);
    if (targets.isEmpty()) return "Cette application n'a plus de processus à arrêter.";
    terminate(targets);
    return {};
}

QString Monitor::endProcess(int pid) {
    Parse::ProcStat st;
    if (!Parse::procStat(readFile(QString("/proc/%1/stat").arg(pid), 4096), &st)) return "Ce processus est déjà terminé.";
    const auto status = Parse::procStatus(readFile(QString("/proc/%1/status").arg(pid), 8192));
    if (status.uid != getuid()) return "Ce processus appartient à un autre compte : il ne peut pas être arrêté d'ici.";
    if (pid == getpid()) return "Myaku ne peut pas s'arrêter lui-même d'ici.";
    if (vital(st.comm)) return "Ce processus fait partie du bureau Sora : l'arrêter fermerait la session.";
    terminate({qMakePair(pid, st.start)});
    return {};
}

QVariantMap Monitor::details(int pid) const {
    const QString dir = QString("/proc/%1").arg(pid);
    Parse::ProcStat st;
    if (!Parse::procStat(readFile(dir + "/stat", 4096), &st)) return {};
    const auto status = Parse::procStatus(readFile(dir + "/status", 8192));
    Parse::ProcStat parent;
    Parse::procStat(readFile(QString("/proc/%1/stat").arg(st.ppid), 4096), &parent);
    qint64 boot = 0;
    for (const QByteArray &line : readFile("/proc/stat").split('\n'))
        if (line.startsWith("btime ")) boot = line.mid(6).toLongLong();
    const QDateTime started = QDateTime::fromSecsSinceEpoch(boot + qint64(st.start / quint64(sysconf(_SC_CLK_TCK))));
    QString cgroup;
    for (const QByteArray &line : readFile(dir + "/cgroup", 4096).split('\n'))
        if (line.startsWith("0::")) cgroup = QString::fromUtf8(line.mid(3));
    const QString command = QString::fromUtf8(readFile(dir + "/cmdline", 8192)).replace(QChar(0), ' ').trimmed();
    const QString exe = QFileInfo(dir + "/exe").symLinkTarget();
    QString app;
    for (int i = 0; i < procRows.count(); ++i)
        if (procRows.get(i).value("pid").toInt() == pid) app = procRows.get(i).value("app").toString();
    return {{"pid", pid}, {"name", st.comm}, {"app", app.isEmpty() ? "—" : app}, {"user", userName(status.uid)},
            {"parent", st.ppid > 0 ? QString("%1 (%2)").arg(parent.comm.isEmpty() ? "?" : parent.comm).arg(st.ppid) : QString("—")},
            {"command", command.isEmpty() ? "—" : command}, {"exe", exe.isEmpty() ? "—" : exe},
            {"started", QLocale(QLocale::French).toString(started, "d MMMM yyyy 'à' HH:mm:ss")},
            {"threads", st.threads}, {"memory", Parse::bytes(status.rssAnon)}, {"cgroup", cgroup.isEmpty() ? "—" : cgroup}};
}

// ---------------------------------------------------------------- objet QML

Monitor::Monitor(QObject *parent)
    : QObject(parent),
      appRows({"key", "name", "icon", "sub", "system", "cpu", "cpuText", "memory", "memoryText", "gpu", "gpuText", "disk", "diskText", "mine"}, "key"),
      procRows({"key", "pid", "name", "app", "user", "mine", "locked", "cpu", "cpuText", "memory", "memoryText", "gpu", "gpuText", "disk", "diskText"}, "key") {
    QPointer<Monitor> self(this);
    sampler = std::make_unique<Sampler>([this, self](std::shared_ptr<Snapshot> s) {
        if (QThread::currentThread() == thread()) { apply(*s); return; }
        QMetaObject::invokeMethod(this, [self, s] { if (self) self->apply(*s); }, Qt::QueuedConnection);
    });
}

Monitor::~Monitor() {
    if (worker.isRunning()) {
        QMetaObject::invokeMethod(sampler.get(), [this] { sampler->moveToThread(QCoreApplication::instance()->thread()); }, Qt::BlockingQueuedConnection);
        worker.quit();
        worker.wait();
    }
}

void Monitor::setGl(const QString &renderer, const QString &version) {
    run([this, renderer, version] { sampler->setGl(renderer, version); });
}

void Monitor::start(int intervalMs) {
    sampler->sample();   // premier relevé tout de suite, pour une fenêtre déjà remplie
    sampler->moveToThread(&worker);
    worker.setObjectName("myaku-relevé");
    worker.start();
    QMetaObject::invokeMethod(sampler.get(), [this, intervalMs] { sampler->start(intervalMs); }, Qt::QueuedConnection);
}

void Monitor::sample() { run([this] { sampler->sample(); }); }

void Monitor::apply(const Snapshot &s) {
    current = s;
    appRows.setRows(s.apps);
    procRows.setRows(s.processes);
    emit updated();
}

void Monitor::sortApps(const QString &key) {
    appKey = key;
    emit sortChanged();
    run([this, key] { sampler->sortApps(key); });
}
void Monitor::sortProcesses(const QString &key) {
    procKey = key;
    emit sortChanged();
    run([this, key] { sampler->sortProcesses(key); });
}
void Monitor::setAppFilter(const QString &text) { run([this, text] { sampler->setAppFilter(text); }); }
void Monitor::setProcessFilter(const QString &text) { run([this, text] { sampler->setProcessFilter(text); }); }
