#pragma once
#include "modulesettings.h"
#include <QFileSystemWatcher>
#include <QJsonArray>
#include <QRegularExpression>

class PeripheralSettings : public ModuleSettings {
    Q_OBJECT
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
    Q_PROPERTY(QString progress READ progress NOTIFY changed)
    QFileSystemWatcher watcher;
    QTimer debounce;
    QString current;
    bool testing = false;
public:
    PeripheralSettings() : ModuleSettings("sobi") {
        debounce.setSingleShot(true);
        connect(&watcher,&QFileSystemWatcher::directoryChanged,this,[this]{ debounce.start(800); });
        connect(&debounce,&QTimer::timeout,this,[this]{
            if (running) debounce.start(800);
            else refresh();
        });
        connect(&process,&QProcess::readyReadStandardError,this,[this]{
            if (!testing || !writing) return;
            current = QString::fromUtf8(process.readAllStandardError()).trimmed().section('\n',-1);
            emit changed();
        });
        connect(this,&ModuleSettings::changed,this,[this]{
            if (!writing) { testing = false; current.clear(); }
        });
    }
    QVariantList groups() const { return sections; }
    QString progress() const { return current; }
    Q_INVOKABLE void watch(bool active) {
        if (active && watcher.directories().isEmpty()) watcher.addPath("/dev/input");
        if (!active) {
            debounce.stop();
            if (!watcher.directories().isEmpty()) watcher.removePaths(watcher.directories());
        }
    }
    static QStringList command(const QVariantMap &items, const QVariantList &groups, QString id, QString value) {
        if (id == "test" || id == "rumble") {
            const auto connected = items.value("connected").toMap();
            if (!connected.value("available").toBool() || !value.contains(QRegularExpression("^/dev/input/event[0-9]+$"))) return {};
            for (const auto &v : connected.value("rows").toList()) {
                auto actions = v.toMap().value("more").toList();
                actions << v.toMap().value("action");
                for (const auto &a : actions)
                    if (a.toMap().value("item") == id && a.toMap().value("value") == value)
                        return {"run","sobi",id,value};
            }
            return {};
        }
        const auto state = items.value(id).toMap();
        if (!state.value("available").toBool()) return {};
        if (id == "search") return {"run","sobi","search"};
        if (id == "udev_rules" || id == "xpadneo" || id == "xone" || id == "ddc") {
            if (value != (state.value("value").toBool() ? "off" : "on")) return {};
            return {"set","sobi",id,value};
        }
        if (!id.contains(QRegularExpression("^ecran_[0-9]+_(luminosite|contraste|volume|entree)$"))) return {};
        for (const auto &group : groups) {
            for (const auto &item : group.toMap().value("items").toList()) {
                const auto spec = item.toMap();
                if (spec.value("id") != id) continue;
                if (spec.value("type") == "number") {
                    bool ok = false;
                    int n = value.toInt(&ok);
                    if (ok && n >= spec.value("min").toInt() && n <= spec.value("max").toInt())
                        return {"set","sobi",id,QString::number(n)+".0"};
                } else if (spec.value("type") == "choice") {
                    for (const auto &opt : spec.value("options").toList()) {
                        if (opt.toMap().value("value") != value) continue;
                        // Conserver les codes d'entrée numériques sous forme de chaînes JSON.
                        auto json = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
                        return {"set","sobi",id,QString::fromUtf8(json.mid(1,json.size()-2))};
                    }
                }
            }
        }
        return {};
    }
    Q_INVOKABLE void apply(QString id, QString value) {
        if (running) return;
        const auto args = command(snapshot,sections,id,value);
        if (args.isEmpty()) { feedback = "Appareil ou réglage indisponible. Actualisez la liste."; emit changed(); return; }
        testing = id == "test";
        feedback = testing ? "Pendant 10 secondes, appuyez sur les boutons et bougez les axes." : "Opération en cours…";
        start(args,true);
    }
};
