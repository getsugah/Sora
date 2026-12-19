#pragma once
#include "modulesettings.h"
#include <QFileInfo>
#include <QStandardPaths>

class Gaming : public ModuleSettings {
    Q_OBJECT
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
public:
    Gaming() : ModuleSettings("gaming") {}
    QVariantList groups() const { return sections; }
    static QStringList command(const QVariantMap &items,const QVariantList &groups,QString id,QString value) {
        const auto info = items.value(id).toMap();
        if (id == "remove_tool" || id == "precharge_set") {
            const auto group = items.value(id == "remove_tool" ? "tools" : "precharge_games").toMap();
            if (!group.value("available").toBool() || value.isEmpty() || value.startsWith('-')) return {};
            if (id == "remove_tool" && (value.startsWith('.') || value.contains('/'))) return {};
            for (const auto &row : group.value("rows").toList()) {
                const auto action = row.toMap().value("action").toMap();
                if (action.value("item") == id && action.value("value") == value)
                    return {"run","gaming",id,value};
            }
            return {};
        }
        if (!info.value("available").toBool()) return {};
        static const QStringList installs{"install_steam","proton_ge","gamemode","vmtouch_install","vulkan_tools"};
        if (installs.contains(id)) return {"run","gaming",id};
        static const QStringList toggles{"max_map_count","split_lock","multiarch","precharge"};
        if (toggles.contains(id) && value == (info.value("value").toBool() ? "off" : "on"))
            return {"set","gaming",id,value};
        if (id == "scheduler" || id == "scheduler_mode") {
            for (const auto &group : groups) {
                for (const auto &v : group.toMap().value("items").toList()) {
                    auto spec = v.toMap();
                    if (spec.value("id") != id) continue;
                    for (const auto &o : info.value("options",spec.value("options")).toList())
                        if (o.toMap().value("value") == value) return {"set","gaming",id,value};
                }
            }
        }
        return {};
    }
    Q_INVOKABLE void launchSteam() {
        if (running || !snapshot.value("install_steam").toMap().value("value").toBool()) return;
        const auto steam = QStandardPaths::findExecutable("steam");
        if (!(steam.isEmpty() ? QProcess::startDetached("/usr/bin/flatpak",{"run","com.valvesoftware.Steam"})
                              : QProcess::startDetached(steam,QStringList{}))) {
            feedback = "Impossible de lancer Steam.";
            emit changed();
        }
    }
    Q_INVOKABLE void apply(QString id,QString value) {
        if (running) return;
        const auto args = command(snapshot,sections,id,value);
        if (args.isEmpty()) { feedback = "Choix indisponible. Actualisez la page."; emit changed(); return; }
        feedback = "Opération en cours…";
        start(args,true);
    }
};
