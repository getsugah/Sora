#pragma once
// Transferts de Hako : copie, déplacement et mise à la corbeille en arrière-plan, avec
// progression, temps restant et annulation, affichés en bas de la fenêtre.
// Une seule file pour tout le processus (onglets et panneaux) : une opération à la fois,
// les suivantes attendent (plus rapide pour un disque que des copies simultanées).
// Copie sûre : chaque élément s'écrit sous un nom caché puis prend son nom une fois complet ;
// rien n'est écrasé ; espace libre et limite FAT32 vérifiés avant de commencer ; la fin
// attend l'écriture réelle sur le support (clé USB).
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariant>
#include <atomic>
#include <functional>
#include <memory>

class Transfers : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList jobs READ jobs NOTIFY changed)
    Q_PROPERTY(bool idle READ idle NOTIFY changed)
public:
    static Transfers *shared();
    QVariantList jobs() const;
    bool idle() const { return queue.isEmpty(); }
    // kind : copy, move, trash. Renvoie l'identifiant de l'opération.
    int start(const QString &kind, const QStringList &sources, const QString &destination);
    Q_INVOKABLE void cancel(int id);
    // Une opération lit ou écrit sous ce dossier (éjection impossible pendant ce temps).
    bool touches(const QString &folder) const;

    // Moteur, sans interface (testé directement).
    struct Progress {
        std::function<void(qint64 done, qint64 total, int phase)> report;   // phase : 0 préparation, 1 transfert, 2 écriture finale
        std::atomic_bool *cancel = nullptr;
        bool cancelled() const { return cancel && cancel->load(); }
    };
    struct Outcome { QString error; bool cancelled = false; };
    static Outcome perform(const QString &kind, const QStringList &sources, const QString &destination,
                           const Progress &progress);
signals:
    void changed();
    void finished(int id, QString kind, QStringList sources, QString error);
private:
    struct Job {
        int id;
        QString kind, destination;
        QStringList sources;
        std::shared_ptr<std::atomic_bool> cancel;
        qint64 done = 0, total = -1;
        int phase = 0;
        double rate = 0;          // octets par seconde, lissé
        qint64 lastDone = 0;
        QElapsedTimer clock;
        qint64 lastTime = 0;
    };
    void next();
    QList<Job> queue;   // le premier est en cours
    int lastId = 0;
    bool running = false;
};
