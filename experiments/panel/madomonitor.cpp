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
    if (!sensors.value("madoGpu").toBool()) { kept.remove("gpu"); kept.remove("vram"); }
    if (!sensors.value("madoGpuTemperature").toBool()) kept.remove("gpuTemperature");
    if (!sensors.value("madoGpu").toBool() && !sensors.value("madoGpuTemperature").toBool()) kept.remove("gpuDriver");
    if (!sensors.value("madoRam").toBool()) { kept.remove("ram"); kept.remove("ramUsed"); kept.remove("ramTotal"); }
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
    if (discover || !discovery.isValid() || discovery.hasExpired(30000)) {
        cpuTemperature = cpuTemp ? HardwarePaths::cpuTemperature() : QString();
        const auto gpu = gpuLoad || gpuTemp ? HardwarePaths::graphicsDevice() : HardwarePaths::GraphicsDevice{};
        gpuDevice = gpu.path;
        gpuDriver = gpu.driver;
        const auto sensor = gpuTemp ? HardwarePaths::hwmonOf(gpuDevice) : QString();
        gpuTemperature = sensor.isEmpty() ? QString() : sensor + "/temp1_input";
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
            if (ok && used >= 0 && used <= total) out.insert("vram", Parse::bytes(used) + " / " + Parse::bytes(total));
        }
    }
    return out;
}
