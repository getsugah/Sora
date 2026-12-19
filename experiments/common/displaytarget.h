#pragma once
#include <QVariantMap>

// Les indices KScreen peuvent changer après le branchement d’un autre écran.
inline bool matchesDisplay(const QVariantMap &hardware, const QVariantMap &command) {
    const auto screens = hardware.value("screens").toList();
    const auto screen = screens.value(command.value("index", -1).toInt()).toMap();
    const auto name = command.value("screenName").toString();
    if (name.isEmpty() || name != screen.value("name").toString()) return false;
    if (command.value("key") == "screenOption") return true;
    const auto mode = screen.value("modes").toList().value(command.value("mode", -1).toInt()).toMap();
    return command.value("key") == "display" && !mode.isEmpty()
        && mode.value("id").toString() == command.value("modeId").toString()
        && screen.value("currentModeId").toString() == command.value("previousMode").toString()
        && screen.value("scale").toDouble() == command.value("previousScale").toDouble();
}
