#pragma once
#include <QVariantMap>

// Les listes sont triées à nouveau après chaque détection. Ne jamais appliquer
// la sélection à une autre entrée qui aurait récupéré le même indice.
inline bool matchesConnection(const QVariantMap &hardware, const QVariantMap &command) {
    const auto key = command.value("key").toString();
    const QString list = key == "join" ? "available" : key == "pair" ? "nearby"
                         : command.value("wifi").toBool() ? "networks" : "paired";
    const auto row = hardware.value(list).toList().value(command.value("index", -1).toInt()).toMap();
    const auto id = command.value("target").toString();
    if (id.isEmpty() || id != row.value(key == "join" ? "ssid" : "id").toString()) return false;
    return key != "join" || (row.value("supported").toBool()
            && command.value("security").toString() == row.value("kind").toString());
}
