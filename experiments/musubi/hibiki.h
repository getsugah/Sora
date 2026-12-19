#pragma once
#include "modulesettings.h"

class Hibiki : public ModuleSettings {
    Q_OBJECT
public:
    Hibiki() : ModuleSettings("hibiki") {}
    static QStringList command(const QVariantMap &items, QString key, QString value) {
        const auto info = items.value(key).toMap();
        if (!info.value("available").toBool()) return {};
        if (key == "adaptive_rate" && value == (info.value("value").toBool() ? "off" : "on"))
            return {"set","hibiki",key,value};
        if (key == "restart_audio" || (key == "pipewire" && !info.value("value").toBool()))
            return {"run","hibiki",key};
        return {};
    }
    Q_INVOKABLE void apply(QString key,QString value) {
        if (running) return;
        const auto args = command(snapshot,key,value);
        if (args.isEmpty()) { feedback = "Réglage audio indisponible. Actualisez la page."; emit changed(); return; }
        feedback = "Opération audio en cours…";
        start(args,true);
    }
};
