#pragma once
#include "modulesettings.h"

class Drivers : public ModuleSettings {
    Q_OBJECT
    Q_PROPERTY(QVariantMap specs READ specs NOTIFY changed)
public:
    Drivers() : ModuleSettings("kudo") {}
    QVariantMap specs() const {
        QVariantMap result;
        for (const auto &section : sections)
            for (const auto &spec : section.toMap().value("items").toList())
                result.insert(spec.toMap().value("id").toString(),spec);
        return result;
    }
    static QStringList command(const QVariantMap &items, const QVariantMap &schema, QString id, QString value) {
        if (!schema.contains(id)) return {};
        const auto info = items.value(id).toMap();
        if (id == "install" || id == "install_extra") {
            const auto proposals = items.value("proposals").toMap();
            if (!proposals.value("available").toBool() || value.isEmpty() || value.startsWith('-')) return {};
            for (const auto &row : proposals.value("rows").toList()) {
                const auto action = row.toMap().value("action").toMap();
                if (action.value("item") == id && action.value("value").toString() == value)
                    return {"run","kudo",id,value};
            }
            return {};
        }
        // Le test OpenCL ne possède pas de sonde d'état dans le module.
        if (id == "opencl_check" && (info.isEmpty() || info.value("available").toBool()))
            return {"run","kudo",id};
        if (!info.value("available").toBool()) return {};
        if (id == "hip" && !info.value("value").toBool()) return {"run","kudo",id};
        static const QStringList toggles{"opencl","repo_firmware","repo_nonfree","repo_rpmfusion_free","repo_rpmfusion_nonfree"};
        if (!toggles.contains(id) || value != (info.value("value").toBool() ? "off" : "on")) return {};
        return {"set","kudo",id,value};
    }
    Q_INVOKABLE void apply(QString id,QString value) {
        if (running) return;
        const auto args = command(snapshot,specs(),id,value);
        if (args.isEmpty()) { feedback = "Proposition indisponible. Actualisez les pilotes."; emit changed(); return; }
        feedback = id == "opencl_check" ? "Calcul de vérification en cours…" : "Modification en cours…";
        start(args,true);
    }
};
