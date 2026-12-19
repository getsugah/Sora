#pragma once
#include "modulesettings.h"

class BootSettings : public ModuleSettings {
    Q_OBJECT
public:
    BootSettings() : ModuleSettings("hajime") {}
    static QStringList command(const QVariantMap &items, QString key, QString value) {
        if (key == "remove_kernel") {
            const auto kernels = items.value("kernels").toMap();
            if (!kernels.value("available").toBool() || value.isEmpty() || value.startsWith('-')) return {};
            for (const auto &entry : kernels.value("rows").toList()) {
                const auto row = entry.toMap();
                const auto action = row.value("action").toMap();
                if (action.value("item") == key && action.value("value") == value && row.value("title") == value)
                    return {"run","hajime",key,value};
            }
            return {};
        }
        const auto state = items.value(key).toMap();
        if (!state.value("available").toBool()) return {};
        if (key == "keep_journal") return {"run","hajime",key};
        if (key == "timeout") {
            bool ok = false;
            const int seconds = value.toInt(&ok);
            if (!ok || seconds < 1 || seconds > 30) return {};
            // musubictl interprète « 1 » comme un booléen.
            value = QString::number(seconds) + ".0";
        } else if (key == "default_entry") {
            if (value != "premier" && value != "dernier") return {};
        } else if (key == "os_prober" || key == "quiet" || key == "splash" || key == "iommu") {
            if (value != (state.value("value").toBool() ? "off" : "on")) return {};
        } else return {};
        return {"set","hajime",key,value};
    }
    Q_INVOKABLE void apply(QString key, QString value) {
        if (running) return;
        const auto args = command(snapshot,key,value);
        if (args.isEmpty()) { feedback = "Réglage indisponible. Actualisez la page."; emit changed(); return; }
        feedback = "Modification en cours…";
        start(args,true);
    }
};
