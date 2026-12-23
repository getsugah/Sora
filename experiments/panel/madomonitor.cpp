#include "madomonitor.h"
#include "../common/hardwarepaths.h"
#include <QtConcurrentRun>

namespace {
void insertTemperature(QVariantMap &out, const QString &key, const QString &path) {
    if (path.isEmpty()) return;
    bool ok = false;
    const auto value = HardwarePaths::readLine(path).toLongLong(&ok);
    if (ok) out.insert(key, qRound(value / 1000.0));
}
}

MadoMonitor::MadoMonitor() {
    connect(&sample, &QFutureWatcher<QVariantMap>::finished, this, [this] {
        sampling = false;
        if (std::exchange(resample, false)) tick();
        else showMetrics(sample.result());
    });
    connect(&timer, &QTimer::timeout, this, &MadoMonitor::tick);
}

MadoMonitor::~MadoMonitor() {
    sample.waitForFinished();
}

void MadoMonitor::configure(QVariantMap options) {
    const int interval = options.take("madoInterval").toInt() * 1000;
    if (sensors == options) {
        if (timer.isActive() && timer.interval() != interval) timer.start(interval);
        return;
    }
    if (!sensors.value("madoCpu").toBool() || !options.value("madoCpu").toBool()) resetCpu = true;
    sensors = std::move(options);
    rediscover = true;
    resample = sampling;

    // Retirer immédiatement les mesures masquées, y compris si un relevé est en cours.
    auto kept = current;
    if (!sensors.value("madoCpu").toBool()) kept.remove("cpu");
    if (!sensors.value("madoCpuTemperature").toBool()) kept.remove("cpuTemperature");
    if (!sensors.value("madoGpu").toBool()) { kept.remove("gpu"); kept.remove("vram"); kept.remove("vramUsage"); }
    if (!sensors.value("madoGpuTemperature").toBool()) kept.remove("gpuTemperature");
    if (!sensors.value("madoGpu").toBool() && !sensors.value("madoGpuTemperature").toBool()) kept.remove("gpuDriver");
    if (!sensors.value("madoRam").toBool())
        for (auto key : {"ram", "ramUsed", "ramTotal", "swapUsed"}) kept.remove(key);
    if (!sensors.value("madoPower").toBool())
        for (auto key : {"cpuPower", "cpuFrequency", "gpuPower", "gpuPowerCap", "gpuFrequency", "gpuFan"}) kept.remove(key);
    showMetrics(std::move(kept));

    timer.stop();
    for (const auto &enabled : std::as_const(sensors)) {
        if (!enabled.toBool()) continue;
        timer.start(interval);
        tick();
        break;
    }
}

void MadoMonitor::tick() {
    if (sampling || !timer.isActive()) return;
    sampling = true;
    sample.setFuture(QtConcurrent::run([this, options = sensors, reset = std::exchange(resetCpu, false),
                                         discover = std::exchange(rediscover, false)] {
        return readHardware(options, reset, discover);
    }));
}

void MadoMonitor::showMetrics(QVariantMap updated) {
    if (current == updated) return;
    current = std::move(updated);
    emit changed();
}

QVariantMap MadoMonitor::readHardware(const QVariantMap &options, bool reset, bool discover) {
    const bool cpuLoad = options.value("madoCpu").toBool();
    const bool cpuTemp = options.value("madoCpuTemperature").toBool();
    const bool gpuLoad = options.value("madoGpu").toBool();
    const bool gpuTemp = options.value("madoGpuTemperature").toBool();
    const bool power = options.value("madoPower").toBool();
    if (discover || !discovery.isValid() || discovery.hasExpired(30000)) {
        cpuTemperature = cpuTemp ? HardwarePaths::cpuTemperature() : QString();
        const auto gpu = gpuLoad || gpuTemp || power ? HardwarePaths::graphicsDevice() : HardwarePaths::GraphicsDevice{};
        gpuDevice = gpu.path;
        gpuDriver = gpu.driver;
        const auto sensor = HardwarePaths::hwmonOf(gpuDevice);
        gpuTemperature = sensor.isEmpty() || !gpuTemp ? QString() : sensor + "/temp1_input";
        gpuSensors = power ? HardwarePaths::hwmonOf(gpuDevice) : QString();
        cpuEnergy.clear();
        if (power)
            for (const QString &zone : QDir("/sys/class/powercap").entryList({"intel-rapl:*"}, QDir::Dirs | QDir::System))
                if (zone.count(QLatin1Char(':')) == 1 && HardwarePaths::readLine("/sys/class/powercap/" + zone + "/name") == "package-0") {
                    cpuEnergy = "/sys/class/powercap/" + zone + "/energy_uj";
                    break;
                }
        previousEnergy = -1;
        discovery.start();
    }

    QVariantMap out;
    // La première ligne de /proc/stat agrège tous les cœurs.
    if (reset) previousCpu.reset();
    const auto cpu = cpuLoad ? Parse::stat(HardwarePaths::readLine("/proc/stat")) : QList<Parse::CpuTimes>{};
    if (!cpu.isEmpty()) {
        const auto now = cpu.first();
        if (previousCpu && now.total > previousCpu->total && now.idle >= previousCpu->idle) {
            const auto total = now.total - previousCpu->total;
            const auto idle = now.idle - previousCpu->idle;
            if (idle <= total) out.insert("cpu", qRound(100.0 * (total - idle) / total));
        }
        previousCpu = now;
    } else {
        previousCpu.reset();
    }
    insertTemperature(out, "cpuTemperature", cpuTemperature);

    QFile memory("/proc/meminfo");
    if (options.value("madoRam").toBool() && memory.open(QIODevice::ReadOnly)) {
        const auto mem = Parse::meminfo(memory.readAll());
        const auto total = mem.value("MemTotal");
        const auto available = mem.value("MemAvailable", -1);
        if (total > 0 && available >= 0 && available <= total) {
            out.insert("ram", qRound(100.0 * (total - available) / total));
            out.insert("ramUsed", Parse::bytes(total - available));
            out.insert("ramTotal", Parse::bytes(total));
        }
        const auto swap = mem.value("SwapTotal") - mem.value("SwapFree", mem.value("SwapTotal"));
        if (swap > 0) out.insert("swapUsed", Parse::bytes(swap));
    }

    if (!gpuDriver.isEmpty()) out.insert("gpuDriver", gpuDriver);
    insertTemperature(out, "gpuTemperature", gpuTemperature);
    if (gpuLoad && !gpuDevice.isEmpty()) {
        bool ok = false;
        const int load = HardwarePaths::readLine(gpuDevice + "/gpu_busy_percent").toInt(&ok);
        if (ok && load >= 0 && load <= 100) out.insert("gpu", load);
        const auto total = HardwarePaths::readLine(gpuDevice + "/mem_info_vram_total").toLongLong();
        if (total > 0) {
            const auto used = HardwarePaths::readLine(gpuDevice + "/mem_info_vram_used").toLongLong(&ok);
            if (ok && used >= 0 && used <= total) {
                out.insert("vram", Parse::bytes(used) + " / " + Parse::bytes(total));
                out.insert("vramUsage", qRound(100.0 * used / total));
            }
        }
    }
    if (power) {
        // Fréquence moyenne des cœurs (kHz dans cpufreq).
        qint64 sum = 0;
        int cores = 0;
        for (const QString &cpu : QDir("/sys/devices/system/cpu").entryList({"cpu[0-9]*"}, QDir::Dirs)) {
            bool ok = false;
            const auto khz = HardwarePaths::readLine("/sys/devices/system/cpu/" + cpu + "/cpufreq/scaling_cur_freq").toLongLong(&ok);
            if (ok && khz > 0) { sum += khz; ++cores; }
        }
        if (cores) out.insert("cpuFrequency", qRound(sum / cores / 1000.0));
        if (!cpuEnergy.isEmpty()) {
            bool ok = false;
            const auto energy = HardwarePaths::readLine(cpuEnergy).toLongLong(&ok);
            if (ok) {
                const auto elapsed = energyClock.isValid() ? energyClock.restart() : (energyClock.start(), 0);
                // Un compteur qui repasse à zéro donne une valeur négative : relevé ignoré.
                if (previousEnergy >= 0 && elapsed > 0 && energy >= previousEnergy)
                    out.insert("cpuPower", qRound((energy - previousEnergy) / 1000.0 / elapsed));
                previousEnergy = energy;
            } else {
                cpuEnergy.clear();   // illisible sans la règle udev de sora-session
            }
        }
        if (!gpuSensors.isEmpty()) {
            auto value = [&](const char *file) {
                bool ok = false;
                const auto v = HardwarePaths::readLine(gpuSensors + "/" + file).toLongLong(&ok);
                return ok ? v : -1;
            };
            auto watts = value("power1_average");
            if (watts < 0) watts = value("power1_input");
            if (watts >= 0) out.insert("gpuPower", qRound(watts / 1e6));
            if (const auto cap = value("power1_cap"); cap > 0) out.insert("gpuPowerCap", qRound(cap / 1e6));
            if (const auto hz = value("freq1_input"); hz > 0) out.insert("gpuFrequency", qRound(hz / 1e6));
            if (const auto rpm = value("fan1_input"); rpm >= 0) out.insert("gpuFan", rpm);
        }
    }
    return out;
}
