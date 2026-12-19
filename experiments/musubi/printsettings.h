#pragma once
#include "modulesettings.h"
#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QRegularExpression>

class PrintSettings : public ModuleSettings {
    Q_OBJECT
    Q_PROPERTY(QVariantList found READ found NOTIFY changed)
    QVariantList printers;
    QString job;
    QTimer deadline;
    const QString service = "org.musubi.Manager1", path = "/org/musubi/Manager1";

    void finishSearch(QString text) {
        deadline.stop();
        job.clear();
        feedback = text;
        running = false;
        emit changed();
    }
    void discover() {
        printers.clear();
        running = true;
        feedback = "Recherche des imprimantes USB et réseau…";
        emit changed();
        auto msg = QDBusMessage::createMethodCall(service, path, service, "RunAction");
        msg << module << QString("discover") << QString("null") << QString("");
        auto *call = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this,call] {
            QDBusPendingReply<QString> reply = *call;
            call->deleteLater();
            if (reply.isError() || reply.value().isEmpty()) return finishSearch("Recherche impossible. " + reply.error().message());
            job = reply.value();
            deadline.start(30000);
        });
    }
private slots:
    void eventReceived(const QString &id, const QString &json) {
        if (job.isEmpty() || id != job) return;
        const auto event = QJsonDocument::fromJson(json.toUtf8()).toVariant().toMap();
        if (event.value("type") != "result") return;
        if (event.value("ok").toBool()) printers = event.value("rows").toList();
        finishSearch(event.value("message").toString());
    }
public:
    PrintSettings() : ModuleSettings("inku") {
        deadline.setSingleShot(true);
        connect(&deadline, &QTimer::timeout, this, [this]{ finishSearch("Recherche interrompue. Réessayez."); });
        QDBusConnection::systemBus().connect(service, path, service, "JobEvent", this, SLOT(eventReceived(QString,QString)));
    }
    QVariantList found() const { return printers; }
    static QStringList command(const QVariantMap &items, const QVariantList &found, QString id, QString value) {
        const auto state = items.value(id).toMap();
        if (id == "add_printer" || id == "test_page" || id == "default_printer") {
            const bool add = id == "add_printer";
            const auto section = items.value(add ? "discover" : "printers").toMap();
            if (!section.value("available").toBool() || value.isEmpty() || value.startsWith('-')) return {};
            if (id == "default_printer" && !state.value("available").toBool()) return {};
            if (add && !value.contains(QRegularExpression("^(ipps?|dnssd|usb|implicitclass)://[^\\s]+$"))) return {};
            const auto rows = add ? found : section.value("rows").toList();
            for (const auto &row : rows) {
                const auto action = row.toMap().value("action").toMap();
                if (action.value("item") == (add ? "add_printer" : "test_page") && action.value("value") == value)
                    return {id == "default_printer" ? "set" : "run", "inku", id, value};
            }
            return {};
        }
        if (!state.value("available").toBool()) return {};
        if (id == "cups" || id == "browsed" || id == "share_printers")
            return {"set", "inku", id, state.value("value").toBool() ? "off" : "on"};
        if (id == "find_scanners" || id == "discover" || id == "drivers_brand" || id == "drivers_generic" || id == "scan_support")
            return {"run","inku",id};
        return {};
    }
    Q_INVOKABLE void apply(QString id, QString value) {
        if (running) return;
        const auto args = command(snapshot, printers, id, value);
        if (args.isEmpty()) { feedback = "Action indisponible. Actualisez les appareils."; emit changed(); return; }
        if (id == "discover") return discover();
        if (id == "add_printer" || id == "cups") printers.clear();
        feedback = id == "find_scanners" ? "Recherche des scanners USB et réseau…" : "Opération en cours…";
        start(args, true);
    }
};
