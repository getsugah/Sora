#pragma once
// Relie le singleton Sora.UI Theme d'un moteur QML au thème partagé.
// Chaque QQuickView a son propre moteur, donc son propre singleton.
#include "soratheme.h"
#include <QQmlEngine>

inline void attachSoraTheme(QQmlEngine *engine, SoraTheme *theme) {
    auto *singleton = engine->singletonInstance<QObject *>("Sora.UI", "Theme");
    if (!singleton) {
        qWarning("Sora UI introuvable : thème non appliqué");
        return;
    }
    singleton->setProperty("dark", theme->dark());
    QObject::connect(theme, &SoraTheme::darkChanged, singleton,
                     [singleton, theme] { singleton->setProperty("dark", theme->dark()); });
}
