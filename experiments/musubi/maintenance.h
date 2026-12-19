#pragma once
#include "modulesettings.h"

class Maintenance : public ModuleSettings {
    Q_OBJECT
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
public:
    Maintenance() : ModuleSettings("mamori") {}
    QVariantList groups() const { return sections; }
    static QStringList command(const QVariantMap &items,const QVariantList &groups,QString id,QString value) {
        QVariantMap spec;
        for (const auto &group : groups)
            for (const auto &v : group.toMap().value("items").toList())
                if (v.toMap().value("id") == id) spec = v.toMap();
        if (spec.isEmpty()) return {};
        const auto info = items.value(id).toMap();
        if (id == "restart_unit") {
            const auto failed = items.value("failed").toMap();
            if (!failed.value("available").toBool() || value.isEmpty() || value.startsWith('-')) return {};
            for (const auto &row : failed.value("rows").toList()) {
                const auto action = row.toMap().value("action").toMap();
                if (action.value("item") == id && action.value("value") == value)
                    return {"run","mamori",id,value};
            }
            return {};
        }
        // Rapport et installation sont des actions sans sonde dans Mamori.
        if (!info.value("available",info.isEmpty() && (id == "report" || id == "install_updates")).toBool()) return {};
        static const QStringList actions{"report","check_updates","repair","install_updates","clean_packages","vacuum_journal","clean_thumbnails","psd_install"};
        static const QStringList toggles{"auto_updates","fstrim","journal_limit","zram","tmp_ram","ramdisk","firefox_ram"};
        if (actions.contains(id) && spec.value("type") == "action") return {"run","mamori",id};
        if (toggles.contains(id) && spec.value("type") == "toggle") {
            if (value != (info.value("value").toBool() ? "off" : "on")) return {};
        } else if (id == "zram_algo") {
            bool known = false;
            for (const auto &option : spec.value("options").toList())
                if (option.toMap().value("value") == value) known = true;
            if (!known) return {};
        } else if (id == "zram_size" || id == "swappiness" || id == "ramdisk_size") {
            bool ok = false;
            const int n = value.toInt(&ok), min = spec.value("min").toInt(), step = spec.value("step").toInt();
            if (!ok || step <= 0 || n < min || n > spec.value("max").toInt() || (n-min)%step) return {};
            value = QString::number(n)+".0";
        } else return {};
        return {"set","mamori",id,value};
    }
    Q_INVOKABLE void apply(QString id,QString value) {
        if (running) return;
        const auto args = command(snapshot,sections,id,value);
        if (args.isEmpty()) { feedback = "Action indisponible. Actualisez la page."; emit changed(); return; }
        feedback = id == "check_updates" ? "Recherche des mises à jour…" : "Opération en cours…";
        start(args,true);
    }
};
