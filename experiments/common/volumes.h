#pragma once
// Volumes : disques et clés vus par UDisks2 (D-Bus système), montés ou non.
// Hako s'en sert pour les lister, les monter au clic et les éjecter ; le shell pour monter
// automatiquement un support amovible au branchement. Pas de montage maison : UDisks2 et
// polkit décident (support amovible de la session active : sans mot de passe ; disque
// interne : mot de passe administrateur demandé par l'agent polkit).
#include <QObject>
#include <QVariant>
#include <QDBusObjectPath>
#include <QSet>
#include <functional>

class QDBusMessage;

class Volumes : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
public:
    using Interfaces = QMap<QString, QVariantMap>;
    using Objects = QMap<QDBusObjectPath, Interfaces>;

    explicit Volumes(bool automount = false, QObject *parent = nullptr);
    QVariantList list() const { return volumes; }
    // Monte (si besoin) puis signale ready(id, dossier) ; échec : failed(raison).
    Q_INVOKABLE void mount(const QString &id);
    // Démonte tous les volumes du même support puis l'éteint ou l'éjecte.
    Q_INVOKABLE void eject(const QString &id);

    // Tri pur (testé sans UDisks2) : volumes utiles à montrer, amovibles d'abord.
    // Chaque entrée : id, label, icon, target (dossier si monté), mounted, removable, drive.
    static QVariantList describe(const Objects &objects);
    // Volumes à monter automatiquement parmi ceux apparus (amovibles, HintAuto).
    static QStringList automountable(const Objects &objects, const QSet<QString> &known);
signals:
    void changed();
    void ready(QString id, QString target);
    void failed(QString reason);
private:
    void refresh();
    void call(const QString &path, const QString &interface, const QString &method,
              const QVariantList &args, std::function<void(const QDBusMessage &)> done);
    QVariantList volumes;
    Objects current;
    QSet<QString> known;
    bool automount, first = true, pending = false, loading = false;
};
