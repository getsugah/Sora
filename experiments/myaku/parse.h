// Myaku : lecture des fichiers du noyau (procfs, sysfs) et des relevés de myaku-hwinfo.
// Fonctions pures, sans accès disque, pour les tests.
#pragma once
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

namespace Parse {

// /proc/stat : index 0 = ensemble, puis un par processeur logique.
struct CpuTimes {
    quint64 total = 0, idle = 0;
};
QList<CpuTimes> stat(const QByteArray &text);

// /proc/meminfo : valeurs en octets.
QHash<QByteArray, qint64> meminfo(const QByteArray &text);

// /proc/PID/stat (nom entre parenthèses pouvant contenir espaces et parenthèses).
struct ProcStat {
    QString comm;
    char state = '?';
    int ppid = 0;
    quint64 ticks = 0;   // utime + stime
    int threads = 0;
    quint64 start = 0;   // en tops d'horloge depuis le démarrage
};
bool procStat(const QByteArray &text, ProcStat *out);

// /proc/PID/status : clés utiles (Uid réel, RssAnon en octets).
struct ProcStatus {
    uint uid = 0;
    qint64 rssAnon = 0;
};
ProcStatus procStatus(const QByteArray &text);

// /proc/PID/io : octets réellement lus et écrits sur disque.
void procIo(const QByteArray &text, quint64 *read, quint64 *written);

// Identifiant d'application d'après le groupe de contrôle systemd
// (app-[lanceur-]ID-ALÉA.scope, app-[lanceur-]ID[@ALÉA].service). Vide sinon.
QString appFromCgroup(const QByteArray &cgroupFile);

// /proc/PID/fdinfo/N d'un client DRM : moteurs (ns cumulées), mémoire (Kio), identifiant.
struct DrmClient {
    bool valid = false;
    QByteArray driver;
    quint64 id = 0;
    QHash<QByteArray, quint64> engines;   // gfx, compute, dma, dec, enc, render, video…
    qint64 vram = 0;                      // octets
};
DrmClient fdinfo(const QByteArray &text);

// /proc/diskstats.
struct DiskStat {
    quint64 readSectors = 0, writeSectors = 0, ios = 0, ioTicks = 0, busyTicks = 0;
};
QHash<QString, DiskStat> diskstats(const QByteArray &text);

// Relevé dmidecode (types 4, 16, 17), sans numéros de série.
struct MemoryModule {
    qint64 size = 0;
    QString type, speed, maker, part, form;
};
struct Dmi {
    QList<MemoryModule> modules;   // barrettes présentes
    int slotCount = 0;
    QString maxCapacity, socket, baseSpeed;
};
Dmi dmi(const QByteArray &text);

// smartctl -j -x : santé, usure, heures, température, liaison.
struct Smart {
    bool valid = false, passed = true;
    int used = -1;          // pourcentage d'usure
    qint64 hours = -1;
    int temperature = -1;
};
Smart smart(const QByteArray &json);

// Fichier de données udev (/run/udev/data/…) : propriétés E:CLÉ=VALEUR.
QHash<QString, QString> udev(const QByteArray &text);

// Formats français.
QString number(double value, int decimals);
QString bytes(double value);          // 1024 : « 14,6 Go »
QString size(double value);           // 1000 : capacités de disques « 960 Go »
QString rate(double bytesPerSecond);  // « 42 Mo/s »
QString percent(double value);        // « 38 % »
QString duration(qint64 seconds);     // « 2 j 04:12:33 »
// Plafond « rond » (1, 2, 5 × 10^n) pour l'échelle des courbes de débit.
double niceCeiling(double value);

}
