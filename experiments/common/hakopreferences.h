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

// Fichiers cachés (nom commençant par un point) : masqués par défaut.
inline bool showHidden() {
    return QSettings("Sora", "Hako").value("showHidden", false).toBool();
}

inline bool setShowHidden(bool value) {
    QSettings settings("Sora", "Hako");
    settings.setValue("showHidden", value);
    settings.sync();
    return settings.status() == QSettings::NoError;
}
}
