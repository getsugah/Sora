#include "parse.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <cmath>

namespace Parse {

QList<CpuTimes> stat(const QByteArray &text) {
    QList<CpuTimes> out;
    for (const QByteArray &line : text.split('\n')) {
        if (!line.startsWith("cpu")) continue;
        const auto fields = line.simplified().split(' ');
        if (fields.size() < 5) continue;
        CpuTimes t;
        // user nice system idle iowait irq softirq steal (guest déjà compté dans user)
        for (int i = 1; i < fields.size() && i <= 8; ++i) t.total += fields[i].toULongLong();
        t.idle = fields[4].toULongLong() + (fields.size() > 5 ? fields[5].toULongLong() : 0);
        out.append(t);
    }
    return out;
}

QHash<QByteArray, qint64> meminfo(const QByteArray &text) {
    QHash<QByteArray, qint64> out;
    for (const QByteArray &line : text.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon < 0) continue;
        const auto value = line.mid(colon + 1).simplified().split(' ');
        qint64 v = value.value(0).toLongLong();
        if (value.value(1) == "kB") v *= 1024;
        out.insert(line.left(colon), v);
    }
    return out;
}

bool procStat(const QByteArray &text, ProcStat *out) {
    const int open = text.indexOf('('), close = text.lastIndexOf(')');
    if (open < 0 || close < open) return false;
    out->comm = QString::fromUtf8(text.mid(open + 1, close - open - 1));
    const auto f = text.mid(close + 2).split(' ');
    // Après le nom : state(0) ppid(1) … utime(11) stime(12) … num_threads(17) … starttime(19)
    if (f.size() < 20) return false;
    out->state = f[0].isEmpty() ? '?' : f[0][0];
    out->ppid = f[1].toInt();
    out->ticks = f[11].toULongLong() + f[12].toULongLong();
    out->threads = f[17].toInt();
    out->start = f[19].toULongLong();
    return true;
}

ProcStatus procStatus(const QByteArray &text) {
    ProcStatus s;
    for (const QByteArray &line : text.split('\n')) {
        if (line.startsWith("Uid:")) s.uid = line.mid(4).simplified().split(' ').value(0).toUInt();
        else if (line.startsWith("RssAnon:")) s.rssAnon = line.mid(8).simplified().split(' ').value(0).toLongLong() * 1024;
    }
    return s;
}

void procIo(const QByteArray &text, quint64 *read, quint64 *written) {
    *read = *written = 0;
    for (const QByteArray &line : text.split('\n')) {
        if (line.startsWith("read_bytes:")) *read = line.mid(11).trimmed().toULongLong();
        else if (line.startsWith("write_bytes:")) *written = line.mid(12).trimmed().toULongLong();
    }
}

namespace {
QString unescapeUnit(const QString &s) {
    QString out;
    for (int i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 3 < s.size() && s[i + 1] == 'x') {
            bool ok = false;
            const int c = s.mid(i + 2, 2).toInt(&ok, 16);
            if (ok) { out += QChar(c); i += 3; continue; }
        }
        out += s[i];
    }
    return out;
}
}

QString appFromCgroup(const QByteArray &cgroupFile) {
    // Ligne cgroup v2 : « 0::/user.slice/…/app.slice/app-sora-org.sora.Hako-1234.scope »
    QString path;
    for (const QByteArray &line : cgroupFile.split('\n'))
        if (line.startsWith("0::")) path = QString::fromUtf8(line.mid(3));
    const QStringList parts = path.split('/', Qt::SkipEmptyParts);
    // Le dernier composant app-… (un service peut avoir des sous-groupes).
    QString unit;
    for (const QString &p : parts)
        if (p.startsWith("app-") && (p.endsWith(".scope") || p.endsWith(".service"))) unit = p;
    // Programmes lancés à l'ouverture de session (app-nom@autostart.service) : fond, pas application.
    if (unit.isEmpty() || unit.contains("@autostart.")) return {};
    const bool scope = unit.endsWith(".scope");
    QString body = unit.mid(4, unit.size() - 4 - (scope ? 6 : 8));
    if (const int at = body.indexOf('@'); at >= 0) body = body.left(at);
    else if (scope) {
        const int dash = body.lastIndexOf('-');
        if (dash > 0) body = body.left(dash);
    }
    static const QStringList launchers{"sora", "gnome", "kde", "flatpak", "plasma", "dbus", "xdg", "systemd"};
    for (const QString &l : launchers)
        if (body.startsWith(l + '-')) { body = body.mid(l.size() + 1); break; }
    body = unescapeUnit(body);
    if (body.endsWith(".desktop")) body.chop(8);
    return body;
}

DrmClient fdinfo(const QByteArray &text) {
    DrmClient c;
    for (const QByteArray &line : text.split('\n')) {
        if (!line.startsWith("drm-")) continue;
        const int colon = line.indexOf(':');
        if (colon < 0) continue;
        const QByteArray key = line.mid(4, colon - 4);
        const auto value = line.mid(colon + 1).simplified().split(' ');
        if (key == "driver") c.driver = value.value(0);
        else if (key == "client-id") { c.id = value.value(0).toULongLong(); c.valid = true; }
        else if (key.startsWith("engine-") && !key.startsWith("engine-capacity")) {
            c.engines.insert(key.mid(7), value.value(0).toULongLong());
        } else if (key == "memory-vram" || key == "resident-vram0" || key == "total-vram0") {
            qint64 v = value.value(0).toLongLong();
            const QByteArray unit = value.value(1);
            if (unit == "KiB") v *= 1024;
            else if (unit == "MiB") v *= 1024 * 1024;
            if (key == "memory-vram" || c.vram == 0) c.vram = v;
        }
    }
    return c;
}

QHash<QString, DiskStat> diskstats(const QByteArray &text) {
    QHash<QString, DiskStat> out;
    for (const QByteArray &line : text.split('\n')) {
        const auto f = line.simplified().split(' ');
        // maj min nom lectures fusions secteurs ms écritures fusions secteurs ms en_cours ms_io ms_pondérées
        if (f.size() < 14) continue;
        DiskStat d;
        d.readSectors = f[5].toULongLong();
        d.writeSectors = f[9].toULongLong();
        d.ios = f[3].toULongLong() + f[7].toULongLong();
        d.busyTicks = f[6].toULongLong() + f[10].toULongLong();
        d.ioTicks = f[12].toULongLong();
        out.insert(QString::fromLatin1(f[2]), d);
    }
    return out;
}

Dmi dmi(const QByteArray &text) {
    Dmi d;
    enum { None, Processor, Array, Device } section = None;
    MemoryModule module;
    bool present = false;
    auto flush = [&] {
        if (section == Device && present) d.modules.append(module);
        module = {};
        present = false;
    };
    for (const QByteArray &raw : text.split('\n')) {
        const QString line = QString::fromUtf8(raw);
        if (line.startsWith("Handle ")) { flush(); section = None; continue; }
        const QString t = line.trimmed();
        if (t == "Processor Information") { section = Processor; continue; }
        if (t == "Physical Memory Array") { section = Array; continue; }
        if (t == "Memory Device") { section = Device; ++d.slotCount; continue; }
        const int colon = t.indexOf(':');
        if (colon < 0) continue;
        const QString key = t.left(colon), value = t.mid(colon + 1).trimmed();
        if (section == Processor) {
            if (key == "Socket Designation") d.socket = value;
            else if (key == "Current Speed" && value.endsWith("MHz")) d.baseSpeed = value;
        } else if (section == Array) {
            if (key == "Maximum Capacity") d.maxCapacity = value;
        } else if (section == Device) {
            if (key == "Size") {
                const auto f = value.split(' ');
                bool ok = false;
                const qint64 n = f.value(0).toLongLong(&ok);
                if (ok) {
                    present = true;
                    const QString unit = f.value(1);
                    module.size = n * (unit == "GB" ? 1LL << 30 : unit == "MB" ? 1LL << 20 : unit == "TB" ? 1LL << 40 : 1);
                }
            } else if (key == "Type" && value != "Unknown") module.type = value;
            else if (key == "Configured Memory Speed" && value != "Unknown") module.speed = value;
            else if (key == "Speed" && module.speed.isEmpty() && value != "Unknown") module.speed = value;
            else if (key == "Manufacturer" && value != "Unknown") module.maker = value;
            else if (key == "Part Number" && value != "Unknown") module.part = value;
            else if (key == "Form Factor" && value != "Unknown") module.form = value;
        }
    }
    flush();
    return d;
}

Smart smart(const QByteArray &json) {
    Smart s;
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    if (o.isEmpty()) return s;
    if (o.contains("smart_status")) {
        s.valid = true;
        s.passed = o["smart_status"].toObject()["passed"].toBool(true);
    }
    if (o.contains("power_on_time")) { s.valid = true; s.hours = o["power_on_time"].toObject()["hours"].toInteger(-1); }
    if (o.contains("temperature")) s.temperature = o["temperature"].toObject()["current"].toInt(-1);
    const QJsonObject nvme = o["nvme_smart_health_information_log"].toObject();
    if (!nvme.isEmpty()) s.used = nvme["percentage_used"].toInt(-1);
    // ATA : indicateur d'endurance des statistiques du périphérique, sinon attributs connus.
    for (const auto &page : o["ata_device_statistics"].toObject()["pages"].toArray())
        for (const auto &entry : page.toObject()["table"].toArray()) {
            const QJsonObject e = entry.toObject();
            if (e["name"].toString() == "Percentage Used Endurance Indicator") s.used = e["value"].toInt(-1);
        }
    if (s.used < 0) {
        for (const auto &attr : o["ata_smart_attributes"].toObject()["table"].toArray()) {
            const QJsonObject a = attr.toObject();
            const int id = a["id"].toInt();
            // 231 « SSD_Life_Left », 202 « Percent_Lifetime_Remain », 169 « Remaining_Lifetime_Perc » : valeur normalisée = reste.
            if (id == 231 || id == 202 || id == 169) {
                const int v = a["value"].toInt(-1);
                if (v >= 0 && v <= 100) { s.used = 100 - v; break; }
            }
        }
    }
    return s;
}

QHash<QString, QString> udev(const QByteArray &text) {
    QHash<QString, QString> out;
    for (const QByteArray &line : text.split('\n')) {
        if (!line.startsWith("E:")) continue;
        const int eq = line.indexOf('=');
        if (eq > 2) out.insert(QString::fromUtf8(line.mid(2, eq - 2)), QString::fromUtf8(line.mid(eq + 1)));
    }
    return out;
}

QString number(double value, int decimals) {
    static const QLocale fr(QLocale::French);
    return fr.toString(value, 'f', decimals);
}

namespace {
QString scaled(double value, double base, const QStringList &units) {
    int i = 0;
    while (std::abs(value) >= base * 0.995 && i + 1 < units.size()) { value /= base; ++i; }
    // Une décimale sous 100 (« 14,6 Go »), aucune au-delà ou si elle vaut zéro.
    QString text = number(value, i == 0 || std::abs(value) >= 99.95 ? 0 : 1);
    if (text.endsWith(",0")) text.chop(2);
    return text + QChar(0xA0) + units[i];
}
}

QString bytes(double value) { return scaled(value, 1024, {"o", "Ko", "Mo", "Go", "To"}); }
QString size(double value) { return scaled(value, 1000, {"o", "Ko", "Mo", "Go", "To"}); }
QString rate(double v) {
    if (v < 1000) return "0" + QString(QChar(0xA0)) + "Mo/s";
    return scaled(v, 1000, {"o/s", "Ko/s", "Mo/s", "Go/s"});
}
QString percent(double value) {
    return number(value, value > 0 && value < 10 ? (value < 1 ? 1 : 0) : 0) + QChar(0xA0) + "%";
}
QString duration(qint64 s) {
    const qint64 days = s / 86400;
    const QString hms = QString("%1:%2:%3").arg((s / 3600) % 24, 2, 10, QChar('0')).arg((s / 60) % 60, 2, 10, QChar('0')).arg(s % 60, 2, 10, QChar('0'));
    return days ? QString("%1 j %2").arg(days).arg(hms) : hms;
}
double niceCeiling(double value) {
    if (value <= 0) return 1;
    const double p = std::pow(10, std::floor(std::log10(value)));
    for (double m : {1.0, 2.0, 5.0, 10.0})
        if (value <= m * p) return m * p;
    return 10 * p;
}

}
