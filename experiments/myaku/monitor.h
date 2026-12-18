// Myaku : relevé du système une fois par seconde (procfs, sysfs, pilote graphique),
// regroupement des processus par application, données prêtes pour Myaku.qml.
#pragma once
#include "parse.h"
#include "rowmodel.h"
#include <QElapsedTimer>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariant>
#include <QThread>
#include <functional>
#include <memory>

// Résultat d'un relevé, transmis du fil de relevé à l'interface.
struct Snapshot {
    QVariantList resources;
    QVariantMap top;
    QList<QVariantMap> apps, processes;
    QHash<QString, QList<QPair<int, quint64>>> targets;   // processus de l'utilisateur par application (pid, départ)
};

// Relevés, dans un fil à part : certaines lectures sont lentes (température d'un SSD NVMe,
// capteurs de la carte graphique) ou peuvent bloquer (statvfs d'un partage réseau).
class Sampler : public QObject {
    Q_OBJECT
public:
    explicit Sampler(std::function<void(std::shared_ptr<Snapshot>)> deliver);
    void setGl(const QString &renderer, const QString &version);
    void start(int intervalMs);
    void sample();
    void sortApps(const QString &key) { appKey = key; publishApps(); send(); }
    void sortProcesses(const QString &key) { procKey = key; publishProcesses(); send(); }
    void setAppFilter(const QString &text) { appFilter = text.trimmed(); publishApps(); send(); }
    void setProcessFilter(const QString &text) { procFilter = text.trimmed(); publishProcesses(); send(); }

private:
    struct History {
        QList<double> a, b;
        void push(double x, double y = 0);
    };
    struct Proc {
        int pid = 0, ppid = 0, threads = 0;
        uint uid = 0;
        quint64 start = 0, ticks = 0, read = 0, written = 0;
        bool fresh = true, kernel = false;
        QString comm, exe, command, cgroupApp;
        qint64 memory = 0, vram = 0;
        double cpu = 0, gpu = 0, disk = 0;
        QList<int> drmFds;
        int fdScan = -1;
        QString group;   // clé d'application ou « system »
    };
    struct App {
        QString id, name, icon;
    };
    struct Disk {
        QString dev, name, kind, model, fstype, link, mounts;
        double capacity = 0;
        bool removable = false, rootDisk = false;
        QString tempPath;
        double tempLimit = 0;
        QStringList mountPoints;
        Parse::Smart smart;
        Parse::DiskStat last;
        bool hasLast = false;
        double readRate = 0, writeRate = 0, activity = 0, response = 0;
    };
    struct Net {
        QString iface, name, model;
        bool wireless = false;
        quint64 rx = 0, tx = 0;
        bool hasLast = false;
        double rxRate = 0, txRate = 0;
        QString ssid;
        int signal = -1, bitrate = 0, frequency = 0;
    };
    struct Engine {
        QString label;
        QStringList keys;
    };

    void loadStatic();
    void loadApps();
    void scanDisks();
    void scanNetworks();
    void sampleCpu();
    void sampleMemory();
    void sampleProcesses(double dt);
    void sampleDisks(double dt);
    void sampleNetworks(double dt);
    void sampleGpu(double dt);
    QString resolveGroup(int pid, int depth);
    void publish();
    void publishApps();
    void publishProcesses();
    void send();
    QVariantMap cpuResource() const;
    QVariantMap memoryResource() const;
    QVariantMap gpuResource() const;
    QVariantMap diskResource(const Disk &d) const;
    QVariantMap netResource(const Net &n) const;
    QVariantList normalized(const QList<double> &values, double scale) const;
    QString processCategory(const Proc &p) const;

    QTimer timer{this};   // enfant : suit le relevé dans son fil
    QElapsedTimer clock;
    qint64 lastNs = -1;
    int tick = 0;
    uint myUid = 0;
    long hz = 100;
    int ncpu = 1;
    qint64 bootTime = 0;

    // Processeur
    QList<Parse::CpuTimes> prevCpu;
    double cpuUsage = 0, cpuFreq = 0, cpuTemp = -1;
    QList<double> coreUsage;
    QString cpuModel, cpuTempPath;
    QVariantList cpuSpecs;
    int processCount = 0, threadCount = 0;
    // Mémoire
    QHash<QByteArray, qint64> mem;
    Parse::Dmi dmi;
    // Processus et applications
    QHash<int, Proc> procs;
    QHash<QString, App> appsById, appsByExe;
    QHash<QString, QString> groupCache;
    QHash<quint64, QHash<QByteArray, quint64>> drmPrev;
    QString appKey = "cpu", procKey = "memory", appFilter, procFilter;
    Snapshot snap;
    std::function<void(std::shared_ptr<Snapshot>)> deliver;
    // Carte graphique
    QString gpuDevice, gpuHwmon, gpuName, gpuDriver, gpuMemoryType, glVersion, mesaVersion;
    bool gpuAmd = false;
    QList<Engine> engines;
    QHash<QString, History> engineHistory;
    QHash<QString, double> engineNow;
    double gpuBusy = -1, gpuMaxClock = 0;
    qint64 vramUsed = -1, vramTotal = -1;
    // Disques et réseau
    QList<Disk> disks;
    QList<Net> nets;
    QHash<QString, History> history;
    int connections = 0;
    QHash<QString, double> diskTemp;
};

class Monitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList resources READ resources NOTIFY updated)
    Q_PROPERTY(QVariantMap top READ top NOTIFY updated)
    Q_PROPERTY(RowModel *apps READ apps CONSTANT)
    Q_PROPERTY(RowModel *processes READ processes CONSTANT)
    Q_PROPERTY(QString appSort READ appSort NOTIFY sortChanged)
    Q_PROPERTY(QString processSort READ processSort NOTIFY sortChanged)
public:
    explicit Monitor(QObject *parent = nullptr);
    ~Monitor() override;
    QVariantList resources() const { return current.resources; }
    QVariantMap top() const { return current.top; }
    RowModel *apps() { return &appRows; }
    RowModel *processes() { return &procRows; }
    QString appSort() const { return appKey; }
    QString processSort() const { return procKey; }

    void setGl(const QString &renderer, const QString &version);
    // Relevé toutes les intervalMs dans le fil de relevé.
    void start(int intervalMs = 1000);
    // Relevé immédiat, dans le fil appelant (tests, avant start()).
    Q_INVOKABLE void sample();
    Q_INVOKABLE void sortApps(const QString &key);
    Q_INVOKABLE void sortProcesses(const QString &key);
    Q_INVOKABLE void setAppFilter(const QString &text);
    Q_INVOKABLE void setProcessFilter(const QString &text);
    // Arrêt : SIGTERM puis SIGKILL après 2 s. Renvoie un message d'erreur, vide si l'ordre est parti.
    Q_INVOKABLE QString endApp(const QString &key);
    Q_INVOKABLE QString endProcess(int pid);
    Q_INVOKABLE QVariantMap details(int pid) const;

signals:
    void updated();
    void sortChanged();

private:
    void apply(const Snapshot &s);
    template <typename F> void run(F f) {
        if (worker.isRunning()) QMetaObject::invokeMethod(sampler.get(), f, Qt::QueuedConnection);
        else f();
    }
    QThread worker;
    std::unique_ptr<Sampler> sampler;
    Snapshot current;
    RowModel appRows, procRows;
    QString appKey = "cpu", procKey = "memory";
};
