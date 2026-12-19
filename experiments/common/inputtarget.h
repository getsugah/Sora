#pragma once
#include <QVariantMap>

// Après un branchement, l'indice seul peut désigner une autre souris.
inline bool matchesInput(const QVariantMap &hardware, const QVariantMap &command) {
    const auto index = command.value("index", -1).toInt();
    const auto key = command.value("key").toString();
    if (key == "layout") {
        const auto label = command.value("layoutName").toString();
        return !label.isEmpty() && hardware.value("layouts").toStringList().value(index) == label;
    }
    const auto row = hardware.value("pointers").toList().value(index).toMap();
    const auto path = command.value("pointerPath").toString();
    return !path.isEmpty() && row.value("path") == path && row.value("name") == command.value("pointerName")
        && row.contains(key) && QStringList{"pointerAcceleration","leftHanded","naturalScroll","tapToClick"}.contains(key);
}
