#pragma once

// Tomo dans le shell : tuile et page du centre de contrôle (TomoLink), et capteur facultatif
// de l'application active (ActiveApplication). Tomo est indépendant : sans lui sur le bus,
// la tuile n'apparaît pas et rien n'est lu.

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariant>

class TomoLink : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool present READ present NOTIFY changed)
    Q_PROPERTY(QVariantMap status READ status NOTIFY changed)
    Q_PROPERTY(QVariantList suggestions READ suggestions NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)

public:
    static constexpr auto Service = "org.sora.Tomo1";
    static constexpr auto Path = "/org/sora/Tomo1";
    static constexpr auto Interface = "org.sora.Tomo1";

    TomoLink()
        : watch(QString::fromLatin1(Service), QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange) {
        // Plusieurs signaux rapprochés (réponse, puis mise à jour de l'icône) : une seule lecture.
        reread.setSingleShot(true);
        reread.setInterval(150);
        connect(&reread, &QTimer::timeout, this, &TomoLink::read);
        connect(&watch, &QDBusServiceWatcher::serviceOwnerChanged, this,
                [this](const QString &, const QString &, const QString &owner) {
                    if (owner.isEmpty()) clear();
                    else reread.start();
                });
        auto bus = QDBusConnection::sessionBus();
        bus.connect(QString::fromLatin1(Service), QString::fromLatin1(Path), QString::fromLatin1(Interface),
                    QStringLiteral("Changed"), this, SLOT(onChanged()));
        if (bus.interface() && bus.interface()->isServiceRegistered(QString::fromLatin1(Service)))
            reread.start();
    }

    bool present() const { return isPresent; }
    QVariantMap status() const { return state; }
    QVariantList suggestions() const { return pending; }
    QString error() const { return lastError; }

    // Essais : état lu par le shell, en JSON.
    Q_INVOKABLE QString describe() const {
        const QVariantMap map{{"present", isPresent}, {"mode", state.value("mode").toMap().value("mode")},
                              {"suggestions", pending.size()}, {"error", lastError}};
        return QString::fromUtf8(QJsonDocument::fromVariant(map).toJson(QJsonDocument::Compact));
    }
    Q_INVOKABLE void respond(double id, const QString &answer) {
        static const QStringList answers{"oui", "plus-tard", "non", "jamais"};
        if (!answers.contains(answer)) return;
        call(QStringLiteral("Respond"), {QVariant::fromValue(qlonglong(id)), answer});
    }
    Q_INVOKABLE void pause(int minutes) { call(QStringLiteral("Pause"), {QVariant::fromValue(uint(qMax(1, minutes)))}); }
    Q_INVOKABLE void resume() { call(QStringLiteral("Resume"), {}); }
    Q_INVOKABLE void observeOnly(bool on) { call(QStringLiteral("ObserveOnly"), {on}); }

private slots:
    void onChanged() { reread.start(); }

signals:
    void changed();

private:
    QDBusMessage message(const QString &method, const QVariantList &args) const {
        auto m = QDBusMessage::createMethodCall(QString::fromLatin1(Service), QString::fromLatin1(Path),
                                                QString::fromLatin1(Interface), method);
        m.setArguments(args);
        return m;
    }
    void call(const QString &method, const QVariantList &args) {
        if (!isPresent) return;
        auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message(method, args), 5000), this);
        connect(w, &QDBusPendingCallWatcher::finished, this, [this, w] {
            w->deleteLater();
            const QDBusPendingReply<QString> reply = *w;
            const QString next = reply.isError() ? reply.error().message() : QString();
            if (next != lastError) { lastError = next; emit changed(); }
            reread.start();
        });
    }
    static QVariant parse(const QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QString> reply = *w;
        if (reply.isError()) return {};
        return QJsonDocument::fromJson(reply.value().toUtf8()).toVariant();
    }
    void read() {
        auto bus = QDBusConnection::sessionBus();
        auto *s = new QDBusPendingCallWatcher(bus.asyncCall(message(QStringLiteral("Status"), {}), 5000), this);
        connect(s, &QDBusPendingCallWatcher::finished, this, [this, s] {
            s->deleteLater();
            const auto status = parse(s);
            if (!status.isValid()) { clear(); return; }
            auto *l = new QDBusPendingCallWatcher(
                QDBusConnection::sessionBus().asyncCall(message(QStringLiteral("Suggestions"), {}), 5000), this);
            connect(l, &QDBusPendingCallWatcher::finished, this, [this, l, status] {
                l->deleteLater();
                QVariantList open;
                // Seules les suggestions qui attendent une réponse ; les acceptées restent dans Tomo.
                for (const auto &v : parse(l).toList()) {
                    const auto s = v.toMap().value("state").toString();
                    if (s == "presentee" || s == "differee") open.append(v);
                }
                isPresent = true;
                state = status.toMap();
                pending = open;
                emit changed();
            });
        });
    }
    void clear() {
        if (!isPresent && state.isEmpty() && pending.isEmpty()) return;
        isPresent = false;
        state.clear();
        pending.clear();
        lastError.clear();
        emit changed();
    }

    QDBusServiceWatcher watch;
    QTimer reread;
    bool isPresent = false;
    QVariantMap state;
    QVariantList pending;
    QString lastError;
};

// Identifiant de l'application active (fiche .desktop), jamais le titre de la fenêtre.
// Rien n'est émis tant qu'aucun client n'a appelé Watch : sans capteur activé dans Tomo
// (capteurs.fenetre_active), le shell ne diffuse rien. Changement signalé après une seconde
// de stabilité, pour qu'un passage rapide d'une fenêtre à l'autre ne réveille pas les clients.
class ActiveApplication : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.ActiveApplication1")

public:
    ActiveApplication() : watchers(QString(), QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForUnregistration) {
        settle.setSingleShot(true);
        settle.setInterval(1000);
        connect(&settle, &QTimer::timeout, this, [this] {
            if (candidate == sent || clients.isEmpty()) return;
            sent = candidate;
            emit Changed(sent);
        });
        connect(&watchers, &QDBusServiceWatcher::serviceUnregistered, this, [this](const QString &name) {
            clients.remove(name);
            watchers.removeWatchedService(name);
        });
    }
    // Instantané des fenêtres du shell (JSON : liste d'objets avec active et name).
    void update(const QString &snapshot) {
        QString id;
        for (const auto &v : QJsonDocument::fromJson(snapshot.toUtf8()).array()) {
            const auto w = v.toObject();
            if (w.value("active").toBool()) { id = w.value("name").toString(); break; }
        }
        candidate = id;
        if (!clients.isEmpty() && candidate != sent) settle.start();
    }

public slots:
    QString Watch() {
        if (calledFromDBus()) {
            const auto name = message().service();
            if (!clients.contains(name)) {
                clients.insert(name);
                watchers.addWatchedService(name);
            }
        }
        sent = candidate;
        return sent;
    }
    void Unwatch() {
        if (!calledFromDBus()) return;
        clients.remove(message().service());
        watchers.removeWatchedService(message().service());
    }
    // Essais : nombre de clients abonnés.
    int Watchers() const { return int(clients.size()); }

signals:
    void Changed(const QString &application);

private:
    QDBusServiceWatcher watchers;
    QSet<QString> clients;
    QTimer settle;
    QString candidate, sent;
};
