#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace HardwarePaths {

inline QByteArray readLine(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readLine().trimmed() : QByteArray();
}

inline QString cpuTemperature(bool allowAcpi = false) {
    QString fallback;
    for (const QString &h : QDir("/sys/class/hwmon").entryList({"hwmon*"}, QDir::Dirs | QDir::System)) {
        const QString dir = "/sys/class/hwmon/" + h;
        const auto name = readLine(dir + "/name");
        if (name == "k10temp" || name == "zenpower" || name == "coretemp") {
            for (int i = 1; i < 10; ++i) {
                const auto sensor = dir + QString("/temp%1").arg(i);
                const auto label = readLine(sensor + "_label");
                if (label == "Tctl" || label == "Tdie" || label.startsWith("Package id")) return sensor + "_input";
            }
            return dir + "/temp1_input";
        }
        if (name == "cpu_thermal" || (allowAcpi && name == "acpitz" && fallback.isEmpty()))
            fallback = dir + "/temp1_input";
    }
    return fallback;
}

struct GraphicsDevice {
    QString path, driver;
};

inline GraphicsDevice graphicsDevice() {
    GraphicsDevice first;
    for (const QString &card : QDir("/sys/class/drm").entryList({"card*"}, QDir::Dirs | QDir::System)) {
        if (card.contains('-')) continue;
        const auto device = QFileInfo("/sys/class/drm/" + card + "/device").canonicalFilePath();
        if (device.isEmpty()) continue;
        const auto driver = QFileInfo(device + "/driver").canonicalFilePath().section('/', -1);
        if (driver == "amdgpu") return {device, driver};
        if (first.path.isEmpty()) first = {device, driver};
    }
    return first;
}

inline QString hwmonOf(const QString &dir) {
    if (dir.isEmpty()) return {};
    for (const QString &base : {dir + "/hwmon", dir}) {
        const auto entries = QDir(base).entryList({"hwmon*"}, QDir::Dirs);
        if (!entries.isEmpty()) return base + "/" + entries.first();
    }
    return {};
}

}
