#pragma once
#include "modulesettings.h"

class DiskSettings : public ModuleSettings {
    Q_OBJECT
public:
    DiskSettings() : ModuleSettings("kura") {}
    static QStringList command(const QVariantMap &items, const QString &id, const QString &value) {
        const bool test = id == "selftest";
        const auto section = items.value(id == "smartd" ? "smartd" : test ? "disks" : "mounts").toMap();
        if (!section.value("available").toBool()) return {};
        if (id == "smartd") {
            if (value != (section.value("value").toBool() ? "off" : "on")) return {};
            return {"set", "kura", id, value};
        }
        if ((!test && id != "mount_on" && id != "mount_off") || value.isEmpty() || value.startsWith('-')) return {};
        for (const auto &entry : section.value("rows").toList()) {
            const auto row = entry.toMap();
            auto actions = row.value("more").toList();
            actions << row.value("action");
            for (const auto &a : actions)
                if (a.toMap().value("item") == id && a.toMap().value("value") == value)
                    return {"run", "kura", id, value};
        }
        return {};
    }
    Q_INVOKABLE void apply(const QString &id, const QString &value) {
        if (running) return;
        const auto args = command(snapshot, id, value);
        if (!args.isEmpty()) start(args, true);
        else { feedback = "Sélection indisponible. Actualisez les disques."; emit changed(); }
    }
};
