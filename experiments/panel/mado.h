#pragma once

#include <QDBusContext>
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <QList>

class Mado : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Mado1")
    Q_PROPERTY(QVariantMap activity READ activity NOTIFY activityChanged)

public:
    Mado();
    QVariantMap activity() const { return shown; }
    // Activités lues par le shell lui-même (lecture en cours, progression des applications) :
    // sans expiration ni propriétaire D-Bus. Champs vides : retrait.
    void setLocal(const QString &key, const QVariantMap &fields, int priority);

public slots:
    bool Publish(const QString &appId, const QString &activityId, const QVariantMap &fields);
    bool Close(const QString &appId, const QString &activityId);
    // Activité affichée, en JSON (essais ; rien que les applications ne puissent déjà lire).
    QString Describe() const;

signals:
    void activityChanged();

private:
    struct Activity {
        QString owner;
        QVariantMap fields;
        int priority;
        qint64 deadline;
    };
    void expire();
    void refresh();
    QList<Activity> activities;
    QVariantMap shown;
    QElapsedTimer clock;
    QTimer expiry;
};
