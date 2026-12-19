#pragma once
#include <QSettings>

namespace HakoPreferences {
inline bool singleClick() {
    return QSettings("Sora", "Hako").value("singleClick", true).toBool();
}

inline bool setSingleClick(bool value) {
    QSettings settings("Sora", "Hako");
    settings.setValue("singleClick", value);
    settings.sync();
    return settings.status() == QSettings::NoError;
}
}
