#pragma once

#include <QDBusMessage>
#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

class Mado;

// Activités de Mado lues dans ce que les applications publient déjà, sans adaptation :
// - progression (com.canonical.Unity.LauncherEntry) : Firefox, Chromium, applications Electron… ;
// - lecture en cours (MPRIS) : annonce brève au début de la lecture et à chaque morceau.
class MadoSources : public QObject {
    Q_OBJECT
public:
    explicit MadoSources(Mado &mado);
    void configure(bool media, bool progress);

private slots:
    void launcherUpdate(const QString &uri, const QVariantMap &properties, const QDBusMessage &message);
    void mediaChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated,
                      const QDBusMessage &message);
    void nameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);

private:
    struct Progress {
        QString sender;
        qint64 seen;
    };
    void dropProgress(const QString &id);
    void readPlayer(const QString &sender);

    Mado &mado;
    bool media = true, progress = true;
    QHash<QString, Progress> transfers;     // identifiant .desktop → émetteur
    QHash<QString, QString> tracks;         // émetteur MPRIS → dernier morceau annoncé
    QString announced;                      // émetteur dont le morceau est affiché
    QTimer mediaTimeout, staleTransfers;
};
