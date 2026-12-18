#pragma once
// Paquets Debian par PackageKit (D-Bus) : installation, suppression, mises à jour,
// fichiers .deb. Les autorisations passent par polkit (mot de passe gardé quelques minutes).
// Tout est asynchrone, dans le fil de l'interface ; l'état « installé » est lu par dpkg-query.
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantMap>
#include <functional>

namespace PackageKit { class Transaction; }

class Debian : public QObject {
    Q_OBJECT
public:
    using Progress = std::function<void(int percent, const QString &status)>;
    using Done = std::function<void(const QString &error)>;
    struct Update { QString id, name, version, summary; bool security = false; qint64 size = 0; };

    // Une opération (éventuellement plusieurs transactions successives), annulable.
    class Job : public QObject {
    public:
        explicit Job(QObject *parent) : QObject(parent) {}
        void cancel();
        QPointer<PackageKit::Transaction> current;
        bool cancelled = false;
        bool restart = false;   // redémarrage conseillé (noyau, bibliothèque système)
    };

    explicit Debian(QObject *parent = nullptr) : QObject(parent) {}
    static bool available();
    static void setInteractive(bool interactive);                          // démon PackageKit joignable
    static QHash<QString, QString> installedPackages();   // nom → version (dpkg-query)

    Job *install(const QStringList &names, Progress progress, Done done);
    Job *remove(const QStringList &names, Progress progress, Done done);
    Job *installFile(const QString &path, Progress progress, Done done);
    Job *updateAll(const QStringList &ids, Progress progress, Done done);
    // Listes rafraîchies (sans autorisation), puis mises à jour disponibles.
    void updates(bool refresh, std::function<void(QList<Update>, QString error)> done);
    // Versions proposées par les dépôts : nom → version.
    void candidates(const QStringList &names, std::function<void(QHash<QString, QString>)> done);
    // Fiche d'un .deb : name, version, summary, size, license, url, extra (paquets à ajouter).
    void inspectFile(const QString &path, std::function<void(QVariantMap)> done);

    static QString statusText(int status);
    static QString errorText(int error, const QString &details);
private:
    Job *track(Job *job, PackageKit::Transaction *t, Progress progress, Done done);
};
