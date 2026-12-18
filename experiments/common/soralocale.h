#pragma once
// Traductions de Qt (boutons standard « Annuler », dialogues, menus contextuels) dans la langue
// de la session. À appeler une fois après la création de l'application.
#include <QCoreApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

inline void installQtTranslations(QCoreApplication &app) {
    auto *qt = new QTranslator(&app);
    if (qt->load(QLocale(), "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(qt);
}
