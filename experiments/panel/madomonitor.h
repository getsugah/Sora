#pragma once

#include "../myaku/parse.h"
#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QTimer>
#include <QObject>
#include <QVariantMap>
#include <optional>

// Un seul relevé pour la session, partagé par les vues de la barre.
class MadoMonitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap metrics READ metrics NOTIFY changed)
public:
    MadoMonitor();
    ~MadoMonitor() override;
    void configure(QVariantMap options);
    QVariantMap metrics() const { return current; }

signals:
    void changed();

private:
    void tick();
    void showMetrics(QVariantMap updated);
    QVariantMap readHardware(const QVariantMap &options, bool resetCpu, bool discover);
    QTimer timer;
    QVariantMap sensors;
    bool sampling = false;
    bool resample = false;
    bool resetCpu = true;
    bool rediscover = true;
    QFutureWatcher<QVariantMap> sample;
    QVariantMap current;

    // État utilisé uniquement par le relevé en arrière-plan.
    std::optional<Parse::CpuTimes> previousCpu;
    QString cpuTemperature, gpuDevice, gpuTemperature, gpuDriver, gpuSensors, cpuEnergy;
    // Compteur RAPL (µJ) et instant du relevé précédent, pour la consommation du processeur.
    qint64 previousEnergy = -1;
    QElapsedTimer energyClock;
    QElapsedTimer discovery;
};
